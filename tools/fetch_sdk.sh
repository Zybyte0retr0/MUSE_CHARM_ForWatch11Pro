#!/bin/sh
# Baixa o Muse Gadget SDK oficial (Apache-2.0) na versão usada pelo projeto. Fica fora do git.
set -e
cd "$(dirname "$0")/.."
dir=third-party/muse-gadget-sdk
sha=702544c3573958886e1d4c8d0c5cbee5ce1d4f0b
[ -d "$dir/.git" ] || git init -q "$dir"
git -C "$dir" config core.autocrlf false
git -C "$dir" fetch -q --depth 1 https://github.com/facebookincubator/muse-gadget-sdk "$sha"
git -C "$dir" checkout -q "$sha"
git -C "$dir" log -1 --format='SDK em %H'
