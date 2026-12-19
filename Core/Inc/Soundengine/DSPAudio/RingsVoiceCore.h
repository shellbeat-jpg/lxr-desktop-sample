/*
 * RingsVoiceCore.h
 *
 * MOD (XT): the Rings resonator (Mutable Instruments, MIT) for the voice
 * engine RingsVoice (C interface to RingsVoiceCore.cc).
 *
 * SPDX-License-Identifier: GPL-3.0-only
 */
#ifndef RINGSVOICECORE_H_
#define RINGSVOICECORE_H_

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct
{
	uint8_t model;			/* 0 modal, 1 sympathetic, 2 string, 3 FM, 4 sympathetic chords */
	float structure, brightness, damping, position;	/* 0..1 */
	uint8_t internalExciter;	/* Rings' own exciter on a strum (pulse / pluck) */
} RingsVoicePar;

/* start Rings in mem (cleared): 0 if it doesn't fit */
/* MOD: the modal model with fewer modes (20 instead of 28) while the master bus
 * FX3 runs, for both the engine and the effect (set by the C side each block) */
#define RINGS_MODES_FULL	28
#define RINGS_MODES_LITE	20
extern volatile uint8_t rings_lite;

uint8_t ringsVoiceCore_init(void* mem, uint32_t size);
/* one block: exc = external excitation (-1..1), out = mono (-1..1), f0 in Hz,
 * strum = a trigger since the last block */
void ringsVoiceCore_render(void* mem, const float* exc, float* out, uint32_t size,
		const RingsVoicePar* p, float f0, uint8_t strum);

#ifdef __cplusplus
}
#endif

#endif /* RINGSVOICECORE_H_ */
