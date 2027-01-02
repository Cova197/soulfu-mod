# Jeu en ligne : étape B, deux joueurs se connectent et se voient bouger

Suite de l'étape A (`notes/technique/serveur.md`). Le serveur dédié décide de tout : chaque joueur lui
envoie ses touches, il fait bouger les héros et renvoie leurs positions à tout le monde. Bibliothèque :
ENet 1.3.18 (licence MIT), copiée telle quelle dans `source/enet/`.

## Essayer sur un PC Windows

Dans le paquet « soulfu-en-ligne-windows » de la vérification de la pull request : `soulfu-serveur.exe`,
`soulfu.exe`, les DLL et **un seul** `datafile.sdf`. Le serveur refuse un jeu qui n'a pas exactement le
même `datafile.sdf` que lui : garder les deux programmes dans le même dossier.

1. Dans une fenêtre de commande ouverte dans ce dossier :

       soulfu-serveur.exe --motdepasse secret

   Windows demande peut-être d'autoriser le programme sur le réseau : accepter pour un réseau privé.
2. Dans une deuxième fenêtre de commande :

       soulfu.exe --rejoindre 127.0.0.1 --motdepasse secret --nom Nomei

3. Dans une troisième :

       soulfu.exe --rejoindre 127.0.0.1 --motdepasse secret --nom Ami --classe 4

Avec deux jeux sur le même PC, mettre le jeu en fenêtre d'abord (réglages), car seule la fenêtre active
reçoit le clavier. Depuis un autre PC du même réseau, remplacer `127.0.0.1` par l'adresse du PC qui fait
tourner le serveur (commande `ipconfig`, ligne « Adresse IPv4 »).

- `--motdepasse` : sans lui, le serveur ne s'ouvre pas au réseau (il tourne seul, comme à l'étape A).
- `--port n` (serveur) ou `--rejoindre adresse:port` (jeu) : 17859 par défaut, en UDP.
- `--classe n` : 0 Soldat, 1 Sorcier, 2 Guérisseuse, 3 G'nome, 4 Elfe, 5 Mystique, 6 D'warfe, 7 Hubbin.
- Le serveur écrit toutes les 10 secondes : joueurs, octets envoyés et reçus par seconde, ping, pertes.

## Ce que fait l'étape B

- **Connexion :** le serveur envoie un défi (16 octets au hasard). Le jeu répond avec le SHA-256 du défi
  et du mot de passe, qui ne passe donc jamais en clair. Même réponse une deuxième fois = refusée, car
  le défi change à chaque connexion.
- **Même version obligatoire :** numéro de version des messages, plus l'empreinte SHA-256 de
  `datafile.sdf`. Autre version = refus avec un message clair dans le jeu.
- **Chaque paquet vérifié :** ENet jette les paquets abîmés (somme de contrôle CRC32) et ceux de plus de
  1 Ko. Ensuite, chaque message doit avoir son type, sa taille exacte, le bon canal, l'état du joueur
  (pas de touches avant le mot de passe) et des valeurs possibles. Au-delà de 10 messages invalides, ou
  de 200 messages en une seconde, le joueur est coupé. 5 secondes pour répondre au défi.
- **Deux canaux :** rapide (touches du joueur 62,5 fois par seconde, positions des héros 31 fois par
  seconde) et garanti (défi, bonjour, bienvenue, arrivée et départ des joueurs, refus).
- **Touches :** le jeu les envoie déjà tournées selon sa caméra. Les appuis sont des compteurs : si un
  paquet se perd, le suivant dit quand même qu'un bouton a été appuyé. Sans touches pendant 0,5 s, le
  héros s'arrête.
- **Même carte :** le serveur tire une graine et la donne à chaque joueur (`MAPGEN.SetupSeed`).
- **Héros :** créés par le script `WRESEAU.CreateHero`, de la même façon sur le serveur (`WSERVEUR`) et
  chez chaque joueur (`WRESEAU`). Chez le joueur, c'est la position reçue qui compte : le jeu fait la
  moitié du chemin à chaque pas, pour rester doux entre deux positions reçues.
- Le serveur commande chaque héros en ligne comme un joueur local (places 1 à 4), avec les touches reçues.

## Mesures (Linux, ce bac à sable, 2 janvier)

Faux joueurs (`notes/tests/bot-reseau.c`) qui parlent exactement comme le jeu ; un qui tourne en carré et
attaque, un qui regarde. Délai et pertes ajoutés par `notes/tests/relais-udp.py` (ping ajouté, gigue de
10 ms, 2 % de paquets jetés dans chaque sens). `bash notes/tests/reseau.sh` refait tout.

| Cas | Serveur envoie | Serveur reçoit | Un joueur reçoit | Positions reçues | Délai touche → mouvement vu |
|---|---|---|---|---|---|
| 2 joueurs, 0 ms | 3,3 Ko/s | 3,6 Ko/s | 1,8 Ko/s | 31,3 par s | 216 ms |
| 2 joueurs, 50 ms, 2 % perdus | 3,2 Ko/s | 3,4 Ko/s | 1,7 Ko/s | 30,7 par s | 261 ms |
| 2 joueurs, 100 ms, 2 % perdus | 3,1 Ko/s | 3,4 Ko/s | 1,7 Ko/s | 30,6 par s | 310 ms |
| 2 joueurs, 200 ms, 2 % perdus | 3,1 Ko/s | 3,3 Ko/s | 1,7 Ko/s | 30,7 par s | 373 ms |
| 4 joueurs, 0 ms | 10,5 Ko/s | 7,2 Ko/s | 2,9 Ko/s | 31,3 par s | - |

- Chaque joueur envoie environ 2 Ko/s (ses touches), quel que soit le nombre de joueurs.
- Le délai « touche → mouvement vu » compte aussi le temps que met le héros à tourner et à repartir
  (élan du jeu) : à 0 ms de ping, c'est déjà 216 ms. Le réseau ajoute à peu près le ping par-dessus.
- Processeur et mémoire du serveur avec 2 ou 4 joueurs : les mêmes qu'à l'étape A (environ 2,5 % d'un
  cœur, 104 Mo), et 62,5 pas par seconde.
- Avec 2 % de paquets perdus, les positions arrivent quand même 30,7 fois par seconde (sur 31,25) :
  un paquet perdu est remplacé par le suivant. ENet ne compte dans « pertes » que les messages garantis.
- Le vrai jeu (Linux, écran virtuel) : rejoint le serveur, charge la ville, son héros bouge au clavier
  (touches Z/Q/S/D ou W/A/S/D selon le clavier), et un faux joueur qui marche se voit bouger à l'écran.
- Sécurité, chaque cas vérifié : mauvais mot de passe refusé, autre `datafile.sdf` refusé, paquets
  abîmés refusés puis joueur coupé, rafale de paquets coupée, et un joueur normal entre ensuite sans
  problème.

## Le jeu seul et l'écran partagé ne changent pas

- Tout ce qui est propre au jeu en ligne ne s'allume qu'avec `--rejoindre` (`reseau_client_actif`).
- Partie de 3000 pas (48 s) avec les mêmes gestes, le même héros et les mêmes monstres, menus coupés
  (pilote `test-meme-partie.py`, gardé hors du dépôt) : positions, vie, hasard et nombre de personnages
  **identiques à chaque pas** entre l'étape A et l'étape B.
- `notes/tests/manettes.sh` à 1, 2 et 4 manettes, avec les détecteurs d'erreurs mémoire : voir la
  pull request.
- `MAPGEN.Setup()` appelle maintenant `MAPGEN.SetupSeed(graine)` avec la même graine qu'avant : même carte.

## Piège trouvé dans le langage des scripts

Une fonction qui se termine par un `if` dont la condition est fausse continue à lire ce qui suit et
exécute n'importe quoi (des milliers de « Invalid variable » dans LOGFILE.TXT, puis un plantage). Mettre
`return 0` à la fin de ces fonctions. Les scripts d'origine ne le font pas, mais ils ont toujours une
instruction après leur dernier `if`.

## Limites de l'étape B (pour les étapes suivantes)

- Tous les joueurs sont dans la salle du serveur. Lancer le serveur dans la ville (par défaut) : dans le
  donjon, chaque jeu ferait encore bouger ses propres monstres, qui ne sont pas encore partagés (étape C).
- Les personnages de la ville bougent chacun de son côté chez chaque joueur (étape C).
- Pas de prédiction : son propre héros bouge avec le délai du ping.
- Pas d'objets, de portes, de changement de salle, de mort ni de sauvegarde en ligne (étape D).
- Rien n'est chiffré : quelqu'un sur le trajet peut lire la partie (pas le mot de passe).
- Pas encore de menu pour rejoindre : la ligne de commande seulement (étape E).

## Pas vérifié

- Un vrai PC Windows, deux PC sur deux connexions différentes, une vraie manette en ligne.
