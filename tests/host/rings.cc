// MOD: host test of Rings as effect (RingsFx) and engine core (RingsVoiceCore).
// Built by run.sh: g++ -DTEST with the Rings sources.
#include <cstdio>
#include <cstring>
#include <cmath>
#include <cstdint>
#include <cstdlib>
extern "C" {
#include "Soundengine/DSPAudio/FX/RingsFx.h"
#include "Soundengine/DSPAudio/RingsVoiceCore.h"
}

// the firmware's sine table (wavetable.c) for fm_voice.h: rings_sine.c fills it
extern "C" void rings_sineInit(void);
alignas(8) static uint8_t mem[65536];
static int fails = 0;
static void check(bool ok, const char* what) { printf("  %-52s %s\n", what, ok ? "ok" : "FAILED"); if(!ok) fails++; }

static float peakOf(const int32_t* o, int n) { float p = 0; for(int i = 0; i < n; i++) { float a = fabsf((float)o[i]); if(a > p) p = a; } return p; }

// effect: n blocks of 64 stereo samples, input from gen(block, i), returns peak and NaN
static float runFx(const uint8_t* set, const float* p, float wet, int blocks, float (*gen)(int, int), bool* finite, int trigTrack = -1)
{
	int16_t in[128]; int32_t out[128]; float peak = 0; *finite = true;
	for(int b = 0; b < blocks; b++)
	{
		for(int i = 0; i < 64; i++) in[i*2] = in[i*2+1] = (int16_t)(gen(b, i) * 32767.f);
		if(trigTrack >= 0 && b % 100 == 0) RingsFx_trigger((uint8_t)trigTrack, (uint8_t)(60 + (b / 100) % 12));
		memset(out, 0, sizeof out);
		RingsFx_process(mem, in, out, 64, 2, wet, p, set);
		float pk = peakOf(out, 128); if(pk > peak) peak = pk;
		for(int i = 0; i < 128; i++) if(out[i] != out[i]) *finite = false;
	}
	return peak;
}
static float silence(int, int) { return 0.f; }
static float lsbNoise(int, int) { return (float)((rand() % 9) - 4) / 32767.f; }
static float drums(int b, int i) { int t = (b % 50) * 64 + i; return 0.7f * expf(-t / 400.f) * sinf(t * 0.05f) + 0.2f * expf(-t / 100.f) * ((rand() / (float)RAND_MAX) * 2 - 1); }

int main()
{
	rings_sineInit();
	printf("== Rings-Effekt\n");
	const float p[4] = { 0.5f, 0.5f, 0.5f, 0.4f };
	for(uint8_t model = 0; model < RNG_NUM_MODELS; model++)
	{
		uint8_t set[3] = { model, 36, RNG_STR_OFF };
		bool fin; char what[64];
		RingsFx_init(mem, sizeof mem);
		float pk = runFx(set, p, 1.f, 200, silence, &fin);
		snprintf(what, sizeof what, "model %u: silence in -> silence out", model); check(pk == 0 && fin, what);
		RingsFx_init(mem, sizeof mem);
		pk = runFx(set, p, 1.f, 200, lsbNoise, &fin);
		snprintf(what, sizeof what, "model %u: noise below the gate -> silence", model); check(pk == 0 && fin, what);
		RingsFx_init(mem, sizeof mem);
		pk = runFx(set, p, 0.5f, 600, drums, &fin);
		snprintf(what, sizeof what, "model %u: drums -> sound, finite, no clip (%.0f)", model, pk); check(pk > 1000 && pk < 32767 && fin, what);
		pk = runFx(set, p, 1.f, 7000, silence, &fin);	// about 10 s (sympathetic: up to 8 s at damping 0.5)
		snprintf(what, sizeof what, "model %u: dies away to silence (idle)", model);
		int16_t in[128] = {0}; int32_t out[128] = {0}; RingsFx_process(mem, in, out, 64, 2, 1.f, p, set);
		check(peakOf(out, 128) == 0 && fin, what);
	}
	{
		uint8_t set[3] = { 2, 36, 1 }; bool fin;
		RingsFx_init(mem, sizeof mem);
		float pk = runFx(set, p, 0.5f, 600, drums, &fin, 0);
		check(pk > 1000 && fin, "strum track 1 with notes: sound, finite");
	}
	check(RingsFx_init(mem, 1000) == 0, "too small a buffer is refused");

	printf("== Rings-Engine\n");
	for(uint8_t model = 0; model < 5; model++)
	{
		RingsVoicePar par = { model, 0.5f, 0.5f, 0.5f, 0.4f, 1 };
		float exc[64] = {0}, out[64]; char what[64];
		ringsVoiceCore_init(mem, sizeof mem);
		float pk = 0; bool fin = true;
		for(int b = 0; b < 100; b++) { ringsVoiceCore_render(mem, exc, out, 64, &par, 130.8f, 0); for(float v : out) { pk = fmaxf(pk, fabsf(v)); fin &= std::isfinite(v); } }
		snprintf(what, sizeof what, "model %u: no strum -> silence", model); check(pk == 0 && fin, what);
		pk = 0;
		for(int b = 0; b < 700; b++) { ringsVoiceCore_render(mem, exc, out, 64, &par, 130.8f, b % 345 == 0); for(float v : out) { pk = fmaxf(pk, fabsf(v)); fin &= std::isfinite(v); } }
		snprintf(what, sizeof what, "model %u: strum -> sound, finite (%.2f)", model, pk); check(pk > 0.05f && pk < 2.f && fin, what);
		par.internalExciter = 0;
		ringsVoiceCore_init(mem, sizeof mem); pk = 0;
		for(int b = 0; b < 300; b++) { ringsVoiceCore_render(mem, exc, out, 64, &par, 130.8f, b % 100 == 0); for(float v : out) pk = fmaxf(pk, fabsf(v)); }
		snprintf(what, sizeof what, "model %u: exciter off, no transient -> silence", model); check(pk == 0, what);
	}
	//MOD (1.2.14): modal with fewer modes while FX3 runs (rings_lite), switched while it rings
	{
		RingsVoicePar par = { 0, 0.5f, 0.7f, 0.7f, 0.4f, 1 };
		float exc[64] = {0}, out[64];
		ringsVoiceCore_init(mem, sizeof mem);
		float pkFull = 0, pkLite = 0, jump = 0, last = 0; bool fin = true;
		for(int b = 0; b < 600; b++)
		{
			rings_lite = (b / 100) & 1;	// 28 / 20 modes, every 100 blocks
			ringsVoiceCore_render(mem, exc, out, 64, &par, 130.8f, b % 200 == 0);
			for(float v : out)
			{
				fin &= std::isfinite(v);
				if(rings_lite) pkLite = fmaxf(pkLite, fabsf(v)); else pkFull = fmaxf(pkFull, fabsf(v));
				jump = fmaxf(jump, fabsf(v - last)); last = v;
			}
		}
		rings_lite = 0;
		char what[80];
		snprintf(what, sizeof what, "modal 28/20 modes, switched live: finite (%.2f / %.2f)", pkFull, pkLite);
		check(fin && pkLite > 0.05f && pkFull > 0.05f, what);
		snprintf(what, sizeof what, "  no jump on switching (largest step %.2f)", jump);
		check(jump < pkFull, what);
	}
	printf(fails ? "RINGS: %d FAILED\n" : "RINGS: ok\n", fails);
	return fails ? 1 : 0;
}
