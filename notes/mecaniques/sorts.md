# Sorts de SoulFu Mod (étape 1c)

Relevé tiré du code, sans aucun changement du jeu. Chaque valeur cite son fichier et sa ligne,
au commit de `master` `bbf7d6b`. Rien n'a été vérifié en jeu : ce sont des lectures du code.
Une image de jeu = 1/62,5 s (16 ms). Le tableau de la partie 2 se recalcule avec
`outils/calcul_sorts.py`.

## 1. Règles communes

### 1.1 Lancer un sort
- Un sort est une **orbe** que l'on équipe dans une main (`ITEMREG.SRC:142` à `:174`, objet de
  type ITEM). Il faut l'**Intelligence** minimum de l'orbe (10, 20, 30 ou 40 selon le cercle) et
  au moins le coût en mana (`STANDARD.SRC:576`, `GENERIC.SRC:389`). Sinon : bruit d'erreur.
- Sorts simples (projectiles, mur, lianes, chance, carte) : `STANDARD.SpellEffect`
  (`STANDARD.SRC:568`). On peut lancer en marchant ou en sautant. Le sort part après une courte
  charge (`PDELAY.SRC`). Délai entre deux sorts : **30 images fixes** (`STANDARD.SRC:1296`),
  la dextérité ne le raccourcit pas.
- Sorts à cible (hâte, invisibilité, enchantement, pétrification, téléportation...) : on choisit
  la cible avec le curseur (`ENCHANT.SRC`), puis le sort agit.

### 1.2 La puissance (charge)
Charge = 50 + (Intelligence − 10) × 5, au plus 255 (`PDELAY.SRC:28` et `:106`). Elle est
**plafonnée dès 51 d'Intelligence** : au-delà, l'Intelligence ne rend plus les sorts plus forts.

### 1.3 La visée
Projectiles, boules et éclair utilisent la même visée automatique que l'arc (`PDELAY.SRC:37` à
`:66`, voir `armes-armures.md` 3.1) : **la dextérité règle la précision**. À dextérité 0, le sort
part au hasard dans un cône de 45° ; à 50, il vise l'ennemi le plus proche du cône. Un sorcier peu
adroit rate donc souvent.

### 1.4 La mana
- Coût : retiré quand le sort marche (`STANDARD.SRC:578`).
- **Mana bloquée** (« tap ») : certains sorts bloquent en plus une partie de la mana maximum tant que
  leur effet dure (`STANDARD.SRC:579`). Elle ne revient que par Désenchanter (le lanceur annule son
  propre sort, `IDCHANT.SRC:129`), par une super potion de mana (1 point, `ISMANA.SRC:14`) ou par une
  perte de niveau (`WSTATUS.SRC:204`).
- Retour de mana : **1 point** toutes les 1800 − 10 × Int images ; 1800 − 15 × Int pour le Sorcier
  (`MREGEN.SRC:16` et `:18`). Soit 27 s par point à Int 10, 21 s à Int 50 (Sorcier : 17 s).
  Potion de mana : la moitié du maximum (`IMANA.SRC:14`) ; super potion : tout, et débloque 1 point.

### 1.5 Les compagnons invoqués
Nombre maximum de compagnons (morts animés, armes volantes, portails) : somme, sur **tous les joueurs
locaux**, de leur Intelligence ÷ 10, +1 par Soldat ; 0 pour qui a le Badge de Compassion
(`GENERIC.SRC:74` à `:97`). Une version de démonstration (non payante) limite à 1 (`:85`).

## 2. Puissance selon l'Intelligence

| Int | Charge | Projectile magique | Boule de feu ou de glace (rayon) | Éclair (si paré) | Nuage de poison : acide, poison | Chance | +1 mana (autres / Sorcier) |
|---|---|---|---|---|---|---|---|
| 10 | 50 | 1 × (0-2 + 1) | 1 + 1 (0,68) | 2 (0) | 0, 600 | 10 s | 27 s / 26 s |
| 20 | 100 | 2 × (0-2 + 1) | 3 + 1 (1,32) | 4 (1) | 0, 800 | 19 s | 26 s / 24 s |
| 30 | 150 | 3 × (0-2 + 1) | 4 + 1 (1,97) | 5 (2) | 1, 1000 | 29 s | 24 s / 22 s |
| 40 | 200 | 4 × (0-2 + 1) | 6 + 1 (2,62) | 7 (3) | 1, 1200 | 38 s | 22 s / 19 s |
| 50 | 250 | 5 × (0-2 + 1) | 7 + 1 (3,27) | 8 (3) | 2, 1400 | 48 s | 21 s / 17 s |

« a + b » = dégâts + blessure. Sources : `PMISSILE.SRC:17` et `:99`, `PFIRBALL.SRC:130`,
`PICEBALL.SRC:130`, `PZAPPY.SRC:182`, `PPSNBALL.SRC:131` et `PDUST.SRC:99` (taille du nuage
estimée d'après ces deux lignes), `ILUCK.SRC:10`. Les sorts de l'Int 10 ne sont lancés qu'à partir
d'Int 10 : la première ligne est le minimum.

## 3. Les 24 sorts

Coût / bloquée = mana retirée / mana bloquée tant que l'effet dure. Prix en or (`ITEMREG.SRC`).

### 3.1 Cercle 1 (Int 10, 50 or)

| Sort | Coût / bloquée | Effet | Source |
|---|---|---|---|
| Projectile magique | 1 / 0 | Charge ÷ 50 projectiles, chacun 0-2 contondant + 1 blessure que la défense de blessure n'arrête pas. Une porte prend 2 de blessure. Avec 5 d'Honneur ou plus, ne touche pas un ennemi à terre. | `IMISSILE.SRC:11`, `PMISSILE.SRC:80` à `:101` |
| Nuage de poison | 1 / 0 | Boule qui éclate en nuage : poison sur chaque cible touchée (600 à 1400), un peu d'acide à forte Int. Le bouclier ne l'arrête pas. | `PPSNBALL.SRC:131`, `PDUST.SRC:97` |
| Animer les morts | 4 / 2 | Fait se lever un mort-vivant allié (`CZOMBI`). Coûte 25 de Foi ; impossible avec le Badge de Foi. Limité par les compagnons (1.5). | `IANIMATE.SRC:21` à `:47` |
| Lianes | 1 / 0 | Zone 5 devant soi pendant environ 4 s ; un ennemi qui y entre est tenu par des lianes 10 s. | `PDELAY.SRC:75`, `PTANGLE.SRC:1`, `:121`, `:170` |
| Désenchanter | 0 / 0 | Annule un effet sur la cible (hâte, invisibilité, lévitation, déviation, métamorphose, compagnon) ou retire la variante d'un objet porté. Rend la mana (1 à 4) et la débloque ; moitié moins sur un ennemi. | `IDCHANT.SRC:8` à `:129` |
| Poussée | 1 / 0 | Ouvre les coffres, tue les mimiques, casse caisses et tonneaux (10 dégâts). Repousse et met à terre la cible, sans coûter d'Honneur. Recule aussi le lanceur. | `PKNOCK.SRC:145` à `:180` |

### 3.2 Cercle 2 (Int 20, 100 or)

| Sort | Coût / bloquée | Effet | Source |
|---|---|---|---|
| Mur de flammes | 1 / 0 | 8 flammes en ligne, 5 devant soi. Chaque flamme touchée : 1 feu + 1 blessure, **met à terre** et fait brûler, **même bouclier levé**. Un seul mur à la fois. | `PDELAY.SRC:74`, `PFWALL.SRC:66` à `:75`, `IFWALL.SRC` |
| Éclair | 1 / 0 | Trait de foudre rapide : (charge ÷ 32) + 1 foudre, sans blessure ; bouclier levé : charge ÷ 64. | `PZAPPY.SRC:177` à `:184` |
| Téléportation | 1 / 0 | Téléporte le lanceur à l'endroit visé. | `ITPORT.SRC:12` à `:40` |
| Enchantement | 4 / 2 | Donne la variante magique à une arme ou une armure. Sur une potion : potion de vie ou de mana → **super potion**, pour 2 / 1. | `IBRAND.SRC:45`, `:57`, `:90` à `:96` |
| Cartographie | 2 / 0 | Montre les salles de la carte ; +1 Diligence par salle découverte. | `IMAPPING.SRC:27` à `:55` |
| Chance | 1 / 0 | Chance pendant 60 × Int images, pour toute l'équipe (bonus de dégâts des armes et flèches, voir `armes-armures.md` 1.1). Lancée par un ennemi : supprime la chance. | `ILUCK.SRC:5` à `:15` |

### 3.3 Cercle 3 (Int 30, 200 or)

| Sort | Coût / bloquée | Effet | Source |
|---|---|---|---|
| Boule de feu | 2 / 0 | Explose : (charge ÷ 32) feu + 1 blessure sur tout le rayon ; ×3 sur une cible pétrifiée. Au-dessus de 2 dégâts, met à terre sauf bouclier levé. Toute cible touchée (héros compris) voit ses super potions projetées au sol. | `PFIRBALL.SRC:130`, `PEXPLODE.SRC:200` à `:220` |
| Boule de glace | 2 / 0 | Comme la boule de feu, en glace. | `PICEBALL.SRC:130` |
| Lévitation | 6 / 4 | Fait flotter la cible, ou fait voler une arme qui combat seule (compagnon). Effet permanent. | `ILEVITAT.SRC:21` à `:63` |
| Pétrification | 2 / 0 | Change un ennemi en pierre 600 images (10 s). Une cible pétrifiée prend moitié moins de dégâts, ×3 aux explosions, ×4 à la pioche. | `IPETRIFY.SRC:23`, `damage.c:158` |
| Portail | 6 / 4 | Ouvre un portail à l'endroit visé (compagnon). | `IPORTAL.SRC:13` à `:74` |
| Déviation | 4 / 2 | Bulle qui renvoie les projectiles libres. Elle s'use à chaque projectile (moitié moins pour les héros) et se répare doucement ; au-delà de 250 d'usure, elle disparaît. | `IDFLECT.SRC:24`, `DEFLECT.SRC:10`, `PDFLECT.SRC:14` à `:45` |

### 3.4 Cercle 4 (Int 40, 500 or)

| Sort | Coût / bloquée | Effet | Source |
|---|---|---|---|
| Tempête de feu | 3 / 0 | Pluie de boules de feu sur la zone visée : (Int × 5) ÷ 4 boules, une toutes les 4 à 9 images ; chacune 3 feu + 1 blessure et fait brûler. | `IFSTORM.SRC:42`, `PFSTORM.SRC:17`, `:76`, `:125` |
| Hâte | 6 / 4 | La cible compte +25 de Dextérité pour sa vitesse de marche et la vitesse de ses animations (attaques comprises), **sans limite de durée**. La recharge des armes, elle, ne change pas. | `IHASTE.SRC:24`, `charact.c:1269` et `:1442` |
| Invisibilité | 6 / 4 | La cible devient presque transparente, **sans limite de durée**. Les monstres ne la repèrent plus qu'à moins de 15 de distance. | `IINVIS.SRC:27`, `PINVIS.SRC:60`, `runsrc.c:5854` |
| Métamorphose | 6 / 4 | Change la cible en une autre créature, en gardant ses stats. | `IMORPH.SRC:13` à `:68` |
| Marque de feu | 6 / 4 | Donne la variante feu à une arme ou une armure. Sur une créature : explosion 7 feu + 1 blessure (rayon 3,34). | `IBRAND.SRC:48`, `:86` |
| Marque de glace | 6 / 4 | Comme la marque de feu, en glace. | `IBRAND.SRC:48`, `:90` |

## 4. Sorts de départ

`CPLAYER.SRC:1094` à `:1142` : le Sorcier commence avec Projectile magique ou Nuage de poison en
main, deux autres orbes au hasard (cercles 1 et 2), 3 potions de mana. Le Mystique commence avec
Poussée ou Désenchanter. Les autres classes n'ont pas de sort.

## 5. Ce qui est cassé, inutile, trop fort ou trop facile

Rien n'est corrigé ici. Chaque point est une lecture du code, à confirmer en jeu avant d'agir.

### 5.1 Cassé ou suspect
- **Mana bloquée pour toujours** (suspect) : quand la Déviation se brise sous les projectiles
  (`PDFLECT.SRC:34` à `:36`), ou qu'un mort animé ou une arme volante meurt, le drapeau ou le compagnon
  disparaît mais **la mana bloquée n'est pas rendue** : aucun de ces scripts ne touche à `manatap`
  (recherche dans tous les `datadir/*.SRC`). Désenchanter ne peut plus la rendre, puisque l'effet n'existe
  plus. Seules une super potion de mana (1 point) ou une perte de niveau la libèrent. À vérifier en jeu.

### 5.2 Inutile
- **Intelligence au-delà de 51** : la charge est plafonnée (`PDELAY.SRC:31`), les dégâts des sorts ne
  montent plus. Seuls la durée de la Chance, le retour de mana et le nombre de compagnons continuent.
- **Projectile magique** : 0 à 2 dégâts par projectile, quelle que soit l'Intelligence ; seul leur nombre
  monte.
- **Nuage de poison** à faible Intelligence : 600 de poison retirent environ 2 points à un monstre
  (`monstres.md` 1.7), et aucun acide sous Int 30.

### 5.3 Trop fort
- **Hâte et Invisibilité sans durée** : une fois lancées, elles restent jusqu'à Désenchanter. Hâte : +25 de
  Dextérité pour la marche et les animations, pour 6 mana, toute la partie.
  Invisibilité : aucun monstre n'a la vue de l'invisible (seule la prière l'utilise, `IPRAY.SRC`).
- **Mur de flammes** : met à terre à chaque flamme, même bouclier levé, pour 1 mana.
- **Tempête de feu** : à Int 50, environ 62 boules de feu de 3 + 1 pour 3 mana.
- **Enchantement des potions** : 2 mana (dont 1 bloquée) changent une potion à 20 or en super potion à
  100 or, et la super potion de mana débloque ce point. À vérifier : la revente des objets enchantés
  pourrait donner de l'or à volonté.
- **Compagnons à plusieurs** : le maximum additionne l'Intelligence de **tous** les joueurs locaux
  (`GENERIC.SRC:91`). À 4 joueurs, chaque lanceur peut invoquer beaucoup plus que seul. Contraire à la
  règle « à 4, le jeu ne doit pas devenir facile ».

### 5.4 Trop facile ou mal réglé
- **Retour de mana très lent** (27 s par point à Int 10) : un Sorcier dépend presque entièrement des
  potions. C'est plutôt « trop dur », mais pas « juste » : le joueur attend sans rien apprendre.
- **Visée selon la dextérité** : le Sorcier (faible dextérité au départ) rate ses projectiles au hasard.
  Le verrouillage de cible de l'étape 3 devra décider si la visée reste liée à la dextérité.
- **Délai fixe de 30 images** entre deux sorts : la dextérité n'aide pas les lanceurs.

### 5.5 Déjà « dur mais juste » (à garder)
- La mana bloquée rend les effets durables coûteux : on choisit ce qu'on garde.
- L'éclair paré perd presque tout : le bouclier sert aussi contre la magie.
- Animer les morts coûte de la Foi : un vrai choix moral.

## 6. Limites de ce relevé
- Les sorts lancés par les monstres (dragon, sorciers ennemis) ne sont pas relevés : voir `monstres.md`.
- La taille exacte du nuage de poison, le choix des créatures de Métamorphose et le détail des
  portails n'ont pas été suivis jusqu'au bout.
- Rien n'a été essayé en jeu.
