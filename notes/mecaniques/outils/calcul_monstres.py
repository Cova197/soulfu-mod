#!/usr/bin/env python3
"""Calcule les stats des monstres de SoulFu a partir des formules relevees
dans datadir/C*.SRC (fonction Spawn de chaque monstre).

Ce script ne lit pas le jeu : les formules sont recopiees a la main ci-dessous,
avec le fichier et la ligne d'ou elles viennent. Il sert a refaire les calculs
de notes/mecaniques/monstres.md si une formule change.

Regles communes (datadir/STANDARD.SRC) :
- SubtypeDifficulty (l. 956) : d = (1,00 a 1,20 au hasard) x multiplicateur^sous-type
- TreasureSetup (l. 989) : experience donnee = exp x d x racine(d) x 0,5 (au moins 1)
- Les stats sont des octets : on garde la partie entiere.
- Vitesse de marche (source/charact.c l. 2288) : x (1 + 0,02 x dexterite).

Usage : python3 notes/mecaniques/outils/calcul_monstres.py
"""
import math

# nom, fichier:ligne du Spawn, multiplicateur, exp de base,
# formules (fonction de d et s) pour vie, force, dexterite, noms des 4 sous-types
M = [
 ("Rat", "CRAT.SRC:88", 1.8, 5, lambda d,s: 3*d+1, lambda d,s: 3*d, lambda d,s: 7*d,
  ["Great Rat","Lab Rat","Plague Rat","Snow King Rat"]),
 ("Slime", "CSLIME.SRC:93", 1.5, 7, lambda d,s: 3*d+5, lambda d,s: 3*d+3, lambda d,s: 2*d+4,
  ["Slime","Ooze","Blob","Cement"]),
 ("Slimette", "CSLIMETT.SRC:75", 1.5, 3, lambda d,s: d+2, lambda d,s: 2*d+1, lambda d,s: 2*d+4,
  ["Slimette","Oozette","Blobette","Cemette"]),
 ("Lumpkin", "CLUMPKIN.SRC:79", 1.8, 7, lambda d,s: 5*d, lambda d,s: 4*d+3, lambda d,s: 6*d+5,
  ["Lumpkin","Goblin","Impkin","Divilkin"]),
 ("Tranch", "CTRANCH.SRC:192", 1.8, 10, lambda d,s: 4*d, lambda d,s: 7*d, lambda d,s: 5*d,
  ["Tranch","Blue Recluse","Blood Widow","Spider Queen"]),
 ("Bat", "CBAT.SRC:156", 1.8, 13, lambda d,s: 2*d+1, lambda d,s: d+4, lambda d,s: 2*d+6,
  ["Giant Bat","Cave Bat","Dungeon Bat","Vampire Bat"]),
 ("Grub Bug", "CGRUBBUG.SRC:76", 1.8, 2, lambda d,s: 2*d+1, lambda d,s: 2*d+3, lambda d,s: 2*d+1,
  ["Grub Bug","Puddle Bug","Crimson Bug","Dusk Bug"]),
 ("Grub Mum", "CGRUBMUM.SRC:171", 1.8, 12, lambda d,s: 7*d+3, lambda d,s: 5*d+3, lambda d,s: 3*d+2,
  ["Grub Mum","Puddle Mum","Crimson Mum","Dusk Mum"]),
 ("Gremf", "CGREMF.SRC:149", 1.8, 4, lambda d,s: 2*d+2, lambda d,s: 2*d+1, lambda d,s: 6*d+3,
  ["Gremlin","Gremf","Papa Gremf","Mini Divil"]),
 ("Snake", "CSNAKE.SRC:110", 1.8, 2, lambda d,s: 2*d+1, lambda d,s: 2*d+3, lambda d,s: 2*d+1,
  ["Emerald Snake","Dust Rattler","Twister","Spit Viper"]),
 ("Lurker", "CLURKER.SRC:166", 1.5, 10, lambda d,s: 3*d+5, lambda d,s: 3*d+3, lambda d,s: 1,
  ["Stone Lurker","Mr. Stalagums","Frostcicle","Iron Spike"]),
 ("Carrion", "CCARRION.SRC:314", 1.8, 10, lambda d,s: 12*d, lambda d,s: max(6*d+8, [0,20,0,0][s]),
  lambda d,s: [max(5*d+5,10), 5*d+5, max(5*d+5,15), 30][s],
  ["Eagle Eye","Carrion Mage","Feather Knight","Tengu"]),
 ("Wuff", "CWUFF.SRC:323", 1.7, 8, lambda d,s: 5*d+8, lambda d,s: 4*d+8, lambda d,s: 5*d+6,
  ["Wuff","Dire Wuff","Winter Wuff","Hot Dog"]),
 ("Lizzer", "CLIZZER.SRC:202", 1.5, 10, lambda d,s: 6*d+5, lambda d,s: 10*d+12,
  lambda d,s: 40 if s == 1 else 2*d+4, ["Lizzerman","Stalker","Naga","Dragonman"]),
 ("Roachie", "CROACHIE.SRC:188", 1.8, 15, lambda d,s: 5*d+3, lambda d,s: 4*d+4, lambda d,s: 6*d+4,
  ["Roachie","Slippergoo","Snatcher","Grippler"]),
 ("Wraithe", "CWRAITHE.SRC:139", 2.5, 5, lambda d,s: [1,5,20,40][s], lambda d,s: 2*d+3,
  lambda d,s: 2.2*d+7, ["Ghost","Haunt","Wraithe","Spork Wraithe"]),
 ("Zombi", "CZOMBI.SRC:339", 1.8, 10, lambda d,s: 14*d, lambda d,s: 5.5*d+12, lambda d,s: 6.5*d+2,
  ["Zombi","Ghoul","Mummy","Ex Pharoh"]),
 ("Porc", "CPORC.SRC:419", 1.8, 10, lambda d,s: 10*d, lambda d,s: 7*d+14, lambda d,s: 6*d+10,
  ["Porc","O'ink-Hai","Dark Warrior","Dark Champion"]),
 ("Eye Bat", "CEYEBAT.SRC:233", 1.8, 25, lambda d,s: 3*d+3, lambda d,s: d+4, lambda d,s: 2*d+6,
  ["Eye Bat","Petriff Eye","Sentinel","Magic Eye"]),
 ("Warlock", "CWARLOCK.SRC:147", 1.5, 10, lambda d,s: (int(6*d+5))*(4 if s == 3 else 1),
  lambda d,s: 3*d+8, lambda d,s: 2*d+4, ["Enchanter","Summoner","Warlock","Noggindorf"]),
 ("Skulton", "CSKULTON.SRC:161", 1.5, 10, lambda d,s: 11*d+10, lambda d,s: 14*d+6,
  lambda d,s: 20 if s >= 2 else 12*d+8, ["Skulton","Reaper","Bone Mage","Lich King"]),
 ("Medusa", "CMEDUSA.SRC:188", 1.8, 40, lambda d,s: 5*d, lambda d,s: max(4*d+3, [0,20,0,30][s]),
  lambda d,s: 6*d+5, ["Kidusa","Gorgon","Medusa","Jivedusa"]),
]

def rng(f, lo, hi, s):
    a, b = int(f(lo, s)), int(f(hi, s))
    return f"{a}" if a == b else f"{a}-{b}"

def main():
    print("| Monstre (fichier) | Sous-type | d | Vie | Force | Dex | Vitesse | Exp |")
    print("|---|---|---|---|---|---|---|---|")
    for name, src, mult, exp, hp, st, dx, names in M:
        for s in range(4):
            lo, hi = 1.0*mult**s, 1.2*mult**s
            e = lambda d: max(1, int(exp*d*math.sqrt(d)*0.5))
            v = lambda d: 1+0.02*int(dx(d, s))
            print(f"| {name} ({src}) | {s} {names[s]} | {lo:.2f}-{hi:.2f} | {rng(hp,lo,hi,s)} | "
                  f"{rng(st,lo,hi,s)} | {rng(dx,lo,hi,s)} | x{v(lo):.2f}-{v(hi):.2f} | {e(lo)}-{e(hi)} |")

if __name__ == "__main__":
    main()
