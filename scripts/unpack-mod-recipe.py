#!/usr/bin/env python3
# Unpacks bass-prism-pro.mk (the MOD recipe) into normal files:
#   src/    DistrhoPluginInfo.h, Makefile, BassPrismPlugin.cpp  (the MOD sound engine, exactly as MOD builds it)
#   lv2/    manifest.ttl, bass-prism.ttl, modgui.ttl
#   modgui/ the face: html, css, js and every picture
# Usage: python3 scripts/unpack-mod-recipe.py path/to/bass-prism-pro.mk out-folder
import base64, os, re, sys
mk, out = sys.argv[1], sys.argv[2]
text = open(mk, encoding='utf-8').read()
blocks = dict(re.findall(r'^define (BASS_PRISM_PRO_\w+)\n(.*?)\nendef$', text, re.S | re.M))
def write(rel, data):
    p = os.path.join(out, rel); os.makedirs(os.path.dirname(p), exist_ok=True)
    open(p, 'wb').write(data if isinstance(data, bytes) else (data + '\n').encode('utf-8'))
    print(rel, len(data))
# the three source files (CONFIGURE_CMDS: printf '%s\n' "$$NAME" > .../FILE)
for name, fn in re.findall(r'"\$\$(BASS_PRISM_PRO_SRC\d+)" > \S+/([\w.]+)', blocks['BASS_PRISM_PRO_CONFIGURE_CMDS']):
    write('src/' + fn, blocks[name])
# the other files (INSTALL_TARGET_CMDS: text files via cp, pictures via base64 -d)
cmds = blocks['BASS_PRISM_PRO_INSTALL_TARGET_CMDS']
tmp = dict((t, n) for t, n in re.findall(r'\$\(file >\$\(@D\)/(\.pb-\w+),\$\((BASS_PRISM_PRO_\w+)\)\)', cmds))
for t, dest in re.findall(r'^\tcp \$\(@D\)/(\.pb-\w+) \S+?/bass-prism-pro\.lv2/(\S+)$', cmds, re.M):
    write(('lv2/' if '/' not in dest else '') + dest, blocks[tmp[t]])
for t, dest in re.findall(r'^\tbase64 -d \$\(@D\)/(\.pb-\w+) > \S+?/bass-prism-pro\.lv2/(\S+)$', cmds, re.M):
    write(dest, base64.b64decode(''.join(blocks[tmp[t]].split())))
