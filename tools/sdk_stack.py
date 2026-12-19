"""Gera inventário das funções destacadas pelo plugin de link, sem expor paths privados."""
import re
import sys
from pathlib import Path
from collections import defaultdict

def audit(work):
    sdk = work / 'sdk'
    log = (work / 'build.log').read_text(errors='replace')
    warnings = re.findall(r'stack size limit exceeded \((\d+)\) in (\S+)', log)
    if not warnings:
        raise ValueError("Use o log de uma compilação limpa com avisos")
    limits = re.findall(r'-warn-stack-size=(\d+)', (sdk / 'Makefile').read_text())
    if len(set(limits)) != 1:
        raise ValueError('Verifique o limite no Makefile')
    origins = defaultdict(set)
    resolution = sdk / 'cpu/br28/tools/sdk.elf.resolution.txt'
    for line in resolution.read_text(errors='replace').splitlines():
        if not line.startswith('-r='):
            continue
        obj, name, flags = line[3:].rsplit(',', 2)
        if 'p' in flags:
            origins[name].add(obj.split('.llvm.')[0].removeprefix('objs/').removesuffix('.o'))
    names = {re.sub(r'\.\d+$', '', name) for _, name in warnings}
    for folder in ('apps','cpu/br28'):
        for file in (sdk / folder).rglob('*.c'):
            for name in set(re.findall(r'\b(\w+)\s*\([^;{}]*\)\s*\{', file.read_text(errors='replace'))):
                if name in names and not any(p.endswith('.a') for p in origins[name]):
                    origins[name].add(str(file.relative_to(sdk)))
    # Símbolos internos podem faltar na resolução LTO. Ocorrência textual é só indício.
    missing = {n for n in names if not origins[n]}
    for lib in sorted((sdk / 'cpu/br28/liba').rglob('*.a')):
        data = lib.read_bytes()
        for name in missing:
            if name.encode() in data:
                origins[name].add(str(lib.relative_to(sdk))+' (?)')
    print('bytes\tlimite\ttriagem\tfuncao\torigem_candidata')
    for size, name in sorted(warnings, key=lambda item: -int(item[0])):
        origin = origins[re.sub(r'\.\d+$','',name)]
        priority = ('CRÍTICO' if int(size)>=1024 else 'ALTO' if int(size)>=512 else 'MÉDIO')
        print(size, limits[0], priority, name, ', '.join(sorted(origin)) or 'NÃO DETERMINADO', sep='\t')

if __name__ == '__main__':
    audit(Path(sys.argv[1]))
