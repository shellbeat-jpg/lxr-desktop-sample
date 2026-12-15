/*
 * Parameters.h
 *
 * Created: 27.07.2012 16:48:46
 *  Author: Julian
 *
 * Copyright (C) 2012-2026 Erica Synths
 * SPDX-License-Identifier: GPL-3.0-only
 *
 * This file is part of the LXR firmware. It is licensed under the GNU General
 * Public License version 3, with the additional permission and terms in
 * NOTICE.md. See LICENSE and NOTICE.md in the root of the repository.
 */ 


#ifndef PARAMETERS_H_
#define PARAMETERS_H_

#define FOLLOW_PATTERN 0x2
#define FOLLOW_BAR 0x1

#define NUM_KIT_SLOTS 64

#include "stm32f7xx_hal.h"

enum ParamEnums
{
	
	PAR_NONE,	//TODO this is modwheel	- stupid offset +/- 1   /*0*/
	PAR_MOD_WHEEL ,												/*1*/
	
	//waveform parameters need to be grouped 
	//makes the special case to show their names instead of 0-127 values easier
	
	PAR_OSC_WAVE_DRUM1 = PAR_MOD_WHEEL,							/*1*/
	PAR_OSC_WAVE_DRUM2,
	PAR_OSC_WAVE_DRUM3,
	PAR_OSC_WAVE_SNARE,
	PAR_NRPN_DATA_ENTRY_COARSE,
	PAR_WAVE1_CYM,
	PAR_WAVE1_HH,
	
	PAR_COARSE1,
	PAR_FINE1,
	PAR_COARSE2,		/*10*/
	PAR_FINE2,
	PAR_COARSE3,
	PAR_FINE3,
	PAR_COARSE4,
	PAR_FINE4,	
	PAR_COARSE5,
	PAR_FINE5,		
	PAR_COARSE6,
	PAR_FINE6,	
	
	PAR_MOD_WAVE_DRUM1,	/*20*/
	PAR_MOD_WAVE_DRUM2,
	PAR_MOD_WAVE_DRUM3,
	PAR_WAVE2_CYM,
	PAR_WAVE3_CYM,	
	PAR_WAVE2_HH,
	PAR_WAVE3_HH,	

	PAR_NOISE_FREQ1,		
	PAR_MIX1,
	
	PAR_MOD_OSC_F1_CYM,
	PAR_MOD_OSC_F2_CYM,		//70		/*30*/
	PAR_MOD_OSC_GAIN1_CYM,	
	PAR_MOD_OSC_GAIN2_CYM,
	PAR_MOD_OSC_F1,
	PAR_MOD_OSC_F2,		
	PAR_MOD_OSC_GAIN1,	
	PAR_MOD_OSC_GAIN2,
	
	PAR_FILTER_FREQ_1,
	PAR_FILTER_FREQ_2,
	PAR_FILTER_FREQ_3,
	PAR_FILTER_FREQ_4,					/*40*/
	PAR_FILTER_FREQ_5,	
	PAR_FILTER_FREQ_6,	

	PAR_RESO_1,
	PAR_RESO_2,
	PAR_RESO_3,	
	PAR_RESO_4,
	PAR_RESO_5,
	PAR_RESO_6,	
	
	PAR_VELOA1,		
	PAR_VELOD1,							/*50*/
	PAR_VELOA2,
	PAR_VELOD2,	
	PAR_VELOA3,		
	PAR_VELOD3,	
	PAR_VELOA4,
	PAR_VELOD4,	
	PAR_VELOA5,
	PAR_VELOD5,	
	PAR_VELOA6,
	PAR_VELOD6_CLOSED,					/*60*/
	PAR_VELOD6_OPEN,
	
	PAR_VOL_SLOPE1,
	PAR_VOL_SLOPE2,
	PAR_VOL_SLOPE3,
	PAR_VOL_SLOPE4,	
	PAR_VOL_SLOPE5,		
	PAR_VOL_SLOPE6,	
	
	PAR_REPEAT4,	
	PAR_REPEAT5,
	
	PAR_MOD_EG1,						/*70*/
	PAR_MOD_EG2,
	PAR_MOD_EG3,
	PAR_MOD_EG4,
	
	PAR_MODAMNT1,
	PAR_MODAMNT2,
	PAR_MODAMNT3,
	PAR_MODAMNT4,	
	
	PAR_PITCH_SLOPE1,
	PAR_PITCH_SLOPE2,
	PAR_PITCH_SLOPE3,					/*80*/
	PAR_PITCH_SLOPE4,
	
	PAR_FMAMNT1,	
	PAR_FM_FREQ1,	
	PAR_FMAMNT2,
	PAR_FM_FREQ2,	
	PAR_FMAMNT3,
	PAR_FM_FREQ3,	
	
	PAR_VOL1,	
	PAR_VOL2,	
	PAR_VOL3,							/*90*/
	PAR_VOL4,		
	PAR_VOL5,
	PAR_VOL6,	
	
	PAR_PAN1,	
	PAR_PAN2,	
	PAR_PAN3,
		PAR_NRPN_FINE,
		PAR_NRPN_COARSE,
	PAR_PAN4,
	PAR_PAN5,							/*100*/
	PAR_PAN6,	
	
	PAR_DRIVE1,	
	PAR_DRIVE2,	
	PAR_DRIVE3,	
	PAR_SNARE_DISTORTION,
	PAR_CYMBAL_DISTORTION,
	PAR_HAT_DISTORTION,	
	
	PAR_VOICE_DECIMATION1,
	PAR_VOICE_DECIMATION2,
	PAR_VOICE_DECIMATION3,				/*110*/
	PAR_VOICE_DECIMATION4,
	PAR_VOICE_DECIMATION5,
	PAR_VOICE_DECIMATION6,
	PAR_VOICE_DECIMATION_ALL, 	
	
	PAR_FREQ_LFO1 ,
	PAR_FREQ_LFO2,
	PAR_FREQ_LFO3,	
	PAR_FREQ_LFO4,
	PAR_FREQ_LFO5,
	PAR_FREQ_LFO6,						/*120*/
	
	PAR_AMOUNT_LFO1,
	PAR_AMOUNT_LFO2,
	PAR_AMOUNT_LFO3,
	PAR_AMOUNT_LFO4,
	PAR_AMOUNT_LFO5,		
	PAR_AMOUNT_LFO6,	
	
			PAR_BANK_CHANGE, //todo stupid offset -> param 0 /*127*/
	//######################################
	//######## END OF MIDI DATASIZE ########
	//######## PARAM NR 127 REACHED ########
	//######################################

	PAR_FILTER_DRIVE_1,					/*128*/
	PAR_FILTER_DRIVE_2,
	PAR_FILTER_DRIVE_3,					/*130*/
	PAR_FILTER_DRIVE_4,
	PAR_FILTER_DRIVE_5,
	PAR_FILTER_DRIVE_6,

	PAR_MIX_MOD_1,
	PAR_MIX_MOD_2,
	PAR_MIX_MOD_3,
	
	PAR_VOLUME_MOD_ON_OFF1,
	PAR_VOLUME_MOD_ON_OFF2,
	PAR_VOLUME_MOD_ON_OFF3,
	PAR_VOLUME_MOD_ON_OFF4,				/*140*/
	PAR_VOLUME_MOD_ON_OFF5,
	PAR_VOLUME_MOD_ON_OFF6,
	
	PAR_VELO_MOD_AMT_1,
	PAR_VELO_MOD_AMT_2,
	PAR_VELO_MOD_AMT_3,
	PAR_VELO_MOD_AMT_4,
	PAR_VELO_MOD_AMT_5,
	PAR_VELO_MOD_AMT_6,	
	
	// modulation destination for the velocity value in the sequencer
	// these are now indices into modTargets
	PAR_VEL_DEST_1,
	PAR_VEL_DEST_2,						/*150*/
	PAR_VEL_DEST_3,
	PAR_VEL_DEST_4,
	PAR_VEL_DEST_5,
	PAR_VEL_DEST_6,	
	
	PAR_WAVE_LFO1,
	PAR_WAVE_LFO2,
	PAR_WAVE_LFO3,
	PAR_WAVE_LFO4, 
	PAR_WAVE_LFO5,
	PAR_WAVE_LFO6,						/*160*/
	
	//the target and voice parameters must be after one another!
	// these represent the voice number that the lfo is targeting
	PAR_VOICE_LFO1,
	PAR_VOICE_LFO2,
	PAR_VOICE_LFO3,
	PAR_VOICE_LFO4,
	PAR_VOICE_LFO5,
	PAR_VOICE_LFO6,
	
	// these represent the parameter being targeted
	// these are now indices into modTargets
	PAR_TARGET_LFO1,	
	PAR_TARGET_LFO2,
	PAR_TARGET_LFO3,
	PAR_TARGET_LFO4,					/*170*/
	PAR_TARGET_LFO5,
	PAR_TARGET_LFO6,
	
	PAR_RETRIGGER_LFO1,
	PAR_RETRIGGER_LFO2,
	PAR_RETRIGGER_LFO3,
	PAR_RETRIGGER_LFO4,
	PAR_RETRIGGER_LFO5,
	PAR_RETRIGGER_LFO6,
	
	PAR_SYNC_LFO1,
	PAR_SYNC_LFO2,						/*180*/
	PAR_SYNC_LFO3,		
	PAR_SYNC_LFO4,
	PAR_SYNC_LFO5,
	PAR_SYNC_LFO6,
				
	PAR_OFFSET_LFO1,	
	PAR_OFFSET_LFO2,
	PAR_OFFSET_LFO3,
	PAR_OFFSET_LFO4,
	PAR_OFFSET_LFO5,
	PAR_OFFSET_LFO6,					/*190*/

	PAR_FILTER_TYPE_1,
	PAR_FILTER_TYPE_2,
	PAR_FILTER_TYPE_3,
	PAR_FILTER_TYPE_4,
	PAR_FILTER_TYPE_5,
	PAR_FILTER_TYPE_6,
	
	PAR_TRANS1_VOL,
	PAR_TRANS2_VOL,
	PAR_TRANS3_VOL,
	PAR_TRANS4_VOL,						/*200*/
	PAR_TRANS5_VOL,
	PAR_TRANS6_VOL,

	PAR_TRANS1_WAVE,
	PAR_TRANS2_WAVE,
	PAR_TRANS3_WAVE,	
	PAR_TRANS4_WAVE,	
	PAR_TRANS5_WAVE,	
	PAR_TRANS6_WAVE,	
	
	PAR_TRANS1_FREQ,
	PAR_TRANS2_FREQ,					/*210*/
	PAR_TRANS3_FREQ,
	PAR_TRANS4_FREQ,
	PAR_TRANS5_FREQ,
	PAR_TRANS6_FREQ,
	
	PAR_AUDIO_OUT1,
	PAR_AUDIO_OUT2,
	PAR_AUDIO_OUT3,
	PAR_AUDIO_OUT4,
	PAR_AUDIO_OUT5,
	PAR_AUDIO_OUT6,						/*220*/
	
//ATTENTION these were MIDI_NOTE_x and still appear as dummies in the mod target array!
	PAR_UNUSED_1,
	PAR_UNUSED_2,
	PAR_UNUSED_3,
	PAR_UNUSED_4,
	PAR_UNUSED_5,
	PAR_UNUSED_6,
	PAR_UNUSED_7,

	PAR_PWM_1,
	PAR_PWM_2,
	PAR_PWM_3,
	PAR_PWM_4,
	PAR_PWM_5,
	PAR_PWM_6,

	PAR_FX_TYPE,
	PAR_FX_ROUTING,
	PAR_FX_DRY_WET,

	PAR_FX_DIST_TYPE,
	PAR_FX_P1,
	PAR_FX_P2,
	PAR_FX_P3,
	PAR_FX_P4,
	PAR_FX_RATIO,
	PAR_FX_WAVE,
	PAR_FX_REVERB_TYPE,
	PAR_FX_DELAY_TYPE,
	PAR_MORPH_KIT_DEST,

	//#########################################
	//######## End of sound Parameters ########
	//#########################################
	
	//all parameters in this section are only there to be referenced from the menu
	//they are not saved anywhere
	END_OF_SOUND_PARAMETERS,
	PAR_ROLL= END_OF_SOUND_PARAMETERS, //228
	PAR_MORPH,

	PAR_ACTIVE_STEP, 					/*230*/
	PAR_STEP_VOLUME,
	PAR_STEP_PROB,
	PAR_STEP_NOTE,
	
	PAR_EUKLID_LENGTH,
	PAR_EUKLID_STEPS,
	PAR_EUKLID_ROTATION,
	
	PAR_AUTOM_TRACK,
	
	// these are now indices into modTargets
	PAR_P1_DEST,
	PAR_P2_DEST,
	
	PAR_P1_VAL,							/*240*/
	PAR_P2_VAL,
	
	PAR_SHUFFLE,

	PAR_UNUSED,				// auto -> switch kits with pattern, off -> pattern change won't change kit
	PAR_PATTERN_NEXT,				//  - UNUSED
	
	PAR_TRACK_LENGTH,
	
	UNUSED_PAR_GLO_SAT,						//  - global saturation
	PAR_DJ_FILTER,					// OpenElixir-02: global DJ filter, 63 = off (performance page, not saved)
	PAR_DJ_RESO,					// OpenElixir-02: its resonance
	PAR_SOM_FREQ,					//  - UNUSED
	PAR_TRACK_ROTATION,				// **PATROT

	PAR_STEP_FLAM,
	PAR_STEP_SHIFT,

	//MOD: FX send level of each voice slot, for the menu only: the values are in
	//the kit data (kitEngines[KIT_SEND_OFFSET + slot]), stored in the kit file
	PAR_FX_SEND1,
	PAR_FX_SEND2,
	PAR_FX_SEND3,
	PAR_FX_SEND4,
	PAR_FX_SEND5,
	PAR_FX_SEND6,
	//MOD: send level of each voice slot into FX slot B (kitEngines[KIT_SENDB_OFFSET + slot])
	PAR_FX_SENDB1,
	PAR_FX_SENDB2,
	PAR_FX_SENDB3,
	PAR_FX_SENDB4,
	PAR_FX_SENDB5,
	PAR_FX_SENDB6,
	//MOD: FX3, the master bus of St1 (menu only, kit data kitEngines[KIT_FX3_OFFSET + MB_x])
	PAR_FX3_SAT,
	PAR_FX3_FRQ,
	PAR_FX3_THR,
	PAR_FX3_RAT,
	PAR_FX3_ATK,
	PAR_FX3_REL,
	PAR_FX3_GAI,
	PAR_FX3_MIX,
	PAR_FX3_ORD,
	PAR_FX3_AMU,	//auto make-up gain on/off
	PAR_FX3_CFQ,	//compressor split
	PAR_FX3_CSM,	//compressor split mode: band split / sidechain
	PAR_FX3_EQL,	//EQ: low shelf, mid 1, mid 2, high shelf
	PAR_FX3_E1F,
	PAR_FX3_E1G,
	PAR_FX3_E1Q,
	PAR_FX3_E2F,
	PAR_FX3_E2G,
	PAR_FX3_E2Q,
	PAR_FX3_EQH,
	PAR_FX3_BIA,	//saturation bias (even harmonics)
	PAR_T7_WAVE,	//MOD: track 7: own waveform (0 = as track 6) and coarse offset (kit data)
	PAR_T7_COARSE,
	PAR_T7_SENDA,	//MOD: track 7: own sends and pan (0 = as track 6, else value + 1)
	PAR_T7_SENDB,
	PAR_T7_PAN,
	PAR_LFOX_FRQ,	//MOD: the extra LFO shown (2nd LFO of a voice, LFO of track 7), kit data
	PAR_LFOX_SYN,
	PAR_LFOX_AMT,
	PAR_LFOX_WAV,
	PAR_LFOX_RTG,
	PAR_LFOX_OFS,
	PAR_LFOX_VOI,
	PAR_LFOX_DST,
	PAR_OSX,		//MOD: voices without the global sample rate (bit = slot), kit data
	PAR_FXA_PRS,	//MOD: FX preset list of slot A / B (menu only)
	PAR_FXB_PRS,
	PAR_STEP_ACCENT,	//MOD: accent of the selected step (menu only, stored in the step)
	PAR_REC,			//MOD: PAR_OCT_RND (was the WAV recorder mode, now PAR_REC_LEN)

	
	//#########################################
	//######## Global Parameters ##############
	//#########################################
	PAR_BEGINNING_OF_GLOBALS, //a placeholder to mark the beginning of the global var space not present in morph and not needed in the seq
	//global params
	PAR_BPM = PAR_BEGINNING_OF_GLOBALS,	/*250*/
	

	
	PAR_MIDI_CHAN_1,
	PAR_MIDI_CHAN_2,
	PAR_MIDI_CHAN_3,
	PAR_MIDI_CHAN_4,
	PAR_MIDI_CHAN_5,
	PAR_MIDI_CHAN_6,

	PAR_FETCH,							// bool - UNUSED
#define PAR_INSTANT_PAT PAR_FETCH		//MOD: instant pattern switching (was the unused PAR_FETCH, saved with the globals)
	PAR_FOLLOW,							// bool
	
	
	PAR_QUANTISATION,					// UNUSED
	
	PAR_SCREENSAVER_ON_OFF,				// bool /*260*/
	PAR_MIDI_MODE,						// unused now
#define PAR_MORPH_VOICES PAR_MIDI_MODE	//MOD: voices left out of the kit morph, 1 bit per voice (was the unused PAR_MIDI_MODE, saved with the globals; 0 = all morph)
	PAR_MIDI_CHAN_7,
	PAR_MIDI_ROUTING,
	PAR_MIDI_FILT_TX,
	PAR_MIDI_FILT_RX,
	//prescaler control for trigger IO extension
	PAR_PRESCALER_CLOCK_IN,
	PAR_PRESCALER_CLOCK_OUT1,
	PAR_PRESCALER_CLOCK_OUT2,			//  - UNUSED
	PAR_TRIG_GATE_MODE,					//  - UNUSED

	PAR_BAR_RESET_MODE,					// bool 0 or 1   /*270*/
	PAR_MIDI_CHAN_GLOBAL,				// global midi channel
	// midi note - This is a note value that is sent when the track triggers, if it's 0 it means that
		// it will trigger the note that is specified on the step (PAR_STEP_NOTE). If it is non-zero then
		// PAR_STEP_NOTE is ignored and this note is sent instead
	//moved to globals

		PAR_MIDI_NOTE1,
		PAR_MIDI_NOTE2,
		PAR_MIDI_NOTE3,
		PAR_MIDI_NOTE4,
		PAR_MIDI_NOTE5,
		PAR_MIDI_NOTE6,
		PAR_MIDI_NOTE7,

		PAR_PATTERN_MODE,

	PAR_MIXER_LIMITER,					// OpenElixir-02: 1 = 32-bit mix with output limiter, 0 = stock mix (clipping)

	//MOD: voice morph switch point per source voice (1..127; 0 or >127 = the
	//default 64: older settings/project files have no or padding bytes here)
	PAR_VMORPH_SW1,
	PAR_VMORPH_SW2,
	PAR_VMORPH_SW3,
	PAR_VMORPH_SW4,
	PAR_VMORPH_SW5,
	PAR_VMORPH_SW6,

	//MOD: FX slots (global settings; 0 or padding bytes are sanitized when applied)
	PAR_FX_MODE,		//order of the slots: A>B, B>A, A+B
	PAR_FXA_SYNC,		//delay tempo sync of slot A
	PAR_FXB_SYNC,		//delay tempo sync of slot B
	PAR_FXB_TYPE,		//slot B: like PAR_FX_TYPE ... PAR_FX_DELAY_TYPE of slot A
	PAR_FXB_ROUTING,
	PAR_FXB_DRY_WET,
	PAR_FXB_DIST_TYPE,
	PAR_FXB_P1,
	PAR_FXB_P2,
	PAR_FXB_P3,
	PAR_FXB_P4,
	PAR_FXB_RATIO,
	PAR_FXB_WAVE,
	PAR_FXB_DELAY_TYPE,
	//MOD: input gain of FX slot A / B (SHIFT + knob 1 / 2): 64 = unity, 1..127
	//(0 = older settings: unity)
	PAR_FXA_GAIN,
	PAR_FXB_GAIN,
	//MOD: FX sends SNA / SNB before the volume fader (1) or after it (0, default)
	PAR_FX_PREFADER,
	//MOD: cue on St2: mix cue (0) .. main (127), cue level (100 = unity, 0 = older settings: 100)
	PAR_CUE_MIX,
	PAR_CUE_VOL,
	PAR_ACCENT,		//MOD: accent level, 1..127 = +0.2 .. +6 dB (0 = older settings: 64)
	PAR_RANDOM,		//MOD: strength of the voice randomization, 1..127 (0 = older settings: 32)
	PAR_REC_LEN,	//MOD: WAV recorder: length 0 x1, 1 x2, 2 x4, 3 until stop (Recorder.h)
	PAR_REC_START,	//MOD: WAV recorder: start 0 with PLAY, 1 at the next pattern start
	PAR_RNG_MDL,	//PROTOTYPE: Rings in FX slot A: model, frequency, strum source (menu only, kit data KIT_RNG_OFFSET)
	PAR_RNG_FRQ,
	PAR_RNG_STR,

	NUM_PARAMS	
};

extern uint8_t parameterOrder[END_OF_SOUND_PARAMETERS];

//MOD: sample length of drum 1-3 (0 = to the end of the sample), stored in kits.
//Free slots of the former MIDI note parameters (OpenElixir uses 3, 4 and 6).
#define PAR_SMP_LEN_1	PAR_UNUSED_1
#define PAR_SMP_LEN_2	PAR_UNUSED_2
#define PAR_SMP_LEN_3	PAR_UNUSED_5
//MOD: choke group of the kit, bit n = track n+1 (7 tracks). A track in the
//group cuts the other tracks of the group when it is triggered.
#define PAR_CHOKE_GROUP	PAR_UNUSED_7
//MOD: random octave (menu only): of the active track (kit data, KIT_OCT_OFFSET) and of
//the selected step (stored in the step, STEP_OCT_x)
#define PAR_OCT_RND		PAR_REC
#define PAR_STEP_OCT	PAR_PATTERN_NEXT
//MOD: voice morph on the performance page (non-sound parameters, not saved)
#define PAR_VMORPH_PAIR		PAR_UNUSED		//0 = off, 1..30: source and target slot
#define PAR_VMORPH_AMT		PAR_SOM_FREQ	//0..127
#define PAR_VMORPH_SWITCH	PAR_TRACK_ROTATION	//menu entry `vsw`: shows/edits PAR_VMORPH_SW1+source voice (track rotation is unused)
#define VMORPH_NUM_PAIRS	30				//6 slots x 5 other slots


#endif /* PARAMETERS_H_ */
