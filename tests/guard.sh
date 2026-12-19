#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
mkdir -p build
probe() {
    printf '#include "firmware/hal/hal.h"\n' | "${CC:-cc}" -std=c11 -x c -fsyntax-only "$@" -
}
probe
probe -DLCD_WIDTH=480 -DLCD_HEIGHT=410 -DLCD_SWAP_XY=1
if probe -DTARGET_HARDWARE 2>build/guard.log; then
    echo "ERRO: configuração sem evidências aceita"; exit 1
fi
grep -q 'Placa ou recuperacao' build/guard.log
grep -q 'LCD_CS sem confirmacao' build/guard.log
echo "Imagem bloqueada com placa incompleta"
