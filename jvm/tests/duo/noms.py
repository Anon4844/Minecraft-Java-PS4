#!/usr/bin/env python3
"""Noms du jeu dont l'écran partagé a besoin, relevés dans les jars de Forge déjà présents : noms.py JAR... (une ligne par version, pour Noms.java)"""
import lzma, re, sys, zipfile
C = ['client/Minecraft', 'client/gui/GuiScreen', 'client/gui/GuiMainMenu', 'client/gui/GuiDisconnected', 'client/multiplayer/GuiConnecting']
M = ['func_71410_x', 'func_71401_C', 'func_147108_a', 'func_71200_ad', 'func_71229_d', 'func_147137_ag', 'func_151265_a', 'func_110326_a']
F = ['field_71441_e', 'field_71462_r', 'field_71346_p', 'field_71456_v']
def lire(jar):
    z = zipfile.ZipFile(jar); d = [x for x in z.namelist() if 'deobfuscation_data' in x and x.endswith('.lzma')]
    if not d: return None
    v = re.search(r'data-(.*)\.lzma', d[0]).group(1); n = {}
    for l in lzma.decompress(z.read(d[0])).decode().splitlines():
        p = l.split()
        if p[0] == 'CL:': n['net/minecraft/' + p[2][14:]] = p[1]
        elif p[0] == 'MD:' and p[3].rsplit('/', 1)[1] in M: n.setdefault(p[3].rsplit('/', 1)[1], (p[1].rsplit('/', 1)[1], p[4], p[3].rsplit('/', 1)[0]))
        elif p[0] == 'FD:' and p[2].rsplit('/', 1)[1] in F: n[p[2].rsplit('/', 1)[1]] = p[1].rsplit('/', 1)[1]
    return v, n
for j in sys.argv[1:]:
    r = lire(j)
    if not r: continue
    v, n = r
    print(v, ' '.join(n.get('net/minecraft/' + c, '?') for c in C), '|', ' '.join(n[m][0] if m in n else '?' for m in M), '|', ' '.join(n.get(f, '?') for f in F))
    for m in M: print('   ', m, *(n.get(m, ('ABSENT',))[1:]))
