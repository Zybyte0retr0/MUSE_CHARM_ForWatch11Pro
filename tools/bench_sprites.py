"""Compara bytes armazenados. Lê apenas o RLE local do dono. Requer liblz4."""
import ctypes as c
import re
import struct
import sys
from pathlib import Path

lz = c.CDLL("liblz4.so.1")
def lz4(block):
    buf = c.create_string_buffer(lz.LZ4_compressBound(len(block)))
    n = lz.LZ4_compress_default(block, buf, len(block), len(buf))
    dest = c.create_string_buffer(len(block))
    assert n and lz.LZ4_decompress_safe(buf, dest, n, len(block)) == len(block)
    assert dest.raw == block
    return n

def mixed(runs):
    # Pacote repetido ou grupo literal. Cada linha é independente.
    out, lit = bytearray(), bytearray()
    def flush():
        if lit:
            out.append(len(lit)//2)
            out.extend(lit)
            lit.clear()
    for n, color in runs:
        if n == 1:
            lit.extend(color)
        else:
            flush()
            out.append(n | 128)
            out.extend(color)
    flush()
    return out

def benchmark(path):
    data = path.read_text()
    ix, rle = [list(map(int, s.split(","))) for s in re.findall(r"= \{([0-9,]+)\}", data)]
    assert len(ix) == 64*112+1 and ix[0] == 0 and ix[-1] == len(rle)
    table = 4*len(ix)
    sizes = dict(RLE=table+2*len(rle), pal4=table, pal8=table, LZ4_row=table, LZ4_frame=65*4)
    offsets, packed, raw = [0], bytearray(), bytearray()
    overflow = 0
    for a, b in zip(ix, ix[1:]):
        runs = [(rle[i], struct.pack("<H", rle[i+1])) for i in range(a,b,2)]
        assert all(0 < n <= 90 for n, _ in runs)
        line = b"".join(color*n for n,color in runs)
        assert len(line) == 180
        colors = len({color for _, color in runs})
        # Paleta local, contagem de cores, uma contagem por run, índices empacotados.
        overflow += colors > 16
        sizes["pal4"] += 1 + (2*colors+len(runs)+(len(runs)+1)//2 if colors<=16 else len(line))
        sizes["pal8"] += 1 + 2*colors + 2*len(runs)
        sizes["LZ4_row"] += lz4(line)
        raw.extend(line)
        packed.extend(mixed(runs))
        offsets.append(len(packed))
    sizes["LZ4_frame"] += sum(lz4(bytes(raw[i:i+20160])) for i in range(0,len(raw),20160))
    sizes["mixed"] = table + len(packed)
    print(sizes, "linhas >16 cores", overflow)
    if "--generate" not in sys.argv:
        return
    Path("build").mkdir(exist_ok=True)
    Path("build/expected.rgb565").write_bytes(raw)
    with Path("firmware/core/sprites.h").open("w") as h:
        print("#define SPRITE_W 90\n#define SPRITE_H 112", file=h)
        for t,name,values in [(32,"ROW",offsets),(8,"DATA",packed)]:
            print("static const uint%d_t SPRITE_%s[] = {" % (t,name), file=h)
            for i in range(0,len(values),48):
                print(",".join(map(str,values[i:i+48]))+",",file=h)
            print("};",file=h)
if __name__ == "__main__":
    benchmark(Path(sys.argv[1]))
