# Armes et armures de SoulFu Mod (étape 1b)

Relevé tiré du code, sans aucun changement du jeu. Chaque valeur cite son fichier et sa ligne,
au commit de `master` `cf03577`. Rien n'a été vérifié en jeu : ce sont des lectures du code.
Les monstres sont dans `monstres.md` (étape 1a). Une image de jeu = 1/62,5 s (16 ms).

Les tableaux de la partie 2 se recalculent avec `outils/calcul_armes.py`.

## 1. Règles communes à toutes les armes de mêlée

### 1.1 Un coup
- Chaque arme a des **dégâts** (tirés entre un minimum et un maximum, `I*.SRC:18`) et une
  **blessure** (`I*.SRC:19`). Les dégâts sont réduits par la défense de la cible dans ce type
  (tranchant T, contondant C, feu, glace, foudre, acide) ; la blessure par sa défense de blessure.
  La blessure retire des points de vie **et** bloque autant de vie maximale jusqu'aux soins
  (`source/damage.c:123` à `:220`, voir `monstres.md` 1.3).
- **Force ÷ 10** est ajoutée aux dégâts de toutes les armes de mêlée (`PATTACK.SRC:376`).
  Force 30 = +3 par coup.
- **Chance** (bonus de durée, `SYS_LUCK`) : 1 chance sur 4 de +1 à +4 dégâts, héros seulement
  (`PATTACK.SRC:381`).
- **3e coup du combo** (ajout du mod) : dégâts × 1,5 (`PATTACK.SRC:388`) et poussée (`:176`).
- **Coup en sautant** : le coup reçoit le drapeau « désarçonner » (`PATTACK.SRC:405`). Il ne fait
  rien de plus sur une cible à pied : il frappe seulement le cavalier à la place de sa monture et
  le met à terre (`PATTACK.SRC:154`).

### 1.2 La cadence (temps de recharge)
`STANDARD.SRC:1307` : recharge = temps de l'arme × (1 − min(dextérité, 50) ÷ 50).
Temps de l'arme (`DEFINE.TXT:106`) : court 50, moyen 65, long 80 images.
**À 50 de dextérité, la recharge tombe à 0 pour toutes les armes** : seule la durée de l'animation
limite alors la cadence. Le mod ajoute un minimum de 22 images pour les héros rapides
(`COMBO_MIN_CYCLE`, voir CLAUDE.md, « combo d'attaque »).

### 1.3 Portée et largeur
Portée (`DEFINE.TXT:112`) : très courte 80, courte 87, moyenne 95, longue 102.
Largeur du coup (`DEFINE.TXT:120`) : petite 1,5, moyenne 2,25, grande 2,75.
Les épées (sauf dague et épée courte) **tranchent plusieurs ennemis** d'un coup
(`SPECIAL_FLAG_CHOP_THROUGH`, `PATTACK.SRC:226`) ; les autres armes s'arrêtent au premier.
Un coup qui touche un mur ou le sol rate et interrompt l'attaque (`PATTACK.SRC:231`).

### 1.4 Coups spéciaux (héros seulement)
- **Critique** (`PATTACK.SRC:124`) : chance ((1d100 − 1) × 4 < dextérité), soit environ
  dextérité ÷ 4 % (0 % à dex 0, 5 % à 20, 8 % à 30, **13 % au plus**, dès dex 50). Avec le biais du
  hasard du jeu, c'est en réalité 5,9 % à 20, 9,4 % à 30 et 15,2 % à 50 (`formules.md` partie 1).
  Effet : blessure × 1d3 + dextérité ÷ 10 (sur une cible normale ; sur un mort-vivant à forte défense
  de blessure, ce sont les dégâts qui sont multipliés). Les armes **tranchantes** mettent en plus la
  cible à terre (`:139`) et la repoussent (`:208`) ; un critique contondant ne met pas à terre et
  écrase seulement la cible à l'écran, sauf si elle meurt (`:208` à `:221`).
  Exemple : épée, dex 50, coup critique = 1 × (1 à 3) + 5 = **6 à 8 de blessure** au lieu de 1.
- **Dans le dos** (`PATTACK.SRC:100`) : tout coup porté par derrière à un ennemi coûte
  **5 points d'Honneur** (`:122`), quelle que soit l'arme. Avec la **dague** (drapeau BACKSTAB),
  c'est un gros coup : blessure × 1d3 + dextérité ÷ 10, cible à terre, mais **−10 d'Honneur** (`:118`).
  Les monstres marqués NO_BACKSTAB (boss, machines) y échappent.
- **Coup à la tête** (`PATTACK.SRC:82`) : dégâts et blessure × 2, mais seulement sur les deux
  monstres qui ont ce drapeau : Lizzer (`CLIZZER.SRC`) et Ogre (`COGRE.SRC`).
- **Pioche** (ROCK_CRUSHER, `PATTACK.SRC:88`) : dégâts et blessure × 4 contre une cible pétrifiée
  ou un Lurker.
- **Badge d'Honneur** (Honneur 255) : on ne peut plus frapper un ennemi à terre (`PATTACK.SRC:35`).

### 1.5 Les stats demandées
`ITEMREG.SRC:126` à `:137` (force ou dextérité minimum). L'objet sous le minimum **ne peut pas
être équipé** : l'échange dans l'inventaire refuse avec un bruit d'erreur (`WSTATUS.SRC:930` et
`:941`), l'équipement automatique le saute (`INONE.SRC:44`), et son nom affiche les stats qui
manquent (`STANDARD.SRC:393`). Les épées demandent de la dextérité, les haches et marteaux de la
force. Aucune arme ne demande les deux.

## 2. Armes de mêlée

Valeurs des scripts `I*.SRC` (lignes 1 à 5, 18 à 26) et du registre `ITEMREG.SRC:126` à `:137`.
« Moyenne » = dégâts + blessure moyens par coup, avec la force minimum de l'arme (avant défense).
Recharge en images, à dextérité 0 / 25 / 50.

| Arme | Prix | Stat min | Type | Dégâts | Blessure | Moyenne | Recharge dex 0 / 25 / 50 | Portée | Largeur | Particularité |
|---|---|---|---|---|---|---|---|---|---|---|
| Dague (`IDAGGER`) | 10 | - | T | 0-2 | 1 | 2,0 | 50 / 25 / 0 | 80 | 2,25 | estoc, gros coup dans le dos |
| Épée courte (`ISSWORD`) | 50 | Dex 10 | T | 1-3 | 1 | 3,0 | 50 / 25 / 0 | 87 | 2,25 | estoc |
| Épée (`ISWORD`) | 200 | Dex 15 | T | 1-4 | 1 | 3,5 | 65 / 33 / 0 | 95 | 2,75 | plusieurs ennemis |
| Grande épée (`IGSWORD`) | 400 | Dex 20 | T | 1-5 | 1 | 4,0 | 80 / 40 / 0 | 102 | 2,75 | plusieurs ennemis |
| Lame d'obsidienne (`IOBLADE`) | 800 | Dex 25 | T | 1-6 | 1 | 4,5 | 65 / 33 / 0 | 95 | 2,75 | plusieurs ennemis |
| Épée de dragon (`IDSWORD`) | 1000 | Dex 30 | T | 1-7 | 1 | 5,0 | 80 / 40 / 0 | 102 | 2,75 | plusieurs ennemis |
| Marteau (`IHAMMER`) | 10 | - | C | 0-2 | 1 | 2,0 | 50 / 25 / 0 | 87 | 2,25 | |
| Pioche (`IPICK`) | 50 | For 10 | T | 1 | 1-3 | 4,0 | 50 / 25 / 0 | 87 | 1,5 | × 4 contre pierre et Lurker |
| Hachette (`IHATCHET`) | 200 | For 15 | T | 2 | 1-3 | 5,0 | 65 / 33 / 0 | 87 | 2,75 | |
| Masse (`IMACE`) | 400 | For 20 | C | 3-6 | 1 | 7,5 | 65 / 33 / 0 | 87 | 2,25 | |
| Hache large (`IBAXE`) | 800 | For 25 | T | 4-5 | 1-3 | 8,5 | 80 / 40 / 0 | 95 | 2,75 | |
| Marteau de guerre (`IWARHAM`) | 1000 | For 30 | C | 5-8 | 1 | 10,5 | 80 / 40 / 0 | 102 | 2,25 | |

Même héros (force 30, dextérité 30), dégâts + blessure moyens par coup et recharge :
dague 5,0 (20 images), épée courte 6,0 (20), épée 6,5 (26), grande épée 7,0 (32),
lame d'obsidienne 7,5 (26), épée de dragon 8,0 (32) ; marteau 5,0 (20), pioche 6,0 (20),
hachette 7,0 (26), masse 8,5 (26), hache large 9,5 (32), marteau de guerre 10,5 (32).

Mesure déjà faite par une session précédente sur le mannequin (CLAUDE.md, « combo d'attaque »),
dégâts par seconde avec / sans combo : épée dex 0 3,35 / 2,90, dex 50 8,8 / 8,6 ;
marteau de guerre dex 0 5,9 / 5,4, **dex 50 19,7 / 19,7**.

Animations : dague et épée courte = estoc ; les autres épées = taille ; marteau, pioche, hachette,
masse, hache large, marteau de guerre = coup de haut en bas (`I*.SRC:26`).

## 3. Armes à distance et objets à lancer

### 3.1 Visée automatique d'origine
Arcs et gonne visent déjà tout seuls (`IBOW.SRC:90`, `IGONNE.SRC:37`, moteur `source/runsrc.c:492`).
Le tir part dans un cône de 45° (à dex 0) à 90° (à dex 50) autour du regard (8192 + 164 × dex,
sur 65536). Le jeu mélange une direction **au hasard** dans ce cône et une visée **précise** sur
l'ennemi le plus proche du cône, en anticipant son déplacement, avec un poids dextérité ÷ 50
(`runsrc.c:739`). **À dextérité 0, le tir part au hasard** (`runsrc.c:556`) ; à 25, à mi-chemin ;
à 50, il est précis. C'est la cause des « balles perdues » des héros peu adroits.
Le mod a ajouté par-dessus une aide qui tourne le personnage (CLAUDE.md, 25/12).

### 3.2 Tableau

| Arme | Prix | Stat min | Main | Dégâts | Blessure | Recharge dex 0 / 25 / 50 | Source |
|---|---|---|---|---|---|---|---|
| Arc | 50 | - | gauche | 1d3 + force ÷ 10, T | 1 | 65 / 33 / 0 | `ITEMREG.SRC:87`, `PARROW.SRC:48`, `IBOW.SRC:105` |
| Arc long | 200 | For 20 | gauche | 1d3 + 1 + force ÷ 10, T | 1 | 65 / 33 / 0 | `ITEMREG.SRC:88`, `PARROW.SRC:54` |
| Gonne | 0 (non vendue) | Int 15 | droite | 1d3 + 1, T (sans force) | 1d3 | 80 / 40 / 0, un tir sur deux | `ITEMREG.SRC:62`, `PGONNE.SRC:32`, `IGONNE.SRC:51` |
| Gronnade | 0 | Int 20 | objet | 2 + 1d3 feu, explosion 2,3 | 3 | 10 fixe | `ITEMREG.SRC:63`, `PGRON.SRC:23`, `IGRON.SRC:19` |
| Lance-flammes | 0 | Int 25 | droite | 1d4 feu par jet, plusieurs ennemis | 0 | surchauffe | `ITEMREG.SRC:69`, `IFLAMER.SRC:121` |

- Flèches : vitesse 1 + 0,006 × force (force plafonnée à 50), + 0,6 avec l'arc long (`IBOW.SRC:87`).
  Variantes d'arc : magique +1 et passe la défense des morts-vivants, feu ou glace +2 et changent le
  type (`PARROW.SRC:57` à `:66`). Critique des flèches : même formule qu'au corps à corps (`PARROW.SRC:88`).
- Gonne : la recharge n'est mise que quand le paquet de munitions a un numéro impair
  (`IGONNE.SRC:72`) : un tir sur deux part sans attendre.
- Gronnade (lancée par un héros) : le lanceur fait un petit saut (`IGRON.SRC:25`). Lancée par un
  monstre : 1 + 1d3 et blessure 1 (`PGRON.SRC:25`).
- Les arcs sont rangés avec les armures (variantes magique, feu, glace, `ITEMREG.SRC:30`).

## 4. Boucliers et parade

| Bouclier | Prix | Force min | Défense permanente | Bonus de variante | Source |
|---|---|---|---|---|---|
| Bouclier | 50 | 10 | T 1, C 1, foudre 1 | × 1 | `ITEMREG.SRC:89`, `ISHIELD.SRC:128` |
| Bouclier miroir | 1000 | 30 | T 2, C 2, feu, glace, foudre, acide 1 | × 2 | `ITEMREG.SRC:90`, `ISHIELD.SRC:117` |

- La défense du bouclier compte **tout le temps**, levé ou non (`STANDARD.SRC:542`).
- **Parade** : bouton de la main gauche maintenu (`ISHIELD.SRC:86`), relâché = fin (`:103`).
  Pendant la parade, **tout coup physique venant de la moitié avant** (angle de 180°) est bloqué
  à 100 %, sans dégâts (`source/particle.c:1195` à `:1240`). L'attaquant rate son attaque
  (`PATTACK.SRC:59`). Les attaques au contact sont bloquées de la même façon (`monstres.md` 1.4),
  sauf celles marquées « imparables ».
- La parade n'a **aucun coût, aucune durée maximum et aucun délai** : on peut la tenir sans fin.
- Les attaques en cône qui ne sont ni tranchantes ni contondantes (comme le feu du lance-flammes,
  `PCONE`) ne sont pas bloquées (`PATTACK.SRC:55` à `:66`).
- **Miroir** : en parade, il renvoie les projectiles libres (`ISHIELD.SRC:92`, `particle.c:1229`).
- Un personnage pétrifié ne pare pas (`particle.c:1195`).

## 5. Armures

Casque, armure de corps et jambières d'un même niveau ont **exactement** les mêmes défenses
(`IHELMn`, `IBODYn`, `ILEGSn`, lignes 10 à 17, vérifié fichier par fichier).
Défense par pièce ; un ensemble complet (3 pièces) donne le triple.

| Niveau | Nom | Prix par pièce | Force min | T | C | Feu | Glace | Foudre | Acide | Bonus de variante | Ensemble complet |
|---|---|---|---|---|---|---|---|---|---|---|---|
| 1 | cuir | 50 | 0 | 1 | 0 | 1 | 1 | 0 | 1 | × 2 | T 3, feu 3, glace 3, acide 3 |
| 2 | mailles | 100 | 15 | 2 | 0 | 0 | 0 | 1 | 0 | × 1 | T 6, foudre 3 |
| 3 | légère | 300 | 20 | 3 | 1 | 0 | 0 | 1 | 0 | × 1 | T 9, C 3, foudre 3 |
| 4 | lourde | 500 | 25 | 3 | 2 | 0 | 0 | 2 | 0 | × 1 | T 9, C 6, foudre 6 |
| 5 | ancienne | 1000 | 30 | 3 | 2 | 1 | 1 | 1 | 1 | × 2 | T 9, C 6, feu, glace, foudre, acide 3 |

Source : `ITEMREG.SRC:91` à `:105` (prix et force), `IHELM1.SRC` à `IHELM5.SRC:10` à `:17`.
**Aucune armure ne donne de défense de blessure** : la blessure de chaque coup passe toujours.

- **Variantes** (`STANDARD.SRC:554`, `ITEMREG.SRC:30`) : magique (+200 or), feu ou glace (+500 or).
  Toute variante donne +1 T et +1 C ; feu ou glace ajoute le « bonus de variante » (× 1 ou × 2 de la
  colonne) dans ce type. Un ensemble ancien de feu = T 12, C 9, feu 9.
- **Qui porte quoi** (`CPLAYER.SRC:1003`) : tout le monde porte l'armure de corps. Pas de casque pour
  le Sorcier, le Mystique, le G'nome et la Guérisseuse. Pas de jambières pour le Sorcier.
  Le Sorcier ne peut donc avoir qu'une pièce (T 3 au mieux).
- Défense totale = casque + corps + jambières + objets des deux mains (`STANDARD.SRC:531`).

## 6. Variantes d'armes

`ITEMREG.SRC:38` à `:45` (prix), `PATTACK.SRC:355` à `:375` (effet). Chaque arme de mêlée existe en
8 versions.

| Variante | Prix | Effet |
|---|---|---|
| Normale | prix de base | - |
| Magique | +200 | +1 dégât, passe la défense de blessure des morts-vivants (la retourne en faiblesse) |
| Feu | +500 | +2 dégâts, type feu (au lieu de T ou C) |
| Glace | +500 | +2 dégâts, type glace |
| Foudre | +500 | +2 dégâts, type foudre ; dans l'eau, électrocute (`PATTACK.SRC:149`) |
| Poison | +500 | empoisonne (600, `PATTACK.SRC:95`), sans dégât de plus |
| Sainte | +500 | +1 blessure, passe la défense des morts-vivants |
| Impie | +500 | +3 dégâts, et vole la vie retirée (`PATTACK.SRC:197`) |

Le type change avec la variante : une épée de feu ne fait plus de dégâts tranchants. Contre un
monstre faible au feu (`monstres.md` partie 3) elle fait plus ; contre un monstre résistant au feu,
moins.

## 7. Équipement de départ des 8 classes

`CPLAYER.SRC:1087` à `:1155`. Tout le monde a Sauter, Parler et Prier.

| Classe | Main droite | Main gauche | Armure | Sacs |
|---|---|---|---|---|
| Soldat | épée courte | bouclier | corps cuir | potion de vie, nourriture, livre |
| Sorcier | dague | sort Projectile ou Nuage de poison | - | 2 orbes de sorts, 3 potions de mana, livre, nourriture |
| Guérisseuse | marteau | bouclier | - | Baiser, 3 potions de vie, nourriture |
| G'nome | gonne | marteau | - | Bricoler, 3 paquets de 10 munitions, nourriture |
| Elfe | dague | arc magique | - | 2 carquois de 10, nourriture, 2 tripes |
| Mystique | épée courte | sort Recul ou Désenchanter | - | nourriture |
| D'warfe | pioche | bouclier | corps mailles | viande |
| Hubbin | dague empoisonnée | Se cacher | - | 2 poissons, anneau |

## 8. Ce qui est cassé, inutile, trop fort ou trop facile

Rien n'est corrigé ici. Chaque point est une lecture du code, à confirmer en jeu avant d'agir.

### 8.1 Cassé ou suspect
- **Carquois dans le dos jamais affiché** (suspect, affichage seulement) : `CPLAYER.SRC:290`,
  `:482` et `:509` cherchent l'arc dans la **main droite** (`eqright`), alors que les arcs ne vont que
  dans la **main gauche** (`ITEMREG.SRC:87`, `ITEM_FLAG_LEFT` ; l'Elfe le porte à gauche, `:1130`).
  La condition est donc toujours fausse. Pas vérifié en jeu.

### 8.2 Inutile
- **Gronnade** : `IGRON.SRC:16` calcule un délai qui baisse avec la dextérité (40 − dex, minimum 5),
  puis ne s'en sert jamais : la recharge est toujours 10 (`:19`).
- **Coup en sautant** : son drapeau ne sert que contre un cavalier (`PATTACK.SRC:154`). Contre un
  ennemi à pied, sauter pour frapper n'apporte rien de plus.
- **Coup à la tête** : seuls deux monstres en profitent (Lizzer, Ogre), et l'Ogre est inachevé
  (`monstres.md` 6.1).
- **Variante poison** : 600 de poison retire environ 2 points sur un monstre (`monstres.md` 1.7),
  pour 500 or de plus. Moins utile qu'un simple +2 de feu ou de glace.
- **Armure de niveau 4** : mêmes T que le niveau 3 (3 par pièce), seulement +1 C et +1 foudre,
  pour 500 or au lieu de 300.

### 8.3 Trop facile
- **Parade sans coût** : tenir le bouclier bloque 100 % des coups physiques de la moitié avant, sans
  limite de temps, sans coût et sans délai, et fait rater l'attaquant. Avec un bouclier, presque tous
  les coups de face deviennent sans danger. Pas d'endurance, pas de parade cassée.
- **Armure contre les petits monstres** : un ensemble léger complet (niveau 3, 900 or, force 20)
  donne T 9. Les monstres de début frappent en tranchant de 1 à (sous-type + 1) (`monstres.md` 3) :
  ces dégâts tombent à 0. Il ne reste que la blessure (souvent 1 par coup).
- **Dextérité 50 = recharge 0** pour toutes les armes (`STANDARD.SRC:1307`), arcs et gonne compris.
  Après 50, la dextérité ne sert plus au combat (critique plafonné aussi, `PATTACK.SRC:76`).

### 8.4 Trop fort ou mal équilibré
- **Les armes de force écrasent les épées.** À stat égale, le marteau de guerre (5-8) fait 10,5 par
  coup contre 5 pour l'épée de dragon (1-7), au même prix et à la même recharge. La masse (400 or,
  force 20) fait plus (7,5) que l'épée de dragon (1000 or, dex 30). Comme la dextérité accélère
  **toutes** les armes, un héros fort et adroit prend toujours un marteau. Mesuré par le mod :
  19,7 dégâts par seconde au marteau de guerre contre 8,8 à l'épée, à dex 50.
  Les épées gardent deux avantages : toucher plusieurs ennemis et le critique qui met à terre.
- **Lame d'obsidienne contre épée de dragon** : à dex 0, la lame (4,5 en 65 images) fait plus de
  dégâts par seconde que l'épée de dragon (5 en 80 images), pour 200 or de moins.
- **Variante impie** : +3 dégâts **et** vol de vie, au même prix que feu ou glace (+2 seulement).
- **Critique des armes tranchantes** : 15 % des coups (13 % sans le biais du hasard) mettent la cible à terre à dex 50, en plus de la
  mise à terre après 3 coups (`monstres.md` 6.3).

### 8.5 Ce qui va déjà dans le sens « dur mais juste » (à garder)
- Les stats demandées bloquent vraiment l'équipement : on progresse en débloquant des armes.
- Viser le dos ou la tête récompense le placement.
- La visée d'origine dépend de la dextérité : un héros peu adroit tire mal (à réfléchir avec le
  verrouillage de cible de l'étape 3, qui remplacera les deux aides à la visée).
- Le coup qui touche un mur rate : l'endroit où l'on se bat compte.
- Frapper dans le dos coûte de l'Honneur : un choix moral, à garder ou à revoir pour un souls-like.

## 9. Limites de ce relevé
- Durée des animations non relevée : la cadence réelle est la plus longue des deux, recharge ou
  animation. Les dégâts par seconde de la partie 2 sont des moyennes par coup, pas des mesures.
- Les objets de soin, la nourriture, les sorts et les anneaux sont pour les étapes 1c et 1d.
- Le prix de revente et le contenu des boutiques ne sont pas relevés.
- Rien n'a été essayé en jeu.
