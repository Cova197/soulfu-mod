#!/usr/bin/env python3
"""Recalcule les tableaux de notes/mecaniques/sorts.md a partir des formules
recopiees des scripts. Aucun lien avec le jeu : ne fait que calculer.

- charge = 50 + (int-10)*5, maximum 255 (PDELAY.SRC:28)
- projectile magique : charge/50 projectiles, 0-2 contondant + 1 blessure chacun (PMISSILE.SRC:17, :99)
- boule de feu / glace : charge>>5 degats + 1 blessure, rayon 0.013*charge+0.025 (PFIRBALL.SRC:130)
- eclair : (charge>>5)+1, pare : charge>>6, foudre, sans blessure (PZAPPY.SRC:182)
- nuage de poison : taille 0.02*charge+2, acide taille*0.65-2, poison 200*taille (PPSNBALL.SRC:131, PDUST.SRC:99)
- chance : 60*int images (ILUCK.SRC:10)
- mana : +1 toutes les 1800-10*int images, sorcier 1800-15*int (MREGEN.SRC:16)
"""

def charge(i):
    c = 50
    if i > 10:
        c = min(255, 50 + (i - 10) * 5)
    return c

print("| Int | Charge | Projectiles | Boule de feu/glace (rayon) | Eclair (pare) | Nuage : acide, poison | Chance | Mana +1 (autres / sorcier) |")
print("|---|---|---|---|---|---|---|---|")
for i in (10, 20, 30, 40, 50):
    c = charge(i)
    t = 0.02 * c + 2.0
    acide = max(0, int(t * 0.65 - 2))
    print(f"| {i} | {c} | {c//50} x (0-2 + 1) | {c>>5} + 1 ({0.013*c+0.025:.2f}) | {(c>>5)+1} ({c>>6}) | "
          f"{acide}, {int(200*t)} | {60*i/62.5:.0f} s | {(1800-10*i)/62.5:.0f} s / {(1800-15*i)/62.5:.0f} s |")
