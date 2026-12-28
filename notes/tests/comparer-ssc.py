#!/usr/bin/env python3
"""Compare ce que deux compilateurs ssc font des scripts du jeu.

    python3 notes/tests/comparer-ssc.py ANCIEN_SSC NOUVEAU_SSC [datadir [datadir_du_nouveau]]

Compile datadir/*.SRC trois fois avec chaque compilateur (dans des copies, sous /tmp). Les octets qui
changent entre deux passages du MÊME compilateur sont du bruit : ssc y laisse des adresses de sa propre
mémoire, que le jeu remplace au chargement. Ils sont ignorés ; le nombre d'octets ignorés est affiché. Affiche les fichiers .RUN qui diffèrent vraiment entre les deux compilateurs.
Avec un 4e argument, le nouveau compilateur lit ce datadir-là : on compare alors deux versions des scripts
(par exemple « git worktree » de master contre la branche), avec le même compilateur deux fois.
"""
import os, shutil, subprocess, sys, tempfile

def compiler(ssc, src):
    d = tempfile.mkdtemp(prefix='ssc-')
    shutil.copytree(src, d, dirs_exist_ok=True)
    for f in os.listdir(d):
        if f.endswith('.RUN'):
            os.remove(os.path.join(d, f))
    r = subprocess.run([ssc, '-c', '-i', d], capture_output=True, text=True, errors='replace')
    if 'Error' in r.stdout + r.stderr:
        print('Erreur de compilation avec', ssc); print(r.stdout[-2000:]); sys.exit(1)
    out = {f: open(os.path.join(d, f), 'rb').read() for f in os.listdir(d) if f.endswith('.RUN')}
    shutil.rmtree(d)
    return out

def bruit(*runs):
    m = {}
    for f in runs[0]:
        m[f] = set()
        for o in runs[1:]:
            x, y = runs[0][f], o.get(f, b'')
            m[f] |= {i for i in range(max(len(x), len(y))) if i >= len(x) or i >= len(y) or x[i] != y[i]}
        # Ces adresses sont des groupes de 4 octets dont un octet ne change pas d'un passage à l'autre
        # (le hasard des adresses garde les bits bas) : on ignore aussi l'octet voisin de chaque octet ignoré.
        m[f] |= {i + d for i in m[f] for d in (-1, 1)}
    return m

src = sys.argv[3] if len(sys.argv) > 3 else 'datadir'
a = [compiler(sys.argv[1], src) for k in range(3)]
src2 = sys.argv[4] if len(sys.argv) > 4 else src
b = [compiler(sys.argv[2], src2) for k in range(3)]
a1, b1 = a[0], b[0]
ma, mb = bruit(*a), bruit(*b)
diff = []
for f in sorted(set(a1) | set(b1)):
    x, y = a1.get(f), b1.get(f)
    if x is None or y is None or len(x) != len(y):
        diff.append((f, 'taille %s / %s' % (len(x) if x else '-', len(y) if y else '-'))); continue
    ign = ma.get(f, set()) | mb.get(f, set())
    n = sum(1 for i in range(len(x)) if x[i] != y[i] and i not in ign)
    if n: diff.append((f, '%d octets' % n))
tot = sum(len(v) for v in a1.values()); ign = sum(len(ma[f] | mb.get(f, set())) for f in a1)
print('%d fichiers .RUN, %d octets, dont %d ignorés comme bruit (%.1f %%)' % (len(a1), tot, ign, 100.0*ign/tot))
print('Différents :', len(diff))
for f, why in diff: print(' ', f, why)
