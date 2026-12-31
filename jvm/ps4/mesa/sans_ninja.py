# Sans ninja (il peut disparaître de /nix/store) : recompile les sources plus récentes que leur objet et les remet dans les archives qui les contiennent. sans_ninja.py DOSSIER_OBJ
import json, os, re, subprocess, sys
o = sys.argv[1]; faits = []
for c in json.load(open(o + '/compile_commands.json')):
    src = os.path.join(c['directory'], c['file']); obj = os.path.join(c['directory'], c['output'])
    if os.path.exists(obj) and os.path.exists(src) and os.path.getmtime(src) > os.path.getmtime(obj):
        avant = open(obj, 'rb').read()
        if subprocess.run(c['command'], shell=True, cwd=c['directory']).returncode:      # l'objet reste, périmé : sinon il serait oublié la fois suivante
            open(obj, 'wb').write(avant); os.utime(obj, (0, 0)); sys.exit('echec : ' + c['file'])
        faits.append((os.path.relpath(obj, o), obj)); print('compile :', c['file'])
n = open(o + '/build.ninja').read().replace('$\n', '')
for rel, obj in faits:
    mis = 0
    for l in re.finditer(r'^build ([^:\n]+\.a): \S*(?:STATIC_LINKER|AR)\S* (.*)$', n, re.M):
        if rel in l.group(2).split('|')[0].split():
            a = os.path.join(o, l.group(1))
            if not os.path.exists(a): continue      # étape intermédiaire, jamais gardée
            membres = subprocess.run(['llvm-ar', 't', a], capture_output=True, text=True).stdout.split()
            pareils = [m for m in membres if os.path.basename(m) == os.path.basename(rel)]
            if len(pareils) != 1: sys.exit(f'{a} : {len(pareils)} membres {os.path.basename(rel)}')
            mince = open(a, 'rb').read(8) == b'!<thin>\n'
            if not mince: subprocess.run(['llvm-ar', 'r', a, obj], check=True)
            mis += 1; print('dans', l.group(1), '(mince)' if mince else '')
    if not mis: sys.exit('aucune archive pour ' + rel)
if not faits: print('rien a refaire')
