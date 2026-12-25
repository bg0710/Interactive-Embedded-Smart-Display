# Converts Playfair Display and Jost (Google Fonts, SIL OFL 1.1) to TFT_eSPI
# smooth-font (.vlw) data and writes firmware/dokira_app/dokira_fonts.h.
# Put the two variable TTF files in tools/fonts/ before running.
import os, struct
from PIL import ImageFont, Image

HERE = os.path.dirname(os.path.abspath(__file__))

PF = os.path.join(HERE, 'fonts', 'PlayfairDisplay[wght].ttf')
JO = os.path.join(HERE, 'fonts', 'Jost[wght].ttf')
ASCII = ''.join(chr(c) for c in range(0x21, 0x7F))

def vlw(path, size, weight, chars):
    f = ImageFont.truetype(path, size)
    f.set_variation_by_axes([weight])
    asc, desc = f.getmetrics()
    glyphs = []
    for ch in chars:
        mask, (ox, oy) = f.getmask2(ch, mode='L', anchor='ls')
        w, h = mask.size
        bits = bytes(mask) if w and h else b''
        # trim fully empty rows/cols is unnecessary; PIL already tight-boxes
        adv = round(f.getlength(ch))
        glyphs.append((ord(ch), h, w, adv, -oy, ox, bits))
    out = bytearray(struct.pack('>6i', len(glyphs), 11, size, 0, asc, desc))
    for (u, h, w, adv, dy, dx, _) in glyphs:
        out += struct.pack('>7i', u, h, w, adv, dy, dx, 0)
    for g in glyphs: out += g[6]
    name = b'Dokira'
    out += bytes([len(name)]) + name + b'\0' + bytes([len(name)]) + name + b'\0' + b'\x01'
    return bytes(out)

FONTS = [
    ('FONT_SERIF_L', PF, 30, 500, ASCII),          # messages (short)
    ('FONT_SERIF_M', PF, 22, 500, ASCII),          # messages (long), reminder titles
    ('FONT_SANS_S',  JO, 17, 400, ASCII),          # subtitles, date, startup lines
    ('FONT_CLOCK',   JO, 64, 300, '0123456789:-'), # clock digits
]
hdr = ['// Smooth (anti-aliased) fonts for the display, TFT_eSPI .vlw format — generated.',
       '// Playfair Display and Jost: SIL Open Font License 1.1.', '#pragma once', '#include <Arduino.h>', '']
total = 0
for name, path, size, wt, chars in FONTS:
    data = vlw(path, size, wt, chars)
    total += len(data)
    hdr.append(f'const uint8_t {name}[] PROGMEM = {{')
    for i in range(0, len(data), 40): hdr.append('  ' + ','.join(str(b) for b in data[i:i+40]) + ',')
    hdr.append('};'); hdr.append('')
    print(name, len(data), 'bytes')
open(os.path.join(HERE, '..', 'firmware', 'dokira_app', 'dokira_fonts.h'), 'w').write('\n'.join(hdr))
print('total', total)
