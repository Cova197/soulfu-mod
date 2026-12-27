# Compilateur des scripts (ssc) : pièges corrigés (27/12)

Demande de l'utilisateur le 27/12 : avancer sur le langage des scripts pendant qu'il n'a pas son PC.
`ssc` était un sous-module venu de `szymor/soulfu-script-compiler` (commit `7911a13`) : il est maintenant
**recopié dans le dépôt** (`ssc/`, à l'identique, puis corrigé), pour pouvoir le corriger ici.
`git submodule update --init sdp slc` suffit désormais (ssc n'est plus un sous-module).

## Les pièges, prouvés avec l'ancien ssc
Petits scripts d'essai dans `notes/tests/essais-ssc/`, vérifiés par `python3 notes/tests/essais-ssc.py`
(aussi lancé sur chaque pull request). Avec l'ancien ssc, les 5 vérifications échouent ; avec le nouveau,
les 5 passent.

| Piège | Ce que faisait l'ancien ssc | Maintenant |
|---|---|---|
| `return a+5` | renvoyait `a` : `return` ne prenait que le morceau suivant, et le `+5` était calculé puis jeté (code `80 41 e3 05 01`) | renvoie `a+5`, même code que `return (a+5)` |
| Variable nommée comme une constante (`int english`, `ENGLISH` étant dans `DEFINE.TXT`) | aucune erreur : la variable devenait la constante (`return english` renvoyait 0) | erreur claire : « Variable ENGLISH has the same name as a #define » |
| Ligne de plus de 64 morceaux | coupée sans le dire, puis erreur trompeuse « Wrong number of arguments (0 to -1) » | 128 morceaux permis ; au-delà, erreur « Line too long » |
| `Cos(x)` | « Unrecognized symbol COS » | écrit comme `Sin(90.0+x)` (le jeu n'a que Sin, en degrés), même code |

Une variable déclarée deux fois dans la même fonction (exemple : `PKEY.SRC`, argument `amount` redéclaré)
reste permise : c'est sans effet.

## Deux pièges cachés trouvés dans les scripts du jeu
La nouvelle erreur a trouvé deux variables locales qui portaient le nom d'une constante du même fichier.
Elles n'ont jamais été de vraies variables : le code utilisait déjà la variable de la fenêtre.
- `WSCREEN.SRC`, `Refresh()` : `testing` (= `self.stat00h`).
- `WTRACKER.SRC`, `DeleteInstrument()` : `num_instrument` (= `self.stat05w`).
Leur nom est retiré de la ligne `int ...` : le jeu fait exactement la même chose qu'avant.

## Vérifié
- `python3 notes/tests/comparer-ssc.py ANCIEN NOUVEAU` : les 258 scripts du jeu, compilés par l'ancien et
  le nouveau ssc, donnent **le même code** (0 fichier différent). Ce script ignore les octets qui changent
  à chaque passage du même compilateur (des adresses de la mémoire de ssc, que le jeu remplace au
  chargement : 14 % des octets). Il trouve bien la seule différence voulue sur l'essai `RETOUR`.
- `make` (Linux) reconstruit ssc puis tous les scripts dès qu'un fichier de `ssc/` change (`common.mk`).
- `verifier.py` OK ; `manettes.sh` à 1, 2 et 4 joueurs : jeu toujours en marche après 60 s.
- Pas vérifié : la construction Windows (`Makefile.mingw64` utilise le même `common.mk`), une partie
  entière. Les numéros de ligne des erreurs de ssc commencent à 0 (ligne 1 du fichier = « Line 0 »),
  comme avant : non changé.

## Reste
- `if` et `while` sans parenthèses ont sans doute le même défaut que `return` ; les scripts mettent
  toujours des parenthèses, donc rien n'a été changé.
- Après une erreur, ssc s'arrête au fichier fautif : les fichiers suivants ne sont pas compilés.
  `make` s'arrête alors avec « FATAL », donc `datafile.sdf` n'est jamais fait avec des scripts à moitié compilés.
