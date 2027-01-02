# Serveur dédié : étape A, le jeu tourne sans fenêtre

L'étape B (joueurs en ligne, mot de passe, mesures du réseau) est dans `jeu-en-ligne.md`.

Décision de l'utilisateur du 28/12 : jeu en ligne avec un serveur dédié en UDP, qui décide de tout
(monstres, dégâts, butin, portes) ; les joueurs envoient leurs touches et reçoivent le résultat.
Bibliothèque choisie : ENet (étape B). Plan complet : 5 étapes, A à E, une pull request chacune.

Cette étape A ne contient **pas encore de réseau** : elle fait tourner le jeu sans fenêtre, sans son,
sans manette et sans OpenGL, ce dont le serveur a besoin.

## Lancer le serveur

Linux : `make serveur`, puis :

    ./soulfu-serveur --salle 1 --duree 60

Windows : `soulfu-serveur.exe` (construit par GitHub à chaque pull request, téléchargeable sous le nom
« soulfu-serveur-windows » dans la vérification de la pull request), à mettre avec `SDL2.dll` et le
`datafile.sdf` de la même pull request. Dans une fenêtre de commande :

    soulfu-serveur.exe --salle 1 --duree 60

- `--salle n` : salle de la carte à charger (0 = la ville, 1 et suivantes = le donjon). La carte est
  tirée au hasard à chaque lancement, comme une nouvelle partie.
- `--duree s` : s'arrête seul au bout de s secondes. Sans cette option, Ctrl+C l'arrête.
- `--rapport s` : un rapport toutes les s secondes (10 par défaut).

Chaque rapport donne : pas de jeu par seconde (62,5 attendus), temps de calcul moyen et maximal d'un pas,
processeur utilisé, mémoire, salle, nombre de personnages dont monstres, combien ont bougé depuis le
rapport précédent, nombre de particules.

## Ce qui a été fait

- `source/serveur.c`, compilé seulement dans `soulfu-serveur` (option `-DSERVEUR`) : options de la ligne
  de commande, pilotes SDL « dummy » (aucun écran, aucune carte son), mesures, attente entre deux pas
  (`SDL_Delay`), et un OpenGL vide (54 fonctions qui ne font rien).
- `source/soulfu.c` : en serveur, la fenêtre de départ est `WSERVEUR` au lieu de `WSTART`, et le dessin
  du monde est sauté. Les pas du jeu sont les mêmes que dans le jeu normal.
- `source/display.c` : en serveur, une fenêtre cachée sans OpenGL.
- `source/runsrc.c` : `SystemGet(SYS_SERVEUR, 0, 0)` vaut vrai dans le serveur, `(…, 0, 1)` la salle
  demandée. N'existe que dans le serveur. Numéro 234, noté dans `datadir/DEFINE.TXT`.
- `datadir/WSERVEUR.SRC` : crée la carte (`MAPGEN.Setup()`), charge la salle, lance la partie et ouvre
  `WMESSAGE` (qui fait revenir les monstres dans les salles, comme une vraie partie).
- `Makefile` : `make serveur` ; `Makefile.mingw64` : `soulfu-serveur.exe`.

## Le jeu normal ne change pas

- Le code C du jeu normal, après le préprocesseur, est **identique octet par octet** à celui de
  `master` (vérifié avec et sans `-DDEVTOOL`) : tout ce qui est propre au serveur est entre
  `#ifdef SERVEUR`.
- Les 258 scripts du jeu donnent le même code qu'avant (`notes/tests/comparer-ssc.py`, qui accepte
  maintenant un 2e datadir) ; seul `WSERVEUR.RUN` s'ajoute, et le jeu normal ne l'ouvre jamais.
- `notes/tests/manettes.sh` à 1, 2 et 4 joueurs : le jeu tourne toujours après 60 s d'actions au hasard.

## Mesures (Linux, ce bac à sable, 28/12)

| Salle | Pas/s | Calcul par pas | Processeur | Mémoire | Personnages |
|---|---|---|---|---|---|
| 0 (ville) | 62,5 | 0,035 ms | 2,4 % | 103 Mo | 13, aucun monstre |
| 1 (donjon) | 62,5 | 0,085 ms | 3,4 % | 103 Mo | 46 dont 20 monstres, les 20 bougent |
| 3 | 62,5 | 0,098 ms | 3,0 % | 103 Mo | 8, 455 particules |

- 10 minutes dans la salle 1 : 62,5 pas/s tout du long, mémoire stable (103 588 Ko), pas le plus long
  4,6 ms (le pas dure 16 ms).
- La mémoire vient surtout des images et des modèles, décodés comme dans le jeu normal ; le serveur
  pourrait s'en passer plus tard.
- Sans joueur, les monstres n'ont personne à attaquer : les combats viennent à l'étape C.

- `soulfu-serveur.exe` lancé 20 s avec wine par GitHub, salle 1 : 62,5 pas/s, 0,03 ms par pas,
  2,2 % de processeur, 176 Mo de mémoire (sous wine), les 20 monstres bougent.

## Pas vérifié

- `soulfu-serveur.exe` sur un vrai Windows : aucun PC Windows ne l'a encore lancé.
- Plusieurs heures de suite, toutes les salles d'une carte, la mort et le retour d'une salle.
