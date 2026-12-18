#!/usr/bin/env bash
# Compilação de referência isolada. Não inclui empacotamento ou envio.
set -eu
: "${1:?Indique o PNG original da assinatura Cezbyte}"
src=$(cd "$(dirname "$0")/.." && pwd)
base=${JL_BUILD:-/workspace/shared/CHARM/jl701n-d36f956/atual}
root=$(cd "$base" && pwd -P)
out=$(mktemp -d "$root/assinatura.XXXXXX")
printf "Saída em %s\n" "$out"
node "$src/branding/encode.mjs" "$1" "$out/cezbyte_pixels.h" > "$out/asset.json"
cat "$out/asset.json"
cp "$src/branding/cezbyte_boot.h" "$out/"
# Compila em uma cópia. Inclui o hook só na variante exata auditada.
cp -a --reflink=auto "$root/sdk" "$out/sdk"
cp "$root/compat/"{assert_br28.c,build.mk} "$out/"
cd "$out/sdk"
dir=cpu/br28/ui_driver/lvgl
cal=$PWD/apps/common/ui/lv_watch/ui_menu/hijri_calendar
ln -s "$cal/Gcalendar_main.h" "$out/gcalendar_main.h"
export CPATH="$out:$cal"
python3 - "$dir/lvgl_main.c" <<'PY'
from pathlib import Path
import sys
p=Path(sys.argv[1])
s=p.read_bytes()
start=b'static void lvgl_task(void *p)'
point=b'        ui_menu_jump(act_id);'
if s.count(start)!=1 or s.count(point)!=1: raise SystemExit('Layout LVGL desconhecido')
p.write_bytes(s.replace(start,b'#include "cezbyte_boot.h"\n'+start)
              .replace(point,point+b'\n        cezbyte_boot();'))
PY
# Exige recompilar a unidade alterada e refazer o link, inclusive ao reutilizar objetos.
make -j4 -f "$out/build.mk" COMPAT="$out" TOOL_DIR="$root/toolchain/pi32v2/bin" \
    RUN_POST_SCRIPT=false -W "$dir/lvgl_main.c" cpu/br28/tools/sdk.elf > "$out/build.log" 2>&1 || {
    tail -30 "$out/build.log"; exit 1;
}
elf=cpu/br28/tools/sdk.elf
grep -F '+LINK cpu/br28/tools/sdk.elf' "$out/build.log"
readelf -sW "$elf" > "$out/symbols.txt"
grep -w cezbyte_pixels "$out/symbols.txt"
"$root/toolchain/pi32v2/bin/objdump" -h "$elf" > "$out/sections.txt"
grep 'ELF32-pi32v2' "$out/sections.txt"
node "$src/branding/verify.mjs" "$out" "$out/abertura.html"
