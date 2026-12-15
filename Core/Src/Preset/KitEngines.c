/*
 * KitEngines.c
 *
 * Copyright (C) 2026 tunefish.at
 * SPDX-License-Identifier: GPL-3.0-only
 *
 * This file is part of OpenElixir-02, based on the LXR firmware. It is
 * licensed under the GNU General Public License version 3, with the
 * additional permission and terms in NOTICE.md. See LICENSE and NOTICE.md in
 * the root of the repository.
 */

#include "Preset/KitEngines.h"
#include "Preset/InitKit.h"
#include "menu/menu.h"
#include "Soundengine/MIDI/MidiMessages.h"
#include "frontPanelParser_ui.h"
#include "Preset/PresetManager.h"
#include "Soundengine/Sequencer/sequencer.h"
#include <string.h>
#include "Soundengine/DSPAudio/FX/MasterBus.h"	//MOD: FX3 setting order
#include "menu/CcNr2Text.h"	//MOD: getNumModTargets
#include "Soundengine/FxBus.h"	//MOD: FXBUS_NUM_MODES
#include "Soundengine/DSPAudio/FX/RingsFx.h"	//PROTOTYPE

uint8_t kitEngines[KIT_DATA_SIZE] = { ENGINE_DRUM, ENGINE_DRUM, ENGINE_DRUM, ENGINE_SNARE, ENGINE_CYMBAL, ENGINE_HIHAT,
		KIT_SEND_DEFAULT, KIT_SEND_DEFAULT, KIT_SEND_DEFAULT, KIT_SEND_DEFAULT, KIT_SEND_DEFAULT, KIT_SEND_DEFAULT, 0,
		KIT_SEND_DEFAULT, KIT_SEND_DEFAULT, KIT_SEND_DEFAULT, KIT_SEND_DEFAULT, KIT_SEND_DEFAULT, KIT_SEND_DEFAULT,
		0, 0, 127, 0, 20, 40, 0, 127, 0, 0, 0, 0, 64, 51, 64, 47, 95, 64, 47, 64, 0,	//MOD: FX3 off (kitEngines_fx3Defaults)
		0, KIT_T7_COARSE_ZERO, 0, 0, 0 };	//MOD: track 7 as track 6
//MOD: FX3 defaults: no saturation, full band, threshold 0 dB, ratio 1:1 (off), no gain, 100 % wet
static const uint8_t kitEngines_fx3Defaults[KIT_FX3_SIZE] = { 0, 0, 127, 0, 20, 40, 0, 127, 0, 0, 0, 0, 64, 51, 64, 47, 95, 64, 47, 64, 0 };	//EQ flat: mids 300 Hz / 3 kHz, Q 1
uint8_t kitEngines_ram[NUM_KIT_SLOTS][KIT_DATA_SIZE];

static const char kitEngines_signature[4] = { 'O', 'E', '0', '2' };
//---------------------------------------------------
//MOD: an extra LFO (x: 0..5 = 2nd LFO of voice x+1, 6 = track 7) as stock: no target
static void kitEngines_lfoXStock(uint8_t* s, const uint8_t x)
{
	static const uint8_t def[KIT_LFOX_STRIDE] = { 32, 0, 0, 0, 0, 0, 1, 0 };
	memcpy(s, def, KIT_LFOX_STRIDE);
	s[LFOX_VOI] = (uint8_t)(x < NUM_VOICE_SLOTS ? x + 1 : NUM_VOICE_SLOTS);
}
//---------------------------------------------------
void kitEngines_setStock(uint8_t* engines)
{
	for(uint8_t slot=0;slot<NUM_VOICE_SLOTS;slot++)
	{
		engines[slot] = slot_stockEngine(slot);
		engines[KIT_SEND_OFFSET + slot] = KIT_SEND_DEFAULT;	//MOD
		engines[KIT_SENDB_OFFSET + slot] = KIT_SEND_DEFAULT;
	}
	memcpy(&engines[KIT_FX3_OFFSET], kitEngines_fx3Defaults, KIT_FX3_SIZE);	//MOD
	engines[KIT_FXMODE_OFFSET] = 0;	//MOD: FX order A>B
	engines[KIT_T7_OFFSET] = 0;		//MOD: track 7 as track 6
	engines[KIT_T7_OFFSET + 1] = KIT_T7_COARSE_ZERO;
	engines[KIT_T7_OFFSET + KIT_T7_SENDA] = 0;
	engines[KIT_T7_OFFSET + KIT_T7_SENDB] = 0;
	engines[KIT_T7_OFFSET + KIT_T7_PAN] = 0;
	for(uint8_t x=0;x<KIT_LFOX_NUM;x++)	//MOD: extra LFOs off
		kitEngines_lfoXStock(&engines[KIT_LFOX_OFFSET + x*KIT_LFOX_STRIDE], x);
	engines[KIT_OSX_OFFSET] = 0;	//MOD: all voices follow the global sample rate
	memset(&engines[KIT_OCT_OFFSET], OCT_RND_OFF, KIT_OCT_SIZE);	//MOD: no random octave
	memset(&engines[KIT_CHK_OFFSET], 0, KIT_CHK_SIZE);	//MOD: no choke groups B, C
	engines[KIT_RNG_OFFSET + RNG_MDL] = 1;	//PROTOTYPE: Rings: sympathetic strings, C2, no strum
	engines[KIT_RNG_OFFSET + RNG_FRQ] = 36;
	engines[KIT_RNG_OFFSET + RNG_STR] = RNG_STR_OFF;
}
//---------------------------------------------------
void kitEngines_init(void)
{
	kitEngines_setStock(kitEngines);
	for(uint8_t kit=0;kit<NUM_KIT_SLOTS;kit++)
	{
		kitEngines_setStock(kitEngines_ram[kit]);
	}
}
//---------------------------------------------------
uint8_t kitEngines_encode(const uint8_t* engines, uint8_t* block)
{
	memcpy(block, kitEngines_signature, 4);
	block[4] = NUM_VOICE_SLOTS;
	memcpy(&block[5], engines, NUM_VOICE_SLOTS);
	//MOD: the sends into slot A, the order of the FX slots, the sends into slot B
	uint8_t* o = &block[KIT_ENGINES_BLOCK_SIZE];
	o[0] = 'S'; o[1] = 'N'; o[2] = 'A'; o[3] = NUM_VOICE_SLOTS;
	memcpy(&o[4], &engines[KIT_SEND_OFFSET], NUM_VOICE_SLOTS);
	o += 4 + NUM_VOICE_SLOTS;
	o[0] = 'O'; o[1] = 'R'; o[2] = 'D'; o[3] = 1; o[4] = engines[KIT_FXMODE_OFFSET];
	o += 5;
	o[0] = 'S'; o[1] = 'N'; o[2] = 'B'; o[3] = NUM_VOICE_SLOTS;
	memcpy(&o[4], &engines[KIT_SENDB_OFFSET], NUM_VOICE_SLOTS);
	o += 4 + NUM_VOICE_SLOTS;
	o[0] = 'F'; o[1] = 'X'; o[2] = '3'; o[3] = KIT_FX3_SIZE;	//MOD: FX3 settings
	memcpy(&o[4], &engines[KIT_FX3_OFFSET], KIT_FX3_SIZE);
	o += 4 + KIT_FX3_SIZE;
	o[0] = 'T'; o[1] = 'R'; o[2] = '7'; o[3] = KIT_T7_SIZE;	//MOD: track 7 waveform, pitch, sends, pan
	memcpy(&o[4], &engines[KIT_T7_OFFSET], KIT_T7_SIZE);
	o += 4 + KIT_T7_SIZE;
	o[0] = 'L'; o[1] = 'F'; o[2] = 'X'; o[3] = KIT_LFOX_SIZE;	//MOD: extra LFOs
	memcpy(&o[4], &engines[KIT_LFOX_OFFSET], KIT_LFOX_SIZE);
	o += 4 + KIT_LFOX_SIZE;
	o[0] = 'O'; o[1] = 'S'; o[2] = 'X'; o[3] = 1; o[4] = engines[KIT_OSX_OFFSET];	//MOD: global sample rate exclusions
	o += 5;
	o[0] = 'O'; o[1] = 'C'; o[2] = 'T'; o[3] = KIT_OCT_SIZE;	//MOD: random octave of the tracks
	memcpy(&o[4], &engines[KIT_OCT_OFFSET], KIT_OCT_SIZE);
	o += 4 + KIT_OCT_SIZE;
	o[0] = 'C'; o[1] = 'H'; o[2] = 'K'; o[3] = KIT_CHK_SIZE;	//MOD: choke groups B, C
	o[4] = engines[KIT_CHK_OFFSET]; o[5] = engines[KIT_CHK_OFFSET+1];
	o += 4 + KIT_CHK_SIZE;
	o[0] = 'R'; o[1] = 'N'; o[2] = 'G'; o[3] = KIT_RNG_SIZE;	//PROTOTYPE: Rings
	memcpy(&o[4], &engines[KIT_RNG_OFFSET], KIT_RNG_SIZE);
	return KIT_DATA_BLOCK_SIZE;
}
//---------------------------------------------------
void kitEngines_decode(const uint8_t* block, const uint16_t size, uint8_t* engines)
{
	kitEngines_setStock(engines);
	if(size < KIT_ENGINES_BLOCK_SIZE || memcmp(block, kitEngines_signature, 4) != 0 || block[4] < NUM_VOICE_SLOTS)
		return;
	for(uint8_t slot=0;slot<NUM_VOICE_SLOTS;slot++)
	{
		if(block[5+slot] < NUM_ENGINES)
			engines[slot] = block[5+slot];
	}
	//MOD: tagged parts after the engines (kits without them keep the defaults)
	uint16_t e = (uint16_t)(5u + block[4]);
	while(size >= e + 4u && size >= e + 4u + block[e+3])
	{
		const uint8_t* t = &block[e];
		const uint8_t n = t[3];
		if(t[0] == 'S' && t[1] == 'N' && (t[2] == 'A' || t[2] == 'B') && n >= NUM_VOICE_SLOTS)
		{
			const uint8_t offset = t[2] == 'A' ? KIT_SEND_OFFSET : KIT_SENDB_OFFSET;
			for(uint8_t slot=0;slot<NUM_VOICE_SLOTS;slot++)
				engines[offset + slot] = t[4+slot] > 127 ? KIT_SEND_DEFAULT : t[4+slot];
		}
		else if(t[0] == 'T' && t[1] == 'R' && t[2] == '7' && n >= 2)	//MOD: track 7 (1.2.11 tests: 2 bytes)
		{
			engines[KIT_T7_OFFSET] = t[4] <= 127 ? t[4] : 0;
			engines[KIT_T7_OFFSET + 1] = t[5] <= 2 * KIT_T7_COARSE_ZERO ? t[5] : KIT_T7_COARSE_ZERO;
			for(uint8_t k = KIT_T7_SENDA; k < KIT_T7_SIZE; k++)
				engines[KIT_T7_OFFSET + k] = (k < n && t[4+k] <= 128) ? t[4+k] : 0;
		}
		else if(t[0] == 'L' && t[1] == 'F' && t[2] == 'X' && n >= KIT_LFOX_STRIDE)	//MOD: extra LFOs
		{
			for(uint8_t i=0;i<KIT_LFOX_SIZE && i<n;i++)
			{
				const uint8_t k = (uint8_t)(i % KIT_LFOX_STRIDE), v = t[4+i];
				uint8_t* s = &engines[KIT_LFOX_OFFSET + i];
				if(k == LFOX_VOI)	{ if(v >= 1 && v <= NUM_VOICE_SLOTS) *s = v; }
				else if(v <= 127)	*s = v;
			}
		}
		else if(t[0] == 'O' && t[1] == 'S' && t[2] == 'X' && n >= 1)	//MOD
			engines[KIT_OSX_OFFSET] = t[4] & ((1u << NUM_VOICE_SLOTS) - 1u);
		else if(t[0] == 'C' && t[1] == 'H' && t[2] == 'K')	//MOD: choke groups B, C
		{
			for(uint8_t k=0;k<KIT_CHK_SIZE && k<n;k++)
				engines[KIT_CHK_OFFSET + k] = t[4+k] & 0x7Fu;
		}
		else if(t[0] == 'R' && t[1] == 'N' && t[2] == 'G' && n >= KIT_RNG_SIZE)	//PROTOTYPE: Rings
		{
			if(t[4+RNG_MDL] < RNG_NUM_MODELS)	engines[KIT_RNG_OFFSET + RNG_MDL] = t[4+RNG_MDL];
			if(t[4+RNG_FRQ] >= RNG_FRQ_MIN && t[4+RNG_FRQ] <= RNG_FRQ_MAX)	engines[KIT_RNG_OFFSET + RNG_FRQ] = t[4+RNG_FRQ];
			if(t[4+RNG_STR] <= RNG_STR_MAX)	engines[KIT_RNG_OFFSET + RNG_STR] = t[4+RNG_STR];
		}
		else if(t[0] == 'O' && t[1] == 'C' && t[2] == 'T')	//MOD: random octave
		{
			for(uint8_t k=0;k<KIT_OCT_SIZE && k<n;k++)
				engines[KIT_OCT_OFFSET + k] = t[4+k] < OCT_RND_NUM ? t[4+k] : OCT_RND_OFF;
		}
		else if(t[0] == 'O' && t[1] == 'R' && t[2] == 'D' && n >= 1)
			engines[KIT_FXMODE_OFFSET] = t[4] < FXBUS_NUM_MODES ? t[4] : 0;
		else if(t[0] == 'F' && t[1] == 'X' && t[2] == '3' && n >= 9)
		{
			//MOD: FX3 settings (ORD and AMU 0/1, the others 0..127); the first test
			//builds wrote 9 to 20 bytes: the missing ones keep their default
			for(uint8_t k=0;k<KIT_FX3_SIZE;k++)
			{
				const uint8_t max = masterBus_maxValue(k);
				engines[KIT_FX3_OFFSET + k] = (k >= n || t[4+k] > max) ? kitEngines_fx3Defaults[k] : t[4+k];
			}
		}
		else if(!((t[0] >= 'A' && t[0] <= 'Z' && t[1] >= 'A' && t[1] <= 'Z') && ((t[2] >= 'A' && t[2] <= 'Z') || (t[2] >= '0' && t[2] <= '9'))))
			break;	//not a part: data that isn't ours
		e = (uint16_t)(e + 4u + n);
	}
}
//---------------------------------------------------
uint8_t kitEngines_stockSlot(const uint8_t engine)
{
	switch(engine)
	{
	case ENGINE_SNARE:	return 3;
	case ENGINE_CYMBAL:	return 4;
	case ENGINE_HIHAT:	return 5;
	default:			return 0;
	}
}
//---------------------------------------------------
static uint8_t kitEngines_isRolePar(const uint8_t slot, const uint16_t par)
{
	for(uint8_t role=0;role<NUM_SLOT_ROLES;role++)
	{
		if(slot_rolePar[slot][role] == par)
			return 1;
	}
	return 0;
}
//---------------------------------------------------
uint8_t kitEngines_rolePar2Slot(const uint16_t par)
{
	for(uint8_t slot=0;slot<NUM_VOICE_SLOTS;slot++)
	{
		if(kitEngines_isRolePar(slot, par))
			return slot;
	}
	return NUM_VOICE_SLOTS;
}
//---------------------------------------------------
int8_t kitEngines_ownRole(const uint16_t par, uint8_t* engine)
{
	const uint8_t slot = kitEngines_rolePar2Slot(par);
	if(slot >= NUM_VOICE_SLOTS || kitEngines[slot] < ENGINE_MODAL)
		return -1;
	*engine = kitEngines[slot];
	for(uint8_t role=0;role<NUM_SLOT_ROLES;role++)
	{
		if(slot_rolePar[slot][role] == par)
			return (int8_t)role;
	}
	return -1;
}
//---------------------------------------------------
static void kitEngines_sendPar(const uint8_t par)
{
	if(par < 128)
		frontPanel_sendData(MIDI_CC, par, activeParameters[par]);
	else
		frontPanel_sendData(CC_2, (uint8_t)(par-128), activeParameters[par]);
}
//---------------------------------------------------
#define NUM_PER_SLOT_GROUPS	21
#define NUM_SLOT_PARAMS		(6 + NUM_PER_SLOT_GROUPS + NUM_SLOT_ROLES)
//The sound parameters of a slot, in the same order for every slot (entry i has
//the same function in all slots). Slot 6 additionally has decay B.
static void kitEngines_slotParams(const uint8_t slot, uint8_t* list)
{
	static const uint8_t oscWave[NUM_VOICE_SLOTS] = { PAR_OSC_WAVE_DRUM1, PAR_OSC_WAVE_DRUM2, PAR_OSC_WAVE_DRUM3, PAR_OSC_WAVE_SNARE, PAR_WAVE1_CYM, PAR_WAVE1_HH };
	static const uint8_t pan[NUM_VOICE_SLOTS] = { PAR_PAN1, PAR_PAN2, PAR_PAN3, PAR_PAN4, PAR_PAN5, PAR_PAN6 };
	//parameter groups with one parameter per slot in slot order
	static const uint8_t perSlot[NUM_PER_SLOT_GROUPS] =
	{
		PAR_FILTER_FREQ_1, PAR_RESO_1, PAR_VOL_SLOPE1, PAR_VOL1, PAR_DRIVE1, PAR_FILTER_DRIVE_1,
		PAR_FILTER_TYPE_1, PAR_VOLUME_MOD_ON_OFF1, PAR_TRANS1_VOL, PAR_TRANS1_WAVE, PAR_TRANS1_FREQ, PAR_PWM_1,
		PAR_VOICE_DECIMATION1, PAR_AUDIO_OUT1, PAR_VELO_MOD_AMT_1,
		PAR_FREQ_LFO1, PAR_AMOUNT_LFO1, PAR_WAVE_LFO1, PAR_RETRIGGER_LFO1, PAR_SYNC_LFO1, PAR_OFFSET_LFO1,
	};
	uint8_t n = 0;
	list[n++] = oscWave[slot];
	list[n++] = PAR_COARSE1 + 2*slot;
	list[n++] = PAR_FINE1 + 2*slot;
	list[n++] = PAR_VELOA1 + 2*slot;
	list[n++] = PAR_VELOD1 + 2*slot;
	list[n++] = pan[slot];
	for(uint8_t i=0;i<NUM_PER_SLOT_GROUPS;i++)
	{
		list[n++] = perSlot[i] + slot;
	}
	for(uint8_t role=0;role<NUM_SLOT_ROLES;role++)
	{
		list[n++] = slot_rolePar[slot][role];
	}
}
//---------------------------------------------------
uint8_t kitEngines_getSlotParams(const uint8_t slot, uint8_t* list)
{
	kitEngines_slotParams(slot < NUM_VOICE_SLOTS ? slot : NUM_VOICE_SLOTS-1, list);
	return NUM_SLOT_PARAMS;
}
//---------------------------------------------------
//parameters of a slot that are not in kitEngines_slotParams(), with one entry per slot
static const uint8_t kitEngines_extraParams[] = { PAR_VEL_DEST_1, PAR_VOICE_LFO1, PAR_TARGET_LFO1 };
//---------------------------------------------------
uint8_t kitEngines_slotOfParam(const uint16_t par)
{
	if(par == PAR_VELOD6_OPEN)
		return NUM_VOICE_SLOTS-1;
	uint8_t list[NUM_SLOT_PARAMS];
	for(uint8_t slot=0;slot<NUM_VOICE_SLOTS;slot++)
	{
		for(uint8_t i=0;i<sizeof(kitEngines_extraParams);i++)
		{
			if(par == kitEngines_extraParams[i] + slot)
				return slot;
		}
		kitEngines_slotParams(slot, list);
		for(uint8_t i=0;i<NUM_SLOT_PARAMS;i++)
		{
			if(list[i] == par)
				return slot;
		}
	}
	return NUM_VOICE_SLOTS;
}
//---------------------------------------------------
uint16_t kitEngines_mapParam(uint16_t par, const uint8_t fromSlot, const uint8_t toSlot)
{
	if(fromSlot == toSlot)
		return par;
	if(par == PAR_VELOD6_OPEN && fromSlot == NUM_VOICE_SLOTS-1)
		par = PAR_VELOD6_CLOSED;
	for(uint8_t i=0;i<sizeof(kitEngines_extraParams);i++)
	{
		if(par == kitEngines_extraParams[i] + fromSlot)
			return kitEngines_extraParams[i] + toSlot;
	}
	uint8_t from[NUM_SLOT_PARAMS], to[NUM_SLOT_PARAMS];
	kitEngines_slotParams(fromSlot, from);
	kitEngines_slotParams(toSlot, to);
	for(uint8_t i=0;i<NUM_SLOT_PARAMS;i++)
	{
		if(from[i] == par)
			return to[i];
	}
	return par;
}
//---------------------------------------------------
static uint8_t kitEngines_initValue(const uint8_t par)
{
	return par < INIT_KIT_SIZE - 8 ? initKit[8 + par] : 0;
}
//---------------------------------------------------
//send a mod target (index into modTargets) of a voice's LFO or velocity modulation
static void kitEngines_sendTarget(const uint8_t status, const uint8_t voice, const uint8_t target)
{
	const uint8_t par = (uint8_t)modTargets[target].param;
	frontPanel_sendData(status, (uint8_t)(((par&0x80)>>7) | (voice<<1)), par&0x7f);
}
//---------------------------------------------------
static void kitEngines_setTarget(const uint8_t par, const uint8_t status, const uint8_t voice, const uint8_t target)
{
	activeParameters[par] = target;
	kitEngines_sendTarget(status, voice, target);
}
//---------------------------------------------------
//after the engine of a slot changed: modulation of its engine specific
//parameters by the other voices and step automation of them would now change
//a different setting, turn it off
static void kitEngines_turnOffRoleModulation(const uint8_t slot)
{
	for(uint8_t i=0;i<NUM_VOICE_SLOTS;i++)
	{
		if(i == slot)
			continue;
		if(kitEngines_isRolePar(slot, modTargets[activeParameters[PAR_TARGET_LFO1+i]].param))
		{
			kitEngines_setTarget(PAR_TARGET_LFO1+i, CC_LFO_TARGET, i, 0);
		}
		if(kitEngines_isRolePar(slot, modTargets[activeParameters[PAR_VEL_DEST_1+i]].param))
		{
			kitEngines_setTarget(PAR_VEL_DEST_1+i, CC_VELO_TARGET, i, 0);
		}
	}
	//MOD: and of the extra LFOs (2nd LFOs, LFO of track 7; they take the kit data)
	for(uint8_t x=0;x<KIT_LFOX_NUM;x++)
	{
		uint8_t* dst = &kitEngines[KIT_LFOX_OFFSET + x*KIT_LFOX_STRIDE + LFOX_DST];
		if(*dst < getNumModTargets() && kitEngines_isRolePar(slot, modTargets[*dst].param))
			*dst = 0;
	}

	for(uint8_t pattern=0;pattern<NUM_PATTERN;pattern++)
	{
		for(uint8_t track=0;track<NUM_TRACKS;track++)
		{
			for(uint8_t step=0;step<NUM_STEPS;step++)
			{
				Step* st = &seq_patternSet.seq_subStepPattern[pattern][track][step];
				if(kitEngines_isRolePar(slot, seq_automationTarget(st->param1Nr)))
				{
					st->param1Nr = NO_AUTOMATION;
					st->param1Val = STEP_KEEP_OCT(st->param1Val, 0);
				}
				if(kitEngines_isRolePar(slot, seq_automationTarget(st->param2Nr)))
				{
					st->param2Nr = NO_AUTOMATION;
					st->param2Val = STEP_KEEP_OCT(st->param2Val, 0);
				}
			}
		}
	}
}
//---------------------------------------------------
//MOD: sample length parameter of drum 1-3 (not in kitEngines_slotParams, which is
//part of the kit format); PAR_NONE for the other slots
static uint16_t kitEngines_smpLenPar(const uint8_t slot)
{
	static const uint8_t par[3] = { PAR_SMP_LEN_1, PAR_SMP_LEN_2, PAR_SMP_LEN_3 };
	return slot < 3 ? par[slot] : PAR_NONE;
}
//---------------------------------------------------
//the slot's parameters in activeParameters are set: send them to the sound engine
static void kitEngines_sendSlot(const uint8_t slot, const uint8_t* list)
{
	//autosave (tmp.snd) like any other kit edit
	preset_touchTimer(PRESET_KIT_TIMER);

	for(uint8_t i=0;i<NUM_SLOT_PARAMS;i++)
	{
		kitEngines_sendPar(list[i]);
	}
	if(slot == NUM_VOICE_SLOTS-1)
	{
		kitEngines_sendPar(PAR_VELOD6_OPEN);
	}
	if(kitEngines_smpLenPar(slot) != PAR_NONE)
	{
		kitEngines_sendPar((uint8_t)kitEngines_smpLenPar(slot));	//MOD: the voice was re-initialized
	}
	menu_repaint();
}
//---------------------------------------------------
static void kitEngines_reset(const uint8_t slot, const uint8_t engine);
void kitEngines_assign(const uint8_t slot, const uint8_t engine)
{
	if(slot >= NUM_VOICE_SLOTS || engine >= NUM_ENGINES || kitEngines[slot] == engine)
		return;
	kitEngines_reset(slot, engine);
}
//---------------------------------------------------
//MOD: factory INIT of a voice - its engine's defaults, the engine is kept
void kitEngines_initVoice(const uint8_t slot)
{
	if(slot >= NUM_VOICE_SLOTS)
		return;
	kitEngines[KIT_SEND_OFFSET + slot] = KIT_SEND_DEFAULT;	//MOD: FX sends
	kitEngines[KIT_SENDB_OFFSET + slot] = KIT_SEND_DEFAULT;
	kitEngines_lfoXStock(&kitEngines[KIT_LFOX_OFFSET + slot*KIT_LFOX_STRIDE], slot);	//MOD: 2nd LFO
	kitEngines[KIT_OSX_OFFSET] &= (uint8_t)~(1u << slot);	//MOD: follows the global sample rate
	kitEngines[KIT_OCT_OFFSET + slot] = OCT_RND_OFF;	//MOD: no random octave
	if(slot == NUM_VOICE_SLOTS-1)	//MOD: track 7
	{
		kitEngines[KIT_OCT_OFFSET + NUM_VOICE_SLOTS] = OCT_RND_OFF;
		kitEngines[KIT_T7_OFFSET] = 0;
		kitEngines[KIT_T7_OFFSET + 1] = KIT_T7_COARSE_ZERO;
		memset(&kitEngines[KIT_T7_OFFSET + KIT_T7_SENDA], 0, KIT_T7_SIZE - KIT_T7_SENDA);
		kitEngines_lfoXStock(&kitEngines[KIT_LFOX_OFFSET + NUM_VOICE_SLOTS*KIT_LFOX_STRIDE], NUM_VOICE_SLOTS);
	}
	kitEngines_reset(slot, kitEngines[slot] % NUM_ENGINES);
}
//---------------------------------------------------
void kitEngines_copySlotData(const uint8_t slot, uint8_t* dst, const uint8_t* src)
{
	if(slot >= NUM_VOICE_SLOTS)
		return;
	dst[KIT_SEND_OFFSET + slot] = src[KIT_SEND_OFFSET + slot];
	dst[KIT_SENDB_OFFSET + slot] = src[KIT_SENDB_OFFSET + slot];
	memcpy(&dst[KIT_LFOX_OFFSET + slot*KIT_LFOX_STRIDE], &src[KIT_LFOX_OFFSET + slot*KIT_LFOX_STRIDE], KIT_LFOX_STRIDE);
	dst[KIT_OSX_OFFSET] = (uint8_t)((dst[KIT_OSX_OFFSET] & ~(1u << slot)) | (src[KIT_OSX_OFFSET] & (1u << slot)));
	dst[KIT_OCT_OFFSET + slot] = src[KIT_OCT_OFFSET + slot];	//MOD: random octave
	if(slot == NUM_VOICE_SLOTS-1)
	{
		dst[KIT_OCT_OFFSET + NUM_VOICE_SLOTS] = src[KIT_OCT_OFFSET + NUM_VOICE_SLOTS];
		memcpy(&dst[KIT_T7_OFFSET], &src[KIT_T7_OFFSET], KIT_T7_SIZE);
		memcpy(&dst[KIT_LFOX_OFFSET + NUM_VOICE_SLOTS*KIT_LFOX_STRIDE], &src[KIT_LFOX_OFFSET + NUM_VOICE_SLOTS*KIT_LFOX_STRIDE], KIT_LFOX_STRIDE);
	}
}
//---------------------------------------------------
void kitEngines_factoryKit(uint8_t* params, uint8_t* engines)
{
	for(uint16_t par=0;par<END_OF_SOUND_PARAMETERS;par++)
		params[par] = kitEngines_initValue((uint8_t)par);
	kitEngines_setStock(engines);
}
//---------------------------------------------------
void kitEngines_copyVoice(const uint8_t slot, uint8_t* dst, const uint8_t* src)
{
	if(slot >= NUM_VOICE_SLOTS)
		return;
	uint8_t list[NUM_SLOT_PARAMS];
	kitEngines_slotParams(slot, list);
	for(uint8_t i=0;i<NUM_SLOT_PARAMS;i++)
		dst[list[i]] = src[list[i]];
	for(uint8_t i=0;i<sizeof(kitEngines_extraParams);i++)
		dst[kitEngines_extraParams[i] + slot] = src[kitEngines_extraParams[i] + slot];
	if(slot == NUM_VOICE_SLOTS-1)
		dst[PAR_VELOD6_OPEN] = src[PAR_VELOD6_OPEN];
	if(kitEngines_smpLenPar(slot) != PAR_NONE)
		dst[kitEngines_smpLenPar(slot)] = src[kitEngines_smpLenPar(slot)];
}
//---------------------------------------------------
static void kitEngines_reset(const uint8_t slot, const uint8_t engine)
{
	const uint8_t engineChanged = kitEngines[slot] != engine;
	kitEngines[slot] = engine;
	slot_setEngine(slot, engine);
	menu_updateVoicePages();

	//every sound parameter of the slot starts from the new engine's defaults:
	//the values of the engine's stock slot in the init kit
	uint8_t list[NUM_SLOT_PARAMS], stockList[NUM_SLOT_PARAMS];
	const uint8_t stockSlot = kitEngines_stockSlot(engine);
	kitEngines_slotParams(slot, list);
	kitEngines_slotParams(stockSlot, stockList);
	for(uint8_t i=0;i<NUM_SLOT_PARAMS;i++)
	{
		activeParameters[list[i]] = kitEngines_initValue(stockList[i]);
	}
	if(slot == NUM_VOICE_SLOTS-1)
	{
		//decay B: the hi-hat's own, otherwise the same as decay A
		activeParameters[PAR_VELOD6_OPEN] = kitEngines_initValue(stockSlot == slot ? PAR_VELOD6_OPEN : PAR_VELOD1 + 2*stockSlot);
	}
	if(kitEngines_smpLenPar(slot) != PAR_NONE)
	{
		activeParameters[kitEngines_smpLenPar(slot)] = 0;	//MOD: sample length "all"
	}
	if(engine >= ENGINE_MODAL)
	{
		//MOD: the added engines' own settings (the drum's would mean something else;
		//255 = keep the drum's, the pitch EG). Modal: a marimba-like bar, long amp decay
		static const uint8_t ownInit[NUM_ENGINES-ENGINE_MODAL][NUM_SLOT_ROLES] =
		{
			{ 1, 70, 30, 0, 80, 60, 0 },		//modal
			{ 2, 255, 255, 255, 50, 40, 0 },	//FM2: ratio 1, index, index decay, no feedback
			{ 0, 255, 255, 255, 0, 60, 0 },		//wavetable: basic set, sweep
			{ 0, 64, 0, 63, 54, 64, 0 },		//vox: vocal folds, adult tract, no vowel EG, "a", no chord
			{ 0, 64, 64, 64, 50, 0, 1 },		//PROTOTYPE: rings: modal, own exciter, no transient
		};
		for(uint8_t role=0;role<NUM_SLOT_ROLES;role++)
			if(ownInit[engine-ENGINE_MODAL][role] != 255)
				activeParameters[slot_rolePar[slot][role]] = ownInit[engine-ENGINE_MODAL][role];
		if(engine == ENGINE_MODAL || engine == ENGINE_VOX || engine == ENGINE_RINGS)
		{
			activeParameters[PAR_VELOD1 + 2*slot] = 110;
			if(slot == NUM_VOICE_SLOTS-1)
				activeParameters[PAR_VELOD6_OPEN] = 110;
		}
	}

	//the slot's own LFO and velocity modulation start off (copied targets would
	//point at the stock slot's voice); the LFO's voice is the slot itself
	activeParameters[PAR_VOICE_LFO1+slot] = slot+1;
	kitEngines_setTarget(PAR_TARGET_LFO1+slot, CC_LFO_TARGET, slot, 0);
	kitEngines_setTarget(PAR_VEL_DEST_1+slot, CC_VELO_TARGET, slot, 0);

	if(engineChanged)	//MOD: a voice INIT keeps the step automation
	{
		//MOD: the slot's 2nd LFO (and the LFO of track 7) start off as its LFO
		kitEngines_lfoXStock(&kitEngines[KIT_LFOX_OFFSET + slot*KIT_LFOX_STRIDE], slot);
		if(slot == NUM_VOICE_SLOTS-1)
			kitEngines_lfoXStock(&kitEngines[KIT_LFOX_OFFSET + NUM_VOICE_SLOTS*KIT_LFOX_STRIDE], NUM_VOICE_SLOTS);
		kitEngines_turnOffRoleModulation(slot);
	}

	//the voice was re-initialized: send all its parameters
	kitEngines_sendSlot(slot, list);
}
//---------------------------------------------------
void kitEngines_loadVoice(const uint8_t slot, const uint8_t engine, const uint8_t* kit)
{
	if(slot >= NUM_VOICE_SLOTS || engine >= NUM_ENGINES)
		return;

	const uint8_t engineChanged = kitEngines[slot] != engine;
	kitEngines[slot] = engine;
	slot_setEngine(slot, engine);
	menu_updateVoicePages();

	//the same slot of the other kit: the parameters have the same numbers
	uint8_t list[NUM_SLOT_PARAMS];
	kitEngines_slotParams(slot, list);
	for(uint8_t i=0;i<NUM_SLOT_PARAMS;i++)
	{
		activeParameters[list[i]] = kit[list[i]];
	}
	if(slot == NUM_VOICE_SLOTS-1)
	{
		activeParameters[PAR_VELOD6_OPEN] = kit[PAR_VELOD6_OPEN];
	}
	if(kitEngines_smpLenPar(slot) != PAR_NONE)
	{
		activeParameters[kitEngines_smpLenPar(slot)] = kit[kitEngines_smpLenPar(slot)];	//MOD
	}

	//velocity modulation always targets the voice itself; the LFO only if it
	//did so in the other kit (a target in another voice of that kit would
	//modulate an unrelated voice here)
	kitEngines_setTarget(PAR_VEL_DEST_1+slot, CC_VELO_TARGET, slot, kit[PAR_VEL_DEST_1+slot]);
	const uint8_t lfoOnItself = kit[PAR_VOICE_LFO1+slot] == slot+1;
	activeParameters[PAR_VOICE_LFO1+slot] = slot+1;
	kitEngines_setTarget(PAR_TARGET_LFO1+slot, CC_LFO_TARGET, slot, lfoOnItself ? kit[PAR_TARGET_LFO1+slot] : 0);

	if(engineChanged)
	{
		kitEngines_turnOffRoleModulation(slot);
	}

	kitEngines_sendSlot(slot, list);
}
//---------------------------------------------------
void kitEngines_apply(void)
{
	for(uint8_t slot=0;slot<NUM_VOICE_SLOTS;slot++)
	{
		slot_setEngine(slot, kitEngines[slot]);
	}
	menu_updateVoicePages();
}
