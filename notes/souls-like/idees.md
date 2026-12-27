# Étape 3 : idées souls-like « donjon et dragon », classées

Écrit le 26/12 à partir de l'étape 1 (`notes/mecaniques/`) et du code au commit `c3f756a`.
Aucune idée n'est faite : l'utilisateur en choisit **une**, elle est faite, il la teste, on continue.
Classement : ce qui rapproche le plus le jeu des règles de difficulté (dur mais juste, mort récupérable,
apprendre les ennemis, défi réel à 4), pour un risque et un effort raisonnables.

Rappel des règles qui valent pour toutes les idées : aucune case dans Options 2 pour une règle de combat,
une seule difficulté, chiffres avant/après pour tout changement de difficulté, test par l'utilisateur avant la fusion.

## 1. Verrouillage de cible (idée demandée en premier)
- **Existe** : deux aides à la visée qui tournent le héros vers l'ennemi le plus proche devant lui,
  seulement pendant un coup (mêlée : portée 8, cône de 60° de chaque côté ; distance : portée 16),
  avec deux cases dans Options 2 (`source/charact.c:1152` à `:1215`, `:2222`). Une caméra par joueur en
  écran scindé (`splitscreen.c`), des barres de vie dessinées au-dessus des ennemis (`healthbar.c`).
- **Manque** : un bouton pour verrouiller et déverrouiller, un moyen de passer à la cible suivante
  (stick droit poussé de côté, ou molette), le héros qui reste tourné vers sa cible pendant tous ses coups
  (mêlée, arc, gonne, sorts visés), une marque visible sur la cible, la caméra qui garde la cible à l'écran
  quand le joueur a sa propre vue, la fin du verrouillage si la cible meurt, s'éloigne trop ou disparaît.
- **Remplace** les deux aides à la visée : leurs deux cases disparaissent d'Options 2. Comme demandé dans la
  mission, l'annulation d'attaque et l'attaque mémorisée deviennent toujours actives, sans case.
- **Risque** : moyen. Le moteur C change (commandes, personnages, caméra) ; il faut un 12e bouton par joueur
  et ses octets dans `CONFIG.DAT` (les octets 384 à 2383 sont libres). Le héros n'a pas d'animation de pas
  de côté : en marchant verrouillé, il marchera de face ou de dos vers sa cible.
- **À plusieurs** : chaque joueur verrouille sa propre cible. Avec l'écran scindé coupé, la caméra est
  commune : elle ne tourne pas vers les cibles, seul le héros se tourne. Ne rend pas le jeu plus facile à 4 :
  les monstres ne changent pas, et viser juste remplace l'aide automatique qui visait déjà.
- **Effort** : moyen.

## 2. Âmes à récupérer après la mort
- **Existe** : mourir en donjon fait perdre la moitié des niveaux, 5 points de stats par niveau perdu et
  jusqu'à 8 objets, sans rien à récupérer (`notes/mecaniques/stats-classes.md` partie 4). La Coupe de
  Wunnup évite la perte (100 de Courage).
- **Manque** : à la mort, une tache laissée sur place qui garde ce qui est perdu (expérience, or), reprise en
  la touchant ; perdue pour de bon si on meurt encore avant de la reprendre.
- **Risque** : moyen. Il faut que la tache survive au changement de salle et à la sauvegarde.
  Change le prix de la mort : chiffres avant/après obligatoires.
- **À plusieurs** : une tache par joueur ; un coéquipier peut protéger le chemin du retour.
- **Effort** : moyen.

## 3. Endurance et posture (fin de l'étourdissement sans fin)
- **Existe** : chaque coup étourdit un monstre 60 images alors qu'une épée recharge en 52 à 65 images ; un
  joueur qui frappe en rythme garde le monstre étourdi sans fin (`monstres.md` 6.3). La parade est gratuite
  et sans limite (`armes-armures.md` 4). Rien ne s'use quand on frappe, pare, court ou saute.
- **Manque** : une jauge d'endurance par héros (affichée comme la faim), dépensée par les coups, la parade,
  la course et le saut ; pour les monstres, une « posture » qui casse après plusieurs coups au lieu d'un
  étourdissement à chaque coup.
- **Risque** : élevé pour l'équilibre (touche toutes les armes et tous les monstres).
- **À plusieurs** : règle la moitié du problème à 4 (un monstre ne reste plus figé sous 4 joueurs).
- **Effort** : moyen à gros.

## 4. Attaques ennemies lisibles
- **Existe** : les monstres au contact blessent en touchant, sans geste avant (`monstres.md` 6.3). Le Wuff se
  ramasse avant de bondir et la Medusa ne pétrifie que si on la regarde : ce sont les bons exemples (6.5).
  Le flash et la micro-pause des coups existent déjà (`damage.c`).
- **Manque** : un signal court et visible avant chaque coup dangereux (geste, éclat ou son), le même pour un
  même monstre, et un vrai coup porté seulement après ce signal.
- **Risque** : moyen (35 scripts de monstres à revoir un par un).
- **À plusieurs** : le signal se voit dans toutes les vues.
- **Effort** : gros (monstre par monstre), mais faisable par lots.

## 5. Esquive (roulade avec un court instant d'invulnérabilité)
- **Existe** : saut et double saut (dextérité > 29, `IJUMP.SRC`), 20 images d'invincibilité après un coup
  reçu, l'outil qui a déjà ajouté 224 images d'animation (`tools/anim/make.py`).
- **Manque** : l'action, son animation, ses images d'invulnérabilité, un bouton.
- **Risque** : moyen à élevé (nouvelle animation, invulnérabilité à doser). Va avec l'endurance (idée 3).
- **À plusieurs** : identique pour chacun.
- **Effort** : moyen.

## 6. Défi réel à plusieurs
- **Existe** : à plusieurs, chaque joueur reçoit la moitié de l'expérience de chaque monstre et l'or est
  multiplié par le nombre de joueurs ; les monstres ne changent pas (`formules.md` 6.2).
- **Manque** : des monstres plus nombreux ou plus résistants selon le nombre de joueurs, et un partage de
  l'expérience qui ne donne pas plus au total à 4.
- **Risque** : moyen ; c'est un changement de difficulté (chiffres avant/après).
- **Effort** : petit à moyen.

## 7. Feu de camp
- **Existe** : sauvegarde en ville (`WSAVE.SRC`), portes qui refont des monstres sans fin dans l'Abysse.
- **Manque** : un point de repos dans le donjon qui soigne, sauvegarde, sert de point de retour et refait
  les monstres des salles déjà vidées.
- **Risque** : élevé (génération des cartes, apparition des monstres).
- **Effort** : gros.

## 8. Boss à apprendre
- **Existe** : salles de boss et monstres à valeurs fixes (dragons, Noggindorf, `monstres.md` 4 et 5.2) ;
  la plongée du dragon est imparable et met à terre.
- **Manque** : des phases, des attaques annoncées, une arène. Mieux après l'idée 4 (attaques lisibles).
- **Risque** : moyen, boss par boss.
- **Effort** : gros.

## 9. Jets de dés et classes façon D&D
- **Existe** : une table de hasard fixe et biaisée (`formules.md` 1), un critique sur 1d100, 8 classes.
- **Manque** : des jets visibles (toucher, sauvegarde contre le poison), des capacités de classe par niveau.
- **Risque** : élevé, change presque tous les calculs.
- **Effort** : gros.

## Recommandation
Commencer par l'idée 1, le verrouillage de cible, comme prévu dans la mission : elle rend les commandes plus
précises (« dur mais juste »), remplace deux cases de confort qui faisaient le travail à la place du joueur,
et sert ensuite à l'esquive, à l'endurance et aux boss.
