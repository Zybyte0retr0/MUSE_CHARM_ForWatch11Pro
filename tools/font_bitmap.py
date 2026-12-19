"""Gera máscara A4 da Noto Sans (OFL). Somente na preparação, requer Pillow."""
import sys
from pathlib import Path
from PIL import Image, ImageDraw, ImageFont

font = ImageFont.truetype(sys.argv[1], 25)
codes = list(range(32, 127)) + sorted(map(ord, "ÀÁÂÃÇÉÊÍÓÔÕÚÜàáâãçéêíóôõúü°…"))
widths, offsets, pixels = [], [], []
for code in codes:
    ch = chr(code)
    x, y, right, bottom = font.getbbox(ch, anchor="ls")
    w = max(round(font.getlength(ch)), right) - min(0, x)
    assert y >= -26 and bottom <= 8
    mask = Image.new("L", (w, 34))
    ImageDraw.Draw(mask).text((-min(x, 0), 26), ch, font=font, fill=255, anchor="ls")
    widths.append(w)
    offsets.append(len(pixels))
    pixels.extend((v + 8) // 17 for v in mask.tobytes())
assert len(pixels) <= 65535
pixels.append(0)
a4 = [(a << 4) | b for a, b in zip(pixels[::2], pixels[1::2])]
with Path("firmware/core/font.h").open("w") as out:
    print("/* CHARM A4 gerada com Noto Sans. Ver OFL-Noto.txt e tools/font_bitmap.py. */", file=out)
    print("#define FONT_H 34\n#define FONT_N", len(codes), file=out)
    for bits, name, values in [(16, "CODE", codes), (8, "W", widths), (16, "AT", offsets), (8, "A", a4)]:
        print("static const uint%d_t FONT_%s[] = {" % (bits, name), file=out)
        for i in range(0, len(values), 32):
            print(",".join(map(str, values[i:i+32])) + ",", file=out)
        print("};", file=out)
print(len(codes), "glifos,", len(a4) + len(codes)*5, "bytes")
