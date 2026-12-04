#!/usr/bin/env bash
# Measure heap cost per synth patch using the firmware's own PsynLoader/PatchImpl on emulated 32-bit ARM.
# Needs: g++-arm-linux-gnueabihf, qemu-user. Usage: run.sh <directory of .psyn files>
set -euo pipefail
[ $# -eq 1 ] || { echo "usage: $0 <directory-with-psyn-files>" >&2; exit 2; }
HERE=$(cd "$(dirname "$0")" && pwd)
ROOT=$(cd "$HERE/../../../.." && pwd)
SYNTHS=$(cd "$1" && pwd)
OUT=$(mktemp -d)
trap 'rm -rf "$OUT"' EXIT
cd "$ROOT"
# Host copy of the loader with the Cortex-M7 cache maintenance compiled out.
sed 's/#if defined(__arm__) || defined(__thumb__)/#if 0/' synth/source/synths/PsynLoader.cpp > "$OUT/PsynLoader_host.cpp"
INC="-Isynth/include -Isynth/config -Isynth/source -Isynth/source/synths -Isynth/source/patch -Isynth
     -Isynth-plugin-sdk/include -Iutil/3rdparty/nanopb -Isynth/3rdparty -Idsp/include -Iutil/3rdparty
     -Iutil/include -I$OUT"
FLAGS="-mfp16-format=ieee -mfpu=neon-fp16 -mthumb -fno-exceptions -fno-rtti -O1 -DPRODUCT_TRACKER_PLUS
       -DNDEBUG -w -ffunction-sections -fdata-sections"
for f in "$HERE/main.cpp" synth/source/patch/PatchImpl.cpp synth/source/patch/PatchImpl_perf.cpp \
         synth/source/instrument/InstrumentTypeRegistry.cpp; do
  arm-linux-gnueabihf-g++ -std=c++20 -includecstdint $FLAGS $INC -c "$f" -o "$OUT/$(basename "$f" .cpp).o"
done
for f in synth/source/patch/Patch.pb.c util/3rdparty/nanopb/pb_*.c; do
  arm-linux-gnueabihf-gcc $FLAGS $INC -c "$f" -o "$OUT/$(basename "$f" .c).o"
done
# Sample-pool and audio-interrupt symbols are never reached by this measurement, so they stay unresolved.
arm-linux-gnueabihf-g++ -static -mthumb "$OUT"/*.o -o "$OUT/meas" -Wl,--gc-sections \
  -Wl,--unresolved-symbols=ignore-all -Wl,--wrap=malloc,--wrap=free,--wrap=calloc,--wrap=realloc
qemu-arm "$OUT/meas" "$SYNTHS"
