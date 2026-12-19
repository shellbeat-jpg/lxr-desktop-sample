/* MOD (1.2.14): host test of the Wobbler2 LFO shapes (lfo.c): range, rest without
 * a trigger, damping, ducking. Linked with the engine objects of test/engine
 * (tests/host/run.sh builds them); writes one value file per case. */
#include "Soundengine/DSPAudio/lfo.h"
#include "Soundengine/DSPAudio/VoiceSlot.h"
#include <stdio.h>
#include <math.h>
static int fail = 0;
static float lastMin, lastMax, lastVal;
static void run(const char* name, uint8_t wave, float frq, float ofs, uint8_t rtg, int trigEvery, int ticks)
{
	Lfo* l = &voiceSlots[0].u.c.lfo;
	lfo_init(l); l->waveform = wave; l->retrigger = rtg; l->modNodeValue = 1;
	l->phaseOffset = (uint32_t)(ofs * 0xffffffffu);
	lfo_setFreq(l, frq);
	float mn = 1e9, mx = -1e9, sum = 0, last = 0; int bad = 0;
	FILE* f = fopen(name, "w");
	for(int t=0;t<ticks;t++)
	{
		if(trigEvery && t % trigEvery == 0) lfo_retrigger(0);
		float v = lfo_calc(l);
		if(!(v >= 0.f && v <= 1.f)) bad++;
		if(v<mn) mn=v; if(v>mx) mx=v; sum += v; last = v;
		fprintf(f, "%f\n", v);
	}
	fclose(f);
	printf("%-10s min %.3f max %.3f mean %.3f last %.3f bad %d\n", name, mn, mx, sum/ticks, last, bad);
	if(bad) fail++;
	lastMin = mn; lastMax = mx; lastVal = last;
}
static void expect(const char* what, int ok)
{
	if(!ok) { printf("   FEHLER: %s\n", what); fail++; }
}
int main(void)
{
	const int S = (int)LFO_SR;	/* ticks per second */
	printf("LFO_SR %d\n", S);
	run("twg_own", LFO_TWANG, 0.35f, 0.3f, 0, S, 3*S);
	expect("twg swings", lastMax - lastMin > 0.3f);
	run("twg_none", LFO_TWANG, 0.35f, 0.3f, 7, 0, S);	/* never triggered: rests */
	expect("twg rests", lastMin == 0.5f && lastMax == 0.5f);
	run("pd1_free", LFO_PEND_1, 0.3f, 0.f, 0, 0, 20*S);
	run("pd2_free", LFO_PEND_2, 0.3f, 0.f, 0, 0, 20*S);
	run("pd2_damp", LFO_PEND_2, 0.3f, 0.999f, 0, 0, 20*S);
	expect("pd2 damped to rest", fabsf(lastVal - 0.5f) < 0.01f);
	run("pd2_fast", LFO_PEND_2, 1.0f, 0.f, 0, 0, 20*S);	/* after the damped one: moves again */
	expect("pd2 moves", lastMax - lastMin > 0.3f);
	run("pd2_kick", LFO_PEND_2, 0.3f, 0.5f, 1, 2*S, 10*S);
	run("dk1", LFO_DUCK_1, 0.3f, 0.f, 0, S/2, 2*S);
	expect("dk1 dips below, never above", lastMin < 0.05f && lastMax == 0.5f);
	run("en1_delay", LFO_ENV_1, 0.3f, 0.3f, 0, S/2, 2*S);
	expect("en1 rises", lastMax > 0.95f && lastMin == 0.5f);
	run("dk1_none", LFO_DUCK_1, 0.3f, 0.f, 0, 0, S);
	printf(fail ? "LFO: FEHLER\n" : "LFO: ok\n");
	return fail;
}
