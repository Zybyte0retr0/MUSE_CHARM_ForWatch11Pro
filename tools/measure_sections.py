"""Conta seções de objetos ELF da mesma arquitetura (GNU size)."""
import subprocess, sys
totals = dict.fromkeys([".text",".rodata",".data",".bss",".noinit"],0)
for path in sys.argv[1:]:
    for line in subprocess.check_output(["size","-A",path], text=True).splitlines():
        fields=line.split()
        if len(fields)<3:
            continue
        for name in totals:
            if fields[0]==name or fields[0].startswith(name+"."):
                totals[name]+=int(fields[1])
print(totals, "flash",sum(totals[k] for k in (".text",".rodata",".data")))
