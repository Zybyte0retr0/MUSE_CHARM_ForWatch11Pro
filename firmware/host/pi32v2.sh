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
M=$X/mg_link_setup
for f in firmware/core/*.c firmware/branding/*.c firmware/muse/*.c firmware/port/*.c \
         firmware/storage/*.c firmware/audio/*.c njy_proto/src/*.c muse/setup_port.c muse/presentation.c \
         "$M"/src/*.c "$M"/src/crypto/mgls_crypto_builtin.c "$M"/src/crypto/mgls_uecc.c \
         "$X"/mg_device_session/src/*.c \
         "$X"/libsbc/src/sbc.c "$X"/libsbc/src/bits.c; do
    case "$f" in
        third-party/*) warn="-Wall" ;;
        *) warn="-Wall -Wextra -Werror" ;;
    esac
    "$B/clang" -target pi32v2 -mcpu=r3 -std=gnu11 -Os $warn -ffunction-sections -fdata-sections \
      -I"$B/../include" -I"$S/protocols" -I"$X/libsbc/include" -Injy_proto/include \
      -I"$M/include" -I"$M/src" -I"$M/src/crypto" -I"$X/mg_device_session/include" \
      -c "$f" -o "$O/$(basename "$f" .c).o"
done
"$B/ld" -r -Map="$O/cezware.map" "$O"/*.o -o "$O/cezware.rel"
python3 tools/measure_sections.py "$O"/*.o
