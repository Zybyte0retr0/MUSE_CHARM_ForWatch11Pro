#!/bin/sh
# Só objetos relocáveis. Nunca cria firmware executável.
set -eu
cd "$(dirname "$0")/../.."
B=${JIELI_BIN:-}
if [ -z "$B" ]; then
  clang=$(find "$HOME/.jieli/toolchain" -path '*pi32v2/bin/clang' -print -quit)
  test -n "$clang"
  B=$(dirname "$clang")
fi
S=third-party/muse-gadget-sdk
X=$S/xplat
O=$(mktemp -d "${TMPDIR:-/tmp}/cezware.XXXXXX")
echo "$O"
for f in firmware/core/*.c firmware/branding/*.c firmware/muse/*.c \
         "$X"/libsbc/src/sbc.c "$X"/libsbc/src/bits.c; do
    "$B/clang" -target pi32v2 -mcpu=r3 -std=gnu11 -Os -Wall -ffunction-sections -fdata-sections \
      -I"$B/../include" -I"$S/protocols" -I"$X/libsbc/include" -Injy_proto/include \
      -c "$f" -o "$O/$(basename "$f" .c).o"
done
"$B/ld" -r -Map="$O/cezware.map" "$O"/*.o -o "$O/cezware.rel"
python3 tools/measure_sections.py "$O"/*.o
