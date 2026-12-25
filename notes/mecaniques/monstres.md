# Étape 1a : les monstres de SoulFu, tirés du code

Ce document décrit les monstres tels que le code les fabrique. Il ne change rien au jeu.
Chaque valeur renvoie au fichier qui la contient (`FICHIER.SRC:ligne`, dans `datadir/`,
ou `source/fichier.c:ligne` pour le moteur). Lignes relevées sur `master` au commit `c658f42`.

Le tableau des stats (partie 2) est recalculé par `notes/mecaniques/outils/calcul_monstres.py`
à partir des formules recopiées des scripts. Ce sont des plages calculées, pas des mesures en jeu.

Lexique : une « image » = un pas de calcul du jeu (62,5 par seconde, donc 60 images ≈ 1 s).
« d » = la difficulté d'un monstre (voir 1.1). « Sous-type » = la variante d'un même monstre (0 à 3).

## 1. Règles communes à tous les monstres

### 1.1 La force d'un monstre : la difficulté d
- `STANDARD.SRC:956` (`SubtypeDifficulty`) : d = (1,00 à 1,20 tiré au hasard) × multiplicateur^sous-type.
  Le multiplicateur dépend du monstre (1,5 à 2,5, voir le tableau). Un sous-type 3 avec un
  multiplicateur de 1,8 a donc d ≈ 5,8 à 7, soit 6 fois la force du sous-type 0.
- Vie, force et dextérité sont des formules en d (partie 2). Ce sont des octets : 0 à 255,
  et une vie maximale de 255 cache le chiffre des dégâts et l'effet de coup (`source/damage.c:220` et `:228`), c'est le cas de l'arbre.
- Le sous-type vient de l'octet `eqcol01` : sous-type = `eqcol01 >> 6`.

### 1.2 Où les monstres apparaissent et comment le sous-type est choisi
- **Monstres posés dans les salles** (`source/room.c:1971`) : chaque salle (`.SRF`) donne le
  script et un code de sous-type : 0 = sous-type 0, 1 = « capitaine » (1), 2 = « super capitaine » (2),
  3 = au hasard (0 à 3), 4 à 7 = sous-type 0 à 3 exact. Le nombre de joueurs ne change rien ici.
- **Monstres au hasard** (`CRANDOM.SRC`) : une case `CRANDOM` dans une salle tire un monstre dans
  la table de la zone (`RANDMON.DAT`, 16 cases par zone, de la plus facile à la plus dure).
  - Difficulté de la salle (`MAPGEN.SRC:282`) = (joueurs − 1) × 42 + 1d50. Cave (`MAPGEN.SRC:372`) = (joueurs − 1) × 64.
    **Elle ne dépend pas de la profondeur** : seule la zone (cave, égouts, grottes…) change la table.
  - Case tirée (`CRANDOM.SRC:10`) = (difficulté + 1d80) ÷ 16, au plus 15.
  - Le sous-type est tiré parmi ceux que la case autorise (`CRANDOM.SRC:43`).
- **Portes qui crachent des monstres** (`PSPAWNER.SRC`, dans les 13 salles de l'Abysse) : toutes les
  20 images, si la salle compte moins de 5 monstres, un nouveau monstre au hasard entre par une porte.
- **Vagues de l'arène** (`PSPAWN.SRC`, salle `ARENA000`) : vagues fixes, coupées en salle d'entraînement.
- Les fonctions `RANDOM.MonsterScript` et `RANDOM.BossMonsterScript` (`RANDOM.SRC:8` et `:56`)
  ne sont appelées par aucun script.

### 1.3 Ce que coûte un coup reçu par un monstre (défense)
`source/damage.c:123` :
- Défense positive dans le type de dégât (tranchant, contondant, acide, feu, glace, foudre) :
  on retire ce nombre aux dégâts (jamais en dessous de 0).
- Défense négative (faiblesse) : +|défense| aux dégâts, ou dégâts × 2 si le coup est plus petit.
- La « blessure » (wound) suit la même règle avec la défense `defwoun`. Elle retire des points de vie
  ET bloque autant de vie maximale (champ `hitstap`, `damage.c:208`).
- Monstre pétrifié : dégâts ÷ 2 (`damage.c:158`).
- Une défense de 50 rend insensible à ce type (fantômes, momies, squelettes à l'acide).

### 1.4 Les dégâts que fait un monstre
Trois façons, selon le monstre :
1. **Au contact** (`STANDARD.SRC:1167`, `BumpDamageEvent`) : le monstre blesse en touchant.
   Après un coup, il attend 60 images (1 s) avant de pouvoir retoucher, un joueur 30 (`:1251`, `:1256`).
   Un bouclier levé face au monstre bloque le coup, sauf pour les attaques marquées « imparables ».
   Un monstre étourdi ou à terre ne blesse pas au contact.
2. **Avec une arme** (`PATTACK.SRC:349`) : dégâts de l'arme (tirés entre un minimum et un maximum)
   + force ÷ 10, + bonus de variante (feu, glace, foudre +2, magique +1, impie +3 et vol de vie).
   Temps entre deux coups (`STANDARD.SRC:1311`) = temps de l'arme × (1 − min(dextérité, 50) ÷ 50) :
   **à 50 de dextérité, ce temps tombe à 0** (seule l'animation limite alors la cadence).
   Armes vues sur les monstres (dégâts, blessure, temps) :
   dague 0-2 (1, 50) ; pioche 1 (1-3, 50) ; épée courte 1-3 (1, 50) ; hachette 2 (1-3, 65) ;
   épée 1-4 (1, 65) ; lame d'obsidienne 1-6 (1, 65) ; masse 3-6 contondant (1, 65) ;
   hache large 4-5 (1-3, 80) ; marteau de guerre 5-8 contondant (1, 80) ; grande épée 1-5 (1, 80) ;
   épée du dragon 1-7 (1, 80). Fichiers `IDAGGER`, `IPICK`, `ISSWORD`, `IHATCHET`, `ISWORD`,
   `IOBLADE`, `IMACE`, `IBAXE`, `IWARHAM`, `IGSWORD`, `IDSWORD.SRC` (lignes 1 à 5). Détail en étape 1b.
   `STANDARD.FixStats` (`STANDARD.SRC:334`) relève la force et la dextérité du monstre au minimum
   demandé par son arme.
3. **Projectiles** : boule de feu et boule de glace font (charge ÷ 32) dégâts + 1 blessure en explosant
   (`PFIRBALL.SRC:130`, `PICEBALL.SRC:130`). Charges utilisées : 40 (poison), 80 (glace), 120 et 160 (feu).

### 1.5 Ce que fait un monstre quand on le frappe
`STANDARD.SRC:1373` (`DamageAction`) :
- **Chaque coup** l'étourdit 20 images × 3 = **60 images (1 s)** et le repousse (`:1449`).
  Un joueur n'est étourdi que 20 images.
- **3 coups en moins de 2 s environ** (le compteur `combo` baisse 120 images après le dernier coup,
  `source/charact.c:2679`) le mettent **à terre 240 à 360 images (4 à 6 s)** (`:1466`).
  Un coup en l'air met à terre tout de suite.
- Frapper un monstre déjà à terre retire 10 points d'Honneur (`:1395`).
- Les monstres marqués « pas de mise à terre » (`SCRIPT_NO_KNOCK_OUT`) sont quand même étourdis
  à chaque coup. Quelques-uns changent cette règle (chauves-souris, Lurker, Skulton : voir partie 3).

### 1.6 L'intelligence de base (IA standard)
`STANDARD.SRC:1827` (`AIScript`), relancée toutes les 10 à 20 images :
- Repère un ennemi à 25 de distance en se promenant, puis le poursuit jusqu'à 500 (toute la salle).
- Frappe quand la cible est devant lui et à portée ; lève son bouclier s'il en a un et attend sa recharge.
- 20 % de chance d'abandonner la poursuite à chaque décision quand la cible est loin.
- Saute s'il se croit bloqué. Évite les trous (`AIPitAvoidance`) ; l'évitement de la lave est désactivé (`:2113`).
- Ne lance un sort ou une attaque spéciale (bouton spécial 2) **que s'il est monté sur une bête** (`:1896`).
  Les lanceurs de sorts (Carrion, Warlock, Medusa) ont leur propre IA (`CCARRION.SRC:179`).
- Les monstres boivent leurs potions sous la moitié de leur vie (`:1617`).

### 1.7 Poison et pétrification
- Poison (`STANDARD.SRC:1126`) : durée en images, **divisée par 2 sur un joueur** (`:1134`).
  Le moteur retire 1 point de vie chaque fois que le compteur passe un multiple de 256, tant qu'il
  reste plus de 64 (`source/charact.c:2631`). Un poison de moins de 320 images sur le joueur ne fait
  donc **aucun dégât**, de 320 à 575 il fait 1 point, etc.
- Pétrification (`STANDARD.SRC:1143`) : le personnage est figé ; les dégâts reçus sont divisés par 2.

### 1.8 Expérience, or et butin
`STANDARD.SRC:989` (`TreasureSetup`), au moment où le monstre apparaît :
- **Expérience donnée** = exp de base × d × √d × 0,5 (au moins 1). Le tueur en reçoit la moitié,
  l'autre moitié va à l'équipe adverse (`STANDARD.SRC:1339`). Le joueur la multiplie ensuite par
  (min(intelligence, 50) + 10) ÷ 25 (`source/experi.c:111`). Niveaux : 100, 250, 700, 1500, 2500,
  4000, 5700, 7700, 10000 points (`source/experi.c:33`).
- **Or** = d × (31 à 130) × exp de base × multiplicateur d'or × 0,03 × **nombre de joueurs**, 1000 au plus.
- **Clé** : 1 chance sur 8 (l'or est alors retiré).
- **Objet rare** : 10 % ; **objet courant** : 30 % (il remplace le rare). Un objet retire l'or et la clé.
  Une potion de soin devient soin ou mana à 50/50, et sa version « super » avec une chance de d × 5 %
  (`STANDARD.SRC:980`).
- Puis 50 % de chance de retirer l'or et la clé (l'objet reste).
- À la mort (`STANDARD.SRC:716`) : s'il a de l'or ou une clé, il ne lâche que ça. Sinon il lâche ses
  objets (seulement viande, porc, poisson, biscuit, potions, carquois, `:651`), sinon un cœur à 40 %.
  **Les armes et armures des monstres ne tombent jamais.**


## 2. Stats calculées (vie, force, dextérité, vitesse, expérience)

Plages minimum–maximum pour chaque sous-type, avant `FixStats` (qui relève force et dextérité au
minimum de l'arme). « Vitesse » = multiplicateur de la vitesse de marche de l'animation
(1 + 0,02 × dextérité, `source/charact.c:2288`) ; la vitesse de base dépend du modèle 3D.
L'animation joue aussi plus vite au-dessus de 19, 39 et 60 de dextérité (`source/charact.c:1442`).
Pour comparer : un héros commence avec environ 5 à 14 de vie (`CPLAYER.SRC:1015`).

| Monstre (fichier) | Sous-type | d | Vie | Force | Dex | Vitesse | Exp |
|---|---|---|---|---|---|---|---|
| Rat (CRAT.SRC:88) | 0 Great Rat | 1.00-1.20 | 4 | 3 | 7-8 | x1.14-1.16 | 2-3 |
| Rat (CRAT.SRC:88) | 1 Lab Rat | 1.80-2.16 | 6-7 | 5-6 | 12-15 | x1.24-1.30 | 6-7 |
| Rat (CRAT.SRC:88) | 2 Plague Rat | 3.24-3.89 | 10-12 | 9-11 | 22-27 | x1.44-1.54 | 14-19 |
| Rat (CRAT.SRC:88) | 3 Snow King Rat | 5.83-7.00 | 18-21 | 17-20 | 40-48 | x1.80-1.96 | 35-46 |
| Slime (CSLIME.SRC:93) | 0 Slime | 1.00-1.20 | 8 | 6 | 6 | x1.12-1.12 | 3-4 |
| Slime (CSLIME.SRC:93) | 1 Ooze | 1.50-1.80 | 9-10 | 7-8 | 7 | x1.14-1.14 | 6-8 |
| Slime (CSLIME.SRC:93) | 2 Blob | 2.25-2.70 | 11-13 | 9-11 | 8-9 | x1.16-1.18 | 11-15 |
| Slime (CSLIME.SRC:93) | 3 Cement | 3.38-4.05 | 15-17 | 13-15 | 10-12 | x1.20-1.24 | 21-28 |
| Slimette (CSLIMETT.SRC:75) | 0 Slimette | 1.00-1.20 | 3 | 3 | 6 | x1.12-1.12 | 1-1 |
| Slimette (CSLIMETT.SRC:75) | 1 Oozette | 1.50-1.80 | 3 | 4 | 7 | x1.14-1.14 | 2-3 |
| Slimette (CSLIMETT.SRC:75) | 2 Blobette | 2.25-2.70 | 4 | 5-6 | 8-9 | x1.16-1.18 | 5-6 |
| Slimette (CSLIMETT.SRC:75) | 3 Cemette | 3.38-4.05 | 5-6 | 7-9 | 10-12 | x1.20-1.24 | 9-12 |
| Lumpkin (CLUMPKIN.SRC:79) | 0 Lumpkin | 1.00-1.20 | 5-6 | 7 | 11-12 | x1.22-1.24 | 3-4 |
| Lumpkin (CLUMPKIN.SRC:79) | 1 Goblin | 1.80-2.16 | 9-10 | 10-11 | 15-17 | x1.30-1.34 | 8-11 |
| Lumpkin (CLUMPKIN.SRC:79) | 2 Impkin | 3.24-3.89 | 16-19 | 15-18 | 24-28 | x1.48-1.56 | 20-26 |
| Lumpkin (CLUMPKIN.SRC:79) | 3 Divilkin | 5.83-7.00 | 29-34 | 26-30 | 39-46 | x1.78-1.92 | 49-64 |
| Tranch (CTRANCH.SRC:192) | 0 Tranch | 1.00-1.20 | 4 | 7-8 | 5-6 | x1.10-1.12 | 5-6 |
| Tranch (CTRANCH.SRC:192) | 1 Blue Recluse | 1.80-2.16 | 7-8 | 12-15 | 9-10 | x1.18-1.20 | 12-15 |
| Tranch (CTRANCH.SRC:192) | 2 Blood Widow | 3.24-3.89 | 12-15 | 22-27 | 16-19 | x1.32-1.38 | 29-38 |
| Tranch (CTRANCH.SRC:192) | 3 Spider Queen | 5.83-7.00 | 23-27 | 40-48 | 29-34 | x1.58-1.68 | 70-92 |
| Bat (CBAT.SRC:156) | 0 Giant Bat | 1.00-1.20 | 3 | 5 | 8 | x1.16-1.16 | 6-8 |
| Bat (CBAT.SRC:156) | 1 Cave Bat | 1.80-2.16 | 4-5 | 5-6 | 9-10 | x1.18-1.20 | 15-20 |
| Bat (CBAT.SRC:156) | 2 Dungeon Bat | 3.24-3.89 | 7-8 | 7 | 12-13 | x1.24-1.26 | 37-49 |
| Bat (CBAT.SRC:156) | 3 Vampire Bat | 5.83-7.00 | 12-14 | 9-10 | 17-19 | x1.34-1.38 | 91-120 |
| Grub Bug (CGRUBBUG.SRC:76) | 0 Grub Bug | 1.00-1.20 | 3 | 5 | 3 | x1.06-1.06 | 1-1 |
| Grub Bug (CGRUBBUG.SRC:76) | 1 Puddle Bug | 1.80-2.16 | 4-5 | 6-7 | 4-5 | x1.08-1.10 | 2-3 |
| Grub Bug (CGRUBBUG.SRC:76) | 2 Crimson Bug | 3.24-3.89 | 7-8 | 9-10 | 7-8 | x1.14-1.16 | 5-7 |
| Grub Bug (CGRUBBUG.SRC:76) | 3 Dusk Bug | 5.83-7.00 | 12-14 | 14-16 | 12-14 | x1.24-1.28 | 14-18 |
| Grub Mum (CGRUBMUM.SRC:171) | 0 Grub Mum | 1.00-1.20 | 10-11 | 8-9 | 5 | x1.10-1.10 | 6-7 |
| Grub Mum (CGRUBMUM.SRC:171) | 1 Puddle Mum | 1.80-2.16 | 15-18 | 12-13 | 7-8 | x1.14-1.16 | 14-19 |
| Grub Mum (CGRUBMUM.SRC:171) | 2 Crimson Mum | 3.24-3.89 | 25-30 | 19-22 | 11-13 | x1.22-1.26 | 34-45 |
| Grub Mum (CGRUBMUM.SRC:171) | 3 Dusk Mum | 5.83-7.00 | 43-51 | 32-37 | 19-22 | x1.38-1.44 | 84-111 |
| Gremf (CGREMF.SRC:149) | 0 Gremlin | 1.00-1.20 | 4 | 3 | 9-10 | x1.18-1.20 | 2-2 |
| Gremf (CGREMF.SRC:149) | 1 Gremf | 1.80-2.16 | 5-6 | 4-5 | 13-15 | x1.26-1.30 | 4-6 |
| Gremf (CGREMF.SRC:149) | 2 Papa Gremf | 3.24-3.89 | 8-9 | 7-8 | 22-26 | x1.44-1.52 | 11-15 |
| Gremf (CGREMF.SRC:149) | 3 Mini Divil | 5.83-7.00 | 13-15 | 12-14 | 37-44 | x1.74-1.88 | 28-37 |
| Snake (CSNAKE.SRC:110) | 0 Emerald Snake | 1.00-1.20 | 3 | 5 | 3 | x1.06-1.06 | 1-1 |
| Snake (CSNAKE.SRC:110) | 1 Dust Rattler | 1.80-2.16 | 4-5 | 6-7 | 4-5 | x1.08-1.10 | 2-3 |
| Snake (CSNAKE.SRC:110) | 2 Twister | 3.24-3.89 | 7-8 | 9-10 | 7-8 | x1.14-1.16 | 5-7 |
| Snake (CSNAKE.SRC:110) | 3 Spit Viper | 5.83-7.00 | 12-14 | 14-16 | 12-14 | x1.24-1.28 | 14-18 |
| Lurker (CLURKER.SRC:166) | 0 Stone Lurker | 1.00-1.20 | 8 | 6 | 1 | x1.02-1.02 | 5-6 |
| Lurker (CLURKER.SRC:166) | 1 Mr. Stalagums | 1.50-1.80 | 9-10 | 7-8 | 1 | x1.02-1.02 | 9-12 |
| Lurker (CLURKER.SRC:166) | 2 Frostcicle | 2.25-2.70 | 11-13 | 9-11 | 1 | x1.02-1.02 | 16-22 |
| Lurker (CLURKER.SRC:166) | 3 Iron Spike | 3.38-4.05 | 15-17 | 13-15 | 1 | x1.02-1.02 | 31-40 |
| Carrion (CCARRION.SRC:314) | 0 Eagle Eye | 1.00-1.20 | 12-14 | 14-15 | 10-11 | x1.20-1.22 | 5-6 |
| Carrion (CCARRION.SRC:314) | 1 Carrion Mage | 1.80-2.16 | 21-25 | 20 | 14-15 | x1.28-1.30 | 12-15 |
| Carrion (CCARRION.SRC:314) | 2 Feather Knight | 3.24-3.89 | 38-46 | 27-31 | 21-24 | x1.42-1.48 | 29-38 |
| Carrion (CCARRION.SRC:314) | 3 Tengu | 5.83-7.00 | 69-83 | 42-49 | 30 | x1.60-1.60 | 70-92 |
| Wuff (CWUFF.SRC:323) | 0 Wuff | 1.00-1.20 | 13-14 | 12 | 11-12 | x1.22-1.24 | 4-5 |
| Wuff (CWUFF.SRC:323) | 1 Dire Wuff | 1.70-2.04 | 16-18 | 14-16 | 14-16 | x1.28-1.32 | 8-11 |
| Wuff (CWUFF.SRC:323) | 2 Winter Wuff | 2.89-3.47 | 22-25 | 19-21 | 20-23 | x1.40-1.46 | 19-25 |
| Wuff (CWUFF.SRC:323) | 3 Hot Dog | 4.91-5.90 | 32-37 | 27-31 | 30-35 | x1.60-1.70 | 43-57 |
| Lizzer (CLIZZER.SRC:202) | 0 Lizzerman | 1.00-1.20 | 11-12 | 22-24 | 6 | x1.12-1.12 | 5-6 |
| Lizzer (CLIZZER.SRC:202) | 1 Stalker | 1.50-1.80 | 14-15 | 27-30 | 40 | x1.80-1.80 | 9-12 |
| Lizzer (CLIZZER.SRC:202) | 2 Naga | 2.25-2.70 | 18-21 | 34-39 | 8-9 | x1.16-1.18 | 16-22 |
| Lizzer (CLIZZER.SRC:202) | 3 Dragonman | 3.38-4.05 | 25-29 | 45-52 | 10-12 | x1.20-1.24 | 31-40 |
| Roachie (CROACHIE.SRC:188) | 0 Roachie | 1.00-1.20 | 8-9 | 8 | 10-11 | x1.20-1.22 | 7-9 |
| Roachie (CROACHIE.SRC:188) | 1 Slippergoo | 1.80-2.16 | 12-13 | 11-12 | 14-16 | x1.28-1.32 | 18-23 |
| Roachie (CROACHIE.SRC:188) | 2 Snatcher | 3.24-3.89 | 19-22 | 16-19 | 23-27 | x1.46-1.54 | 43-57 |
| Roachie (CROACHIE.SRC:188) | 3 Grippler | 5.83-7.00 | 32-37 | 27-31 | 38-45 | x1.76-1.90 | 105-138 |
| Wraithe (CWRAITHE.SRC:139) | 0 Ghost | 1.00-1.20 | 1 | 5 | 9 | x1.18-1.18 | 2-3 |
| Wraithe (CWRAITHE.SRC:139) | 1 Haunt | 2.50-3.00 | 5 | 8-9 | 12-13 | x1.24-1.26 | 9-12 |
| Wraithe (CWRAITHE.SRC:139) | 2 Wraithe | 6.25-7.50 | 20 | 15-18 | 20-23 | x1.40-1.46 | 39-51 |
| Wraithe (CWRAITHE.SRC:139) | 3 Spork Wraithe | 15.62-18.75 | 40 | 34-40 | 41-48 | x1.82-1.96 | 154-202 |
| Zombi (CZOMBI.SRC:339) | 0 Zombi | 1.00-1.20 | 14-16 | 17-18 | 8-9 | x1.16-1.18 | 5-6 |
| Zombi (CZOMBI.SRC:339) | 1 Ghoul | 1.80-2.16 | 25-30 | 21-23 | 13-16 | x1.26-1.32 | 12-15 |
| Zombi (CZOMBI.SRC:339) | 2 Mummy | 3.24-3.89 | 45-54 | 29-33 | 23-27 | x1.46-1.54 | 29-38 |
| Zombi (CZOMBI.SRC:339) | 3 Ex Pharoh | 5.83-7.00 | 81-97 | 44-50 | 39-47 | x1.78-1.94 | 70-92 |
| Porc (CPORC.SRC:419) | 0 Porc | 1.00-1.20 | 10-12 | 21-22 | 16-17 | x1.32-1.34 | 5-6 |
| Porc (CPORC.SRC:419) | 1 O'ink-Hai | 1.80-2.16 | 18-21 | 26-29 | 20-22 | x1.40-1.44 | 12-15 |
| Porc (CPORC.SRC:419) | 2 Dark Warrior | 3.24-3.89 | 32-38 | 36-41 | 29-33 | x1.58-1.66 | 29-38 |
| Porc (CPORC.SRC:419) | 3 Dark Champion | 5.83-7.00 | 58-69 | 54-62 | 44-51 | x1.88-2.02 | 70-92 |
| Eye Bat (CEYEBAT.SRC:233) | 0 Eye Bat | 1.00-1.20 | 6 | 5 | 8 | x1.16-1.16 | 12-16 |
| Eye Bat (CEYEBAT.SRC:233) | 1 Petriff Eye | 1.80-2.16 | 8-9 | 5-6 | 9-10 | x1.18-1.20 | 30-39 |
| Eye Bat (CEYEBAT.SRC:233) | 2 Sentinel | 3.24-3.89 | 12-14 | 7 | 12-13 | x1.24-1.26 | 72-95 |
| Eye Bat (CEYEBAT.SRC:233) | 3 Magic Eye | 5.83-7.00 | 20-23 | 9-10 | 17-19 | x1.34-1.38 | 176-231 |
| Warlock (CWARLOCK.SRC:147) | 0 Enchanter | 1.00-1.20 | 11-12 | 11 | 6 | x1.12-1.12 | 5-6 |
| Warlock (CWARLOCK.SRC:147) | 1 Summoner | 1.50-1.80 | 14-15 | 12-13 | 7 | x1.14-1.14 | 9-12 |
| Warlock (CWARLOCK.SRC:147) | 2 Warlock | 2.25-2.70 | 18-21 | 14-16 | 8-9 | x1.16-1.18 | 16-22 |
| Warlock (CWARLOCK.SRC:147) | 3 Noggindorf | 3.38-4.05 | 100-116 | 18-20 | 10-12 | x1.20-1.24 | 31-40 |
| Skulton (CSKULTON.SRC:161) | 0 Skulton | 1.00-1.20 | 21-23 | 20-22 | 20-22 | x1.40-1.44 | 5-6 |
| Skulton (CSKULTON.SRC:161) | 1 Reaper | 1.50-1.80 | 26-29 | 27-31 | 26-29 | x1.52-1.58 | 9-12 |
| Skulton (CSKULTON.SRC:161) | 2 Bone Mage | 2.25-2.70 | 34-39 | 37-43 | 20 | x1.40-1.40 | 16-22 |
| Skulton (CSKULTON.SRC:161) | 3 Lich King | 3.38-4.05 | 47-54 | 53-62 | 20 | x1.40-1.40 | 31-40 |
| Medusa (CMEDUSA.SRC:188) | 0 Kidusa | 1.00-1.20 | 5-6 | 7 | 11-12 | x1.22-1.24 | 20-26 |
| Medusa (CMEDUSA.SRC:188) | 1 Gorgon | 1.80-2.16 | 9-10 | 20 | 15-17 | x1.30-1.34 | 48-63 |
| Medusa (CMEDUSA.SRC:188) | 2 Medusa | 3.24-3.89 | 16-19 | 15-18 | 24-28 | x1.48-1.56 | 116-153 |
| Medusa (CMEDUSA.SRC:188) | 3 Jivedusa | 5.83-7.00 | 29-34 | 30 | 39-46 | x1.78-1.92 | 281-370 |

Le multiplicateur de d et l'exp de base de chaque monstre sont dans `calcul_monstres.py`.
Lizzer : 1 chance sur 4 d'être « grand » (pas le Stalker), avec vie × 3 (`CLIZZER.SRC:211`).
Noggindorf (Warlock 3) a déjà sa vie × 4 dans le tableau (`CWARLOCK.SRC:206`).

## 3. Attaques, défenses, comportement et butin, monstre par monstre

Défenses : T = tranchant, C = contondant, A = acide, F = feu, G = glace, Fo = foudre, B = blessure.
Un nombre négatif est une faiblesse. « Imparable » = le bouclier ne bloque pas.

**Rat** (`CRAT.SRC`). Contact tranchant de (sous-type) dégâts + 1 blessure (`:14`) : le Great Rat fait
0 + 1. Plague Rat : + poison 600 (`:16`), soit 300 sur un joueur = 1 point. Snow King Rat : contact
glace 3 (`:12`). Défenses : T et G = sous-type, C = sous-type ÷ 2 ; Plague A 2 et pas de poison ;
Snow King F −2, G 6. IA standard. Butin : viande (pourrie pour le Plague Rat). Pas de mise à terre.

**Slime / Slimette** (`CSLIME.SRC`, `CSLIMETT.SRC`). Contact acide (sous-type + 1), Slimette
(sous-type) (`CSLIME:69`, `CSLIMETT:53`) ; Blob : poison 600 ; Cement : pétrification 600.
En mourant, un Slime se divise en Slimettes du même sous-type, environ 1 pour 5 points de vie max
+ 1 (`CSLIME:60`). Défenses : A sous-type + 2, T sous-type, F 1, Fo et G −1 − sous-type (faibles au froid
et à la foudre). Pas de poison. Pas d'objet (or × 0,5).

**Lumpkin** (`CLUMPKIN.SRC:79`). Gobelin à arme : 0 dague ou pioche (25 % une 2e dague),
1 épée courte ou hachette, 2 épée ou dague empoisonnée, 3 lame d'obsidienne ou hache large (50 % de feu).
Saute, peut monter une bête, boit ses potions. Défenses : T sous-type ; Impkin F 5, G 5, Fo −2 ;
Divilkin F 10, G −4. Butin : potion (courant), viande (rare).

**Tranch** (araignée, `CTRANCH.SRC`). Charge et mord : tranchant force ÷ 8 + 1 blessure, met à terre,
puis poison (force × 32 + 200) (`:83`, `:90`). IA propre (`:144`) : s'approche en zigzag, mord à
courte distance, recule si la cible est à terre. Tourne plus vite avec d. Montable. Pas de mise à terre.
Défenses : C −2, A sous-type + 1, F −1. Ni or ni objet.

**Bat** (chauve-souris, `CBAT.SRC`). Vole ; plonge puis remonte (`CDRAGON.AISwoopAndRise`).
Contact tranchant 1 + sous-type (`:54`). Ne peut pas être étourdie : un coup la fait sauter (`:74`).
Vampire Bat : vole la vie qu'elle retire (`:57`) et ne garde jamais de blessure. Giant Bat : T −1, C −1.
Butin : viande (rare).

**Grub Bug / Grub Mum** (`CGRUBBUG.SRC`, `CGRUBMUM.SRC`). Le Bug touche (tranchant 1 à sous-type + 1)
et devient une Grub Mum au niveau 5 s'il est un compagnon (`CGRUBBUG:17`). La Mum frappe des deux
pattes, tranchant 1d(force + 6) ÷ 6 (`CGRUBMUM:94`), saute, et pond jusqu'à (sous-type + 2) Bugs
(`:27`, environ 4 % de chance à chaque décision, `:158`). Défenses : C −3, T sous-type, puis G 2 / F 4 / A 4
selon le sous-type. Ni or ni objet.

**Gremf** (`CGREMF.SRC`). Griffe tranchant 1 à sous-type + 1 (`:84`). Dans l'eau (la lave pour le
Mini Divil), il se divise : sa vie est coupée en deux entre lui et sa copie, jusqu'à (2 × sous-type + 1)
copies (`:33`), et chacun garde 5/8 de l'expérience + 1. Défenses de plus en plus hautes (Papa Gremf 2
partout, T 4). Butin : biscuit (courant), potion (rare), or × 2.

**Snake** (`CSNAKE.SRC`). Contact tranchant 1 à sous-type + 1 (`:33`), poison (force × 32 + 200) à
partir du sous-type 1. Spit Viper : crache une boule de poison (charge 40, `:61`). Mêmes formules et
défenses que le Grub Bug (copie). Pas de mise à terre ; reste étourdi moitié moins. Ni or ni objet.

**Mushi** (champignon, `CMUSHI.SRC`). Vie 4 + 1d3, force 6 + 1d6, dex 9 + 1d6, sans difficulté.
Contact tranchant 1 (`:63`). Sauter dessus l'écrase (`:51`) : il est étourdi puis meurt. Expérience =
sa vie (4 à 7), sans le calcul habituel (`:104`). C −1. N'est dans aucune salle ni table du jeu normal
(arène et entraînement seulement).

**Lurker** (stalactite, `CLURKER.SRC`). Presque invisible (transparence 15) et accroché 25 plus haut
(`:180`) ; tombe dès que son IA veut frapper, donc sur la cible qui passe dessous (`:18`), ou quand on le
frappe ; il blesse en tombant : tranchant 2 × sous-type + 1, met à terre (`:43`).
Attaque : Stone Lurker coup tranchant 2 (`:98`), Mr. Stalagums boule de poison 40, Frostcicle boule
de glace 80, Iron Spike boule de feu 120 (`:112`). Dextérité 1 : il ne se déplace presque pas.
À 0 de vie, les sous-types 0 à 2 sont changés en pierre un instant (`:68`). Insensible au contact,
au poison et à la pétrification. Défenses T et C = sous-type + 1 ; Frostcicle G 3, F −3 ; Iron Spike
Fo −4. Or × 1, pas d'objet.

**Carrion** (homme-oiseau, `CCARRION.SRC`). Eagle Eye : arc et 2 carquois ; Carrion Mage : sort
d'appui (relever les morts, déviation ou enchantement) + projectile (missile, boule de feu ou éclair)
+ masse ; Feather Knight : arc long et 4 carquois ; Tengu : téléportation, désenchantement ou
lame de glace + pétrification ou boule de glace + grande épée. IA de tireur (`:179`) : tire entre 5 et
30 de distance (35 à l'arc long), sinon IA standard. G 2 × sous-type. Butin : potion, viande.

**Wuff** (loup, `CWUFF.SRC`). Se ramasse puis bondit (pose visible) : morsure tranchant force ÷ 8,
met à terre (`:141`). Dire Wuff : hurle pour appeler jusqu'à 2 Wuffs (`:176`). Winter Wuff :
souffle froid 1d3 ; Hot Dog : 2 têtes, souffle de feu 1d4 (`:207`), perd une tête quand il est mis à terre.
Montable. Défenses : T sous-type, C sous-type ÷ 2, A 1, G 2, F −1 ; Winter F −4 G 8 ; Hot Dog F 8 G −4.
Butin : viande.

**Lizzer** (homme-lézard, `CLIZZER.SRC`). Lizzerman : hache large et bouclier ; Stalker : presque
invisible, dague empoisonnée, dextérité 40 ; Naga : sort missile et lame d'obsidienne magique ;
Dragonman : bouclier miroir et épée du dragon. 25 % de « grands » (vie × 3). Défenses : sous-types 0-1
T 2, C 1, A 1, Fo/G/F −2 ; Naga T 3, Fo 3, F −2 ; Dragonman T 5, F 5, Fo 5, G −5. Butin : potion, viande.

**Roachie** (cafard volant, `CROACHIE.SRC`). Plane à 20 de haut (`:202`), hors de portée, et descend
près de sa cible. Coup tranchant 1d(force + 6) ÷ 6, portée 4 (`:104`), cadence 60 − dex (`:24`).
Pas de mise à terre. C −3, T sous-type. Butin : biscuit (rare).

**Wraithe** (fantômes, `CWRAITHE.SRC`). **Insensible au tranchant, au contondant, à l'acide et aux
blessures (50, `:167`)**. Ghost et Haunt : au contact, blessure imparable de (vie + 1) ÷ 2, puis ils
entrent dans la cible et disparaissent en donnant la moitié de leur expérience (`:20`). Wraithe : épée ;
Spork Wraithe : grande épée ; tous deux F −2. Vie fixe 1 / 5 / 20 / 40. Pas de mise à terre, de poison
ni de pétrification. Butin : potion de mana, soin.

**Zombi** (`CZOMBI.SRC`). Poing contondant 1, ou 1d((force − 30) ÷ 4 + sous-type + 1) au-dessus de 30
de force (`:208`) ; Ghoul + poison, Mummy et Ex Pharoh + vol de vie. Armes : Ghoul hache large, Mummy
lame d'obsidienne, Ex Pharoh grande épée de feu. Souffle (Ghoul poison 1d2, Mummy froid 1d3, Ex Pharoh
feu 1d4) à 10 de distance, avec une chance de sous-type ÷ 6 à chaque décision (`:314`). Le Zombi 0 sort
du sol quand on approche à 15. Regagne 1 point de vie toutes les 300 à 1100 images (`:63`).
Défenses : A 2 × sous-type + 2, F −2 × sous-type − 2, G 2, B 50 ; Ex Pharoh T, C, A 50 (seuls le feu
et la magie le touchent). Pas de poison. Butin : potion (à partir de la Mummy), viande pourrie.

**Porc** (homme-porc, `CPORC.SRC`). Bouclier, puis épée / masse / marteau de guerre (bouclier miroir) /
épée du dragon de foudre (Dark Champion, plus grand). IA propre (`:260`) : bloque, contre-attaque
après un coup bloqué (`:73`), garde le bouclier sous les flèches. **Défenses qui montent avec d :
T 3 + d, C 1 + d (`:466`)**, Fo 2 × (sous-type + 2), F sous-type + 1. Butin : porc (courant et rare).

**Eye Bat** (œil volant, `CEYEBAT.SRC`). Vole, plonge. Contact tranchant 2 + sous-type (`:121`).
Rayon (coûte de la mana) : Eye Bat poison, Petriff Eye pétrification (`:62`), Sentinel feu 1 + 1 blessure,
Magic Eye glace 2 + 1 blessure + vol de vie, avec déviation. Défenses : C sous-type − 1, T sous-type − 3
(faibles au tranchant). Exp de base 25. Butin : viande (rare).

**Warlock** (sorciers, `CWARLOCK.SRC`, IA du Carrion). Enchanter : enchantement + enchevêtrement
ou repousser + dague ; Summoner : portail + éclair ou nuage de poison ; Warlock : téléportation +
boule de feu ou métamorphose, déviation ; Noggindorf : boss (fin de combat de boss, `:24`), grand,
vie × 4, épée impie, téléportation, éclair. Défenses 1 + sous-type partout (C moitié).
Butin : mana (courant), super mana (rare).

**Skulton** (squelettes, `CSKULTON.SRC`). Skulton : arc et épée courte, ou bouclier et épée/hachette ;
Reaper : arc long et épée, ou bouclier miroir et grande épée/hache large ; Bone Mage : épée du dragon,
ou bouclier miroir et masse, boule de feu, déviation ; Lich King : plus grand, déviation, **sans arme**.
Étourdi et à terre moitié moins longtemps (`:14`). Défenses : A 50, B 50, T 0, **C −5 + sous-type**
(très faibles aux masses), F/G/Fo sous-type + 1. Butin : potion, biscuit.

**Medusa** (`CMEDUSA.SRC`, IA du Carrion). Regard : toutes les 8 images, pétrifie un ennemi **qui la
regarde** (face à elle) à moins de 20 + 10 × sous-type (`:148`, `:180`). Kidusa arc et dague ;
Gorgon arc long ; Medusa sort missile et masse ; Jivedusa arc long de feu et marteau de guerre.
Défenses : C 1, T −3. Exp de base 40. Or fixe 100-130 / 200-250 / 300-370 / 400-490 (`:221`).

## 4. Monstres à valeurs fixes (boss, machines, inachevés)

| Monstre (fichier) | Vie | Autres stats | Attaques et comportement | Exp / butin |
|---|---|---|---|---|
| Dragon (`CDRAGON.SRC:160`) : Red, Green, Blue, Black, White | 40 / 30 / 20 / 20 / 30, + 2d6 | Red force 50 ; Green dex 30, pas de poison ; Blue int 30 ; Black int 50 ; White 30 partout ; mana 10 + 2d6. T 6 (Red 10), C 4 (Red 6), plus 4 à 8 selon la couleur (Red F 8 G −4, White G 8 F −4) | Vole, plonge sur sa cible : tranchant 7 × vitesse + force ÷ 16 + 1, imparable, met à terre (`:364`). Souffle chargé (bouton tenu, lâché quand la cible est devant, à moins de 14 environ, `:44`) : feu, poison, foudre, acide ou glace selon la couleur (`:112`). Regagne 1 mana toutes les 150 à 450 images. Pas de mise à terre : à 0 de vie, fin de combat de boss (`:382`). Montable | Exp = vie × 2,5 (`:469`) ; ni or ni objet |
| Dragonnet (`CWHELP.SRC:226`) | moitié du dragon | toutes les stats ÷ 2, défenses ÷ 2 sauf celles ≥ 20 | Comme le dragon, souffle à moitié de charge | Exp = vie × 1,5 (`:259`) ; viande (rare) |
| Tanke (char g'nome, `CTANKE.SRC:388`) | 20 | dex 50 (120 pour le « Recon ») ; T 4, C 2, Fo 4, F 2, G 2 ; insensible à beaucoup de choses | Véhicule qu'on conduit ; canon (`:117`) | Exp 80 fixe (`:408`) |
| Ogre / Ogre Shaman / Frost Giant / Fire Giant (`COGRE.SRC:110`) | 10 | dex 50 ; aucune défense | **Aucune arme ni attaque** : appuyer sur « frapper » sans arme ne fait que chercher une arme dans son sac (`INONE.SRC:59`) | **Ni exp ni butin** (pas de `TreasureSetup`) |
| Watcher / Observer (`CWATCHER.SRC:120`) | 20 | insensible au contact | Gros œil flottant | rien |
| Wisp (`CWISP.SRC:132`), Vine Mage (`CVINMAGE.SRC:54`) | 10 | — | Le Wisp tire des missiles (`CWISP:80`) | rien |
| Golem (`CGOLEM.SRC:57`) | 2d + 1 | mêmes formules que le Grub Bug | Seulement dans la salle d'entraînement | 2 de base |
| Tangle Vines (`CTANGLE.SRC:89`) | celle de sa cible | — | Effet du sort d'enchevêtrement, pas un vrai monstre | — |
| Tree (`CTREE.SRC:76`) | 255 | — | Décor | — |
| MiniGonne (`CMINIGON.SRC:226`), Kart, Copter, Row Boat, Kitten, Audience | — | — | Véhicules, monture, spectateurs de l'arène : hors sujet ici | — |

## 5. Où on rencontre quels monstres

### 5.1 Monstres au hasard (`RANDMON.DAT` + `CRANDOM.SRC`), selon le nombre de joueurs
Entrées de la table réellement tirables (calcul de la partie 1.2) :

| Zone | 1 joueur | 2 joueurs | 4 joueurs |
|---|---|---|---|
| Cave | entrées 0-5 : Rat, Slime, Slimette, Lumpkin | 4-9 : + Tranch | 12-15 : Rat, Lumpkin, Wraithe, Zombi |
| Égouts | 0-8 : Rat, Slime, Grub Bug, Grub Mum, Snake, Lumpkin, Gremf, Wraithe | 2-10 | 8-15 : + Carrion, Roachie, Zombi |
| Grottes | 0-8 : Bat, Grub Mum, Snake, Slime, Mushi, Lurker, Lumpkin, Carrion | 2-10 : + Lizzer | 8-15 : + Roachie, Wraithe, Zombi |
| Haut | 0-8 : Porc, Zombi, Lumpkin, Wuff, Carrion, Bat, Lizzer, Wraithe | 2-10 : + Slime | 8-15 : + Roachie, Tranch |
| Bas | 0-8 : Porc, Zombi, Lumpkin, Carrion, Lizzer, Wuff, Wraithe, Bat | 2-10 | 8-15 : + **Warlock** |
| Mines | 0-8 : Gremf, Bat, Lumpkin, Carrion, Tranch, Porc, Wuff, Lurker | 2-10 | 8-15 : + **Eye Bat, Warlock**, Lizzer, Zombi |
| Abysse | Skulton, Warlock, Zombi (table en boucle) | idem | idem |
| Invocation (sort de portail, `IPORTAL.SRC:42`) | selon l'intelligence du lanceur ; Dragon, Dragonnet, Medusa en fin de table | | |

Chaque case de la table n'autorise que certains sous-types (dernier octet de la case).

### 5.2 Salles de boss et salles spéciales (monstres posés, sous-type fixe)
Relevé dans les fichiers `.SRF` (octet 13 de chaque objet, `source/room.c:1971`) :

| Salle | Monstres |
|---|---|
| `CELLRBS0` | 9 Great Rats + 1 Plague Rat |
| `CELLRBS1` | 9 Zombis (sous-type 0) |
| `SEWERBS0` | 4 Lizzermen |
| `SEWERBS1` | 8 Skultons, Wuffs, Lumpkins et Goblins (dont des alliés) |
| `CAVESBS0` | 2 Dark Warriors + 1 Dark Champion |
| `CAVESBS1` | 5 Dragonmen |
| `UPPERBS0` / `UPPERBS1` | Black Dragon / Blue Dragon |
| `UPPERBS2` | Noggindorf + 2 Carrion Mages + 21 Zombis |
| `LOWERBS0` | Green Dragon |
| `LOWERBS1` | Medusa (sous-type 2) + 8 Spit Vipers |
| `MINESBS0` | Red Dragon |
| `MINESBS1` | 2 Tankes + 7 Impkins + 1 Winter Wuff |
| `BOSS000` | 2 Red Dragons |
| `ABYSSST0` | 5 Ex Pharohs + 6 Bone Mages |
| `LOWERST0` | 1 Dark Champion + 5 Dark Warriors |

## 6. Ce qui est cassé, inutile, trop fort ou trop facile

Rien n'est corrigé ici. Chaque point vient de la lecture du code ; **aucun n'a encore été vérifié en jeu**.

### 6.1 Cassé (le code ne fait pas ce qu'il semble vouloir faire)
1. **Le Lich King n'attaque jamais.** Il n'a ni arme ni sort (`CSKULTON.SRC:232`) ; sans arme,
   « frapper » ne fait que chercher une arme dans son sac (`INONE.SRC:59`), et il n'en a pas.
2. **L'Ex Pharoh ne lance jamais sa boule de feu.** Elle demande de la mana (`CZOMBI.SRC:178`) et
   rien ne lui en donne.
3. **Les attaques « bouton spécial 2 » des monstres non montés ne servent pas** : l'IA standard ne
   l'utilise que sur une monture (`STANDARD.SRC:1896`). Boule de feu du Bone Mage et du Lich King perdue.
   Le hurlement du Dire Wuff et le souffle des Winter Wuff et Hot Dog passent par les boutons spéciaux
   (`CWUFF.SRC:94`) : l'IA standard n'appuie sur « spécial 1 » que quand elle se croit coincée, donc ils
   ne partent presque jamais.
4. **La Medusa ne lâche jamais ses super potions.** Son or est fixé après le tirage du butin
   (`CMEDUSA.SRC:221`), et un monstre qui a de l'or ne lâche que l'or (`STANDARD.SRC:723`).
   Même perte pour l'objet du Carrion archer, remplacé par une épée qui ne tombe pas (`CCARRION.SRC:339`).
5. **Stone Lurker** : ses dégâts sont calculés puis remplacés par 2 fixe (`CLURKER.SRC:97-98`).
6. **Ogre et ses variantes sont inachevés** : 10 de vie, aucune attaque, ni exp ni butin (`COGRE.SRC:110`),
   alors qu'un Ogre est posé dans la salle `ABYSS012`.
7. **IA, condition toujours vraie** (`STANDARD.SRC:1846`) : `|| STANDARD_AISTATE_DOOR` sans comparaison.
   Tout personnage géré par l'IA qui se fait mettre à terre repasse en « attaque », même un compagnon
   qui suivait le joueur.
8. **IA, condition jamais vraie** (`STANDARD.SRC:1959`) : l'état est mis à « errer » juste avant de
   tester « attaque en suivant ». Un compagnon qui abandonne un combat se met à errer au lieu de revenir.

### 6.2 Inutile (présent mais sans effet en jeu)
1. **Poisons trop courts** : sur un joueur la durée est divisée par 2 et il faut au moins 320 images
   pour 1 point (1.7). Le poison du Tranch (sous-type 0, 424 à 456 → 212 à 228) et du Dust Rattler
   (392 à 424 → 196 à 212) ne fait **aucun dégât**. Le Plague Rat (600 → 300) fait 1 point.
2. **Monstres jamais rencontrés** : Watcher, Wisp, Vine Mage ne sont posés dans aucune salle ;
   `RANDOM.BossMonsterScript`, seule voie vers Ogre, Watcher et Warlock « boss », n'est jamais appelée,
   et ne tire de toute façon que ses 3 premiers choix (`RANDOM.SRC:55`).
3. **À 1 joueur, la moitié la plus dure des tables n'est jamais tirée** (entrées 9 à 15, partie 5.1) :
   le Warlock des zones Bas et Mines, l'Eye Bat des Mines, le Zombi et le Wraithe de la Cave.
4. **La profondeur ne change pas la difficulté** des monstres au hasard (`MAPGEN.SRC:282`) : seul le
   passage d'une zone à l'autre la change.
5. L'intelligence de plusieurs monstres s'écrit `(3+d)+2` au lieu d'un multiple de d (Lumpkin `:100`,
   Gremf, Lurker, Roachie, Wuff, Grub Bug, Snake). Probable faute de frappe, sans effet chez un
   monstre qui ne lance pas de sort.

### 6.3 Trop facile
1. **Verrouillage par étourdissement.** Chaque coup étourdit un monstre 60 images (1.5). Une épée
   recharge en 65 images, et seulement 52 à 10 de dextérité (`STANDARD.SRC:1311`). Un joueur qui frappe
   en rythme garde donc le monstre étourdi sans fin, et le met à terre 4 à 6 s au 3e coup. Un monstre
   étourdi ne blesse pas non plus au contact (`STANDARD.SRC:1174`). C'est le plus gros obstacle à un
   combat « dur mais juste » : rien ne résiste aux coups (pas d'endurance, pas de « posture »).
2. **À plusieurs, les monstres ne s'adaptent pas.** Leur vie, leurs dégâts et leur nombre ne dépendent
   pas du nombre de joueurs ; seul le choix dans la table change (5.1), et l'or est multiplié par le
   nombre de joueurs (`STANDARD.SRC:995`). À 4, le joueur fait 4 fois plus de dégâts au même monstre.
3. L'IA abandonne une poursuite 1 fois sur 5 à chaque décision quand la cible est loin
   (`STANDARD.SRC:1957`) et ne repère un ennemi qu'à 25 en se promenant.
4. Les monstres au contact n'annoncent pas leur coup : ils blessent en touchant, sans geste avant.
   C'est plutôt un défaut de lisibilité qu'une difficulté.

### 6.4 Trop fort (ou trop généreux)
1. **Expérience très inégale.** Une Jivedusa donne 281 à 370 points de base, une Magic Eye 176 à 231,
   un Spork Wraithe 154 à 202 : une seule victoire fait passer du niveau 1 au niveau 3
   (seuils 100 et 250). Un Great Rat en donne 2 ou 3.
2. **Élevage d'expérience** : les portes de l'Abysse refont des monstres sans fin (`PSPAWNER.SRC`),
   et chaque division d'un Gremf dans l'eau donne à chaque moitié 5/8 de l'expérience + 1
   (`CGREMF.SRC:51`), soit 25 % de plus au total à chaque division.
3. **Dark Champion** : défense tranchante 8 à 10 (`CPORC.SRC:466`). Une épée de héros débutant fait
   1-4 + force ÷ 10 : 0 dégât. Il n'est battable qu'au contondant, à la magie ou à haut niveau.
4. **Fantômes et Ex Pharoh insensibles aux armes** (défense 50) : seuls le feu, la glace, la foudre ou
   une arme magique ou sainte les touchent, et le jeu ne le montre nulle part. La blessure du Haunt
   (3 points) est imparable.
5. Dextérité de 50 ou plus = attaque sans temps de recharge (1.4) : Ogre (s'il attaquait), Tanke.
6. Plongée du dragon : imparable et met à terre, 7 × vitesse + force ÷ 16 + 1.

### 6.5 Ce qui est déjà « dur mais juste » (à garder)
- Le regard de la Medusa ne pétrifie que si on la regarde : on peut l'éviter en lui tournant le dos.
- Le Wuff se ramasse visiblement avant de bondir.
- Les faiblesses sont logiques : squelettes faibles aux masses, slimes au froid et à la foudre,
  Snow King Rat au feu.

## 7. Limites de ce relevé
- Rien n'a été mesuré en jeu : ce sont des lectures du code. Les vitesses de base des modèles 3D,
  la portée exacte des attaques et le détail des projectiles (rayons, souffles, nuages) seront
  mesurés dans les étapes suivantes.
- Le tableau de la partie 2 ne compte pas `FixStats` ni les « grands » Lizzers.
- Les formules des armes et des sorts sont résumées ici ; elles seront détaillées en 1b et 1c.
- L'IA propre du Porc et du Tranch n'est que résumée.
