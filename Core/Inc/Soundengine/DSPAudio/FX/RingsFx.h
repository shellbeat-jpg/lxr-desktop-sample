/*
 * RingsFx.h
 *
 * PROTOTYPE: the resonator of Mutable Instruments Rings (MIT, Emilie Gillet)
 * as an effect of FX slot A. It lives in slot A's delay buffer (FX_BUFFER,
 * 64 KB DTCM), so slot A can run either the delay or Rings.
 *
 * Settings: P1 structure, P2 brightness, P3 damping, P4 position (0..1, the
 * modulation targets of slot A), and kit data KIT_RNG_OFFSET: model, frequency
 * (MIDI note of the tonic), strum source (auto = onsets of the input,
 * track 1..7 = the triggers of that track with its note, off).
 *
 * SPDX-License-Identifier: GPL-3.0-only
 */

#ifndef INC_SOUNDENGINE_DSPAUDIO_FX_RINGSFX_H_
#define INC_SOUNDENGINE_DSPAUDIO_FX_RINGSFX_H_

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

enum { RNG_MDL, RNG_FRQ, RNG_STR, RNG_SIZE };
#define RNG_NUM_MODELS		5	//modal, sympathetic, string, FM, sympathetic chords
#define RNG_FRQ_MIN			12
#define RNG_FRQ_MAX			96
#define RNG_STR_AUTO		0
#define RNG_STR_OFF			8	//1..7 = track 1..7
#define RNG_STR_MAX			RNG_STR_OFF

//(re)start Rings in mem (cleared, takes size bytes): 0 if it doesn't fit
uint8_t RingsFx_init(void* mem, uint32_t size);
//one block (interleaved stereo input), the result (dry/wet) added to out like
//the other effects (channels 2: interleaved stereo, 1: left channel only)
void RingsFx_process(void* mem, const int16_t* in, int32_t* out, uint32_t size, uint8_t channels,
		float dryWet, const float* p, const uint8_t* settings);
//a track was triggered (strum source track n)
void RingsFx_trigger(uint8_t track, uint8_t note);

#ifdef __cplusplus
}
#endif

#endif /* INC_SOUNDENGINE_DSPAUDIO_FX_RINGSFX_H_ */
