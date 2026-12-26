# Diagnostic technique et fluidité (étape 2)

Mesures faites le 26/12 au commit de `master` `99a68b8`, dans le bac à sable : 4 processeurs,
**rendu OpenGL logiciel** (Mesa llvmpipe, pas de carte graphique). Sur une vraie carte graphique, le rendu
est bien plus rapide ; les chiffres du moteur (calcul du jeu), eux, restent proches.

## 1. Mesures

| Mesure | Valeur | Comment |
|---|---|---|
| Démarrage jusqu'au menu | 0,9 s (1,24 puis 0,90 et 0,90) | 3 lancements, jusqu'à la première ligne du pilote de test |
| Partie à 2 joueurs, écran scindé, 60 s d'actions au hasard | 4054 calculs du jeu, 6442 images dessinées (environ 99 images/s) | `manettes.sh` + `singe.py`, compilé avec `-pg` |
| Calcul du moteur par image dessinée | **0,5 ms** (3,2 s en tout) | `gprof`, fil principal, sans le pilote OpenGL |
| Mémoire au plus haut | 310 Mo, dont 5 Mo pour le jeu lui-même | `/proc/…/status` (VmHWM), `size` |
| Construction des données en parallèle (`make -j4`) | **2 échecs sur 3** avant, 0 sur 6 après | voir 3.1 |

Où part le calcul du moteur (gprof) : interpréteur de scripts 17,5 %, ombres des personnages 12,5 %,
dessin des salles 12 %, ombres des salles 10 %, préparation des modèles 6,5 %, os des modèles 5,6 %.

**Conclusion** : le code du jeu n'est pas ce qui freine. À 0,5 ms par image, il laisse plus de 15 ms
libres à 60 images/s. L'utilisateur confirme que le jeu tourne très bien sur son PC (RTX 3080). Les gains
de fluidité possibles sont pour des machines faibles (portable, carte graphique intégrée), pas pour la sienne.

## 2. Ce qu'il y a dans chaque partie

### 2.1 Langage de script et compilateur ssc
- 258 scripts `datadir/*.SRC`, compilés en `.RUN` par `ssc`, tous à chaque fois (2 s environ).
- `ssc` est un sous-module venu d'un autre dépôt (`szymor/soulfu-script-compiler`, `.gitmodules`) :
  le corriger demande de le copier dans ce dépôt ou d'en faire une copie (fork) sur ton compte.
- Pièges déjà rencontrés par les sessions précédentes (`CLAUDE.md`) : `return row+5` renvoie `row` ;
  une variable nommée comme une constante de `DEFINE.TXT` est remplacée sans message ; une ligne avec
  trop de parenthèses ne se compile pas ; pas de `cos()`.
- `ssc` écrit dans les `.RUN` quelques octets qui changent à chaque exécution (probablement des adresses
  mémoire, que le moteur remplace au chargement ; pas vérifié en détail). Résultat mesuré : deux constructions de suite donnent 232 fichiers `.RUN` différents sur 258,
  alors que rien n'a changé. Sans effet en jeu, mais on ne peut pas comparer deux constructions octet par octet.

### 2.2 Moteur C
- 52 500 lignes ; `soulfu.c` inclut tous les autres `.c` (un seul gros fichier compilé d'un coup).
- Compilé en `-O2` depuis le 25/12. Détecteurs d'erreurs mémoire (AddressSanitizer, UBSan) : aucune erreur
  en partie à 1, 2 et 4 joueurs (session du 25/12).
- Avertissements du compilateur (`-Wall -Wextra`) : 20 « peut-être pas initialisé », presque tous dans
  l'éditeur de modèles (outil de développement, pas le jeu), et 15 lectures de fichier dont le résultat
  n'est pas vérifié (un fichier abîmé serait lu sans le dire). Rien de prouvé dans le jeu.

### 2.3 SDL2
- SDL2, manettes par `SDL_GameController` (toutes marques), son par SDL. SDL3 existe ; passer à SDL3 ne
  changerait rien pour le joueur aujourd'hui.

### 2.4 OpenGL
- OpenGL 1 en « mode immédiat » : chaque triangle est envoyé un par un à la carte (`glBegin`/`glVertex`),
  aucun tampon de sommets (0 `glBindBuffer`), aucun shader. Ombres par volumes de pochoir, calculées sur le
  processeur (22 % du calcul du moteur, partie 1).
- Les cartes d'aujourd'hui acceptent encore ce mode. Un rendu moderne (tampons et shaders) servirait surtout
  aux machines faibles et à de nouveaux effets graphiques (lumière, brouillard, contours). C'est un gros chantier.

### 2.5 Construction et vérification
- `make -j` (construction en parallèle) échouait au hasard (partie 3.1).
- Aucune vérification automatique sur les pull requests : les PR 5 à 9 n'avaient aucun test lancé par
  GitHub. Seule la version Windows est fabriquée, après la fusion sur `master` (`nightly.yml`).

## 3. Améliorations, classées

| # | Amélioration | Gain | Risque | Effort | Décision |
|---|---|---|---|---|---|
| 1 | Construction en parallèle réparée | 2 échecs sur 3 → 0 sur 6 | Très faible | 1 ligne | **Fait** (3.1) |
| 2 | Vérification automatique de chaque pull request | 0 test → construction, `verifier.py` et 30 s de jeu sur chaque PR | Très faible (ne touche pas au jeu) | 1 fichier | **Fait** (3.2) |
| 3 | Corriger les pièges du langage de script (ssc) | Moins de bugs cachés dans les scripts des étapes 3 et suivantes | Moyen : tous les scripts recompilés, à comparer avant/après | Moyen | **À te demander** (ssc vient d'un autre dépôt) |
| 4 | Rendu OpenGL moderne | Machines faibles, nouveaux effets graphiques ; rien de visible sur ton PC | Élevé | Gros chantier | **À te demander** |
| 5 | Ombres calculées plus vite | 22 % du calcul du moteur, soit environ 0,1 ms par image | Moyen | Moyen | Plus tard, seulement si une machine faible rame |
| 6 | Vérifier les lectures de fichier | Message clair si `datafile.sdf` est abîmé | Faible | Petit | Plus tard |
| 7 | Découper le moteur en fichiers séparés | Aucun pour le joueur | Élevé | Gros chantier | Déconseillé |
| 8 | Passer à SDL3 | Aucun pour le joueur aujourd'hui | Élevé | Gros chantier | Déconseillé |

### 3.1 Construction en parallèle (fait)
- Cause : `common.mk` disait « chaque `.RUN` dépend de tous les `.SRC` » avec une règle ordinaire. Avec
  `make -j`, `make` lançait donc `ssc` une fois par fichier, en même temps, et les copies écrivaient les
  mêmes fichiers.
- Correction : `&:` (cible groupée, GNU make 4.3) dit qu'un seul passage de `ssc` fait tous les `.RUN`.
- Mesure : `rm datadir/*.RUN ; make -j4 data`, 3 fois avant (sortie 0, puis 2 avec 25 erreurs, puis 2 avec
  334 erreurs), 6 fois après (sortie 0 à chaque fois, 2,2 s). Sans `-j` : rien ne change (2,0 à 2,2 s).
- Les constructions officielles (`packaging/*.sh`) n'utilisent pas `-j` : les versions publiées n'ont
  jamais été touchées.

### 3.2 Vérification de chaque pull request (fait)
- `.github/workflows/verification.yml` : à chaque pull request, GitHub construit le jeu et les données en
  parallèle (ce qui vérifie aussi 3.1), lance `notes/tests/verifier.py`, puis lance le jeu 30 s sur un écran
  virtuel et échoue s'il s'arrête de lui-même.
- Vérifié ici avec les mêmes commandes : construction `make -j4` réussie, `verifier.py` OK, jeu toujours
  lancé après 30 s. Le fichier lui-même ne tournera sur GitHub qu'à l'ouverture de la pull request.
- Il ne remplace pas `manettes.sh` (1, 2 et 4 manettes), qui reste à lancer avant chaque envoi.
