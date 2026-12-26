#!/usr/bin/env python3
"""Recalcule les stats de depart des 8 classes de notes/mecaniques/stats-classes.md
a partir de CPLAYER.SRC:1015 a :1084. Aucun lien avec le jeu : ne fait que calculer.

Chaque stat part d'un de 0 a 4 (1d5-1, CPLAYER.SRC:1015). Certaines classes
ajoutent le de de mana a une autre stat puis mettent la mana a 0.
Les variantes de WSPAWN.SRC (ajout du mod) ne sont pas comptees ici.
"""
import itertools

# (vie, mana, force, dex, int) : bonus fixe ; 'M' = le de de mana va dans cette stat
CLASSES = [
    ("Soldat",      (5, None, 10, 10, 5), "vie"),
    ("Sorcier",     (3, 7, 2, 3, 15), None),
    ("Guerisseuse", (8, None, 10, 6, 6), "vie"),
    ("G'nome",      (7, None, 3, 5, 15), "force"),
    ("Elfe",        (2, None, 5, 15, 8), "vie"),
    ("Mystique",    (4, 1, 5, 10, 10), None),
    ("D'warfe",     (10, None, 15, 5, 5), "vie"),
    ("Hubbin",      (5, None, 4, 15, 6), "int"),
]
NOMS = ["vie", "mana", "force", "dex", "int"]

print("| Classe | Vie | Mana | Force | Dex | Int | Total moyen |")
print("|---|---|---|---|---|---|---|")
for nom, bonus, cible in CLASSES:
    cases = []
    for des in itertools.product(range(5), repeat=5):
        v = {}
        for i, n in enumerate(NOMS):
            if n == "mana":
                v[n] = 0 if bonus[1] is None else des[1] + bonus[1]
            else:
                v[n] = des[i] + bonus[i]
        if cible:
            v[cible] += des[1]
        cases.append(v)
    cols = []
    for n in NOMS:
        vals = [c[n] for c in cases]
        lo, hi, m = min(vals), max(vals), sum(vals) / len(vals)
        cols.append(f"{lo}-{hi} ({m:.0f})" if hi else "0")
    tot = sum(sum(c[n] for n in NOMS) for c in cases) / len(cases)
    print(f"| {nom} | " + " | ".join(cols) + f" | {tot:.0f} |")

print()
print("Experience gagnee selon l'Int (experi.c:111) : x (min(int,50)+10)/25")
for i in (0, 5, 15, 30, 50):
    print(f"- Int {i} : x {(min(i,50)+10)/25:.2f}")
