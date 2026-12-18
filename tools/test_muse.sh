#!/usr/bin/env bash
set -eu
: "${1:?Indique a raiz do Muse Gadget SDK 702544c}"
repo=$(cd "$(dirname "$0")/.." && pwd)
bin=${JL_BUILD:-/workspace/shared/CHARM/jl701n-d36f956/atual}/toolchain/pi32v2/bin
out=$repo/build/muse
mkdir -p "$out"
cd "$1/xplat/mg_link_setup"
src=(src/mg_link_setup.c src/mgls_util.c src/mgls_store.c src/mg_token_proof.c
     src/crypto/mgls_crypto_builtin.c src/crypto/mgls_uecc.c "$repo/muse/setup_port.c")
inc=(-Iinclude -Isrc -Isrc/crypto -I../../protocols -I"$repo/muse")
cc -std=c99 -Wall -Wextra -Werror -O1 -fsanitize=address,undefined -fno-sanitize-recover=all \
   "${inc[@]}" "${src[@]}" "$repo/muse/test_setup.c" -o "$out/host"
"$out/host"
if [ -x "$bin/clang" ]; then
  objects=()
  for f in "${src[@]}"; do
    obj="$out/$(basename "$f").o"
    "$bin/clang" -target pi32v2 -mcpu=r3 -Oz -std=c99 -I"$bin/../include" "${inc[@]}" -c "$f" -o "$obj"
    objects+=("$obj")
  done
  "$bin/ld" -r "${objects[@]}" -o "$out/setup.o"
  "$bin/objdump" -h "$out/setup.o"
fi
