"""Lê o relatório textual recebido. Não executa o gerador nem grava APKs temporários."""
import hashlib
import json
from pathlib import Path
import re
import sys
from collections import Counter


def report(path):
    raw = path.read_bytes()
    lines = raw.decode('utf-8-sig').splitlines()
    m = re.fullmatch(r'== .+  \((\d+) bytes, sha256=([a-f0-9]{64})\)', lines[0])
    if not m:
        raise ValueError("Cabeçalho incompatível")
    containers, apks = {}, {}
    members = []
    manifest = ""
    for line in lines[1:]:
        if line.startswith("   manifest.json: "):
            manifest = line.split(': ',1)[1]
            continue
        nested = re.fullmatch(r'  == (.+\.apk)  \((\d+) bytes, sha256=([a-f0-9]{64})\)',line)
        if nested:
            name = nested[1]
            if name in apks or containers.get(name)!=int(nested[2]):
                raise ValueError("APK duplicado ou tamanho divergente")
            apks[name] = nested[3]
            continue
        entry = re.fullmatch(r'( {3}| {5})(\S.*?)  (\d+) bytes',line)
        if not entry:
            raise ValueError("Inventário incompleto ou malformado")
        indent,name,size = entry.groups()
        if len(indent)==3 and name.endswith('.apk'):
            if name in containers:
                raise ValueError('Entrada APK duplicada')
            containers[name]=int(size)
        if len(indent)==5:
            members.append((name,int(size)))
    if containers.keys()!=apks.keys() or not apks:
        raise ValueError('Faltam APKs internos')
    fields = dict(re.findall(r'"(version_name|version_code|package_name|min_sdk_version|target_sdk_version)":\s*"([.\w]+)"',manifest))
    extensions = Counter(Path(n.lower()).suffix for n,_ in members)
    return dict(inventory_sha256=hashlib.sha256(raw).hexdigest(),declared_sha256=m[2],
                archive_bytes=int(m[1]),apks=len(apks),manifest_prefix=fields,
                members=len(members),extensions={x:extensions[x] for x in
                ('.so','.dex','.ufw','.buf','.bin','.zip')},
                jl_libraries=sorted(Path(n).name for n,_ in members if re.fullmatch(
                    r'lib/[\w-]+/libjl_[a-z0-9_]+\.so',n)),
                gojni_bytes=[s for n,s in members if n.endswith('/libgojni.so')],
                dial_bin_bytes=sum(s for n,s in members if n.startswith('assets/bin/') and n.endswith('.bin')),
                pt=containers.get('config.pt.apk'))


if __name__=='__main__':
    print(json.dumps(report(Path(sys.argv[1])), indent=2))
