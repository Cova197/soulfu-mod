#!/usr/bin/env python3
"""Recalcule les chances de notes/mecaniques/formules.md.

Le jeu tire ses nombres dans une table fixe de 4096 octets (datadir/RANDOM.DAT),
lue a la suite. Un de a N faces vaut (octet % N) + 1 (source/random.c:79).
Ce script lit la vraie table et compte les resultats, ce qui montre le biais
quand N ne divise pas 256. Aucun lien avec le jeu : ne fait que calculer.
"""
import collections, os, sys

racine = os.path.join(os.path.dirname(__file__), "..", "..", "..")
table = open(os.path.join(racine, "datadir", "RANDOM.DAT"), "rb").read()

def loi(faces):
    c = collections.Counter((b % faces) + 1 for b in table)
    return {k: v / len(table) for k, v in sorted(c.items())}

print(f"Table : {len(table)} octets, chaque valeur 0-255 apparait "
      f"{min(collections.Counter(table).values())} a {max(collections.Counter(table).values())} fois")
for f in (3, 4, 6, 100):
    l = loi(f)
    print(f"- 1d{f} : le plus frequent {max(l.values())*100:.2f} %, le moins frequent {min(l.values())*100:.2f} %")

d100 = loi(100)
print()
print("Critique (PATTACK.SRC:128) : ((1d100 - 1) * 4) < dex")
for dex in (10, 20, 30, 40, 50):
    p = sum(v for k, v in d100.items() if (k - 1) * 4 < dex)
    print(f"- dex {dex} : {p*100:.1f} % (sans biais : {sum(1 for k in range(1,101) if (k-1)*4 < dex)} %)")

print()
print("Partage de l'experience (STANDARD.SRC:1350) : le tueur a la moitie arrondie au-dessus,")
print("chaque personnage d'une autre equipe que le monstre a l'autre moitie (runsrc.c:7604).")
for exp in (10, 40, 100):
    eq = exp >> 1
    tueur = exp - eq
    for n in (1, 2, 4):
        print(f"- monstre a {exp} : {n} joueur(s) -> tueur {tueur + eq}, chaque autre {eq}, total {tueur + eq*n}")
