# Formules : hasard, dégâts, défense, expérience, or (étape 1e)

Relevé tiré du code, sans aucun changement du jeu. Chaque valeur cite son fichier et sa ligne,
au commit de `master` `79b8104`. Rien n'a été vérifié en jeu : ce sont des lectures du code.
Cette page rassemble les formules dispersées dans `monstres.md`, `armes-armures.md`, `sorts.md` et
`stats-classes.md`, et ajoute ce qui manquait : le hasard, l'ordre des calculs, l'invincibilité,
le partage de l'expérience et les prix. Les chances se recalculent avec `outils/calcul_formules.py`,
qui lit la vraie table du jeu.

## 1. Le hasard

- Le jeu ne tire pas ses nombres au hasard à chaque fois : il lit **une table fixe de 4096 octets**
  (`datadir/RANDOM.DAT`, `source/random.c:30` à `:58`), à la suite, en boucle. Chaque valeur de 0 à 255
  y est exactement 16 fois.
- Le point de départ dans la table (la graine) est tiré au lancement du jeu (`gameseed.c:23`,
  `soulfu.c:1030`). Un script peut le fixer (`SYS_RANDOMSEED`, `runsrc.c:2184`) : l'écran de création
  le fait pour les stats du héros (`WSPAWN.SRC:477`), avec une graine parmi 256 seulement.
- Un dé à N faces vaut (octet mod N) + 1 (`random.c:79`). Quand N ne divise pas 256, les petites valeurs
  sortent plus souvent :

| Dé | Valeur la plus fréquente | La moins fréquente |
|---|---|---|
| 1d3 | 33,6 % (le 1) | 33,2 % |
| 1d4 | 25 % | 25 % |
| 1d6 | 16,8 % (1 à 4) | 16,4 % |
| 1d100 | 1,17 % (1 à 56) | 0,78 % (57 à 100) |

Les tests « 1d100 sous un seuil » réussissent donc plus souvent que prévu. Exemple, le critique :

| Dextérité | 10 | 20 | 30 | 40 | 50 |
|---|---|---|---|---|---|
| Chance de critique réelle | 3,5 % | 5,9 % | 9,4 % | 11,7 % | 15,2 % |
| Ce que la formule laisse croire | 3 % | 5 % | 8 % | 10 % | 13 % |

`armes-armures.md` (1.4 et 8.4) donne 13 % au plus : la vraie valeur est **15,2 %**.

## 2. Un coup, dans l'ordre des calculs

Coup d'arme de mêlée d'un héros (`PATTACK.SRC:349` à `:410`, puis `:16` à `:230`, puis `damage.c:83` à `:220`) :

1. **Dé de l'arme** : dégâts entre le minimum et le maximum de l'arme, blessure de même (`I*.SRC:18`).
2. **Variante** : magique +1, feu, glace ou foudre +2 (et le type change), impie +3 et vol de vie,
   sainte +1 blessure, poison 600 (`PATTACK.SRC:355` à `:375`).
3. **Force ÷ 10** ajoutée aux dégâts (`:376`).
4. **Chance** (buff) : 1 chance sur 4 de +1d4 (`:381`).
5. **3e coup du combo** (mod) : dégâts × 1,5 (`:388`).
6. **Le coup touche** : refusé si la cible est derrière l'attaquant (`:50`), ou à terre avec le Badge d'Honneur
   (`:35`). **Paré** : aucun dégât et l'attaquant rate (`:53`).
7. **Tête** : × 2 dégâts et blessure sur Lizzer et Ogre (`:82`). **Pioche** : × 4 sur pierre ou Lurker (`:88`).
8. **Dans le dos** : −5 Honneur ; avec la dague, blessure × 1d3 + dex ÷ 10, mise à terre, −10 Honneur (`:100` à `:122`).
9. **Critique** (chance partie 1) : blessure × 1d3 + dex ÷ 10, mise à terre pour les armes tranchantes (`:124` à `:139`).
   Sur une cible à forte défense de blessure (morts-vivants), c'est le dégât qui est multiplié.
10. **Défense de la cible** (`damage.c:123`) : dégâts − défense du type, jamais sous 0. Défense négative
    (faiblesse) : + |défense|, ou dégâts × 2 si le coup est plus petit. Même chose pour la blessure avec la
    défense de blessure. Les sorts magiques et saints retournent cette défense en faiblesse sur les morts-vivants.
11. **Pétrifié** : dégâts ÷ 2 (`damage.c:158`) ; × 3 aux explosions (`PEXPLODE.SRC:218`).
12. **Retrait** : dégâts puis blessure retirés de la vie ; la blessure bloque aussi autant de vie maximale
    (`damage.c:195` à `:208`).
13. **Réaction** : la cible est invincible **20 images** (`STANDARD.SRC:1381`) ; un monstre est étourdi 60 images
    et tombe après 3 coups rapprochés (`monstres.md` 1.5).

Coéquipiers : un héros ne blesse jamais un autre héros ; un personnage neutre (non monture) ne descend pas
sous la moitié de sa vie (`damage.c:164` à `:190`).

## 3. La défense

- Défense d'un héros = somme des pièces portées : casque, armure, jambières (si la classe les porte),
  et les objets des deux mains (`STANDARD.SRC:531`). Valeurs dans `armes-armures.md` partie 5.
- Une défense de 50 rend insensible à ce type (`monstres.md` 1.3).
- **Aucune armure ne donne de défense de blessure** : chaque coup reçu retire au moins sa blessure.
- La parade arrête tout coup physique venant de la moitié avant (`particle.c:1195`), sans coût.

## 4. L'expérience

- **Donnée par un monstre** : exp de base × d × √d × 0,5, au moins 1 (`monstres.md` 1.8, `STANDARD.SRC:989`).
- **Partage** (`STANDARD.SRC:1339` à `:1354`, `runsrc.c:7596` à `:7612`) : le tueur reçoit la moitié arrondie
  au-dessus, et **chaque personnage d'une autre équipe que le monstre** reçoit l'autre moitié, où qu'il soit.
  Le tueur reçoit donc les deux moitiés. Rien n'est divisé par le nombre de joueurs :

| Monstre à 40 | 1 joueur | 2 joueurs | 4 joueurs |
|---|---|---|---|
| Le tueur | 40 | 40 | 40 |
| Chaque autre joueur | - | 20 | 20 |
| Total distribué | 40 | 60 | 100 |

- **Multiplicateur du héros** : × (min(Int, 50) + 10) ÷ 25, soit × 0,4 à × 2,4 (`experi.c:111`) ;
  Badge de Diligence ÷ 2 (`experi.c:84`) ; un tir d'équipe arrondi à 0 reste 0 (`experi.c:113`).
- **Niveaux** : 100, 250, 700, 1500, 2500, 4000, 5700, 7700, 10000 ; badges demandés dès le niveau 6
  (`stats-classes.md` partie 3). Au passage de niveau, l'expérience repart du seuil atteint : le surplus est perdu
  (`experi.c:124`).

## 5. L'or et les prix

- **Or d'un monstre** : d × (31 à 130) × exp de base × multiplicateur d'or × 0,03 × **nombre de joueurs**,
  1000 au plus (`monstres.md` 1.8).
- **Acheter** : prix du registre (`ITEMREG.SRC`). **Vendre** : moitié du prix ; lingot d'or au prix plein
  (`WSTATUS.SRC:982` à `:994`). Objets à prix négatif : invendables.
- Variantes : magique +200, feu, glace, foudre, poison, saint, impie +500 (`ITEMREG.SRC:38` à `:45`).

## 6. Ce qui est cassé, inutile, trop fort ou trop facile

Rien n'est corrigé ici. Chaque point est une lecture du code, à confirmer en jeu avant d'agir.

### 6.1 Cassé ou suspect
- **Hasard biaisé** : les dés qui ne divisent pas 256 favorisent les petites valeurs (partie 1). Les chances
  « sur 100 » (critique, butin, clé, objets) sont un peu plus hautes que ce que les nombres laissent croire.
- **Hasard prévisible** : une seule table de 4096 octets, la même à chaque partie ; seul le point de départ change.
  Toutes les actions tirent dans la même suite : deux parties avec la même graine et les mêmes gestes donnent
  les mêmes résultats.
- **Graine du héros** : 256 tirages possibles seulement à la création (`WSPAWN.SRC:741`), relançables sans fin.

### 6.2 Trop facile à plusieurs (contraire à la règle « à 4, le défi reste réel »)
- **Expérience** : chaque joueur reçoit la moitié de chaque monstre tué par un autre. À 4, chacun monte presque
  aussi vite que s'il tuait tout lui-même, alors que les monstres ne sont pas plus forts.
- **Or** multiplié par le nombre de joueurs.
- **Compagnons** comptés sur l'Intelligence de tous les joueurs (`sorts.md` 5.3).
- Les monstres, eux, ne gagnent ni vie ni dégâts avec le nombre de joueurs (`monstres.md` 1.2) : seul le choix de
  l'espèce change.

### 6.3 Trop facile ou injuste en général
- **Étourdissement (60 images) plus long que l'invincibilité (20 images)** : on peut enchaîner les coups sur un
  monstre qui ne riposte pas (`monstres.md` 6.3).
- **Blessure qui passe toujours** : contre un héros bien armé, seule la blessure fait mal, et les petites attaques
  rapides deviennent plus dangereuses que les grosses.
- **Surplus d'expérience perdu au passage de niveau** : un gros monstre tué juste avant le seuil ne compte pas en entier.

### 6.4 Déjà « dur mais juste » (à garder)
- Les faiblesses et résistances par type (feu, glace, foudre, acide) récompensent celui qui apprend les ennemis.
- La parade fait rater l'attaquant : un coup paré au bon moment est une ouverture.
- L'invincibilité de 20 images après un coup empêche de mourir d'un seul enchaînement de plusieurs ennemis.

## 7. Limites de ce relevé
- La formule exacte de la vitesse des projectiles des monstres et de leur visée n'est pas relevée.
- Les prix des boutiques en ville (stock, rabais) ne sont pas relevés.
- Rien n'a été essayé en jeu.
