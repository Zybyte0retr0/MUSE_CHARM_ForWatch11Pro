#!/usr/bin/env python3
"""Inventário local conservador de indicadores conhecidos, sem extrair ou executar APKs."""
import hashlib
import io
import json
import re
import sys
import zipfile
from pathlib import Path

MIB = 1024*1024
TERMS = {
    'pacote': 'com.njj.mactivepro', 'versao': '2.1.0',
    'NJY': '000001ff-3c17-d293-8e48-14fe2e4da212',
    'ff02': '0000ff02-', 'ff03': '0000ff03-',
    'AE00': '0000ae00-', 'AE01': '0000ae01-', 'AE02': '0000ae02-',
    'RCSP': 'rcsp', 'BLE': 'uuidconfig', 'Jiagu': 'jiagu', 'stub': 'com.stub.stubapp',
    'Go': 'libgojni', 'WhatsApp': 'whatsmeow', 'chat': 'njjchat', 'chamadas': 'wacallservice',
    'Opus': 'opus', 'Speex': 'speex', 'ASR': 'sherpa-ncnn', 'JieLi': 'jl_bt_ota',
    'OTA': 'jieliotafromfileactivity', 'firmware': 'nj-lfh-2.0.5', 'UFw': '.ufw',
    'modelo': 'ua5_1.3', 'cartao': 'business_card_whatsapp',
    'consulta': 'get_update_dfu_info', 'versao_dfu': 'dfuversion',
    'navegador': 'firefox', 'nome_ble': 'ultron',
}
PATTERNS = {s.encode(enc): label for label,s in TERMS.items() for enc in ('ascii','utf-16le')}
INDICATORS = re.compile(b'|'.join(map(re.escape, PATTERNS)))
OVERLAP = max(map(len, PATTERNS))-1


def inventory(path):
    with path.open('rb') as f:
        sha = hashlib.file_digest(f, 'sha256').hexdigest()
    budget = 2048*MIB
    summary = {'sha256':sha, 'apks':[], 'ignorados':0}
    def read_chunks(z, entry):
        nonlocal budget
        with z.open(entry) as file:
            while block := file.read(MIB):
                budget -= len(block)
                if budget < 0:
                    raise ValueError('Limite de 2 GiB de descompressão')
                yield block

    def examine(z, index, digest):
        # O ZIP interno é percorrido sem extrair arquivos para o disco.
        result = {'indice':index,'sha256':digest,'indicadores':[], 'firmwares':[], 'manifest':False}
        for i,entry in enumerate(z.infolist()):
            name = entry.filename.lower()
            if name.endswith(('.ufw','.buf','.bin')):
                result['firmwares'].append({'indice':i,'sufixo':Path(name).suffix,'bytes':entry.file_size})
            if not name.endswith(('.dex','.so','.xml','.arsc','.json','.js','.properties')):
                continue
            if entry.file_size > 192*MIB or entry.flag_bits & 1:
                summary['ignorados'] += 1
                continue
            kind = 'manifest' if name=='androidmanifest.xml' else Path(name).suffix
            if kind=='manifest':
                result['manifest']=True
            hits = set()
            tail = name.encode()+b'\n'
            for block in read_chunks(z,entry):
                data = tail+block.lower()
                hits.update(PATTERNS[x[0]] for x in INDICATORS.finditer(data))
                tail = data[-OVERLAP:]
            if hits:
                result['indicadores'].append({'indice':i,'tipo':kind,'ocorrencias':sorted(hits)})
        summary['apks'].append(result)

    with zipfile.ZipFile(path) as z:
        if 'AndroidManifest.xml' in z.namelist():
            examine(z,0,sha)
        else:
            for i,entry in enumerate(z.infolist()):
                if not entry.filename.lower().endswith('.apk'):
                    continue
                if entry.file_size > 512*MIB or entry.flag_bits & 1:
                    summary['ignorados'] += 1
                    continue
                with io.BytesIO() as buffer:
                    for chunk in read_chunks(z,entry):
                        buffer.write(chunk)
                    with zipfile.ZipFile(buffer) as apk:
                        examine(apk,i,hashlib.sha256(buffer.getbuffer()).hexdigest())
    if not summary['apks']:
        raise ValueError('Nenhum APK analisável')
    return summary


if __name__=='__main__':
    print(json.dumps(inventory(Path(sys.argv[1])),indent=2))
