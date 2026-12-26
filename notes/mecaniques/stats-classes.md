# Stats, niveaux, classes, mort, soins et vertus (étape 1d)

Relevé tiré du code, sans aucun changement du jeu. Chaque valeur cite son fichier et sa ligne,
au commit de `master` `b310614`. Rien n'a été vérifié en jeu : ce sont des lectures du code.
Une image de jeu = 1/62,5 s (16 ms). Les tableaux 2 et 3 se recalculent avec
`outils/calcul_classes.py`. Les buffs magiques (Hâte, Invisibilité, Chance...) sont dans `sorts.md`.

## 1. À quoi sert chaque stat

| Stat | Effets (source) |
|---|---|
| Vie | Points de vie maximum. Blessures : la vie perdue par blessure bloque autant de vie maximale jusqu'aux soins (`damage.c:208`). |
| Mana | Mana maximum (`sorts.md` 1.4). Pour une classe sans mana, le 1er point coûte 5 points de stats (10 pour le D'warfe), puis 1 (`WSTATUS.SRC:2649`, `CPLAYER.SRC:1070`). |
| Force | +1 dégât par tranche de 10 au corps à corps et à l'arc (`PATTACK.SRC:376`, `PARROW.SRC:51`) ; vitesse des flèches (`IBOW.SRC:87`) ; recul des critiques (`PATTACK.SRC:210`) ; hauteur du lancer d'un ami (mod, `grab.c`). Force demandée par les haches, marteaux, armures et boucliers. |
| Dextérité | Recharge des armes : −2 % par point jusqu'à 50, donc 0 à 50 (`STANDARD.SRC:1307`) ; critique, environ dex ÷ 4 %, 13 % au plus (`PATTACK.SRC:128`) ; précision de la visée des arcs, de la gonne et des sorts (`runsrc.c:739`) ; vitesse de marche ×(1 + 0,02 × dex), soit ×2 à 50 (`charact.c:2288`) ; animations plus rapides au-dessus de 19 (×1,25), 39 (×1,5), 60 (×2, seulement avec Hâte ou course) (`charact.c:1442`) ; double saut au-dessus de 29 (`IJUMP.SRC:48`). Dextérité demandée par les épées. |
| Intelligence | Puissance des sorts jusqu'à 51 (`PDELAY.SRC:28`) ; retour de mana (`MREGEN.SRC:16`) ; **expérience gagnée × (min(Int, 50) + 10) ÷ 25** (`experi.c:111`) ; nombre de compagnons, Int ÷ 10 (`GENERIC.SRC:97`). Intelligence demandée par les sorts, la gonne, la gronnade, le lance-flammes et les explosifs. |

Expérience selon l'Intelligence : × 0,4 à Int 0 ; × 0,6 à 5 ; × 1 à 15 ; × 1,6 à 30 ; × 2,4 à 50.

## 2. Les 8 classes au départ

Chaque stat part d'un dé de 0 à 4 (`CPLAYER.SRC:1015`), plus le bonus de la classe (`:1020` à `:1080`).
Plusieurs classes sans mana versent leur dé de mana dans une autre stat. Valeurs : minimum-maximum (moyenne).
Les variantes de départ du mod (`WSPAWN.SRC`, flèches à côté de l'aperçu) redistribuent les mêmes points.

| Classe | Vie | Mana | Force | Dex | Int | Total moyen |
|---|---|---|---|---|---|---|
| Soldat | 5-13 (9) | 0 | 10-14 (12) | 10-14 (12) | 5-9 (7) | 40 |
| Sorcier | 3-7 (5) | 7-11 (9) | 2-6 (4) | 3-7 (5) | 15-19 (17) | 40 |
| Guérisseuse | 8-16 (12) | 0 | 10-14 (12) | 6-10 (8) | 6-10 (8) | 40 |
| G'nome | 7-11 (9) | 0 | 3-11 (7) | 5-9 (7) | 15-19 (17) | 40 |
| Elfe | 2-10 (6) | 0 | 5-9 (7) | 15-19 (17) | 8-12 (10) | 40 |
| Mystique | 4-8 (6) | 1-5 (3) | 5-9 (7) | 10-14 (12) | 10-14 (12) | 40 |
| D'warfe | 10-18 (14) | 0 | 15-19 (17) | 5-9 (7) | 5-9 (7) | 45 |
| Hubbin | 5-9 (7) | 0 | 4-8 (6) | 15-19 (17) | 6-14 (10) | 40 |

### Ce que chaque classe a de propre

| Classe | Particularités (source) |
|---|---|
| Soldat | +1 compagnon possible (`GENERIC.SRC:99`). Casque, armure et jambières. |
| Sorcier | Retour de mana plus rapide : 1800 − 15 × Int (`MREGEN.SRC:16`). Ni casque ni jambières (`CPLAYER.SRC:1005`). |
| Guérisseuse | Baiser : perd 1 point de vie pour envoyer un cœur qui soigne un allié de 1 et débloque 1 blessure (`IKISS.SRC:13`, `PHEART.SRC:71`). Pas de casque. |
| G'nome | Bricoler : fabrique des munitions, Int 15 demandée (`ITINKER.SRC`). Pas de casque. |
| Elfe | Commence avec un arc magique (`CPLAYER.SRC:1130`). |
| Mystique | La prière repousse les morts-vivants à moins de 20 (`IPRAY.SRC:43` à `:57`). Pas de casque. |
| D'warfe | **Insensible au poison et à la pétrification** (`CPLAYER.SRC:1071`). 5 points de plus que les autres au départ. Petit (hauteur 4). |
| Hubbin | Voit les coffres, caisses et tonneaux piégés (`CCHEST.SRC:378`, `CBARREL.SRC:38`). Se cacher près d'un mur (`IHIDE.SRC`, invisible tant qu'il reste caché). Petit. |

Le bouton « ? » de l'écran de création relance l'apparence et la graine du hasard (`WSPAWN.SRC:735`
à `:741`), sans limite. Si les stats en dépendent (la graine est donnée au hasard avant la création,
`:477`), on peut relancer jusqu'aux meilleurs dés : à vérifier en jeu.

## 3. Niveaux

- Expérience pour passer au niveau suivant (`experi.c:33`), niveau maximum 10 :

| Niveau | 2 | 3 | 4 | 5 | 6 | 7 | 8 | 9 | 10 |
|---|---|---|---|---|---|---|---|---|---|
| Expérience totale | 100 | 250 | 700 | 1500 | 2500 | 4000 | 5700 | 7700 | 10000 |
| Badges de vertu demandés | 0 | 0 | 0 | 0 | 1 | 2 | 3 | 4 | 5 |

- Sans le nombre de badges, le héros ne gagne plus d'expérience (`experi.c:97`). Le niveau 10 demande
  donc les 5 badges.
- Chaque niveau donne **5 points de stats** à répartir, 2 en version « non payante » (`experi.c:129`).
  Une stat ne monte pas au-delà de 50 (20 en version non payante) (`WSTATUS.SRC:2632`).
  La version « payante » est celle où le joueur a tapé le serment de la fenêtre « Be Nice »
  (`WMONEY.SRC:153`), à garder intacte.
- Du niveau 1 au niveau 10 : 45 points au total, soit une stat de départ moyenne de 40 + 45 = 85.
- Badge de Diligence : expérience divisée par 2 (`experi.c:84`).

## 4. Mourir

`WSTATUS.SRC:1925` à `:1995`, `WFADER.SRC:94` à `:102`.

| Où et comment | Ce qui se passe |
|---|---|
| En ville | Retour sur place. Le héros perd **la moitié de ses niveaux**, et 5 points de stats par niveau perdu (d'abord les points pas encore dépensés, puis au hasard, pondéré par la taille des stats). L'expérience revient au début du niveau. **8 tirages au hasard dans le sac** détruisent les objets touchés (sauf lingots d'or et Coupe de Wunnup). L'équipement devenu trop exigeant retourne au sac. (`WSTATUS.SRC:150` à `:250`, `:1988`) |
| En donjon, avec une Coupe de Wunnup (et sans le badge de Courage) | Retour sur place, sans perte de niveau. Coûte la Coupe et 100 de Courage (`WSTATUS.SRC:1938`, `:1979`). |
| En donjon, sans Coupe | Le héros attend. Quand toute l'équipe est morte, écran noir puis retour à la dernière ville (`WFADER.SRC:102`), où s'applique la perte de la ligne « En ville ». |
| Salle d'entraînement (mod) | Retour au bout de 60 images, sans perte (`WSTATUS.SRC`, `TRAINING_RESPAWN_TIME`). |

**Rien de ce qui est perdu ne se récupère** : pas de tache de sang, pas d'objet à ramasser à l'endroit
de la mort. C'est le contraire de la règle « on peut le récupérer en revenant ».

## 5. Soins, blessures, poison et faim

| Source | Effet (source) |
|---|---|
| Potion de vie (20 or) | Moitié de la vie maximum, guérit le poison, **−20 Courage** ; refusée avec le badge de Courage (`IHEAL.SRC:20` à `:52`). |
| Super potion de vie (100 or) | Toute la vie, débloque 1 blessure, −20 Courage (`ISHEAL.SRC:25`). |
| Prière (« coup de pouce ») | Une fois : si la vie est à moitié ou moins, soin complet, blessures et poison effacés. Rechargée à chaque badge gagné (`IPRAY.SRC:64` à `:74`, `:104`). Chaque prière donne +1 Foi, +4 de plus si le héros a faim (`IPRAY.SRC:157`). |
| Nourriture | **Ne soigne pas les héros** : la viande, le poisson et le porc ne soignent que les compagnons morts-vivants (`IMEAT.SRC:27`, `IFISH.SRC:21`, `IPORC.SRC:28`). Repas : +24000 de faim (`IFOOD.SRC:12`), porc +24000, viande +18000, poisson +12000, biscuit +1500. Viande −10 de Foi, porc −25 (`IMEAT.SRC:19`, `IPORC.SRC:20`). Viande pourrie : poison 1800 (`IMEAT.SRC:31`). |
| Tripes | Soignent 10 et débloquent 5 blessures, seulement pour ceux qui mangent des tripes (montures, animaux) (`ITRIPE.SRC:12` à `:19`). |
| Blessures | Ne se débloquent qu'avec une super potion, la prière, un cœur de Guérisseuse ou la réapparition (`WSTATUS.SRC:1999`). |
| Poison | Héros : durée divisée par 2 (`STANDARD.SRC:1133`). 1 point de vie toutes les 256 images (4 s), sauf les 64 dernières (`charact.c:2631`). |
| Faim | 36000 au maximum, 1 par image (environ 10 min). À 0 : −1 vie **et +1 blessure**, puis de nouveau toutes les 3600 images (1 min) (`charact.c:2573` à `:2590`, `DEFINE.TXT:24`). Départ : 36000 moins 30 à 900 (`CPLAYER.SRC:1157`). |

## 6. Vertus et badges

Cinq vertus, de 0 à 100 (`experi.c:162`). À 100, prier près d'un autel de vertu donne le **badge**
(la vertu passe à 255, elle ne bouge plus) et recharge le coup de pouce de la prière (`IPRAY.SRC:100` à `:125`).

| Vertu | Monte avec | Baisse avec | Effet du badge |
|---|---|---|---|
| Compassion | Soigner un allié blessé : potion donnée +5, tripe +5, cœur +2 (`IHEAL.SRC:24`, `ITRIPE.SRC:17`, `PHEART.SRC:71`) | - | **Aucun compagnon possible** (`GENERIC.SRC:97`) |
| Diligence | Nouvelle salle +1 pour tous, coffre +2, caisse, tonneau, statue +1, Cartographie (`MAPGEN.SRC:52`, `CCHEST.SRC:179`) | Repasser par une salle déjà vue −1 (`MAPGEN.SRC:63`), porte (`CDOOR.SRC:68`) | **Expérience divisée par 2** (`experi.c:84`) |
| Honneur | Mettre à terre ou tuer un ennemi +1 (`STANDARD.SRC:1458`) | Frapper dans le dos −5, gros coup de dague −10 (`PATTACK.SRC:119`, `:122`), frapper un ennemi à terre −10 (`STANDARD.SRC:1395`) | **Ne peut plus frapper un ennemi à terre** (`PATTACK.SRC:35`) ; Projectile magique non plus à partir de 5 (`PMISSILE.SRC:95`) |
| Foi | Prier +1 (+4 affamé) (`IPRAY.SRC:157`) | Animer les morts −25, viande −10, porc −25 | **Plus d'Animer les morts** (`IANIMATE.SRC:21`) |
| Courage | Tuer un monstre, plus si la vie du héros est basse (`STANDARD.SRC:1362`) | Potion de vie −20, Coupe de Wunnup −100 | **Plus de potions de vie ni de Coupe** (`IHEAL.SRC:38`, `WSTATUS.SRC:1939`) |

Chaque badge est une contrainte, pas un bonus. Il en faut pourtant 1 à 5 pour monter du niveau 6 au niveau 10.

## 7. Ce qui est cassé, inutile, trop fort ou trop facile

Rien n'est corrigé ici. Chaque point est une lecture du code, à confirmer en jeu avant d'agir.

### 7.1 Cassé ou suspect
- **Autel de vertu** : la vérification du type d'autel est en commentaire (`IPRAY.SRC:102` à `:122`,
  `// && type==0`...). N'importe quel autel donne le premier badge dont la vertu est à 100.
- **Relance des stats sans limite** à la création (voir partie 2) : à vérifier en jeu.

### 7.2 Inutile
- **Nourriture** : elle ne soigne pas les héros, seulement les morts-vivants alliés. On ne mange que
  contre la faim.
- **Dextérité au-delà de 50** : recharge, critique et visée sont plafonnés à 50 ; seule la marche continue.

### 7.3 Trop fort
- **Intelligence et expérience** : un héros à Int 50 gagne 6 fois plus d'expérience qu'à Int 0
  (`experi.c:111`). Le Sorcier et le G'nome (Int 17 en moyenne) montent bien plus vite que le D'warfe
  (Int 7). On progresse par une stat, pas en apprenant les ennemis.
- **D'warfe** : 5 points de plus que les autres classes, et insensible au poison et à la pétrification.
- **Dextérité** : à 50, recharge 0, vitesse de marche ×2, critique au maximum et visée parfaite. Une seule
  stat règle presque tout le combat (voir `armes-armures.md` 8.4).

### 7.4 Trop dur ou injuste (contraire aux règles de difficulté)
- **Mort sans retour** : moitié des niveaux, 5 points de stats par niveau et jusqu'à 8 objets perdus, sans
  rien à récupérer. Pour un souls-like, c'est la partie à changer en premier : la règle demande qu'on puisse
  regagner ce qu'on a perdu en revenant.
- **Faim** : elle bloque aussi de la vie maximum à chaque point perdu.
- **Badges** qui retirent des moyens (potions, compagnons, expérience) mais sont obligatoires pour finir les
  niveaux : un joueur qui ne lit pas le code ne peut pas le prévoir.

### 7.5 Déjà « dur mais juste » (à garder)
- Les vertus récompensent une façon de jouer (soigner, explorer, se battre loyalement, prier, risquer sa vie).
- Le coup de pouce de la prière ressemble à une fiole de soin à une seule charge, rechargée par les badges.
- Les blessures, qui bloquent la vie maximum, rendent chaque coup reçu important.

## 8. Limites de ce relevé
- La table d'apparition des classes (classes à débloquer) n'est pas relevée.
- Les montures, la Coupe de Wunnup en détail et l'anneau (`IRING.SRC`) ne sont pas suivis jusqu'au bout.
- Rien n'a été essayé en jeu.
