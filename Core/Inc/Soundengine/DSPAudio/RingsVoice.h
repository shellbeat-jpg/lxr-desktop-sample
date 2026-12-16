/*
 * RingsVoice.h
 *
 * MOD (XT): engine "rings", the resonator of Mutable Instruments Rings
 * (RingsVoiceCore.h). Uses the drum voice's pages; its 7 engine specific
 * settings (roles of VoiceSlot.h): 0 model, 1 structure, 2 brightness,
 * 3 damping, 4 position, 5 transient (level of the transient sample as an
 * exciter), 6 exciter (Rings' own pulse / pluck on a trigger). Pitch, amp EG,
 * filter, distortion, LFO and mix as for every engine.
 * Rings needs 28 KB: it borrows FX slot B's delay buffer, so only one slot can
 * run it and slot B can't use the delay meanwhile.
 *
 * SPDX-License-Identifier: GPL-3.0-only
 */
#ifndef RINGSVOICE_H_
#define RINGSVOICE_H_

#include "Soundengine/DSPAudio/VoiceCommon.h"
#include "Soundengine/DSPAudio/RingsVoiceCore.h"

#define RINGS_VOICE_NONE	0xff

typedef struct
{
	VOICE_COMMON_FIELDS

	RingsVoicePar par;
	uint8_t		trn;			/* role 5: transient level 0..127 */
	uint8_t		active;			/* this slot owns the Rings state */
	volatile uint8_t strum;		/* triggered since the last block */
	float		ampFilterInput;	/* amp EG, this block and the last */
	float		lastGain;
	OnePoleFilter MixerPageFilter[2];
} RingsVoice;

extern volatile uint8_t ringsVoice_owner;	/* slot running Rings, RINGS_VOICE_NONE = none */

void RingsV_init(RingsVoice* v, uint8_t slot);
void RingsV_release(uint8_t slot);	/* the slot changes to another engine */
void RingsV_tick(void);			/* main loop: sets Rings up for the first slot with the engine, clears the buffer */
uint8_t RingsV_bufferFree(void);	/* slot B's delay may use FX_BUFFER_B */
void RingsV_trigger(RingsVoice* v, const uint8_t vel, const uint8_t note);
void RingsV_calcAsync(RingsVoice* v);
void RingsV_calcSyncBlock(RingsVoice* v, int16_t* buf, const uint8_t size);
/* role 0..6 (see above) */
void RingsV_setRole(RingsVoice* v, const uint8_t role, const uint8_t itg, const float flt, const uint8_t isFloatModulator);

#endif /* RINGSVOICE_H_ */
