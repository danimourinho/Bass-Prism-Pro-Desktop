#!/usr/bin/env python3
# Turns the face pictures in art/ into plugins/bass-prism-pro/BassPrismProArt.hpp (pictures stored inside the plugin).
# The pictures are the MOD version's own face pictures (unpacked from bass-prism-pro.mk with scripts/unpack-mod-recipe.py).
# Run again only when a picture changes:  python3 scripts/make-art.py   (needs Pillow)
import io, os
from PIL import Image

here = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')
art = lambda n: os.path.join(here, 'art', n)

def png_bytes(im):
    b = io.BytesIO(); im.save(b, 'PNG', optimize=True); return b.getvalue()

def grid(name, cols):
    # a strip of frames side by side, re-arranged into a grid (very wide pictures fail on some graphics chips)
    strip = Image.open(art(name)).convert('RGBA')
    fw, fh = (strip.height, strip.height) if 'knob' in name else (54, strip.height)
    n = strip.width // fw; rows = (n + cols - 1) // cols
    g = Image.new('RGBA', (cols * fw, rows * fh), (0, 0, 0, 0))
    for i in range(n):
        g.paste(strip.crop((i * fw, 0, (i + 1) * fw, fh)), ((i % cols) * fw, (i // cols) * fh))
    return png_bytes(g), n, fw, fh, cols

out, info = {}, {}
out['panel'] = open(art('bpp-panel.jpg'), 'rb').read()   # the whole face: kept as the original JPEG
out['knob'], *info['Knob'] = grid('bpp-knob.png', 8)        # 61 frames of 120 x 120
out['fader'], *info['Fader'] = grid('bpp-fader.png', 7)     # 49 frames of 54 x 160
for n in ('feed', 'gateon', 'lowmute', 'midmute', 'highmute', 'eqon', 'cabon', 'cablow', 'led'):
    out[n] = png_bytes(Image.open(art('bpp-%s.png' % n)))   # two frames side by side: off, on
out['footdown'] = png_bytes(Image.open(art('bpp-foot-down.png')).convert('RGBA'))
out['irdown'] = png_bytes(Image.open(art('bpp-irsel-down.png')).convert('RGBA'))
out['font'] = open(art('BarlowSemiCondensed-SemiBold.ttf'), 'rb').read()   # SIL Open Font Licence, see art/

with open(os.path.join(here, 'plugins', 'bass-prism-pro', 'BassPrismProArt.hpp'), 'w') as h:
    h.write('// Made by scripts/make-art.py from the pictures in art/. Do not edit by hand.\n#pragma once\n\n')
    h.write('namespace BassPrismProArt {\n')
    for k, (n, fw, fh, cols) in info.items():
        h.write('static const int k%sFrames = %d, k%sFrameW = %d, k%sFrameH = %d, k%sColumns = %d;\n' % (k, n, k, fw, k, fh, k, cols))
    for name, data in out.items():
        h.write('static const unsigned int %sSize = %d;\n' % (name, len(data)))
        h.write('static const unsigned char %sData[] = {\n' % name)
        for i in range(0, len(data), 24):
            h.write('    ' + ','.join(str(x) for x in data[i:i + 24]) + ',\n')
        h.write('};\n')
    h.write('}\n')
print({k: len(v) for k, v in out.items()}, info)
