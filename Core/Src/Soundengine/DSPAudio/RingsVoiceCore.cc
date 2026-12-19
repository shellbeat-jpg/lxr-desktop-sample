/*
 * RingsVoiceCore.cc
 *
 * MOD (XT): Rings (Mutable Instruments, MIT, Emilie Gillet) as a voice engine
 * (RingsVoice.h). Same configuration as the Rings effect (RingsFx.cc): one
 * voice (2 strings, modal 28 modes) at half the sample rate, no reverb. Its
 * state (28 KB) lives in FX slot B's delay buffer, so only one slot can run it.
 *
 * SPDX-License-Identifier: GPL-3.0-only
 */

#include <new>
#include <string.h>
#include <math.h>
#include "rings/dsp/part.h"
#include "Soundengine/DSPAudio/RingsVoiceCore.h"

using namespace rings;

struct RingsVoiceState
{
	Part part;
	float downPrev;
	float upPrev;
	uint8_t idle;
};

extern "C" { volatile uint8_t rings_lite = 0; }

static_assert(sizeof(RingsVoiceState) <= 65536, "Rings must fit into FX_BUFFER_B (64 KB)");
static_assert(alignof(RingsVoiceState) <= 8, "FX_BUFFER_B is 8-byte aligned");

extern "C" uint8_t ringsVoiceCore_init(void* mem, uint32_t size)
{
	if(sizeof(RingsVoiceState) > size)
		return 0;
	memset(mem, 0, sizeof(RingsVoiceState));
	RingsVoiceState* s = new (mem) RingsVoiceState;
	s->part.Init(NULL);
	s->part.set_polyphony(1);
	s->part.set_model(RESONATOR_MODEL_MODAL);
	s->idle = 1;
	return 1;
}

static inline float ringsVoice_clamp01(const float x)
{
	return x < 0.f ? 0.f : x > 1.f ? 1.f : x;
}

static void ringsVoiceCore_renderBlock(void* mem, const float* exc, float* out, uint32_t size,
		const RingsVoicePar* p, float f0, uint8_t strum)
{
	RingsVoiceState* s = (RingsVoiceState*)mem;

	//idle: nothing excites it and it has died away (about -100 dBFS)
	float excPeak = 0.f;
	for(uint32_t i = 0; i < size; i++)
	{
		const float a = fabsf(exc[i]);
		if(a > excPeak) excPeak = a;
	}
	if(s->idle && !strum && excPeak < 1e-6f)
	{
		memset(out, 0, size * sizeof(float));
		return;
	}

	s->part.set_model((ResonatorModel)(p->model < 5 ? p->model : 0));
	s->part.set_modal_resolution(rings_lite ? RINGS_MODES_LITE : RINGS_MODES_FULL);
	Patch patch;
	patch.structure = ringsVoice_clamp01(p->structure);
	patch.brightness = ringsVoice_clamp01(p->brightness);
	patch.damping = ringsVoice_clamp01(p->damping);
	patch.position = ringsVoice_clamp01(p->position);

	PerformanceState ps;
	ps.internal_exciter = p->internalExciter != 0;
	ps.internal_strum = false;
	ps.internal_note = false;
	//pitch of the voice (with its modulation) as the tonic, MIDI note number
	ps.tonic = f0 > 1.f ? 69.f + 12.f * log2f(f0 * (1.f / 440.f)) : 0.f;
	ps.note = 0.f;
	ps.fm = 0.f;
	int32_t chord = (int32_t)(patch.structure * (float)(kNumChords - 1) + 0.5f);
	ps.chord = chord < 0 ? 0 : chord >= kNumChords ? kNumChords - 1 : chord;

	float outPeak = 0.f;
	for(uint32_t pos = 0; pos < size; pos += 2 * kMaxBlockSize)
	{
		const uint32_t n2 = (size - pos) < 2 * kMaxBlockSize ? (size - pos) : 2 * kMaxBlockSize;
		const uint32_t n = n2 / 2;
		float ib[kMaxBlockSize], ob[kMaxBlockSize], ab[kMaxBlockSize];
		for(uint32_t j = 0; j < n; j++)
		{
			const float a = exc[pos + j*2], b = exc[pos + j*2 + 1];
			ib[j] = 0.25f * s->downPrev + 0.5f * a + 0.25f * b;
			s->downPrev = b;
		}
		ps.strum = strum && pos == 0;
		s->part.Process(ps, patch, ib, ob, ab, n);
		for(uint32_t j = 0; j < n; j++)
		{
			const float m = 0.5f * (ob[j] + ab[j]);
			out[pos + j*2] = 0.5f * (s->upPrev + m);
			out[pos + j*2 + 1] = m;
			s->upPrev = m;
			if(fabsf(m) > outPeak) outPeak = fabsf(m);
		}
	}
	//MOD: idle below -80 dBFS (was -100): stops computing sooner after a note
	s->idle = (excPeak < 1e-6f && outPeak < 1e-4f) ? 1 : 0;
}

//flush-to-zero while Rings runs (as in RingsFx.cc)
extern "C" void ringsVoiceCore_render(void* mem, const float* exc, float* out, uint32_t size,
		const RingsVoicePar* p, float f0, uint8_t strum)
{
#if defined(__arm__)
	uint32_t fpscr;
	__asm volatile("vmrs %0, fpscr" : "=r"(fpscr));
	__asm volatile("vmsr fpscr, %0" : : "r"(fpscr | (1u << 24)) : "memory");
	ringsVoiceCore_renderBlock(mem, exc, out, size, p, f0, strum);
	__asm volatile("vmsr fpscr, %0" : : "r"(fpscr) : "memory");
#else
	ringsVoiceCore_renderBlock(mem, exc, out, size, p, f0, strum);
#endif
}
