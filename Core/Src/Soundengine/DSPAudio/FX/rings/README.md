# Rings (prototype, branch `rings-proto`)

DSP code of Mutable Instruments Rings by Emilie Gillet, from
https://github.com/pichenettes/eurorack (`rings/`, `stmlib/`), MIT license (see the file headers
and `stmlib/LICENSE`). Only the parts the LXR needs; no hardware, UI or easter egg code.

Used by the effect `rgs` of FX slot A (`RingsFx.cc`) and the engine `rings` (`RingsVoiceCore.cc`,
`RingsVoice.c`).

Changes to the original:
- `rings/dsp/dsp.h`: `kSampleRate` 22070 (half of the LXR's 44140), `kMaxBlockSize` 16.
- `rings/dsp/part.h`: `kMaxPolyphony` 1 (one voice: 2 strings); `part.cc`: modal resolution
  fixed at 28 modes; `Init()` without a reverb buffer (the model "string and reverb" is not offered).
- Array sizes in `part.h`/`part.cc` (`chords`, `lfo_frequencies`) fixed for one voice.

Measured on the LXR-02 (PROTO5/6): 56 % DSP without FX, 68-86 % with the effect depending on the
model, effect plus engine about 85 %.
