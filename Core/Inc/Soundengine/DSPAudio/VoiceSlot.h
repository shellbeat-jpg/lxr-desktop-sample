/*
 * VoiceSlot.h
 *
 * Copyright (C) 2026 tunefish.at
 * SPDX-License-Identifier: GPL-3.0-only
 *
 * This file is part of OpenElixir-02, based on the LXR firmware. It is
 * licensed under the GNU General Public License version 3, with the
 * additional permission and terms in NOTICE.md. See LICENSE and NOTICE.md in
 * the root of the repository.
 *
 * The 6 voice slots. Each slot holds one voice of any engine (drum, snare,
 * cymbal, hi-hat) in a union; the fields all engines share (VoiceCommon) are
 * at the same place whatever engine the slot runs. Tracks 1-6 trigger slots
 * 1-6, track 7 is the second trigger of slot 6 with its own amp decay.
 */

#ifndef VOICESLOT_H_
#define VOICESLOT_H_

#include "Soundengine/DSPAudio/VoiceCommon.h"
#include "Soundengine/DSPAudio/DrumVoice.h"
#include "Soundengine/DSPAudio/Snare.h"
#include "Soundengine/DSPAudio/CymbalVoice.h"
#include "Soundengine/DSPAudio/HiHat.h"
#include "Soundengine/DSPAudio/ModalVoice.h"	//MOD: test engines
#include "Soundengine/DSPAudio/Fm2Voice.h"
#include "Soundengine/DSPAudio/WaveVoice.h"
#include "Soundengine/DSPAudio/VoxVoice.h"
#include "Soundengine/DSPAudio/RingsVoice.h"	//PROTOTYPE
#include "Parameters.h"

#define NUM_VOICE_SLOTS	6
#define NUM_SLOT_ROLES	7

//engine numbers are stored in kits and sent via MIDI: never change them
enum VoiceEngine
{
	ENGINE_DRUM		= 0,
	ENGINE_SNARE	= 1,
	ENGINE_CYMBAL	= 2,
	ENGINE_HIHAT	= 3,
	ENGINE_MODAL	= 4,	//MOD: physical model (test)
	ENGINE_FM2		= 5,	//MOD: 2-operator FM percussion (test)
	ENGINE_WAVE		= 6,	//MOD: wavetable (test)
	ENGINE_VOX		= 7,	//MOD: voice / syrinx physical model (test)
	ENGINE_RINGS	= 8,	//PROTOTYPE: Rings resonator (one slot at a time)
	NUM_ENGINES
};

typedef struct
{
	union
	{
		VoiceCommon	c;		//the fields of every engine
		DrumVoice	drum;
		SnareVoice	snare;
		CymbalVoice	cymbal;
		HiHatVoice	hat;
		ModalVoice	modal;
		Fm2Voice	fm2;
		WaveVoice	wave;
		VoxVoice	vox;
		RingsVoice	rings;	//PROTOTYPE
	} u;
	uint8_t		engine;		//enum VoiceEngine
	float		decay[2];	//slot 6 only: amp decay of track 6 [0] and track 7 [1]
} VoiceSlot;

extern VoiceSlot voiceSlots[NUM_VOICE_SLOTS];

//The engine specific settings of a slot are stored in 7 parameters per slot,
//indexed by role: analogous controls of the engines share a role, so a knob or
//MIDI CC keeps a similar meaning when the engine changes. For the stock engine
//of a slot these are exactly its stock parameters. This table is part of the
//kit format: never change it.
extern const uint8_t slot_rolePar[NUM_VOICE_SLOTS][NUM_SLOT_ROLES];

//write-only command (NRPN 98, not stored in kits): value = slot*4 + engine for
//the engines 0..3, MOD: 24 + 6 * (engine - 4) + slot for the engines 4..7
#define PAR_SLOT_ENGINE	PAR_UNUSED_6
#define SLOT_ENGINE_CMD_SLOT(v)		((uint8_t)((v) < 24u ? (v)>>2 : ((v)-24u) % 6u))
#define SLOT_ENGINE_CMD_ENGINE(v)	((uint8_t)((v) < 24u ? (v)&3u : ENGINE_MODAL + ((v)-24u) / 6u))

//the engine every slot has in the stock firmware (and in kits without engine data)
uint8_t slot_stockEngine(const uint8_t slot);

//initialize all slots with their stock engines
void slot_init(void);

//MOD: the parameter a modulation or step automation of par acts on. The main
//oscillator waveform targets of voice 4 and voice 6 stand for the engine settings
//the stock snare (role 0) and hi-hat (role 6) don't have, while the slot runs one
//of the added engines (modal, FM2, wavetable), which have no oscillator waveform.
uint16_t slot_modDestination(const uint16_t par);

//change the engine of a slot. The voice is re-initialized (LFO and fader
//smoothing are kept); its sound parameters have to be sent again afterwards.
void slot_setEngine(const uint8_t slot, const uint8_t engine);

//MOD: choke group (PAR_CHOKE_GROUP): bit n = track n. A triggered track of the
//group fades out the slots of the other tracks of the group (~2 ms) and keeps
//them silent until they are triggered again.
extern uint8_t slot_chokeGroup;
void slot_applyChoke(const uint8_t slot, int16_t* buf, const uint8_t size);
//MOD: fade out (~2 ms) every slot that plays a loop sample, until its next trigger;
//on sequencer stop (with the amp decay at 127 a loop never ends by itself)
void slot_stopLoops(void);
//MOD: 1 while slot 6 plays a trigger of track 7 (the mixer takes its sends then)
extern uint8_t slot_t7Playing;
//MOD: cue: slot_cueOnly[slot] = 1 while the slot plays a trigger of a muted, cued track
//(heard on the cue only); the sequencer sets slot_triggerCueOnly around such a trigger
extern uint8_t slot_cueOnly[NUM_VOICE_SLOTS];
extern uint8_t slot_triggerCueOnly;
void slot_clearCueOnly(const uint8_t track);	//the track was unmuted (7: all)
//MOD: accent: slot_accentGain[slot] = the gain of the slot's last trigger (accented step:
//slot_accentAmount, else 1); the sequencer sets slot_triggerAccent around the trigger
extern float slot_accentGain[NUM_VOICE_SLOTS];
extern float slot_accentAmount;
extern uint8_t slot_triggerAccent;
//MOD: random octave per trigger: the track's setting (kit, KIT_OCT_OFFSET, OCT_RND_x) or,
//when the sequencer sets slot_triggerOct (STEP_OCT_x, SeqStep.h) around the trigger, the step's
enum { OCT_RND_OFF, OCT_RND_PM1, OCT_RND_UP1, OCT_RND_DOWN1, OCT_RND_PM2, OCT_RND_UP2, OCT_RND_DOWN2,
	OCT_RND_PM3, OCT_RND_UP3, OCT_RND_DOWN3, OCT_RND_NUM };
extern uint8_t slot_triggerOct;

//trigger track 0-6 (track 6 = 2nd trigger of slot 5)
void slot_trigger(const uint8_t track, const uint8_t vel, const uint8_t note);

//if par is one of the engine specific parameters (slot_rolePar), apply it to
//the engine the slot runs and return 1; otherwise return 0
uint8_t slot_setRoleParameter(const uint16_t par, const uint8_t itg, const float flt, const uint8_t isFloatModulator);

#endif /* VOICESLOT_H_ */
