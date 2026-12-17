#!/usr/bin/env bash
set -eu
root=/workspace/shared/CHARM/jl701n-d36f956
mkdir -p "$root"
cd "$root"
obter() {
    if [ ! -f "$1" ]; then
        temp=$(mktemp "$root/entrada.XXXXXX")
        curl --fail --silent --show-error --location --retry 2 --max-time 360 "$2" -o "$temp"
        echo "$3  $temp" | sha256sum -c -
        mv -n "$temp" "$1"
    fi
    echo "$3  $1" | sha256sum -c -
}
obter watch.zip https://codeload.github.com/zhengzhengchuang/umeox_JL701n_128_lvgl_watch/zip/d36f956a9e61afaf7cbb707a7f1c0f8af74de408 5c8d6c2a550668c37ee06fe37ceff64de713880be17816709e101f9f0b51bd3e
obter tc.tar.xz https://github.com/DimmKirr/setup-fm1-toolchain/releases/download/toolchain-20260730.1/toolchain-20260730.1.tar.xz d3fc3be92cfc07ccb0ac682b3b2e41e4d14593426067e6c3c6e908db2f90c0e0
work=$(mktemp -d "$root/build.XXXXXX")
tar -xJf tc.tar.xz -C "$work"
python3 - "$work" <<'PY'
import sys,zipfile,pathlib
prefix='umeox_JL701n_128_lvgl_watch-d36f956a9e61afaf7cbb707a7f1c0f8af74de408/code/sdk/'
with zipfile.ZipFile('watch.zip') as z:
    count=0
    for info in z.infolist():
        if info.is_dir() or not info.filename.startswith(prefix): continue
        rel=pathlib.Path(info.filename[len(prefix):])
        if rel.is_absolute() or '..' in rel.parts: raise ValueError(rel)
        target=pathlib.Path(sys.argv[1])/'sdk'/rel
        target.parent.mkdir(parents=True,exist_ok=True)
        with target.open('xb') as out: out.write(z.read(info))
        count+=1
    if count!=5280: raise ValueError(count)
PY
cd "$work/sdk"
bin="$work/toolchain/pi32v2/bin"
"$bin/clang" --version
mkdir "$work/compat"
cal="$PWD/apps/common/ui/lv_watch/ui_menu/hijri_calendar"
ln -s "$cal/Gcalendar_main.h" "$work/compat/gcalendar_main.h"
export CPATH="$work/compat:$cal"
cat > "$work/compat/assert_br28.c" <<'END_C'
#include "system/includes.h"
#include "app_config.h"
#include <assert.h>
/* Route newlib assertion failures to BR28's own handler. Never return. */
void __assert_func(const char *file, int line, const char *func, const char *expr)
{
    ASSERT(0, "%s:%d %s: %s\n", file, line, func ? func : "?", expr);
    for (;;) { }
}
END_C
cat > "$work/compat/build.mk" <<'END_MK'
include Makefile
LIBS := $(COMPAT)/assert_br28.o $(LIBS)
$(OUT_ELF): $(COMPAT)/assert_br28.o
$(COMPAT)/assert_br28.o: $(COMPAT)/assert_br28.c
	$(QUITE) $(CC) $(CFLAGS) $(DEFINES) $(INCLUDES) -c $< -o $@
END_MK
cat > "$work/compilar.sh" <<'END_SH'
#!/usr/bin/env bash
set -eu
work=$(cd "$(dirname "$0")" && pwd)
cd "$work/sdk"
export CPATH="$work/compat:$PWD/apps/common/ui/lv_watch/ui_menu/hijri_calendar"
jlmake() {
    make -f "$work/compat/build.mk" COMPAT="$work/compat" TOOL_DIR="$work/toolchain/pi32v2/bin" RUN_POST_SCRIPT=false "$@"
}
jlmake pre_build
jlmake -j4 cpu/br28/tools/sdk.elf
elf=cpu/br28/tools/sdk.elf
test -s "$elf"
test -s cpu/br28/tools/sdk.map
test "$(wc -w < "$elf.objs.txt")" = 844
python3 - "$elf" <<'PY'
import sys,struct
with open(sys.argv[1],'rb') as f: h=f.read(28)
if h[:6]!=b'\x7fELF\x01\x01' or struct.unpack_from('<HH',h,16)!=(2,241) or not any(h[24:28]):
    raise ValueError('ELF inválido')
print('ELF PI32v2 verificado. Entrada',hex(struct.unpack_from('<I',h,24)[0]))
PY
END_SH
bash "$work/compilar.sh" > "$work/build.log" 2>&1 || { tail -25 "$work/build.log"; exit 1; }
tail -1 "$work/build.log"
ln -sfnT "$work" "$root/atual"
