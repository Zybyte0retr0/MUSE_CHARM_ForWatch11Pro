#!/bin/sh
# Auditoria local, sem imagem, rádio ou gravação. Qualquer dúvida bloqueia.
set -eu
cd "$(dirname "$0")/.."
mkdir -p build
blocked=0
reject() { echo "BLOQUEIO — $1" >&2; blocked=1; }
config=firmware/hal/board_config.h
if ! printf '#include "%s"\n' "$config" | "${CC:-cc}" -DTARGET_HARDWARE -std=c11 -x c -fsyntax-only - 2>build/hardware-check.log; then
    reject "configuração física pendente, consulte build/hardware-check.log"
fi
if grep -vE '^#define TBD_PIN ' "$config" | grep -q 'TBD_PIN'; then
    reject "há sinais sem atribuição"
fi
if grep -nER --include='*.c' --include='*.h' '\b(malloc|calloc|realloc|free)[[:space:]]*\(' \
    firmware/core firmware/port firmware/hal firmware/storage firmware/audio firmware/muse firmware/branding njy_proto/src njy_proto/include muse; then
    reject "alocação dinâmica"
fi
manifest=private/assets.sha256
if [ ! -s "$manifest" ]; then
    reject "manifesto de arte privado ausente"
else
    for f in firmware/core/sprites.h firmware/core/font.h firmware/branding/cezbyte_pixels.h; do
        [ -s "$f" ] && grep -Fxq "$(sha256sum "$f")" "$manifest" || reject "hash inválido para $f"
    done
fi
if make budget ASSETS= >build/release-stack.log 2>&1; then
    awk -F '\t' '$2>=256 || $3=="dynamic" {print; bad=1} END {exit bad || !NR}' build/stack/*.su ||
        reject "pilha acima do teto ou sem limite demonstrado"
    nm -u build/stack/*.o >build/imports.log || reject "símbolos não auditados"
    if grep -Eq '[[:space:]](malloc|calloc|realloc|free)$' build/imports.log; then
        reject "símbolo de alocação importado"
    fi
else
    reject "orçamento do host indisponível ou reprovado, veja build/release-stack.log"
fi
if [ "$blocked" -ne 0 ]; then echo "Imagem de teste bloqueada"; exit 1; fi
echo "Pré-verificações locais aprovadas. Ainda exige validação da placa, memória, recuperação e autorização."
