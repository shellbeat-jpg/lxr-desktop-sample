/*
 * RingsFx.cc
 *
 * MOD (XT): Rings (Mutable Instruments, MIT) as an effect of FX slot A,
 * see RingsFx.h. One voice (2 strings, modal 28 modes) at half the sample
 * rate (22070 Hz), no reverb: the full version took about half of the CPU.
 *
 * SPDX-License-Identifier: GPL-3.0-only
 */

#include <new>
#include <string.h>
#include "rings/dsp/part.h"
#include "rings/dsp/strummer.h"
#include "Soundengine/DSPAudio/FX/RingsFx.h"
#include "Soundengine/DSPAudio/RingsVoiceCore.h"	//MOD: rings_lite

using namespace rings;

//the input is trimmed before the resonator: Rings' output limiter saturates
//from about 0.12 of full scale on, drums reach 0.7 (measured with the host
//prototype); the output gets it back
static const float kInTrim = 0.05f;
static const float kInScale = kInTrim / 32768.f;
static const float kOutScale = 0.5f / kInTrim * 32768.f;
static const int kSeqDefaultNote = 60;	//SEQ_DEFAULT_NOTE (sequencer.h)

struct RingsFxState
{
	Part part;
	Strummer strummer;
	float note;			//held note of the strum track (semitones from the tonic)
	uint8_t lastTrack;	//strum source this state was last run with
	float downPrev;		//half rate: last input sample, last output samples
	float upPrevL, upPrevR;
	uint8_t idle;		//silent in and out: Rings is not run (only the dry signal)
};

static_assert(sizeof(RingsFxState) <= 65536, "Rings must fit into FX_BUFFER (64 KB)");
static_assert(alignof(RingsFxState) <= 8, "FX_BUFFER is 8-byte aligned");

static volatile uint8_t ringsFx_trigFlags = 0;	//bit n = track n+1 triggered since the last block
static volatile int8_t ringsFx_trigNote[8];

extern "C" uint8_t RingsFx_init(void* mem, uint32_t size)
{
	if(sizeof(RingsFxState) > size)
		return 0;
	memset(mem, 0, sizeof(RingsFxState));
	RingsFxState* s = new (mem) RingsFxState;
	s->part.Init(NULL);
	s->part.set_polyphony(1);	//one voice (2 strings / 28 modes): load
	s->part.set_model(RESONATOR_MODEL_SYMPATHETIC_STRING);
	s->strummer.Init(0.01f, kSampleRate / kMaxBlockSize);
	s->note = 0.f;
	s->lastTrack = 0xff;
	ringsFx_trigFlags = 0;
	return 1;
}

extern "C" void RingsFx_trigger(uint8_t track, uint8_t note)
{
	if(track >= 8)
		return;
	ringsFx_trigNote[track] = (int8_t)((int)note - kSeqDefaultNote);
	ringsFx_trigFlags |= (uint8_t)(1u << track);
}

static inline int32_t ringsFx_sat16(const int32_t x)
{
	return x < -32768 ? -32768 : x > 32767 ? 32767 : x;
}

static inline float ringsFx_clamp01(const float x)
{
	return x < 0.f ? 0.f : x > 1.f ? 1.f : x;
}

static void ringsFx_processBlock(void* mem, const int16_t* in, int32_t* out, uint32_t size, uint8_t channels,
		float dryWet, const float* p, const uint8_t* settings);

//flush-to-zero while Rings runs: in silence its filters decay into denormal
//numbers, which the FPU computes many times slower (measured: DSP load over
//100 % with the sends at 0, lower with a signal)
extern "C" void RingsFx_process(void* mem, const int16_t* in, int32_t* out, uint32_t size, uint8_t channels,
		float dryWet, const float* p, const uint8_t* settings)
{
#if defined(__arm__)
	uint32_t fpscr;
	__asm volatile("vmrs %0, fpscr" : "=r"(fpscr));
	__asm volatile("vmsr fpscr, %0" : : "r"(fpscr | (1u << 24)) : "memory");
	ringsFx_processBlock(mem, in, out, size, channels, dryWet, p, settings);
	__asm volatile("vmsr fpscr, %0" : : "r"(fpscr) : "memory");
#else
	ringsFx_processBlock(mem, in, out, size, channels, dryWet, p, settings);
#endif
}

static void ringsFx_processBlock(void* mem, const int16_t* in, int32_t* out, uint32_t size, uint8_t channels,
		float dryWet, const float* p, const uint8_t* settings)
{
	RingsFxState* s = (RingsFxState*)mem;

	const uint8_t model = settings[RNG_MDL] < RNG_NUM_MODELS ? settings[RNG_MDL] : 1;
	s->part.set_model((ResonatorModel)model);
	s->part.set_modal_resolution(rings_lite ? RINGS_MODES_LITE : RINGS_MODES_FULL);	//MOD

	Patch patch;
	patch.structure = ringsFx_clamp01(p[0]);
	patch.brightness = ringsFx_clamp01(p[1]);
	patch.damping = ringsFx_clamp01(p[2]);
	patch.position = ringsFx_clamp01(p[3]);

	const uint8_t src = settings[RNG_STR] <= RNG_STR_MAX ? settings[RNG_STR] : RNG_STR_OFF;
	uint8_t frq = settings[RNG_FRQ];
	if(frq < RNG_FRQ_MIN) frq = RNG_FRQ_MIN;
	if(frq > RNG_FRQ_MAX) frq = RNG_FRQ_MAX;

	//triggers since the last block: only those of the strum track count
	const uint8_t flags = ringsFx_trigFlags;
	ringsFx_trigFlags = 0;
	if(src != s->lastTrack)
	{
		s->note = 0.f;
		s->lastTrack = src;
	}
	bool strumNow = false;
	if(src >= 1 && src <= 7 && (flags & (1u << (src - 1))))
	{
		strumNow = true;
		s->note = (float)ringsFx_trigNote[src - 1];
	}

	PerformanceState ps;
	ps.internal_exciter = false;		//the FX input excites the resonator
	ps.internal_note = src < 1 || src > 7;	//no note: tonic only
	ps.internal_strum = src == RNG_STR_AUTO;	//onsets of the input
	ps.strum = false;
	ps.tonic = (float)frq;
	ps.note = ps.internal_note ? 0.f : s->note;
	ps.fm = 0.f;
	int32_t chord = (int32_t)(patch.structure * (float)(kNumChords - 1) + 0.5f);
	ps.chord = chord < 0 ? 0 : chord >= kNumChords ? kNumChords - 1 : chord;

	//noise gate: a block below about -72 dBFS (dither, leftovers of the voices)
	//would make the resonators ring on noise, they get silence instead
	int32_t peak = 0;
	for(uint32_t i = 0; i < size * 2; i++)
	{
		const int32_t a = in[i] < 0 ? -in[i] : in[i];
		if(a > peak) peak = a;
	}
	const float gate = peak > 8 ? 1.f : 0.f;

	//idle: no input and the resonators have died away (below 1 LSB at the output).
	//Then Rings is skipped: measured on the LXR, it took more time in silence than
	//with a signal. A strum or an input wakes it up.
	if(s->idle && peak <= 8 && !strumNow)
	{
		if(channels == 2)
			for(uint32_t i = 0; i < size * 2; i++) out[i] += (int32_t)(in[i] * (1.f - ringsFx_clamp01(dryWet)));
		else
			for(uint32_t i = 0; i < size; i++) out[i*2] += (int32_t)(in[i*2] * (1.f - ringsFx_clamp01(dryWet)));
		return;
	}
	float outPeak = 0.f;

	//half sample rate (kSampleRate 22070): 2:1 down with a [1 2 1]/4 filter, up
	//with linear interpolation
	const float wet = ringsFx_clamp01(dryWet);
	const float inGain = 0.5f * kInScale * gate;
	for(uint32_t pos = 0; pos < size; pos += 2 * kMaxBlockSize)
	{
		const uint32_t n2 = (size - pos) < 2 * kMaxBlockSize ? (size - pos) : 2 * kMaxBlockSize;
		const uint32_t n = n2 / 2;
		float ib[kMaxBlockSize], ob[kMaxBlockSize], ab[kMaxBlockSize];
		const int16_t* x = &in[pos * 2];
		for(uint32_t j = 0; j < n; j++)
		{
			const float a = (float)((int32_t)x[j*4] + x[j*4+1]) * inGain;
			const float b = (float)((int32_t)x[j*4+2] + x[j*4+3]) * inGain;
			ib[j] = 0.25f * s->downPrev + 0.5f * a + 0.25f * b;
			s->downPrev = b;
		}

		ps.strum = strumNow && pos == 0;	//strum only in the first sub-block
		s->strummer.Process(ps.internal_strum ? ib : NULL, n, &ps);
		s->part.Process(ps, patch, ib, ob, ab, n);

		int32_t* o = &out[pos * 2];
		for(uint32_t j = 0; j < n; j++)
		{
			const float l[2] = { 0.5f * (s->upPrevL + ob[j]), ob[j] };
			const float r[2] = { 0.5f * (s->upPrevR + ab[j]), ab[j] };
			s->upPrevL = ob[j];
			s->upPrevR = ab[j];
			const float m = (ob[j] < 0.f ? -ob[j] : ob[j]) + (ab[j] < 0.f ? -ab[j] : ab[j]);
			if(m > outPeak) outPeak = m;
			for(uint32_t k = 0; k < 2; k++)
			{
				const uint32_t i = j * 2 + k;
				const float dl = x[i*2], dr = x[i*2+1];
				if(channels == 2)
				{
					o[i*2] += ringsFx_sat16((int32_t)(dl + (l[k] * kOutScale - dl) * wet));
					o[i*2+1] += ringsFx_sat16((int32_t)(dr + (r[k] * kOutScale - dr) * wet));
				}
				else
				{
					//mono: both outputs of Rings
					o[i*2] += ringsFx_sat16((int32_t)(dl + ((l[k] + r[k]) * 0.5f * kOutScale - dl) * wet));
				}
			}
		}
	}
	s->idle = (peak <= 8 && outPeak * kOutScale < 1.f) ? 1 : 0;
}
