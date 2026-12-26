# Boss à apprendre : le dragon (étape 3, idée 8)

Choisie par l'utilisateur le 26/12. Le dragon est le boss de 5 salles (`UPPERBS0`, `UPPERBS1`, `LOWERBS0`,
`MINESBS0`, `BOSS000`) et un seul script le fait vivre : `datadir/CDRAGON.SRC`. Seul un dragon de l'équipe
des monstres change ; un dragon monté, un dragon allié, le dragonnet (`CWHELP.SRC`), la chauve-souris et
l'Eye Bat (qui utilisent aussi `AISwoopAndRise`) gardent leur comportement.

## Avant
- Le dragon tourne autour de la cible et plonge au hasard (20 % à chaque décision, `AISwoopAndRise`),
  en suivant la cible pendant la plongée.
- **Il blesse au simple contact dès qu'il vole vite**, même sans plonger : 7 × vitesse + force ÷ 16 + 1,
  imparable, et le coup met à terre.
- Aucun signal avant la plongée. Seul le souffle se voit venir (charge visible).

## Après
1. **Annonce** (0,8 s ; 0,64 s en 2e phase) : le dragon s'arrête, se tourne vers la cible, monte un peu,
   pousse un cri et un grand « ! » apparaît au-dessus de lui.
2. **Plongée** (0,72 s) vers l'endroit où était la cible **à la fin de l'annonce** : un pas de côté au moment où
   il plonge l'évite ; bouger pendant l'annonce ne sert à rien (il vise là où l'on est à la fin).
3. **Temps mort** (1,44 s ; 0,96 s en 2e phase) : il reste au sol, sur place, sans attaquer : c'est le
   moment de le frapper. Puis il remonte.
4. Le contact ne blesse plus que pendant la plongée.
5. **2e phase** à la moitié de sa vie, annoncée une fois (cri plus grave, « ! », arrêt d'une seconde) : annonce
   et temps mort plus courts, plongées plus fréquentes (35 % au lieu de 20 %).
- Dégâts d'un coup, vie, défenses, souffle : **inchangés**.
- Réglages en tête de `CDRAGON.SRC` (`DIVE_*`). Le 2e phase est retenue dans `aimode` (jamais utilisé par un
  dragon monstre ailleurs : seulement pour les alliés qui suivent un chef).

## Chiffres avant/après
Mesurés avec `notes/tests/test-dragon.py` (dragon rouge apparu en ville à 12 du héros, héros gardé en vie,
60 s de jeu par essai, une ou deux parties par cas : le hasard du dragon fait varier les chiffres).

| Cas | Coups reçus en 60 s | Annonces | Remarque |
|---|---|---|---|
| Avant, héros immobile | 14 (7 au simple contact, 7 en plongée) | 0 | 7 de dégâts par coup en moyenne |
| Après, héros immobile | 8 puis 3 | 12 puis 9 | presque tous en plongée annoncée |
| Après, pas de côté 10 images après la fin de l'annonce | 1 puis 2 (3 sur 24 plongées, 12 %) | 13 puis 11 | le bon moment |
| Après, pas de côté pendant l'annonce (trop tôt) | 10 puis 5 (15 sur 22 plongées, 68 %) | 13 puis 9 | le dragon vise la nouvelle place |
| Après, 2e phase, héros immobile | 9 | 19 | phase annoncée une fois au début |

Ce que ça veut dire : avant, rester sur place ou bouger revenait au même (contact sans prévenir). Après, chaque
coup du dragon est annoncé, et celui qui apprend le bon moment évite presque toutes les plongées.

## Vérifié / pas vérifié
- Vérifié dans le bac à sable : le « ! » se voit bien au-dessus du dragon (capture), la plongée descend sur le
  héros, le temps mort au niveau du sol, la 2e phase annoncée une seule fois. `verifier.py` OK ; `manettes.sh`
  à 1, 2 et 4 joueurs : jeu toujours en marche après 60 s.
- **Pas vérifié** : les vraies salles de boss, les 4 autres couleurs, un vrai coup d'épée pendant le temps mort,
  un combat à plusieurs joueurs contre le dragon, monter un dragon. À tester par l'utilisateur
  (salle d'entraînement, menu F1, page des ennemis, « Dragon »).
