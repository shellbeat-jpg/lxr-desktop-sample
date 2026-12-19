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
# MOD (1.2.14): the Wobbler2 LFO shapes, linked with the engine objects of test/engine
bash "$R/test/engine/build.sh" "$R" "$T/engine" > engine_build.log 2>&1 || { tail -20 engine_build.log; exit 1; }
H="$R/test/engine"
gcc -c -O1 -fno-fast-math -fno-strict-aliasing -fcommon -w -DSTM32F765xx -DUSE_HAL_DRIVER -DFIRMWARE_NAME=\"OE\" -D__fp16=_Float16 -include "$H/shim/host_cmsis.h" \
    -I"$H/shim" -I"$R/Core/Inc" -I"$R/Drivers/CMSIS/Include" -I"$R/Drivers/CMSIS/Device/ST/STM32F7xx/Include" -I"$R/Drivers/STM32F7xx_HAL_Driver/Inc" \
    -I"$R/Middlewares/JS/STM32_USB_Device_Library/Core/Inc" -I"$R/Middlewares/JS/STM32_USB_Device_Library/Class/CDC/Inc" -I"$R/USB_DEVICE_MIDI/Target" \
    -I"$R/USB_DEVICE_MIDI/App" -I"$R/FATFS/App" -I"$R/FATFS/Target" -I"$R/Middlewares/Third_Party/FatFs/src" "$R/tests/host/lfo_wobbler.c" -o lfo_wobbler.o
objcopy --redefine-sym main=harness_main "$T/engine/obj/harness_main.o" harness_main.o
g++ -o lfo_test lfo_wobbler.o harness_main.o $(ls "$T"/engine/obj/*.o | grep -v harness_main) -lm
echo "== Wobbler2-LFO-Formen"; ./lfo_test
