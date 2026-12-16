#!/bin/sh
# MOD: host tests for the sample extension (Linux, gcc). Simulates the
# STM32 flash at its real address (0x08080000) and the SD card in ./sd.
# Usage: sh tests/host/run.sh   (from the repository root)
set -e
R=$(cd "$(dirname "$0")/../.." && pwd)
T=$(mktemp -d)
cd "$T"
sed 's/^int main(){/int harness_main(){/; s/^static char root\[512\];/char root[512]=".\/sd";/' "$R/tests/host/harness.c" > harness_lib.c
gcc -O1 -w "-DSF_READ_FLASH_KB()=2048" "-DSF_BIG_AVAILABLE()=host_bigAvailable()" -I"$R/tests/host/stub" -I"$R/Core/Inc" -no-pie -o import_test "$R/tests/host/harness.c" "$R/tests/host/dirwrap.c" "$R/Core/Src/SampleRom/sampleFlash.c" "$R/Core/Src/SampleRom/wtBuild.c" -lm
gcc -O1 -w -DIN_ITCM_RAM= "-DSF_READ_FLASH_KB()=2048" "-DSF_BIG_AVAILABLE()=host_bigAvailable()" -I"$R/tests/host/stub" -I"$R/tests/host/stub2" -I"$R/tests/host" -I"$R/Core/Inc" -no-pie -o play_test \
    "$R/tests/host/play.c" harness_lib.c "$R/tests/host/dirwrap.c" \
    "$R/Core/Src/Soundengine/DSPAudio/Oscillator.c" "$R/Core/Src/SampleRom/sampleFlash.c" "$R/Core/Src/SampleRom/wtBuild.c" -lm
echo "== Import (Schritt 1)"; ./import_test
echo "== Wiedergabe (Schritt 2)"; ./play_test
gcc -O1 -w -I"$R/Core/Inc" -o modal_test "$R/tests/host/modal.c" -lm
echo "== Modal-Engine"; ./modal_test
gcc -O2 -w -I"$R/Core/Inc" -I"$R/tests/host" -o vox_test "$R/tests/host/vox.c" -lm
echo "== Vox-Engine (Prototyp)"; ./vox_test
RG="$R/Core/Src/Soundengine/DSPAudio/FX/rings"
gcc -O2 -w -c "$R/tests/host/rings_sine.c" -o rings_sine.o
g++ -O2 -w -DTEST -fno-exceptions -fno-rtti -I"$R/Core/Inc" -I"$RG" -o rings_test "$R/tests/host/rings.cc" rings_sine.o \
    "$R/Core/Src/Soundengine/DSPAudio/FX/RingsFx.cc" "$R/Core/Src/Soundengine/DSPAudio/RingsVoiceCore.cc" \
    "$RG/rings/dsp/fm_voice.cc" "$RG/rings/dsp/part.cc" "$RG/rings/dsp/resonator.cc" "$RG/rings/dsp/string.cc" \
    "$RG/rings/resources.cc" "$RG/stmlib/dsp/units.cc" "$RG/stmlib/utils/random.cc" -lm
echo "== Rings (Effekt und Engine)"; ./rings_test
