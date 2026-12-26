#!/usr/bin/env python3
"""Recalcule les tableaux de notes/mecaniques/armes-armures.md a partir des
valeurs recopiees des scripts (datadir/I*.SRC, ITEMREG.SRC, DEFINE.TXT,
STANDARD.SRC, PATTACK.SRC). Aucun lien avec le jeu : ne fait que calculer.

Formules recopiees :
- degats d'un coup = 1d(haut-bas+1) + bas - 1 (I*.SRC:18), + force/10 (PATTACK.SRC:376)
- blessure = 1d(haut-bas+1) + bas - 1 (I*.SRC:19)
- recharge = base - dex*base/50, dex plafonnee a 50 (STANDARD.SRC:1307)
- critique (melee, equipe des heros) : ((1d100-1)*4) < dex  (PATTACK.SRC:128)
"""

# nom, prix, force min, dex min, type, degats bas-haut, blessure bas-haut, recharge, portee, rayon, special
ARMES = [
    ("Dague",           10,  0,  0, "T", 0, 2, 1, 1, 50, 80, 2.25, "estoc, gros coup dans le dos"),
    ("Epee courte",     50,  0, 10, "T", 1, 3, 1, 1, 50, 87, 2.25, "estoc"),
    ("Epee",           200,  0, 15, "T", 1, 4, 1, 1, 65, 95, 2.75, "tranche plusieurs ennemis"),
    ("Grande epee",    400,  0, 20, "T", 1, 5, 1, 1, 80, 102, 2.75, "tranche plusieurs ennemis"),
    ("Lame d'obsidienne", 800, 0, 25, "T", 1, 6, 1, 1, 65, 95, 2.75, "tranche plusieurs ennemis"),
    ("Epee de dragon", 1000, 0, 30, "T", 1, 7, 1, 1, 80, 102, 2.75, "tranche plusieurs ennemis"),
    ("Marteau",         10,  0,  0, "C", 0, 2, 1, 1, 50, 87, 2.25, ""),
    ("Pioche",          50, 10,  0, "T", 1, 1, 1, 3, 50, 87, 1.5, "x4 contre pierre et Lurker"),
    ("Hachette",       200, 15,  0, "T", 2, 2, 1, 3, 65, 87, 2.75, ""),
    ("Masse",          400, 20,  0, "C", 3, 6, 1, 1, 65, 87, 2.25, ""),
    ("Hache large",    800, 25,  0, "T", 4, 5, 1, 3, 80, 95, 2.75, ""),
    ("Marteau de guerre", 1000, 30, 0, "C", 5, 8, 1, 1, 80, 102, 2.25, ""),
]

def moy(bas, haut):
    return (bas + haut) / 2.0

def recharge(base, dex):
    dex = min(dex, 50)
    return base - (dex * base) // 50

def crit(dex):
    dex = min(dex, 50)
    return sum(1 for d in range(1, 101) if ((d - 1) * 4) < dex) / 100.0

def main():
    print("| Arme | Prix | Force/Dex min | Type | Degats | Blessure | Moyenne (force mini) | Recharge dex 0 / 25 / 50 | Portee | Rayon | Special |")
    print("|---|---|---|---|---|---|---|---|---|---|---|")
    for (n, p, fs, dx, t, db, dh, bb, bh, rl, por, ray, sp) in ARMES:
        force = fs
        total = moy(db, dh) + force // 10 + moy(bb, bh)
        req = f"F {fs}" if fs else (f"D {dx}" if dx else "-")
        print(f"| {n} | {p} | {req} | {t} | {db}-{dh} | {bb}-{bh} | {total:.1f} | "
              f"{recharge(rl,0)} / {recharge(rl,25)} / {recharge(rl,50)} | {por} | {ray} | {sp} |")
    print()
    print("Chance de critique selon la dexterite :")
    for d in (0, 10, 20, 30, 40, 50, 99):
        print(f"- dex {d} : {crit(d)*100:.0f} %")
    print()
    # Meme heros (force 30, dex 30) avec chaque arme : degats moyens par coup
    print("Meme heros force 30 / dex 30, degats + blessure moyens par coup, par recharge :")
    for (n, p, fs, dx, t, db, dh, bb, bh, rl, por, ray, sp) in ARMES:
        total = moy(db, dh) + 3 + moy(bb, bh)
        print(f"- {n} : {total:.1f} par coup, recharge {recharge(rl,30)} images")

if __name__ == "__main__":
    main()
