/*
 * RingsVoice.c
 *
 * MOD (XT): engine "rings" (RingsVoice.h, RingsVoiceCore.cc).
 *
 * SPDX-License-Identifier: GPL-3.0-only
 */
#include "Soundengine/DSPAudio/RingsVoice.h"
#include "Soundengine/DSPAudio/VoiceSlot.h"
#include "Soundengine/DSPAudio/EnginePost.h"
#include "Soundengine/DSPAudio/modulationNode.h"
#include "Soundengine/DSPAudio/FX/FxRamBuffer.h"
#include "Soundengine/DSPAudio/FX/MasterBus.h"	//MOD: masterBus_active
#include <string.h>
#include <math.h>

#define RINGS_OUT_GAIN	(1.5f * 32767.f)	/* strikes peak at about -6..-12 dBFS (host test) */
#define RINGS_TRN_GAIN	(0.1f / 32768.f / 127.f)	/* transient as exciter, below Rings' limiter */

volatile uint8_t ringsVoice_owner = RINGS_VOICE_NONE;
static volatile uint8_t ringsVoice_dirty = 0;	/* the buffer still holds Rings: clear it before the delay */

void RingsV_init(RingsVoice* v, uint8_t slot)
{
	enginePost_init((VoiceCommon*)v, slot, &v->MixerPageFilter[0]);
	const RingsVoicePar p = { 0, 0.5f, 0.5f, 0.5f, 0.4f, 1 };
	v->par = p;
	v->trn = 0;
	v->strum = 0;
	v->active = 0;	/* Rings itself is set up by the main loop (RingsV_tick) */
}

void RingsV_release(uint8_t slot)
{
	if(ringsVoice_owner != slot)
		return;
	ringsVoice_dirty = 1;
	ringsVoice_owner = RINGS_VOICE_NONE;
}

uint8_t RingsV_bufferFree(void)
{
	return ringsVoice_owner == RINGS_VOICE_NONE && !ringsVoice_dirty;
}

/* main loop: clearing the buffer and setting Rings up take too long for an
 * audio block; the first slot running the engine gets it */
void RingsV_tick(void)
{
	if(ringsVoice_dirty)
	{
		memset(FX_BUFFER_B, 0, sizeof(FX_BUFFER_B));	/* clean for slot B's delay */
		ringsVoice_dirty = 0;
	}
	if(ringsVoice_owner != RINGS_VOICE_NONE)
		return;
	for(uint8_t s = 0; s < NUM_VOICE_SLOTS; s++)
	{
		if(voiceSlots[s].engine != ENGINE_RINGS)
			continue;
		RingsVoice* v = &voiceSlots[s].u.rings;
		v->active = 0;
		ringsVoice_dirty = 1;	/* no delay in slot B while Rings is set up */
		if(ringsVoiceCore_init(FX_BUFFER_B, sizeof(FX_BUFFER_B)))
		{
			v->strum = 0;
			v->active = 1;
			ringsVoice_owner = s;
			ringsVoice_dirty = 0;
		}
		return;
	}
}

void RingsV_setRole(RingsVoice* v, const uint8_t role, const uint8_t itg, const float flt, const uint8_t isFloatModulator)
{
	const float f = isFloatModulator ? flt : itg / 127.f;
	switch(role)
	{
	case 0:
	{
		const uint8_t m = isFloatModulator ? (uint8_t)lrintf(flt * 127.f) : itg;
		v->par.model = m > 4 ? 4 : m;
		break;
	}
	case 1:	v->par.structure = f;	break;
	case 2:	v->par.brightness = f;	break;
	case 3:	v->par.damping = f;		break;
	case 4:	v->par.position = f;	break;
	case 5:	v->trn = isFloatModulator ? (uint8_t)lrintf(flt * 127.f) : itg;	break;
	default: v->par.internalExciter = (isFloatModulator ? lrintf(flt * 127.f) : itg) != 0;	break;
	}
}

void RingsV_trigger(RingsVoice* v, const uint8_t vel, const uint8_t note)
{
	lfo_retrigger(v->slot);
	modNode_updateValue(&velocityModulators[v->slot], vel/127.f);
	osc_setBaseNote(&v->osc, note);
	slopeEg2_trigger(&v->oscVolEg);
	v->velo = vel/127.f;
	transient_trigger(&v->transGen);
	SnapEg_trigger(&v->snapEg);
	enginePost_updatePan((VoiceCommon*)v);
	v->strum = 1;
}

void RingsV_calcAsync(RingsVoice* v)
{
	enginePost_calcAmp((VoiceCommon*)v, &v->ampFilterInput, &v->lastGain);
}

void RingsV_calcSyncBlock(RingsVoice* v, int16_t* buf, const uint8_t size)
{
	if(!v->active || ringsVoice_owner != v->slot)
	{
		memset(buf, 0, size * sizeof(int16_t));	/* another slot runs Rings */
		v->strum = 0;
		return;
	}
	int16_t tr[size];
	float exc[size], out[size];
	transient_calcBlock(&v->transGen, tr, size);
	const float g = v->trn * RINGS_TRN_GAIN;
	for(uint8_t i=0;i<size;i++)
		exc[i] = tr[i] * g;
	const uint8_t strum = v->strum;
	v->strum = 0;
	rings_lite = masterBus_active;	//MOD: fewer modes while FX3 runs
	ringsVoiceCore_render(FX_BUFFER_B, exc, out, size, &v->par, enginePost_pitch((VoiceCommon*)v), strum);
	for(uint8_t i=0;i<size;i++)
		buf[i] = enginePost_s16(out[i] * RINGS_OUT_GAIN);
	enginePost_block((VoiceCommon*)v, &v->MixerPageFilter[0], buf, size, v->ampFilterInput, v->lastGain);
}
