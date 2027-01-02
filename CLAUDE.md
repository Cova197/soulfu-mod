# Projet SoulFu : notes pour Claude

## À LIRE EN PREMIER : ne pas détruire le travail des autres sessions
Plusieurs sessions de Claude travaillent sur ce jeu, sans se voir. GitHub est la seule référence : le PC et le .patch ne sont que des copies.

**Avant de modifier**
1. `git fetch origin`, puis regarder les branches et les pull requests ouvertes. Partir de la plus récente qui contient tout, pas forcément de `master`.
2. Lire la fin de ce fichier et, si le PC est accessible, `SoulFu-Projet\CLAUDE.md` et `SoulFu-Projet\VERSION.txt`.
3. Le PC contient quelque chose qui n'est pas sur GitHub ? Le mettre d'abord sur GitHub, dans un commit à part.
4. Ne jamais repartir d'une copie gardée d'une conversation ancienne, même la sienne, sans refaire l'étape 1.

**Avant d'envoyer sur GitHub**
5. Refaire `git fetch`. Si la branche a avancé, réunir les deux travaux (`git merge`). Jamais `push --force`, jamais de branche d'une autre session supprimée.
6. En cas de conflit, garder les deux fonctions. Si c'est impossible, demander à l'utilisateur.
7. Relire `git diff` contre le point de départ : aucune ligne d'une autre session ne doit disparaître sans raison.

**Avant de livrer sur le PC**
8. Relister `SoulFu-Mod` juste avant, et comparer `soulfu.exe` et `datafile.sdf` à `VERSION.txt` (taille et sha256). S'ils diffèrent, une autre session est passée : retour à l'étape 3.
9. Copier la version en place dans `SoulFu-Projet\sauvegarde-<nom>` (nouveau nom, ne jamais écraser une sauvegarde).
10. Écrire avec `expectedMtimeMs`, jamais `force`. Fichier verrouillé = le jeu est ouvert : livrer l'exe sous un autre nom et le dire.
11. Livrer `soulfu.exe` et `datafile.sdf` ensemble, faits du même commit déjà envoyé sur GitHub, puis mettre à jour `VERSION.txt`.
12. `CLAUDE.md` : ajouter à la fin, sans réécrire ni effacer les notes des autres.

**Numéros déjà pris** (compléter en en prenant un nouveau)
- CONFIG.DAT : 92 combo, 94 sprint, 96 tampon, 103-104 caméra et curseur, 105 V-Sync, 106 images/s, 107 volume, 108 muet, 109 impact, 110 visée, 111 annulation, 233 écran scindé, 234 mouvement lissé, 235 barre de vie, 236 caméra à la souris, 242 jauge de faim, 243 attraper/lancer. Par joueur (256+32×joueur) : +29 à +31 sprint — ce bloc de 32 octets est maintenant complètement plein, aucune place par joueur restante sans l'agrandir. Réserve globale 244-255 : complètement prise (3 octets par joueur, touche/bouton « Attraper »). Plus aucun octet libre dans CONFIG.DAT sans agrandir le fichier (384 octets actuellement). À éviter : 91, 93, 95, 97 (valent 1 d'origine).
- Appels SYS_ : 231 KEYNAME, 232 COMBO, 233 PADCURSOR, 234 SERVEUR (serveur dédié seulement), 235 RESEAU (jeu en ligne, côté joueur). Actions d'animation : 64 à 72. Touches : 500 à 504 (souris).
- PLAYER_DEVICE_BUTTON (bouton de joueur, 0 à MAX-1) : 0 à 9 déjà utilisés (9 = sprint), 10 = attraper (`PLAYER_DEVICE_BUTTON_GRAB`), `MAX_PLAYER_DEVICE_BUTTON` = 11. `PLAYER_DEVICE_BUTTON_PAGE` vaut 11 (pseudo-code pour SYS_LOCALPLAYERINPUT seulement, pas une vraie case) : ne pas lui redonner la valeur d'une vraie case.
- PLAYER.DDD et PLAYERSM.DDD sont binaires, git ne sait pas les réunir : les refaire avec `tools/anim/make.py`.

## Objectif
Améliorer le **gameplay** et les **graphismes** de SoulFu (jeu d'enfance), sans dénaturer son style.
La traduction n'est pas prioritaire.

## Version et fichiers
- Dépôt : github.com/Cova197/soulfu-mod (public), branche `master`. Issu de github.com/soulfu-dev/soulfu, commit ac68403.
- Les dossiers `sauvegarde-...` et `SoulFu-Projet` cités plus bas sont sur le PC de l'utilisateur, pas dans le dépôt.
- L'utilisateur parle français et ne code pas sans IA : expliquer simplement, répondre en français.

## Travailler depuis GitHub
- Cloner avec les outils : `git submodule update --init ssc sdp slc` (les autres sous-modules ne servent pas).
- Une branche par demande, puis une pull request : ne pas pousser sur `master` sans accord.
- Chaque ajout sur `master` lance `.github/workflows/nightly.yml`, qui fabrique la version Windows et la met dans Releases, « Latest ».
- Version stable pour les joueurs : mettre à jour `notes/RELEASE.md`, puis pousser un tag `v1.1`, `v1.2`... (`release.yml` publie la version, les liens du README ne changent pas). Seulement si l'utilisateur le demande.
- Garder intacts WSPLASH.SRC, WMAIN.SRC, WMONEY.SRC et Manual.htm (demande de l'auteur dans le manuel). README.md (anglais) et LISEZMOI.md (français) disent la même chose : changer les deux.
- L'exe Windows se teste avec wine : `env -i PATH=$PATH HOME=/tmp/wh DISPLAY=:99 LANG=C.UTF-8 SDL_AUDIODRIVER=dummy /usr/lib/wine/wine64 soulfu.exe`.
- Compiler sous Linux : `make`. Supprimer d'abord `datadir/*.RUN` si un script a changé.
- Avant chaque commit : `python3 notes/tests/verifier.py`. Plusieurs manettes sans matériel : `notes/tests/manettes.sh`.
- Essayer sur écran virtuel : `notes/tests/ecran.sh`. Pilotes de test dans `notes/tests/` : à appliquer sur une COPIE, jamais dans un commit.
- Difficulté : **une seule, exigeante, pour tout le monde** (règle de l'utilisateur du 25/12, elle remplace « garder la difficulté »). Jamais de mode facile, de choix de difficulté ni de case qui adoucit le jeu. Les règles de combat n'ont pas de case ; Options 2 garde seulement le confort (affichage, son, caméra, commandes), en français et en anglais. Détail dans « Règles de difficulté » à la fin de ce fichier. Pas de secousse de caméra (écran partagé).
- Noter chaque modification à la fin de ce fichier. Ne jamais dire « testé » pour ce qui ne l'a pas été.

## Repères dans le code
- datadir/*.SRC : scripts du jeu (C* personnages, I* objets, P* particules, W* fenêtres)
- source/ : moteur en C (rendu : render.c, display.c ; personnages : charact.c)
- Faim : quantité au départ dans CPLAYER.SRC ; nourriture dans IFOOD, IMEAT, IFISH, ICOOKIE, IPORC ;
  dégâts de faim dans source/charact.c (vers la ligne 2230)
- Compilation : common.mk (ssc compile les scripts, sdp assemble datafile.sdf)

## État des vérifications
- Les outils de données (slc, sdp, ssc) compilent.
- soulfu.exe (Windows 64 bits) compilé sans modification le 2026-12-24 ; lancement validé par l'utilisateur sur son PC.
- Un script modifié n'a pas encore été réinjecté dans datafile.sdf.

## Règles de travail
1. Une seule modification à la fois.
2. Toujours sur la copie de travail, avec la liste des fichiers changés.
3. Dire clairement ce qui a été vérifié et ce qui reste à tester en jeu.
4. Préférer les scripts au moteur quand c'est possible.
5. Sonnet pour les petites tâches ; Opus pour les plans, le rendu, l'IA et les plantages.
6. Licence : GPL v3 (license.txt). Le manuel d'origine demande aussi de garder intacts l'écran titre,
   le menu principal, la fenêtre "Be Nice" et son système, avec distribution non commerciale.

## Modèle de demande
- Ce que j'observe :
- Ce que je voudrais :
- Où (salle, personnage, objet) :
- Capture d'écran si possible :

## Journal (une ligne par modification testée)
| Date | Modification | Fichiers | Résultat en jeu |
|---|---|---|---|
| 2026-12-24 | Mise en place des notes | CLAUDE.md | - |
| 2026-12-24 | Test de départ de SoulFu-latest | aucun | Version validée |
| 2026-12-24 | Compilation d'essai, aucun changement du jeu | SoulFu-Mod/soulfu.exe | Fonctionne très bien |
| 2026-12-24 | Projet déplacé dans "projet soulfu" | CLAUDE.md | - |

## Compilation
apt install mingw-w64 cmake ; packaging/setup_win64_sysroot.sh (si downloads.xiph.org est bloqué,
prendre libogg et libvorbis sur github.com/xiph) ; make -f Makefile.mingw64 soulfu.exe

## Curseur "Mouse" (sensibilité caméra souris), 2026-12-24 : À TESTER
- Menu des réglages ; milieu = vitesse d'origine ; de 0,25x à 3x. Octet 103 de CONFIG.DAT.
- Fichiers : source/input.c, datadir/WSETTING.SRC (voir camera-souris.patch, qui contient les modifications du code).
- Construire : make -f Makefile.mingw64 (soulfu.exe + datafile.sdf).
- La reconstruction de datafile.sdf est fiable : les seuls écarts avec l'officiel sont des adresses remplies au lancement.
- Plus tard : multijoueur à 4 manettes (4 joueurs locaux prévus par le moteur ; caméra commune).

### Mise à jour (14:56) : À TESTER
- "Mouse" renommé "Camera" (vu par l'utilisateur ; effet sur la rotation à confirmer).
- Nouveau curseur "Cursor" (octet 104) : vitesse de la flèche, en plein écran seulement (en fenêtre, c'est le pointeur Windows).
- Demande de l'utilisateur : pouvoir régler les paramètres habituels des jeux.
- 14:59 : curseurs Camera et Cursor confirmés "ça fonctionne" par l'utilisateur.

## Lots de réglages proposés
A souris/caméra (axe vertical inversé, vitesse du zoom) ; B affichage (V-Sync, images/s, sans redémarrage) ;
C son (volume général, muet en arrière-plan) ; D manette (stick droit, zone morte, sensibilité) ;
E confort (valeurs par défaut, onglets). Ordre conseillé : A, C, puis D (avec Opus).

## Options 2 : affichage et son (lots B et C, 24/12)
- Bouton "More" dans Settings : V-Sync, Show FPS, Mute in background, Master, Back.
- Plein écran/fenêtre et taille d'écran appliqués sans redémarrer.
- Octets CONFIG.DAT : 105 vsync, 106 FPS, 107 volume général, 108 muet en arrière-plan.
- Vérifié sur écran virtuel Linux : pages de réglages, case Show FPS, compteur, bouton Back.
- À tester sur le PC : V-Sync, muet en arrière-plan, volume Master, changement de mode à chaud.
- Version précédente (caméra/curseur) : SoulFu-Projet\sauvegarde-camera\

## Gameplay : impact des coups (24/12)
- Micro-pause (4 images de jeu) de la cible et de l'attaquant au corps à corps, flash de la cible (10 images). Pas de secousse caméra (écran partagé, demandé).
- Case "Hit impact" dans Options 2 (octet 109 : 0 = activé, 1 = coupé). Réglages : HIT_FREEZE_TIME / HIT_FLASH_TIME dans source/damage.c.
- Pas testé en combat dans le cloud : à juger sur le PC.
- Version précédente : SoulFu-Projet\sauvegarde-options\
- Suite choisie : 3 (aide à la visée, Sonnet), puis 4 (annuler la fin d'une attaque, Opus).

## Gameplay : aide à la visée (24/12)
- Pendant une attaque au corps à corps, le personnage du joueur pivote vers l'ennemi le plus proche devant lui (portée 8, cône de 60° de chaque côté). Coupée si le joueur dirige à plus de 90° de la cible. Arcs et sorts non concernés.
- Case "Aim assist" dans Options 2 (octet 110 : 0 = activée, 1 = coupée). Réglages AIM_* dans source/charact.c.
- Pas testée en combat dans le cloud.

## Gameplay : annuler la fin d'une attaque (24/12, Opus)
- Après le coup (CANCEL_DELAY = 10 images de jeu, source/charact.c), un joueur peut sauter (au sol) ou lever le bouclier (main gauche) sans attendre la fin de l'animation. La lame cesse alors de blesser. Réattaquer attend toujours le rechargement de l'arme.
- Case "Attack cancel" dans Options 2 (octet 111 : 0 = activé, 1 = coupé).
- Testé en vraie partie (Linux, écran virtuel) avec un ennemi : épée courte, grande épée, dague, masse. Saut/parade à l'image 17 au lieu de 26 environ quand le coup touche.
- Le même test a confirmé Hit impact et Aim assist en combat.
- test-combat.py : pilote de test à appliquer sur une COPIE de source/charact.c, jamais sur la version livrée.
- S1 (visée des sorts) : rien à faire, PDELAY.SRC vise déjà (précision selon dextérité). Choix de l'utilisateur : ne rien changer aux sorts, arcs, gonne.
- Version précédente : SoulFu-Projet\sauvegarde-visee\

## 24/12 - Tampon d'attaque (input buffering)
- charact.c : `attack_buffer[perso][bouton]`, `ATTACK_BUFFER_TIME` = 18 images de jeu, comptées depuis l'appui. Armes de mêlée seulement (objets 136 à 231), joueurs locaux seulement.
- Le jeu gardait déjà l'appui tant que la touche était maintenue ; le tampon ajoute l'appui bref relâché trop tôt.
- Le temps de rechargement n'est pas modifié. Seul le dernier bouton appuyé est retenu (un bouclier après une attaque annule l'attaque en attente).
- Réglage : CONFIG.DAT octet 96 (1 = désactivé), case "Attack buffer" dans Options 2. L'octet 97 vaut 1 d'origine : ne pas l'utiliser pour ce genre de case.
- Testé sur écran virtuel (Linux) avec épée courte, grande épée et masse. Version Windows compilée mais pas lancée.
- test-tampon.py : pilote de test, à appliquer sur une COPIE de source/charact.c. Le menu refuse de lancer une partie si aucun clavier n'est réglé (octet 279 = 1).
- Compilation : si WSETTING.RUN est plus récent que le .SRC, le menu n'est pas recompilé. Supprimer le .RUN.
- Version précédente : sauvegarde-annulation.

## 24/12 - Salle d'entraînement
- Accès : Jeu Local, écran du personnage, bouton "Salle d'entraînement" (WLEAVE.SRC). Carte à une seule salle (ARENA000), `MAPGEN.TrainingSetup()`. `MAPGEN.IsTraining()` = la carte n'a qu'une salle.
- WTRAIN.SRC : menu (F1), pages armes / sorts / ennemis / héros, compteur de dégâts (lit puis remet à 250 les points de vie du mannequin). `Text(français, anglais)` choisit la langue.
- CDUMMY.SRC : mannequin (modèle du golem), ne frappe pas, ne recule pas.
- En entraînement : pas de sauvegarde (WFADER), pas de meilleurs scores (WHISCORE), pas de vagues de monstres (PSPAWN).
- Langage des scripts : ne pas nommer une variable comme une constante de DEFINE.TXT (FRENCH, ENGLISH...), elle est remplacée sans message d'erreur.
- Testé sur écran virtuel (Linux) avec le datafile.sdf livré, à un joueur. Version Windows pas lancée.
- Le .patch contient maintenant aussi les scripts datadir. Version précédente : sauvegarde-tampon.

## 24/12 : course (sprint) et nouveau menu Contrôles
- Sprint : touche à maintenir, `character_is_sprinting()` dans charact.c. Compte comme +25 en dextérité pendant ACTION_WALK seulement (même effet que la Hâte, ne se cumule pas avec elle). Marche aussi sur une monture. Case « Sprint » dans Options 2 = octet 94 de CONFIG.DAT (0 = activé). Ne pas prendre les octets 91, 93, 95, 97 : ils valent 1 par défaut.
- 10e touche par joueur (`PLAYER_DEVICE_BUTTON_SPRINT` = 9). CONFIG.DAT, à partir de 256+32×joueur : clavier +29/+30, manette +31. Vide dans un ancien fichier = Maj gauche (joueur 1) ou Maj droite (joueur 2).
- Boutons de souris = touches de codes 500 à 504 (`KEY_MOUSE_FIRST`). Un clic sur une fenêtre du jeu n'attaque pas. Un bouton assigné ne tourne plus la caméra.
- `SYS_KEYNAME` (231) : nom lisible d'une touche, `input_key_name()` dans input.c.
- WCONTROL.SRC réécrit : une seule fenêtre pour les 4 joueurs. WSTART utilise `WCONTROL.LoadBindings()`.
- Piège du langage de script : `return row+5` renvoie `row`. Toujours mettre des parenthèses : `return (row+5)`.
- Piège : SYS_CURSORLASTPOS n'est juste qu'après WindowBorder.
- Testé sur écran virtuel à 1 et 2 joueurs (clavier et souris) : marche 0,25, course 0,35 par image. Pas testé : manette, monture, clavier AZERTY, exe Windows.
- Version d'avant : `sauvegarde-entrainement`.

## 24/12 : combo d'attaque
- `attack_combo_start()` / `attack_combo_update()` dans charact.c, tableaux `combo_*` dans damage.c. Joueurs locaux, armes de mêlée 136-231, au sol seulement. Option « Attack combo » = octet 92 de CONFIG.DAT (0 = activé).
- Coup suivant si le coup a touché ET si on a réappuyé, au plus 30 images après la recharge (`COMBO_WINDOW`). Bouton maintenu = pas de combo.
- Mouvements : habituel, puis estoc (ou tranche pour les armes d'estoc), puis coup lourd. 3e coup : dégâts x1,5 et poussée (PATTACK.SRC), recharge x1,5 (`COMBO_MIN_CYCLE` = 22 pour les héros rapides).
- `SYS_COMBO` (232) : Get = 3e coup en cours, Set = le coup a touché.
- Dégâts par seconde mesurés sur le mannequin, combo / sans : épée dex 0 3,35/2,90, dex 25 6,0/5,3, dex 50 8,8/8,6 ; dague dex 0 2,5/2,1 ; marteau de guerre dex 0 5,9/5,4, dex 50 19,7/19,7.
- Pas testé : exe Windows, deux joueurs. Version d'avant : `sauvegarde-course`.

## 24/12 : version 1.0 publique
- WMAIN.SRC remis à l'identique : WCONTROL garde seulement la première des 4 fenêtres ouvertes par le menu.
- SAVELOG.TXT va dans `.soulfu` (`open_savelog()`), sinon plantage à la sauvegarde si le dossier du jeu est protégé.
- Installateur : pour l'utilisateur seul, dans AppData\\Local\\Programs\\SoulFu Mod. Joueur 1 au clavier par défaut (octet 279 de CONFIG.DAT).
- Exe Windows testé avec wine : menus, contrôles souris, entraînement, combo, sauvegarde. Pas testé : manette, installateur sur un vrai Windows.

## 24/12 : réanimation après la mort
- Bug : quand tous les joueurs sont morts, WFADER cache la flèche, et `input_mouse_key()` (input.c) ignorait tout clic quand la flèche est cachée. Un joueur qui attaque à la souris restait bloqué sur l'écran noir ; seules les touches d'action du clavier le ranimaient. Corrigé, aussi pour la partie normale.
- Salle d'entraînement : retour automatique après 60 images (`TRAINING_RESPAWN_TIME`, WSTATUS.SRC), sans écran noir, sans perte de niveaux ni d'objets, invincible 120 images.
- Testé sur écran virtuel (Linux), à un joueur : bug reproduit avec l'ancienne version, puis 3 morts de suite en entraînement et une mort en ville ranimée au clic. Pas testé : exe Windows, deux joueurs.
- Pour tester : le jeu lit $HOME/.soulfu/CONFIG.DAT ; octet 279 = 1 (clavier), 72 = 0 (fenêtre).
- Version d'avant : `sauvegarde-combo`.

## 24/12 : mouvement lissé et caméra régulière
- source/smooth.c : le jeu calcule toujours 62,5 fois par seconde ; l'affichage mélange les 2 derniers calculs (personnages, os, ombres, particules, caméra), puis remet les vraies valeurs. Collisions, dégâts et scripts ne sont pas touchés. Retard d'affichage : 16 ms au plus.
- Caméra : 2 pas par calcul, quel que soit l'écran (avant : 1 pas de plus par image affichée). Vitesse proche de celle d'un écran 60 Hz.
- common.c : `main_timer_fraction`, temps plus précis que la milliseconde.
- Case "Smooth motion" dans Options 2 = octet 112 de CONFIG.DAT (0 = activé). Désactivé = ancien affichage et ancienne caméra.
- Un objet créé dans un emplacement déjà utilisé doit appeler `smooth_forget_character()` ou `smooth_forget_particle()` (fait dans object.c). Déplacement de plus de 5 en un calcul = téléportation, pas de mélange.
- Mesuré sous Linux en marche continue : images où le personnage est figé, 47 % avant et 0 % après (environ 115 images/s) ; à 60, sauts doubles 3,2 % avant et 0 % après. Valeurs réelles bien remises à chaque image contrôlée (entraînement, attaques, ville).
- Exe Windows testé avec wine : menu, entraînement, marche, attaques. Pas testé : vrai écran rapide, V-Sync, manette, plusieurs joueurs, monture, changement de salle.
- Version d'avant : `sauvegarde-reanimation`.
- Suite prévue : barre de vie des ennemis touchés, signal avant les coups lourds, transitions d'animation, objets rapides.

## 24/12 : animations de course et de combo (réunies avec la réanimation et le mouvement lissé)
- Branche GitHub `animations` : tout le code, réanimation et mouvement lissé compris. **Repartir de cette branche** (ou du .patch, qui ne contient pas PLAYER.DDD, PLAYERSM.DDD ni CONFIG.DAT) avant toute nouvelle livraison, sinon les animations disparaissent.
- 224 nouvelles images à la fin de PLAYER.DDD et PLAYERSM.DDD (actions 64 à 72), faites par `tools/anim/make.py datadir` à partir des poses de `tools/anim/moves.py`. On peut le relancer : il remplace ses images.
- 64 course ; 65/66 coupe ; 67/68 fente (dague, épée courte) ; 69/70 revers ; 71/72 saut et coup écrasant (droite/gauche).
- charact.c : `character_animation()` choisit les images à montrer. Les scripts voient toujours ACTION_WALK, ACTION_SLASH_RIGHT... Option combo coupée = anciennes animations.
- Portée identique aux anciens coups (`same_reach()`). Mesuré sur mannequin et rat : chaque coup touche, à 4, 4,7 et 5,2 de distance comme avant ; dagues : rien à 4,7, comme avant.
- Vérifié pose par pose : soldat, sorcier en robe, petit modèle. Exe Windows testé avec wine en combat. Pas testé : main gauche en jeu, plusieurs joueurs, manette.
- Version d'avant : `sauvegarde-lissage`.

## 24/12 : barre de vie des ennemis touchés
- source/healthbar.c, appelé par `damage_character()` (coup reçu), la boucle principale (mise à jour, dessin) et object.c (nouvel ennemi).
- Équipes TEAM_MONSTER et TEAM_EVIL seulement. Affichée 180 images après le dernier coup. Partie pâle = vie qui vient d'être perdue. Verte si empoisonné. Cachée si la vie est pleine (donc jamais sur le mannequin) ou si l'ennemi est presque invisible.
- Case "Enemy health" dans Options 2 = octet 116 de CONFIG.DAT (0 = activé).
- Testé sous Linux : rat, ogre, porc (vrais coups d'épée avec les nouvelles animations). Pas testé : plusieurs joueurs, manette, boss.
- Basé sur la branche GitHub `animations` (7b21edf). Le curseur manette a été réuni ensuite (section suivante).
- Version d'avant : `sauvegarde-animations`.

## 24/12 : curseur à la manette, et tout réuni dans un seul jeu
- Code venu de la discussion « Bug réanimation salle d'entraînement », réuni avec les animations et la barre de vie. source/input.c.
- Stick droit = curseur, vitesse du réglage « curseur » (octet 104). Il tourne aussi la caméra, qui est sur ce stick d'origine.
- Bouton de la main gauche (bouclier) = clic quand le curseur est sur un menu, sinon bouclier comme avant.
- Corrigé en réunissant : le contrôle de la vraie souris (toutes les 16 images) relâchait le clic de la manette, une réglette ne pouvait pas être tenue (`mouse_joystick_player`).
- Testé sous Linux avec une manette virtuelle SDL (vrais signaux) : menu principal, salle, onglets, cases, réglette, combat, barres de vie. Exe Windows testé avec wine : menus et salle. Pas testé : vraie manette, plusieurs joueurs.
- Il n'y a plus qu'un jeu : `SoulFu-Mod\soulfu.exe` + `datafile.sdf`. Aucune autre discussion n'a de code en attente à cette date.
- Version d'avant : `sauvegarde-barre-de-vie`.

## 24/12 : manettes refaites (la DualSense de l'utilisateur ne marchait pas)
- L'utilisateur joue avec une **DualSense (PS5)**. Le jeu lisait les axes dans l'ordre Xbox : L2 au repos tirait le curseur, le stick droit était pris pour une gâchette.
- source/gamepad.c (inclus par input.c) : lecture par SDL_GameController, mêmes numéros pour toutes les marques. 1-4 croix/rond/carré/triangle, 5 Create, 7 Options, 8 L3, 9 R3, 10 L1, 11 R1, 20-23 croix directionnelle, 24-25-27-28 stick droit, 26 L2, 29 R2. Une manette inconnue de SDL passe encore par les événements joystick (sans curseur).
- Stick droit : curseur dans les menus, caméra en jeu, jamais les deux. R3 inverse. Une fenêtre qui a besoin du curseur en jeu appelle `SystemSet(SYS_PADCURSOR, 0, 0, TRUE)` (233) à chaque image. Vitesse en secondes, pas en images.
- Croix clique sur un menu, sinon garde son action. Options = Echap, Create = F1 (si ces boutons ne sont pas assignés).
- Course : R1 par défaut. Maintenir, ou appui court pour courir jusqu'à ce que le stick soit lâché.
- CONFIG.DAT : l'octet course manette (+31) vaut maintenant bouton+128. Plus petit que 128 = ancien réglage, remplacé par les boutons par défaut.
- Testé sous Linux avec une fausse DualSense (mêmes axes) : menus, Contrôles, réassignation, salle, course, caméra, pause, inventaire. Exe Windows testé avec wine au clavier et à la souris. Pas testé : vraie DualSense, manette Xbox, plusieurs manettes.
- Version d'avant : `sauvegarde-curseur-manette`.

## 24/12 : inventaire à la manette et au clavier
- L'utilisateur a confirmé que sa vraie DualSense marche avec la version d'avant.
- datadir/WSTATUS.SRC. Inventaire ouvert = curseur au stick droit (`SystemSet(SYS_PADCURSOR, joueur, 0, 2)`), pour la manette de ce joueur seulement. L'objet survolé devient l'objet choisi. Croix : appui court = même effet que le bouton, maintenu = glisser. Si le stick gauche ou la croix directionnelle a bougé en dernier, le curseur ne clique plus (`pad_cursor_last`).
- Équipement accessible (`equip_sel` 242 à 248) : à côté des objets si un seul joueur et assez de place (`equip_side`), sinon page à part. N'importe quel bouton enlève l'objet.
- Bouton de course = page suivante (`PLAYER_DEVICE_BUTTON_PAGE` 10, `SetPage()`, `NextPage()`) : objets, équipement, caractéristiques + vertus.
- Potions, nourriture : les 2 boutons de main utilisent, les 2 boutons d'action équipent (avant : impossible à équiper sans souris).
- Aide affichée (`ItemTip()`, `TipLine()`), avec les vrais noms des boutons, en français ou en anglais. Souris : le nom s'affiche au survol.
- Nouvelles lectures : `SystemGet(SYS_PADCURSOR, 0, 0/1)` curseur bouge / dernier clic manette ; `SystemGet(SYS_FASTFUNCTION, script, n)` = le script a cette fonction. Variables de fenêtre prises : stat09 et stat10. String(2) et String(3) servent à l'aide.
- Testé sous Linux avec une fausse DualSense : survol, utiliser, équiper, enlever, glisser, jeter, acheter, montée de niveau, écran large ; au clavier : navigation et pages. Exe Windows testé avec wine au clavier. Boutique testée en la forçant dans la salle d'entraînement. Pas testé : plusieurs joueurs, boutique d'une vraie ville, animaux à vendre.
- Version d'avant : `sauvegarde-manette`.

## 24/12 : écran scindé
- source/splitscreen.c. Une vue par joueur local (2 : côte à côte, 3 : deux en haut et une large en bas, 4 : quarts). Le monde est dessiné une fois par vue ; les mises à jour du jeu ne sont faites qu'une fois.
- Chaque vue garde sa copie des variables de caméra (`SPLIT_VIEW`). `split_select(n)` met celles de la vue n dans les variables globales. **Toujours revenir à `split_select(0)`.** Toute nouvelle variable de caméra doit être ajoutée dans `split_copy()`.
- Ce qui dépend de la caméra doit passer par `split_map_side()`, `split_target()`, `split_view_near()` (sons) ou `split_view_of_character()`. Portes et arbres transparents : `split_see_through()`.
- Pendant le dessin d'une vue, `virtual_x` et la souris sont en coordonnées de la vue. Le curseur ne touche que les personnages de sa vue.
- `SystemGet(SYS_SCREENPARAMS, joueur, 6 à 9)` = gauche, haut, droite, bas de sa vue ; `(…, 0, 10)` = nombre de vues. WSTATUS se place dans sa vue (`ScreenSpot()`).
- Case « Split screen » dans Options 2 = octet 233 de CONFIG.DAT (0 = activé). Éteinte : caméra commune d'origine.
- Corrigé : les octets 112 (mouvement lissé) et 116 (barre de vie) étaient dans le nom du joueur 1 (112 à 127). Ils sont maintenant en 234 et 235. **Ne plus utiliser 112 à 232** ; 236 à 255 sont libres.
- Testé sous Linux (manettes virtuelles) : 2, 3 et 4 joueurs, inventaires, clavier + souris avec manette, combat, mort et retour, changement de salle forcé, ombres, 16:9, réglage coupé, joueur seul. Exe Windows avec wine : 2 joueurs au clavier. Pas testé : vraie partie à plusieurs, karts, jeu en réseau, carte graphique lente.
- Version d'avant : `sauvegarde-inventaire`.

## 24/12 : un curseur par joueur, et choix du joueur dans le menu F1
- L'utilisateur a confirmé que l'écran scindé marche chez lui.
- source/gamepad.c : à plusieurs, chaque manette a son propre curseur (`pad_cursor[]`, une couleur par joueur) pour son inventaire et pour le menu d'entraînement. `pad_cursor_swap(joueur)` échange ce curseur avec les variables `mouse_...` pendant que la fenêtre tourne (boucle des fenêtres dans soulfu.c), puis remet. Toute nouvelle variable `mouse_...` lue par une fenêtre doit être ajoutée dans `pad_cursor_swap()`.
- Pause, menu principal, sorts à cible, livre : curseur commun. Seul : curseur commun aussi.
- Le curseur se place sur le menu qu'on vient d'ouvrir. Celui de la souris est caché si tout le monde joue à la manette.
- datadir/WTRAIN.SRC : rangée « Joueur 1 / Joueur 2... » en haut (`PlayerButtons()`), pour les armes, les sorts et l'onglet Héros. Celui qui ouvre le menu (`pad_menu_player`) est choisi d'office. Seul son curseur y agit, sa caméra seule s'arrête. Create ou F1 d'un autre joueur lui prend le menu. La souris le reprend en passant dessus.
- La barre d'un joueur ne se déplace plus à la souris en écran scindé.
- Testé sous Linux : 2 manettes en même temps (menu F1 et inventaire), clavier + souris avec une manette, manette seule, pause. Exe Windows avec wine : 2 joueurs au clavier, choix d'une arme. Pas testé : 3 ou 4 curseurs, sorts à cible à la souris à plusieurs.
- Limite : à la manette et à plusieurs, on ne peut pas glisser un objet vers l'inventaire d'un autre joueur.
- Version d'avant : `sauvegarde-ecran-scinde`.

## 24/12 : la souris tourne la caméra
- Demande : la caméra ne marchait pas pour le joueur clavier + souris (les deux boutons servent à attaquer, seul le bouton du milieu tenu la tournait).
- source/input.c, `mouse_look_update()` : si un joueur au clavier a un bouton de souris assigné, bouger la souris tourne sa caméra (celle de sa vue), la molette zoome. Le curseur est rangé hors de l'écran (`MOUSE_LOOK_AWAY`) : les clics attaquent toujours.
- Le curseur revient en pause, dans son inventaire, le menu F1, l'enchantement et la saisie de texte. Clic du milieu = libérer ou reprendre le curseur.
- Case « Mouse camera » dans Options 2 = octet 236 de CONFIG.DAT (0 = activé, 1 = ancien comportement). Vitesse : réglette de caméra (octet 103). 237 à 255 restent libres.
- WSTATUS.SRC prévient avec `SystemSet(SYS_PADCURSOR, joueur, 0, 2)` quand l'inventaire d'un joueur au clavier est ouvert.
- Testé sous Linux : seul et à deux, clavier joueur 1 ou 2, plein écran et fenêtre, attaque, inventaire, F1, pause, option éteinte. Exe Windows avec wine : la caméra tourne, mais wine sans gestionnaire de fenêtres donne de faux déplacements (distance au centre) en mode relatif ; ils sont justes avec SDL_MOUSE_RELATIVE_MODE_WARP=1. À CONFIRMER sur le vrai Windows de l'utilisateur.

## 24/12 : curseur bloqué par un « mur invisible »
- Cause : en plein écran le jeu dessine son propre curseur à partir des déplacements du pointeur Windows (caché). Les deux se décalaient (vitesse du curseur, curseur replacé par le jeu, manette) ; quand le vrai pointeur touchait le bord de l'écran, celui du jeu s'arrêtait.
- source/input.c, `mouse_look_update()` : en plein écran, mode relatif SDL tout le temps (plus de bord). `SDL_HINT_MOUSE_RELATIVE_SYSTEM_SCALE` garde la vitesse de Windows pour le curseur, pas pour la caméra. En fenêtre, rien ne change.
- L'utilisateur a confirmé que la caméra à la souris marche chez lui.
- Reproduit puis corrigé sous Linux (curseur lent au menu, inventaire ouvert avec le vrai pointeur au bord).
- L'utilisateur a confirmé le 24/12 que tout marche chez lui (écran scindé, curseurs, caméra, mur invisible).

## 24/12 : barre d'actions
- datadir/WSTATUS.SRC, `ActionBar()` et `ActionSlot()` : 4 cases (spécial 1, main gauche, main droite, spécial 2) avec l'objet équipé et sa touche. La case s'allume tant que la touche est tenue ; rouge si le joueur n'a pas le niveau.
- Place : des deux côtés de la vie s'il y a la place, au-dessus du nom sinon (2 joueurs en 4:3), en colonnes dans les vues basses (3 et 4 joueurs). Cachée quand l'inventaire du joueur est ouvert.
- source/input.c : `input_key_glyph()` (dessins : croix, rond, carré, triangle, souris, flèches) et `input_key_short_name()` (4 lettres). Appels : `SystemGet(SYS_KEYNAME, touche, appareil+512)` et `+256`.
- Case « Action bar » dans Options 2 = octet 237 de CONFIG.DAT (0 = activé). 238 à 255 restent libres.
- Pièges des scripts : pas de `cos()` ; une ligne avec trop de parenthèses ne se compile pas (calculer avant dans des variables). Si un script échoue, `make` garde l'ancien datafile.sdf : lire « Error: » dans le journal.
- Testé sous Linux : seul, 2, 3 et 4 joueurs, clavier, souris, fausses DualSense, 4:3 et 16:9, écran scindé coupé, option coupée. Exe Windows avec wine : 2 joueurs au clavier. Pas testé : réseau.
- Idée restante : le nombre de munitions n'est pas montré avec un arc ou un fusil (il est sur l'objet munitions).
- Suite prévue de l'interface : alertes (vie basse, mana), aide selon la situation, expérience, icônes à la place des points rouges, conseils de départ.

## 25/12 : bugs d'interface corrigés
- Textes français : source = language/FRENCH.txt (latin-1, une ligne = un texte, 475 lignes, ne pas en ajouter ni en enlever). datadir/*.LAN est fabriqué par make : ne jamais le modifier. StringLanguage(n) = ligne n. Les majuscules accentuées n'existent pas dans la police (écrire Equipement, Ecran).
- Corrigés : textes qui débordaient (menu, réglages, quitter), « 259 Réservé », mauvais mots de la fiche du héros, Options 2 traduit (fonction Text() comme dans WTRAIN).
- Bulles : nouvelle police datadir/=BUBLFNT.PCX (=BOOKFNT + accents à la place des dessins), utilisée pour le texte noir (runsrc.c). Les livres gardent =BOOKFNT.
- WAUTOMAP.SRC : la carte s'ouvre entièrement dans l'écran, à gauche de son icône.
- WTRAIN.SRC : à 3 ou 4 joueurs, le compteur fermé est caché tant qu'un inventaire est ouvert (`SystemGet(SYS_PADCURSOR, joueur, 3)`).
- Manette Xbox (simulée) : la barre d'actions montre bien X A B Y.
- Reste en anglais : noms des objets et dialogues (ils sont dans les scripts, pas dans language/).

## 25/12 : architecture (constantes CONFIG.DAT, construction, WTRAIN)
- Demande de l'utilisateur : chercher les failles d'architecture, puis les corriger en priorité, et réunir ce qui existe ailleurs.
- `datadir/DEFINE.TXT` et `source/soulfu.h` : un nom (`CFG_*`) pour chaque octet de CONFIG.DAT déjà pris par le mod, des deux côtés, pour qu'une future case ne puisse plus reprendre un octet sans s'en rendre compte. Tous les octets magiques de WSETTING.SRC et de 5 fichiers C (soulfu.c, input.c, smooth.c, healthbar.c, splitscreen.c) utilisent maintenant ces noms. Aucun octet n'a changé : seul le nom change.
- `common.mk` : si un script ne compile plus, la construction s'arrête maintenant avec un message clair (`.DELETE_ON_ERROR` + lecture du journal de ssc), au lieu de risquer de garder un `datafile.sdf` périmé sans qu'on s'en aperçoive. Testé en cassant exprès un script : la construction s'arrête bien, puis repart normalement une fois corrigé.
- WSETTING.SRC avait sa propre fonction `Text(fr, en)`, identique à celle de WTRAIN : supprimée, elle utilise maintenant `WTRAIN.Text(...)` comme le fait déjà WCONTROL.
- WTRAIN.SRC : à 3-4 joueurs, le compteur d'entraînement fermé n'est plus caché pour tout le monde dès qu'un inventaire est ouvert, mais seulement pour le joueur dont l'écran recouvre vraiment le compteur (calcul à partir des vraies coordonnées de `SystemGet(SYS_SCREENPARAMS, ...)`, pas d'un numéro de joueur ou de vue fixé d'avance).
- Vérifié : recherche des autres discussions en cours sur ce jeu (il y en avait 2) et comparaison avec ce dépôt : tout leur travail (animations, barre de vie, réanimation, mouvement lissé, écran scindé, caméra souris) est déjà réuni ici, rien à fusionner. GitHub (branches et pull requests) et le PC revérifiés avant de commencer : rien en attente ailleurs.
- Vérifié : compilation Linux et Windows (croisée) sans erreur, avec tous les correctifs.
- Vérifié en session virtuelle (4 manettes simulées) : la salle d'entraînement s'ouvre et s'affiche correctement, les inventaires s'ouvrent et se ferment par joueur. Une tentative de vérifier précisément quel joueur voit le compteur disparaître a été gênée par des arrêts du rendu logiciel (Mesa/llvmpipe) propres à cette machine de test dans le cloud (confirmé par une pile d'appels bloquée dans `libgallium`/`pthread_cond_wait`, donc un problème de cette machine et pas du jeu) : **le calcul de recouvrement n'a donc été vérifié que par relecture attentive du code, pas par une capture d'écran confirmant visuellement le bon joueur**. Pas testé non plus : exe Windows, vraie manette, plusieurs joueurs en même temps sur un vrai poste.
- Tout est maintenant poussé sur GitHub, branche `animations` (commit `03375f8`), dans la pull request #4 : https://github.com/Cova197/soulfu-mod/pull/4 (pas fusionnée sur `master`, en attente de l'accord de l'utilisateur).
- Sauvegarde d'avant cette livraison : `SoulFu-Projet\sauvegarde-architecture`.

## 25/12 : nouveaux yeux des 8 héros
- Reprise du travail d'une autre discussion (« Fluidité du jeu ») : des yeux de couleur avec un sourcil assorti pour chacune des 8 classes, à la place du point noir d'origine partagé par tous. Cette autre discussion n'avait encore rien livré (ni sur GitHub, ni sur le PC), seulement une copie de test ; j'ai donc refait le travail moi-même, à partir du code Python qu'elle avait montré, directement dans ce dépôt.
- `datadir/=EYC0.PCX` à `=EYC7.PCX` : une texture par classe (Soldat, Sorcier, Guérisseuse, G'nome, Elfe, Croyant, D'warfe, Hubbin), 4 cadres de clignement chacune, même disposition en quadrants que `=EYE0.PCX` d'origine (le clignement continue de fonctionner).
- `datadir/CPLAYER.SRC` : après la pose des yeux habituelle, une case remplace la texture selon `self.class`, seulement pour les héros et leurs compagnons recrutés (team good/neutral) ; les monstres gardent leurs yeux.
- Case « Nouveaux yeux » dans Options 2 (octet 238 de CONFIG.DAT, `CFG_NEW_EYES`, 0 = activé) : 239 à 255 restent libres. Nom ajouté dans `datadir/DEFINE.TXT` et `source/soulfu.h`, comme les autres.
- Repéré en marge : `make -j` (en parallèle) échoue au hasard sur un dépôt propre (des scripts qui dépendent les uns des autres compilent dans le désordre) ; ce n'est pas lié à cette modification, ni à la precedente. Construire avec `make` tout court (sans `-j`) jusqu'à ce que ce soit corrigé.
- Vérifié : compilation Linux et Windows (croisée) sans erreur. En session virtuelle, les 8 textures affichées séparément sont correctes (couleur et sourcil). En jeu, vérifié que la couleur suit bien la classe choisie (Soldat = bleu acier, Sorcier = violet avec une étoile dans la pupille), y compris quand l'apparence du personnage ne correspond pas à sa classe. **Pas vérifié en jeu pour les 6 autres classes** (menu de sélection peu commode à piloter à l'aveugle dans cette session) ni le clignement sur les nouveaux yeux : à confirmer sur le PC. Pas testé : exe Windows, compagnons recrutés.
- Poussé sur GitHub, branche `animations` (commit `d4e867d`), dans la même pull request #4 (toujours pas fusionnée sur `master`).
- Sauvegarde d'avant cette livraison : `SoulFu-Projet\sauvegarde-yeux`.
- L'utilisateur a confirmé sur son PC : les yeux sont bons et le jeu tourne très bien avec tous les correctifs.

## 25/12 : petits correctifs de stabilité (repris de la discussion « Fluidité du jeu »)
- Trois points signalés dans cette autre discussion (pas encore livrés ailleurs) : écran noir après la mort sans indication, pas de confirmation de sauvegarde, quelques erreurs mémoire mineures. Ce sont des corrections de bugs, pas des nouveautés : pas de case dans Options 2 (comme la réanimation ou les bugs d'interface déjà corrigés).
- **Écran de mort** : `datadir/WFADER.SRC`, une deuxième ligne de texte (« Cliquez ou appuyez sur une touche d'action pour continuer », `WTRAIN.Text()`) juste sous le texte d'ambiance existant, en mode 2 (écran noir avant réanimation). Testé en jeu (mort provoquée, salle non-entraînement) : les deux lignes s'affichent bien, centrées, sans chevauchement ni débordement.
- **Confirmation de sauvegarde** : `datadir/WSAVE.SRC`. Premier essai avec `LocalMessage()` (fenêtre de messages) : ne s'affichait jamais (la fenêtre `WMESSAGE.SRC` est en pratique inutilisée en solo, son défilement n'est jamais déclenché). Remplacé par un texte « Partie sauvegardée ! » affiché directement dans la fenêtre de sauvegarde pendant 150 images après le clic, avec un compteur (`saved_timer`). Testé en jeu : le texte apparaît bien après avoir cliqué sur Sauvegarder.
- **Erreurs mémoire** : cherchées avec valgrind. La quasi-totalité des erreurs (lectures de mémoire non initialisée, répétées à chaque chargement de modèle 3D) venaient d'un seul buffer (`mainbuffer`, `source/common.c`, `get_mainbuffer()`) alloué avec `malloc` et jamais mis à zéro. Changé en `calloc`. Revérifié avec valgrind après coup : toutes ces erreurs répétées ont disparu.
- Reste un bug mineur, séparé et non corrigé (une seule occurrence, pas répétée) : une lecture de pile non initialisée dans `sdf_load()` (`source/datafile.c:406`). Pas traité cette fois, à signaler si l'utilisateur veut qu'on s'en occupe.
- Compilation Linux et Windows (croisée) sans erreur. Poussé sur GitHub, branche `animations`, toujours dans la pull request #4 (pas fusionnée sur `master`).
- Sauvegarde d'avant cette livraison : `SoulFu-Projet\sauvegarde-stabilite`.

## 25/12 : aide à la visée pour les armes à distance (arc, gonne)
- Demande de l'utilisateur : éviter les « balles perdues » (le tir qui part alors que rien n'est visé) avec l'arc et la gonne. Changement de décision assumé : la règle précédente (« ne rien changer aux sorts, arcs, gonne ») ne s'applique plus pour les armes à distance ; les sorts (PDELAY.SRC, qui vise déjà selon la dextérité) ne sont pas concernés.
- Même principe que l'aide à la visée au corps à corps (24/12) : pendant que le personnage s'apprête à tirer, il pivote légèrement vers l'ennemi le plus proche devant lui. `source/charact.c` : la fonction a été généralisée (`aim_assist_facing_core`, portée/cône/hauteur en paramètres) puis séparée en deux réglages : corps à corps (portée 8, inchangé) et distance (portée 16, un peu plus longue, cône à 60° comme au corps à corps). Déclenché pour les actions « sur le point de tirer » (`ACTION_FIRE_BEGIN` à `ACTION_FIRE`, arc normal, arc en cloche, gonne), pas pour l'arc sans munitions ni pour la magie.
- Case « Ranged aim assist » dans Options 2 (octet 239 de CONFIG.DAT, `CFG_RANGED_AIM`, 0 = activée) : 240 à 255 restent libres. Nom ajouté dans `datadir/DEFINE.TXT` et `source/soulfu.h`, comme les autres.
- Testé en jeu (salle d'entraînement, écran virtuel) avec un pilote de test temporaire (ennemi placé à 12 de distance et 31° de l'axe du regard, hors de portée du corps à corps mais dans celle de la distance, action de tir forcée) : avec l'option activée, le personnage a tourné de 20° vers l'ennemi en une trentaine d'images ; avec l'option coupée, aucune rotation (0°). `notes/tests/test-ranged.py` : pilote de test, à appliquer sur une COPIE de source/charact.c, jamais sur la version livrée.
- Pas testé avec un vrai tir d'arc ou de gonne en situation (munitions, visée à la souris/manette) ni à plusieurs joueurs. Pas testé : exe Windows.
- Compilation Linux et Windows (croisée) sans erreur.
- Sauvegarde d'avant cette livraison : `SoulFu-Projet\sauvegarde-visee-distance`.

## 25/12 : variantes de stats par classe, à la création du héros
- Demande de l'utilisateur : améliorer l'écran de choix du héros et le choix des stats de départ. Suggestions données d'abord (blurbs, bouton d'aide, icônes...), puis direction choisie par l'utilisateur parmi 4 options : des « variantes » prédéfinies par classe (pas le point-buy libre, ni la distribution du bonus aléatoire, ni du cosmétique seul).
- `datadir/WSPAWN.SRC` (écran de création du héros) : chaque classe a maintenant 2 répartitions possibles de ses points de départ, choisies avec des flèches `<`/`>` à côté de l'aperçu 3D (même style que les flèches de relance) : « Classique » (inchangée) et une nouvelle variante nommée (ex. Sorcier → « Mage de guerre »), qui redistribue exactement les mêmes points (Vie/Mana/Force/Dextérité/Intelligence), donc **la difficulté ne change pas**. Disponible même classe verrouillée.
- Aucune modification de `CPLAYER.SRC` ni du moteur C : la variante est un correctif appliqué après coup, entièrement dans `WSPAWN.SRC`, juste après le `Spawn()` du personnage (réel et aperçu), car ce `Spawn()` est synchrone et la défense ne dépend pas de ces stats (vérifié dans `STANDARD.SRC`).
- CONFIG.DAT : octet +25 du bloc par joueur (`player<<5 + 112`, à côté de `rand_seed` et `class_list`, jusque-là inutilisé) = variante choisie (0 ou 1), sauvegardée seulement si la classe est verrouillée, comme le reste de ce bloc.
- Testé sur écran virtuel (Linux) : flèches et nom affichés sans chevaucher l'aperçu 3D (repositionnés une fois après un premier essai qui chevauchait), bascule dans les deux sens, stats de l'aperçu correctes pour le Sorcier (Classique 5/7/5/6/17 ↔ Mage de guerre 9/4/7/7/13, même total). **Vraie partie lancée** avec la variante choisie : vie et mana en jeu (9/9 et 4/4) conformes à l'aperçu, confirmant que le vrai personnage engendré reçoit bien le correctif.
- Pas testé : les 7 autres classes en jeu (la sélection de classe à la souris dans cet environnement de test n'a pas réussi à changer de classe ; le calcul des 8 variantes a été revérifié à la main, chaque total égal à l'original). Compilation croisée Windows : `soulfu.exe` inchangé (aucun fichier C modifié) et à jour avec le nouveau `datafile.sdf` ; test sous wine impossible cette fois (SDL2.dll absente de ce conteneur, sans lien avec cette modification) : **exe Windows pas testé**, à confirmer sur le PC comme d'habitude.
- Sauvegarde d'avant cette livraison : `SoulFu-Projet\sauvegarde-variantes-heros`.

## 25/12 : correction d'un bug dans les variantes de stats (G'nome, Soldat, Guerisseuse, Mystique)
- Bug signalé par l'utilisateur : avec la variante du G'nome, impossible de fabriquer des munitions de base. Cause trouvée en deux parties : la variante faisait tomber l'Intelligence du G'nome de 15 a 7, or (a) `ITINKER.SRC` (`ChanceOfWorking()`) exige Intelligence >= 15 pour fabriquer des munitions, et (b) `ITEMREG.SRC` enregistre la gonne elle-meme avec un minimum d'Intelligence de 15 : sous ce seuil, l'arme de depart du G'nome devient inutilisable (`STANDARD.SRC`, `ItemName()`, "Item is unuseable").
- Par prudence, les 8 classes ont ete revues une a une contre les minimums (Force/Dexterite/Intelligence) de leur equipement de depart (`ITEMREG.SRC`). Trois autres classes avaient le meme genre de probleme : Soldat (epee courte, Dexterite >= 10) et Guerisseuse (bouclier, Force >= 10) tombaient sous le seuil de leur propre equipement ; Mystique (epee courte + sort de depart) a trois seuils a la fois (Dexterite >= 10, Intelligence >= 10, Mana >= 1).
- Correction dans `datadir/WSPAWN.SRC` : les tables de deltas (`VariantDeltaHits/Mana/Str/Dex/Int`) ont ete recalculees pour ces 4 classes, en ne deplacant plus jamais de points depuis une stat qui a un seuil chez cette classe (Sorcier, Elfe, Nain et Hobbin n'avaient aucun probleme, inchanges). Le total par classe (donc la difficulte) reste exactement le meme qu'avant, verifie par le calcul.
- Nouveaux totaux (Vie/Mana/Force/Dexterite/Intelligence) : Soldat 8/0/10/10/2, Guerisseuse 4/0/10/10/6, G'nome 9/0/5/1/15, Mystique 7/1/2/10/10 (Sorcier, Elfe, Nain, Hobbin inchanges).
- Teste sur ecran virtuel (Linux), avec un pilote de test temporaire pour debloquer les 8 classes et forcer le G'nome au demarrage (jamais applique a la version livree) : partie reellement lancee en G'nome avec la variante active, gonne bien equipee et utilisable (Intelligence 15, comme en Classique), Vie a 9/9 conforme au calcul. Non-regression verifiee sur le Sorcier (seule classe testable sans le pilote) : Classique et « Mage de guerre » toujours corrects (9/6/8/6/15 pour la variante, inchange).
- Pas teste : fabrication de munitions elle-meme en jeu (ChanceOfWorking), et les 3 autres classes corrigees (Soldat, Guerisseuse, Mystique) en jeu reel — revu seulement par le calcul des seuils. Exe Windows : inchange (aucun fichier C modifie), pas relance sous wine (SDL2.dll absente de ce conteneur, comme la derniere fois).
- Compilation Linux et Windows (croisee) sans erreur.
- Sauvegarde d'avant cette livraison : `SoulFu-Projet\sauvegarde-correctif-variantes`.

## 25/12 : mini-carte compacte, et partage d'objets entre joueurs
- Demande de l'utilisateur : ajuster la minimap pour un maximum d'informations dans un minimum de taille, et une mecanique pour partager le butin avec un autre joueur.
- **Mini-carte** : `datadir/WAUTOMAP.SRC`. La fenetre de carte (ouverte/fermee par le rouleau en haut a droite, inchange) est maintenant a 60% de sa taille d'origine (9x9 au lieu de 15x15, meme echelle en largeur et hauteur pour ne pas deformer le dessin), boussole et bouton de fermeture reduits pareil. Toutes les informations deja affichees (forme des salles, portes, salle actuelle en jaune vif, icones de salles speciales, boussole, niveau) restent presentes, juste en plus petit. Case « Compact minimap » dans Options 2 (octet 241 de CONFIG.DAT, `CFG_MINIMAP`, 0 = active) : en option coupee, la carte revient exactement a l'ancienne taille (15x15). Pas touche : le zoom/la portee de ce qui est montre (fixee cote moteur, `source/runsrc.c`), ni l'ajout d'un point de position des joueurs sur la carte (ecarte : la transformation de rotation de salle necessaire pour un point precis n'a pas de `cos()` fiable dans ce langage de script, risque juge trop eleve pour etre livre sans le verifier en jeu dans plusieurs salles tournees differemment ; a reprendre plus tard si souhaite).
- **Partage d'objets** : `datadir/WSTATUS.SRC`. Reutilise le geste deja existant pour jeter un objet a la manette (maintenir le bouton Objets, puis un bouton sur l'objet choisi dans l'inventaire) : le 2e bouton (jusque-la inutilise dans ce mode) depose maintenant l'objet au sol pres du joueur, avec sa propre icone (`SYS_ITEMREGISTRYICON`, fonctionne pour n'importe quel objet), exactement comme un objet lache par un monstre — n'importe quel coequipier (ou le meme joueur) qui marche dessus le ramasse automatiquement, meme mecanisme que le reste du jeu (`PDROP.SRC`). Comme le jeter existant, reserve aux emplacements normaux de l'inventaire (pas l'equipement porte, pas les objets de quete a prix negatif) et aux joueurs a la manette (le jeter l'etait deja). Case « Item sharing » dans Options 2 (octet 240, `CFG_ITEM_SHARE`, 0 = active) : en option coupee, le 2e bouton ne fait de nouveau rien, comme avant.
- Teste sur ecran virtuel (Linux) : les deux cases s'affichent et se cochent/decochent correctement dans Options 2 (nouvelle 2e colonne, premiere utilisee sur cette page), sans chevaucher les cases existantes. Mini-carte verifiee en jeu dans les deux tailles (case activee et coupee) : meme contenu, tailles bien differentes, rien de deforme ni de coupe.
- Compilation Linux et Windows (croisee) sans erreur.
- Sauvegarde d'avant cette livraison : `SoulFu-Projet\sauvegarde-minimap-partage`.

## 25/12 : partage d'objets refait (le depot au sol ne marchait pas)
- Retour de l'utilisateur : le partage d'objets livre plus haut (depot au sol) ne fonctionne pas. Nouvelle demande, plus precise : prendre un objet avec le curseur et le poser directement dans l'inventaire d'un autre joueur. **Le depot au sol (PDROP, 2e bouton) est entierement retire** (code et infobulle), remplace par ce qui suit. La case Options 2 "Item sharing" (octet 240, `CFG_ITEM_SHARE`) est reutilisee pour cette nouvelle mecanique.
- Cause du probleme de fond (pas seulement du depot au sol) : a la manette et a plusieurs joueurs, l'inventaire de chaque joueur n'a toujours vu que le curseur de CE joueur (`pad_window_cursor()`), et le stick droit de ce joueur reste cantonne a son propre quart/moitie d'ecran (`pad_cursor_update()`) — jamais a celui d'un autre. C'est pour ca que glisser un objet vers l'inventaire d'un autre joueur etait impossible a la manette (deja note le 24/12, "Limite" de l'ecran scinde). A la souris, ce probleme n'existe pas : un seul curseur partage, deja utilise par toutes les fenetres (`SpecialDragDropStuff()`, qui marche depuis longtemps).
- **Solution** : pendant qu'un joueur manette tient Objets (et que la case est activee), son stick droit pilote maintenant directement le curseur PARTAGE (le meme que la souris), sur tout l'ecran, au lieu de son curseur personnel limite a sa vue — exactement comme un joueur solo a la manette (deja existant). Pendant ce court instant, toutes les fenetres d'inventaire ouvertes (la sienne et celles des autres joueurs) arretent de reprendre chacune son curseur perso et lisent ce curseur partage, donc n'importe quel inventaire ouvert devient atteignable. Le reste (prendre un objet, le faire glisser, le deposer dans un autre inventaire) ne change pas : c'est le meme mecanisme que pour la souris, deja fiable.
- Fichiers : `source/gamepad.c` (nouveau `pad_share_timer[]` par joueur, decompte comme `pad_items_timer[]` ; fonction `pad_is_sharing()` ; `pad_cursor_update()` : le partage empeche le curseur perso du joueur qui partage ; `pad_window_cursor()` : retourne -1 pendant un partage, pour toutes les fenetres), `source/runsrc.c` (nouveau signal `SYS_PADCURSOR` m=4, "ce joueur partage"), `datadir/WSTATUS.SRC` (envoie ce signal tant qu'Objets est tenu et la case activee ; nouvelle infobulle "Stick droit : partager un objet").
- Inconvenient assume, pas verifie : pendant qu'un joueur partage, le curseur personnel des AUTRES joueurs manette (dans leur propre inventaire ouvert) s'arrete aussi un court instant (meme mecanisme global), le temps du partage. Mineur et temporaire, mais a confirmer en situation reelle.
- Relu en detail le cote script (`WSTATUS.SRC`) qui recoit le curseur partage : confirme que la position du curseur (pas seulement un index choisi au stick) pilote deja la selection de l'objet (`joy_x`/`joy_y` suit la position du curseur quand il bouge, meme logique que l'inventaire manette solo deja en service), et que le depot entre fenetres (`SpecialDragDropStuff()`) ne regarde que la position et le clic du curseur partage, jamais le type de joueur — donc rien a changer de ce cote, tout est deja pret a recevoir un curseur manette partage.
- **Pas teste en jeu** : impossible de simuler plusieurs manettes a la fois dans cet environnement de test (deja le cas pour la version precedente, qui s'est revelee ne pas marcher — a prendre comme un avertissement serieux). Verifie seulement par relecture complete et attentive du code des deux cotes (moteur C et scripts), plus un test sans manette (lancement du jeu, menu, salle d'entrainement, inventaire a la souris) pour s'assurer qu'il n'y a pas de plantage ni de regression. **A tester en priorite sur le PC avec deux vraies manettes** avant de considerer cette fonctionnalite acquise.
- Compilation Linux et Windows (croisee) sans erreur.
- Sauvegarde d'avant cette livraison : `SoulFu-Projet\sauvegarde-partage-curseur`.

## 25/12 : jauge de faim (barre + icône existante)
- Demande de l'utilisateur : avoir une jauge de faim pour savoir exactement ce que donne la nourriture et quand la faim va arriver (le système de faim existait déjà mais était invisible).
- Système de faim retrouvé dans le code (jamais documenté avant) : `self.food` descend en continu (10 min pleine, `MAX_FOOD` = 36000), remis à 3600 et 1 point de Vie perdu à chaque fois qu'il tombe à 0 (toutes les 60s en cas de famine). Un avertissement existait déjà et n'est pas touché : une icône clignotante à côté du nom (`WSTATUS.SRC`), visible seulement sous 21% de faim environ.
- Choix de l'utilisateur (questions posées) : une barre + icône toujours visible (style Zelda/Minecraft), en plus de l'icône existante (garder les deux), avec le chiffre exact.
- `datadir/WSTATUS.SRC` : nouvelle ligne « Faim : » sous Vie/Mana dans le panneau de statut compact, avec la fonction déjà utilisée pour Vie/Mana (`DrawStatusBar`, donc même style, et affichage exact `actuel/maximum`). Couleur verte/orange/rouge selon le niveau (mêmes seuils que l'icône existante : 7650 et 2550). Panneau agrandi d'une ligne seulement quand la case est cochée (`taille` du cadre et de l'ancrage vertical, deux endroits distincts dans le fichier qui calculent la même valeur — corrigé aux deux endroits, sinon la nouvelle ligne débordait en bas de l'écran, repéré par un test en jeu).
- Case « Hunger bar » dans Options 2 (octet 242 de CONFIG.DAT, `CFG_HUNGER_BAR`, 0 = activée) : 243 à 255 restent libres. Nom ajouté dans `datadir/DEFINE.TXT` et `source/soulfu.h`, comme les autres. Première position choisie (à côté de « Mute in background ») chevauchait ce texte (repéré par screenshot), déplacée à côté de « Sprint »/« Course » (textes courts dans les deux langues).
- Testé en jeu (salle d'entraînement, écran virtuel), avec un pilote de test temporaire (faim forcée basse au démarrage, jamais appliqué à la version livrée) : barre bien visible, chiffre exact, couleur rouge en faim basse et verte en faim pleine (démarrage normal), panneau non coupé en bas de l'écran que le personnage ait de la Mana ou non (2 ou 3 lignes). Non testé : le changement de couleur orange (palier intermédiaire, pas essayé en jeu) et l'option désactivée (le mécanisme de case à cocher est le même que les cases déjà existantes, pas re-vérifié séparément).
- Compilation Linux et Windows (croisée) sans erreur.
- Sauvegarde d'avant cette livraison : `SoulFu-Projet\sauvegarde-jauge-faim`.

## 25/12 : attraper et lancer un coéquipier en hauteur
- Demande de l'utilisateur : une mécanique pour attraper un coéquipier et le lancer en hauteur, utile pour atteindre une hauteur juste (pas juste pour le fun/chaos). Choix confirmés (questions posées) : un nouveau bouton dédié (pas une combinaison sur un bouton existant), déclenchement automatique dès qu'on est assez proche et qu'on appuie (pas de lutte/échappement), et uniquement hors combat.
- Architecture : entièrement réutilisé le système monture/cavalier déjà existant dans le moteur (celui de CKITTEN.SRC) — `rider`/`mount` (octets 106/164), `character_bone_frame_all()` fait déjà suivre la position du cavalier sur l'os de la monture à chaque image, et la copie des contrôles du cavalier vers la monture est déjà bloquée quand la monture est un joueur local. Résultat : aucune ligne à ajouter pour faire « suivre » ou « geler » le coéquipier porté, le système générique s'en charge.
- Nouveau bouton « Attraper » (`source/input.c`, `datadir/WCONTROL.SRC`) : 11e bouton de joueur (`MAX_PLAYER_DEVICE_BUTTON` 10→11, `PLAYER_DEVICE_BUTTON_GRAB`=10). Collision trouvée et corrigée au passage : `PLAYER_DEVICE_BUTTON_PAGE` utilisait déjà la valeur 10 (un pseudo-code, pas une vraie case, pour une requête clavier/manette différente) — décalé à 11 pour laisser la vraie case 10 au nouveau bouton. Touche par défaut : G (joueur 1), Ctrl droit (joueur 2) ; manette : L3. Menu Contrôles : nouvelle ligne « Attraper », fenêtre agrandie d'une unité en hauteur (plus de place libre dans le cadre, comme pour la jauge de faim) pour ne pas chevaucher la case « Shop with the mouse » en dessous — vérifié par capture d'écran.
- Octets CONFIG.DAT : case « Grab teammate » dans Options 2 à l'octet 243 (`CFG_GRAB_THROW`, 0 = activée). Le bloc de 32 octets par joueur (Contrôles) était déjà complètement plein (vérifié octet par octet) : la touche/bouton « Attraper » de chaque joueur est donc stockée dans la réserve libre globale, 3 octets par joueur à partir de 244 (244-246 joueur 1, 247-249 joueur 2, 250-252 joueur 3, 253-255 joueur 4). **Ça consomme entièrement la réserve libre 243-255** notée lors de la jauge de faim : il ne reste plus d'octet libre dans CONFIG.DAT sans agrandir le fichier (actuellement le bloc par joueur s'arrête à l'octet 384).
- Logique (`source/charact.c`, fin de `character_local_player_control()`) : à l'appui, cherche le coéquipier local le plus proche (même équipe, moins de 3 unités, personne déjà monté/attrapé des deux côtés, les deux hors combat c.-à-d. en état Debout/Marche) et le monte dessus (même os que CKITTEN.SRC). Au relâchement, le détache et le lance : état Saut (comme un vrai saut), vitesse verticale uniquement (pas de poussée horizontale — une fois lâché il est en état Saut comme après un vrai saut, donc il garde le contrôle de ses propres déplacements en l'air). Formule `vz = 0,86 + (Force × 0,0033)`, calquée sur la forme de celle du saut normal (`vz = 0,65 + Dextérité × 0,0025` dans IJUMP.SRC) mais visant une hauteur d'environ 1,75× celle du propre saut du personnage lancé, quelle que soit sa Force — un vrai outil de hauteur, pas juste un saut un peu plus haut.
- Testé (salle d'entraînement, écran virtuel), avec un pilote de test temporaire (jamais appliqué à la version livrée, planification appui/relâchement automatique du bouton) : premier essai avec un deuxième « joueur » créé par copie brute de toutes les données du personnage 0 — plantage reproductible (deux fois de suite, même adresse mémoire) très tôt, avant même que le code d'attraper/lancer ne s'exécute. Deuxième essai en évitant complètement la copie : utilisé un personnage déjà existant et valide dans la salle (son équipe forcée à celle du joueur) comme « coéquipier » à la place — plus aucun plantage, 175 images sans incident. Vérifié dans ce test : attraper met bien `rider`/`mount`/état des deux personnages à jour, le coéquipier porté suit la position du porteur sans dérive tant qu'il est porté, relâcher le détache et lui donne la vitesse verticale attendue (vérifiée exacte par calcul), montée puis chute sous la gravité normale, retour au sol. **Non testé** : une vraie session à deux joueurs/deux manettes réelles (limite du bac à sable, comme pour les fonctionnalités précédentes à plusieurs joueurs) ; le cas où le coéquipier visé n'est pas libre/est déjà en combat (la condition est vérifiée dans le code mais pas déclenchée volontairement en jeu) ; le blocage par la case Options 2 (mécanisme identique aux autres cases, pas re-vérifié séparément).
- Leçon pour les prochains tests à plusieurs joueurs simulés dans ce bac à sable : ne pas créer un deuxième personnage par copie brute des 256 octets (`character_data`) d'un personnage existant — ça plante de façon reproductible, probablement un champ non couvert par la copie brute que le moteur attend dans un état valide ailleurs (modèle, inventaire, ou autre). Préférer réutiliser un personnage déjà présent et déjà généré normalement dans la salle (ex. le mannequin d'entraînement), juste en forçant son équipe si besoin.
- Compilation Linux et Windows (croisée) sans erreur.
- Pas encore livré sur le PC : l'utilisateur n'a pas encore demandé la livraison de cette fonctionnalité.

## 25/12 : correctifs attraper/lancer (retour de l'utilisateur après un vrai test à 2 manettes)
- Retour de l'utilisateur après un vrai test sur son PC (2 manettes réelles, ce que le bac à sable ne peut pas faire) : le joueur lancé reste bloqué (ne peut plus bouger ni agir une fois lancé et atterri), l'animation reste parfois coincée, et la hauteur du lancer est jugée trop faible (demandée : au moins comme un double saut).
- **Cause du blocage trouvée par lecture du code du saut normal (`datadir/IJUMP.SRC`)** : un vrai saut démarre avec `action = ACTION_JUMP_BEGIN` (pas `ACTION_JUMP`) et pose un drapeau `CHAR_FALL_ON`. C'est seulement grâce à ce drapeau que le moteur (`source/charact.c`) détecte l'atterrissage et déclenche l'événement `EVENT_HIT_FLOOR`, que `STANDARD.SRC` utilise pour remettre le personnage en état Debout. Mon premier lancer posait directement `ACTION_JUMP` sans le drapeau : l'atterrissage n'était donc jamais détecté, et le personnage restait coincé pour toujours dans un état de saut brut (ni mouvement, ni attaque, l'un et l'autre expliquant probablement les trois symptômes remontés). Corrigé en reproduisant exactement la même recette que IJUMP.SRC (`action = ACTION_JUMP_BEGIN`, drapeau `CHAR_FALL_ON` posé, drapeau `CHAR_ON_PLATFORM` enlevé).
- **Hauteur revue à la hausse**, en se basant cette fois sur un repère réel trouvé dans le code plutôt qu'une estimation : le jeu a déjà un **double saut** natif (`IJUMP.SRC`, dextérité > 29, même formule de vitesse que le premier saut, redéclenchable en l'air), qui double à peu près la hauteur d'un saut simple. Nouvelle formule du lancer : `vz = 1,3 + (Force × 0,012)`, qui dépasse la hauteur du meilleur double saut possible même à Force 0, et grimpe encore avec la Force du lanceur.
- Revérifié par le même test en salle d'entraînement (coéquipier emprunté, pas de clonage) : l'état revient bien à Debout après l'atterrissage (confirmé par les champs internes), et un mouvement simulé après l'atterrissage a bien déplacé le personnage — la commande répond de nouveau normalement. Hauteur mesurée conforme à la nouvelle formule.
- Compilation Linux et Windows (croisée) sans erreur.
- **L'utilisateur a confirmé sur son PC (2 vraies manettes) : plus aucun bug.** Attraper/lancer/retomber/rejouer normalement fonctionne.

## 25/12 : jauge de faim, chiffre affiché échelonné
- Demande de l'utilisateur : un chiffre moins grand pour la jauge de faim, juste échelonner les valeurs (le chiffre brut de `self.food` montait jusqu'à 36000, bien plus grand et moins lisible que Vie/Mana).
- `datadir/WSTATUS.SRC` (ligne ~2718) : seul le chiffre affiché change, en divisant `binding.food` et `MAX_FOOD` par 360 avant de les passer à `DrawStatusBar` (échelle 0-100, comme un pourcentage). Le rapport `current/max` que `DrawStatusBar` utilise pour remplir la barre reste mathématiquement identique (les deux nombres sont divisés pareil), donc le remplissage visuel de la barre ne change pas du tout, seul le texte devient plus petit. Les seuils de couleur (verte/orange/rouge, lignes juste au-dessus) restent sur le vrai `self.food`, pas sur ce chiffre échelonné : rien à changer là.
- Pas touché à `DrawStatusBar` lui-même (fonction partagée avec Vie et Mana) : le changement est seulement dans les deux nombres passés à l'appel pour Faim, donc Vie et Mana ne sont pas concernés.
- Testé sur écran virtuel (Linux), salle d'entraînement : affichage confirmé « Food: 96/100 » (barre verte, personnage frais), au lieu du nombre brut.
- Compilation Linux et Windows (croisée) sans erreur. `soulfu.exe` inchangé au niveau binaire (aucun fichier C modifié, seul un script) ; `datafile.sdf` reconstruit.
- Sauvegarde d'avant cette livraison : `SoulFu-Projet\sauvegarde-attraper-lancer-corrige` (contient la version attraper/lancer déjà corrigée et confirmée par l'utilisateur, juste avant ce petit ajustement).

## 25/12 : partage d'objets à la manette — retour « ne fonctionne toujours pas même activé » (pas de bug trouvé, une amélioration appliquée)
- Retour de l'utilisateur après un vrai essai à 2 manettes : le partage (tâche #15, curseur manette partagé, voir plus haut) ne fonctionne toujours pas, même la case Options 2 activée.
- **Relecture complète et approfondie du mécanisme**, fichier par fichier, à la recherche d'un bug concret (pas seulement une relecture rapide) :
  - `source/gamepad.c` : `pad_share_timer[]`/`pad_is_sharing()` (armé après ~30 images de maintien d'Objets, voir `garbage_timer` dans WSTATUS.SRC), `pad_window_cursor()` (renvoie bien -1, donc curseur partagé, pour **toutes** les fenêtres d'inventaire ouvertes pendant qu'un partage est actif, pas seulement celle du partageur), `pad_cursor_update()` (le stick droit du partageur pilote bien `mouse_x`/`mouse_y` globaux pendant le partage au lieu de son curseur perso ; `pad_cursor_mode[]`, qui bascule le stick droit entre curseur et caméra, est déjà à TRUE dès qu'un inventaire est ouvert, partage ou non — pas de souci de stick qui tournerait la caméra à la place).
  - `source/input.c` : confirmé que la caméra ne vole pas le stick droit pendant qu'un inventaire est ouvert (`pad_cursor_mode` les en empêche).
  - `datadir/WSTATUS.SRC`, fonction `RowIcon()` : le suivi `joy_x`/`joy_y` (donc la case sélectionnée) est déjà resynchronisé sur la position réelle du curseur à chaque image, quel que soit le joueur — donc en théorie ça suit déjà le curseur partagé dans n'importe quelle fenêtre, pas seulement celle du partageur.
  - `SpecialDragDropStuff()` (le dépôt entre fenêtres, déjà utilisé par la souris) : confirmé qu'il écrit bien directement dans les variables de la fenêtre cible (`last_object.stat02l/03l/03h/11w`) via `SYS_MOUSELASTOBJECT`, indépendamment de qui a ouvert cette fenêtre — rien qui empêcherait ça de marcher entre deux manettes.
  - Résultat : **aucun bug trouvé dans ce mécanisme après cette relecture.** Tout semble correctement câblé pour qu'un partage entre 2 joueurs manette fonctionne, en théorie.
- **Essai de reproduire le bug dans ce bac à sable** : pas de manette réelle ni virtuelle disponible ici (`/dev/uinput` absent du conteneur, donc ni manette virtuelle Linux (uinput/evdev) ni manette SDL virtuelle pilotée depuis l'extérieur n'ont pu être mises en place pour un vrai test à 2 manettes cette fois). Construire un pilote de test interne (sur le modèle de `test-combat.py`) demanderait de fausser `joystick_pad[]` (risque de plantage sur un faux pointeur SDL) et un deuxième joueur local complet (personnage, fenêtre d'inventaire) : pas fait cette fois, faute de certitude que ça aurait simulé fidèlement une vraie manette plutôt que d'introduire ses propres artefacts.
- **Une seule amélioration concrète trouvée et appliquée** : `datadir/WSTATUS.SRC`, l'infobulle avec le nom de l'objet (`RowIcon()`, ligne ~1191) était **complètement coupée** dès que `joy_mode` est actif (donc pour tout joueur clavier ou manette ayant ouvert son inventaire, partage ou non) — aucune confirmation visuelle de l'objet survolé/sur le point d'être pris ou déposé. Changé pour l'afficher quand même si c'est bien la case actuellement sélectionnée par le stick/curseur (`icon_index == joy_index`), y compris donc pendant un partage, dans n'importe quelle fenêtre visée. Changement uniquement additif (l'ancienne condition reste une des deux branches), testé en compilation (Linux + Windows croisés, sans erreur) mais **pas vérifié visuellement en jeu** dans ce bac à sable (déplacement de souris absolu peu fiable ici cette fois, voir note sous VERSION.txt) — à confirmer par l'utilisateur.
- **Hypothèse la plus probable à ce stade** : pas un bug caché, mais un geste exigeant à exécuter sur une vraie manette — il faut (1) maintenir Objets assez longtemps (~0,5s) pour armer le partage, (2) **en gardant Objets enfoncé**, approcher le curseur partagé de l'objet et appuyer-maintenir Croix pour le prendre, (3) **toujours en gardant Objets enfoncé**, déplacer le stick jusqu'à la fenêtre de l'autre joueur, (4) relâcher Croix pour déposer, (5) seulement après, relâcher Objets. Relâcher Objets avant l'étape 5 referme l'inventaire du partageur (`joy_mode = FALSE`, voir ligne ~2127) et met fin au partage pour tout le monde. Noté : CONFIG.DAT 365 décrit aussi une ancienne piste (dépose au sol, ramassée en marchant dessus) qui ne correspond à aucun code actuellement présent dans le fichier (recherché, rien trouvé) — vraisemblablement une première idée remplacée par le curseur partagé (tâche #15) sans que cette ligne du journal ait été corrigée à l'époque ; à ne pas suivre, le mécanisme actuel est bien celui du curseur partagé.
- **Pas corrigé** (aucun bug identifié avec certitude à corriger) : tâche #19 laissée ouverte, en attente d'un nouveau retour de l'utilisateur après un essai avec le geste précis ci-dessus, ou de détails sur ce qui se passe exactement (le curseur partagé bouge-t-il bien dans l'autre fenêtre ? arrive-t-il seulement à prendre l'objet dans sa propre fenêtre ?).
- Compilation Linux et Windows (croisée) sans erreur. Note sur `soulfu.exe` : deux compilations successives à partir du **même** code source donnent deux `soulfu.exe` différents au sha256 (vérifié cette fois) — la comparaison de sha256 pour « exe inchangé » dans les entrées précédentes de ce journal n'était donc pas une preuve fiable ; seul « aucun fichier C modifié » l'est vraiment. `datafile.sdf` reconstruit (le seul fichier qui change vraiment ici).

## 25/12 (suite) : réorganisation de l'interface des réglages (tâche #20)
- Retour utilisateur : « l'interface dans les réglages... c'est bâclé de fou et serré partout, agrandi l'espace utilisé et le nombre de rubriques s'il faut mais soit propre et structuré ».
- Confirmé en lisant `datadir/WSETTING.SRC` (395 lignes) puis en capturant l'écran réel (Xvfb) : les deux pages (« Settings » et « Options 2 », ouverte via le bouton « Plus ») empilaient tous leurs contrôles dans une seule colonne étroite (ou une 2e colonne quasi vide pour Options 2 : 3 cases sur 19 utilisaient la colonne de droite), sans aucun regroupement ni espacement, dans une fenêtre fixe 20×19 alors qu'il restait beaucoup d'espace écran inutilisé (confirmé par capture).
- **Corrigé, les deux pages** :
  - Page « Options 2 » (19 cases + 1 curseur de volume) : fenêtre agrandie à 26×24 (`WindowBorder(FALSE, -13.0, -8.5, 26, 24, BORDER_FULL)`), répartie en 4 rubriques avec titres en jaune (`- Affichage -`, `- Combat -` à gauche ; `- Multijoueur -`, `- Interface -` à droite), colonnes équilibrées (5+10 à gauche, 6+2 titres à droite), plus d'espace entre les blocs. Bouton « Retour » élargi à la nouvelle largeur.
  - Page « Settings » (dropdowns/curseurs/cases) : fenêtre agrandie à 20×27 (hauteur seulement, une seule colonne car les contrôles sont larges), 4 rubriques (`- Affichage -`, `- Son -`, `- Qualité graphique -`, `- Confort -`) avec espacement. La petite fenêtre de note sous le panneau principal a été décalée plus bas (y=20.85 au lieu de 12.85) pour ne plus être recouverte par le panneau agrandi.
  - **Aucun changement de logique** : uniquement des coordonnées x/y repositionnées + quelques `WindowString` de titre ajoutés. Chaque case à cocher/curseur garde exactement sa même constante CONFIG.DAT, son même `FileReadByte`/`FileWriteByte`, sa même condition `old`/`new` — vérifié par `git diff` ligne à ligne avant livraison.
  - **Piège rencontré en cours de route** (à savoir pour la prochaine fois) : une première tentative plaçait des éléments des deux colonnes sur les mêmes `y` par erreur d'indexation (ex. un titre à gauche et un titre à droite sur le même y=1, un libellé long comme « Mute in background » sur le même y qu'un titre à droite) → texte superposé illisible à l'écran. Détecté uniquement par capture d'écran réelle (Xvfb + `import`), pas par relecture du code seule. Corrigé en construisant un tableau ligne-par-ligne unique couvrant les deux colonnes à la fois (jamais deux plans de colonnes indépendants), et en testant de nouveau par capture avant de livrer.
  - Vérifié visuellement (captures d'écran) : aucun chevauchement de texte sur les deux pages, tout tient bien dans 1024×768 avec de la marge. Navigation (bouton « Plus » → Options 2) confirmée fonctionnelle par un clic réel en jeu. Un clic précis sur une case à cocher et sur « Retour » n'a pas pu être confirmé dans ce bac à sable (déplacement de souris peu fiable ici, déjà documenté plus haut), mais la logique de ces contrôles n'a pas été touchée.
  - Tâche #20 : considérée close pour cette session ; à confirmer par l'utilisateur sur sa vraie manette/souris.
- Compilation Linux + Windows sans erreur. `datafile.sdf` reconstruit ; `soulfu.exe` inchangé au niveau C (make le signale « up to date », aucun .c modifié dans cette tâche).

## 25/12 (suite 2) : régression trouvée par l'utilisateur sur le fix ci-dessus (interface réglages, tâche #20 rouverte)
- **Bug réel, trouvé par l'utilisateur sur sa vraie machine** (pas en sandbox) : capture d'écran réelle envoyée par l'utilisateur, en français, montrant Options 2 avec du texte qui se chevauche sévèrement (ex. « Afficher les FPS » fusionné avec la case « Ecran partagé », « Caméra souris » fusionné avec « - Interface - »). Verdict de l'utilisateur : « c'est propre et structuré ça ? » (clairement non).
- **Cause racine** : le fix précédent plaçait la colonne de droite à des positions x fixes (x=15.0 / 16.5), calibrées en testant uniquement en anglais dans le bac à sable (qui démarre en anglais par défaut). Les libellés français sont nettement plus longs (ex. « Caméra souris » = 13 caractères vs « Mouse camera » = 12, mais surtout « Afficher les FPS » = 16-17 vs « Show FPS » = 8) et débordaient sur la colonne de droite.
- **Confirmé dans le code** : `StringLength()` (script) = `strlen()` C (`source/runsrc.c`, opcode `OPCODE_STRINGLENGTH`) — un simple compte de caractères, pas une largeur pixel pré-calculée. La convention déjà en place ailleurs dans le moteur (ex. fenêtre de note dans ce même fichier, `GENERIC.SRC`) est **1 caractère ≈ 1 unité de coordonnée fenêtre**, utilisée telle quelle (pas de facteur 0.5 ou autre).
- **Précédent de taille de fenêtre sûre trouvé** par recherche dans tous les `datadir/*.SRC` : `WEMACS.SRC` et `WRANDMON.SRC` utilisent déjà des fenêtres jusqu'à 41×26 unités sans problème connu — sert de plafond de référence.
- **Correction appliquée (cette fois robuste à la langue)** : la position x de la colonne de droite (`rx`) et la largeur totale de la fenêtre (`ww`) sont maintenant **calculées au moment de l'exécution** via `StringLength(WTRAIN.Text(fr, en))` sur chaque libellé concerné, plutôt que des positions fixes devinées. Deux nouvelles variables locales `rx, ww` (type `float`, comme `screenx`) déclarées dans l'en-tête de `Refresh()`. Résultat : correct quelle que soit la langue active, et robuste si un libellé change plus tard. Largeur finale calculée ≈ 38.5 unités (FR et EN), confortablement sous le plafond de 41.
- Un seul libellé raccourci pour tenir sous ce plafond : « Mini-carte compacte » (FR, 19 caractères) → « Mini-carte » (10 caractères) ; la version anglaise « Compact minimap » n'a pas eu besoin d'être raccourcie.
- Piège de compilation rencontré : le langage de script exige que toute variable locale soit déclarée explicitement en en-tête de fonction (`int ...` / `float ...`) — `rx`/`ww` non déclarées → erreurs « Unrecognized symbol ». Ajoutées à la déclaration existante (`float screenx, rx, ww`).
- **Revérifié cette fois dans les deux langues** en sandbox (bascule via l'octet 67 de `CONFIG.DAT`, correspondant à `SYS_USERLANGUAGE` / `SystemSet(SYS_USERLANGUAGE,...)`, écrit aussi par le clic sur les drapeaux dans `WMAIN.SRC`) : capture d'écran réelle d'Options 2 en français (propre, zéro chevauchement) et en anglais (propre aussi). Page « Settings » revérifiée en français également : propre, aucun débordement.
- Leçon pour la suite : **toute vérification visuelle d'une interface doit être refaite dans la langue réellement utilisée par l'utilisateur (français ici)**, pas seulement en anglais (langue par défaut du bac à sable).
- `datafile.sdf` reconstruit avec ce correctif. `soulfu.exe` inchangé au niveau C (aucun .c modifié).

## 25/12 (suite 3) : nouvel indice sur le partage d'objets (tâche #19) + diagnostic temporaire posé
- Nouveau retour utilisateur (test réel à 2 manettes) : seul le curseur du joueur 1 peut traverser vers l'autre côté de l'écran pendant le partage (pas grave selon lui) ; **mais dans tous les cas, impossible de déposer un objet dans l'inventaire d'un autre joueur** — confirmé avec curseur pile sur la case cible, les deux inventaires ouverts, et c'est bien le joueur qui transporte l'objet qui tient Objets. Un bruit d'erreur (BuzzerSound) se produit au moment du lâcher.
- **Relecture complète (encore une fois) de toute la chaîne** : détection du geste (`WSTATUS.SRC`, `garbage_mode`/`CFG_ITEM_SHARE`), `SYS_PADCURSOR` (`source/runsrc.c`), `pad_cursor_update()`/`pad_is_sharing()`/`pad_window_cursor()`/`pad_cursor_swap()` (`source/gamepad.c`, appelé par la boucle de fenêtres dans `source/soulfu.c` autour de la ligne 385), `split_view_of_player()` (`source/splitscreen.c`), et la fonction `SpecialDragDropStuff()` + `IconSwap()` dans `WSTATUS.SRC`. **Tout est indexé par le bon numéro de joueur partout où j'ai regardé** (aucun `[0]` ou `player` en dur trouvé à la place de l'index réel) — donc je n'ai pas pu confirmer la cause exacte par simple lecture, cette fois encore.
- Piste écartée : `last_object.stat03l = icon_drag` dans `SpecialDragDropStuff()` écrit une valeur déjà remise à 0 juste avant (donc "copie" un 0) — repéré en relisant, mais ça ne semble affecter qu'un état visuel (`icon_drag` sert à l'affichage du surlignage de la case en cours de glisser-déposer), pas la logique de l'échange elle-même (qui dépend de `icon_pick`/`icon_from`, pas de `icon_drag`). Donc probablement pas la cause du bug, mais à garder en tête.
- **Limite de cet environnement** : impossible de brancher ou simuler deux vraies manettes ici (pas de `/dev/input`), donc impossible de reproduire le bug en conditions réelles pour l'observer directement.
- **Solution adoptée : diagnostic temporaire posé dans le code**, pas un vrai correctif. Dans `SpecialDragDropStuff()` (`WSTATUS.SRC`), juste avant le `BuzzerSound()` du cas d'échec, une ligne est maintenant écrite dans `LOGFILE.TXT` via `LogMessage()`, avec : la valeur de `icon_pick` au moment de l'échec, si `last_object` valait 0 (déposé "sur un personnage" plutôt que sur une fenêtre), si `last_script` a été reconnu comme `WSTATUS`/`WHELPER` ou aucun des deux, et le numéro du joueur source. Objectif : la prochaine fois que l'utilisateur reproduit le bug, lire `LOGFILE.TXT` donnera la vraie raison de l'échec au lieu de deviner.
- **À retirer une fois la cause trouvée** (ce n'est pas un ajout permanent au jeu, juste un outil de diagnostic).
- `datafile.sdf` reconstruit. `soulfu.exe` inchangé au niveau C.

## 25/12 (suite 4) : premier résultat du diagnostic + deuxième diagnostic posé (tâche #19)
- L'utilisateur a reproduit l'échec et envoyé `LOGFILE.TXT`. Résultat net : **sur chaque tentative (16 lignes), `last_object_est_0=oui`** — c'est-à-dire qu'au moment précis où le joueur relâche le clic sur la case de l'autre joueur, le moteur ne considère que le curseur est au-dessus **d'aucune fenêtre** (ni la sienne, ni celle de l'autre). C'est la cause directe du `BuzzerSound()` : le code prend la branche « dépose sur un personnage/le vide » au lieu de la branche « dépose sur l'inventaire d'un autre joueur ».
- Bug annexe trouvé dans mon propre diagnostic (pas dans le jeu) : `StringAppend(..., 64)` tronquait la chaîne totale à 64 caractères à chaque appel, donc le champ `script_reconnu=` n'apparaissait jamais dans le journal (coupé juste avant). Corrigé : toutes les limites `64` passées à `250` dans ce diagnostic (`SpecialDragDropStuff()`), pour obtenir l'info complète la prochaine fois.
- **Relecture approfondie** de toute la chaîne de détection « objet/fenêtre sous le curseur » : `mouse_last_object`/`mouse_current_object` (`source/input.c`), mise à jour une fois par image dans `input_update()` (`mouse_last_object = mouse_current_object` puis remise à zéro de `mouse_current_object`, qui est ensuite re-rempli par chaque fenêtre via son propre appel `WindowBorder()`, opcode `OPCODE_WINDOWBORDER` dans `source/runsrc.c` ~ligne 6044 : test géométrique pur, sans dépendre du joueur ni du `joy_mode`), `pad_cursor_swap()`/`pad_window_cursor()` (`source/gamepad.c` : pendant le partage, `pad_window_cursor()` renvoie `-1` pour **toutes** les fenêtres, donc **aucun échange n'a lieu** et toutes les fenêtres lisent/écrivent le même curseur global — confirmé, pas de bug d'index ici), et le hack `split_draw_begin()/split_draw_end()` (`source/splitscreen.c`, confirmé réservé au rendu du monde 3D, n'intervient pas dans la boucle de rafraîchissement des fenêtres d'interface). **Rien d'anormal trouvé dans cette chaîne** — architecture cohérente partout où j'ai regardé, donc la cause exacte du « rien sous le curseur » au moment du lâcher reste à confirmer : hypothèse la plus probable, un problème de timing d'une image (le survol de la fenêtre cible doit avoir été détecté à l'image **précédant** le relâchement du bouton, et un micro-mouvement du stick au moment de lâcher pourrait suffire à sortir du rectangle de la fenêtre cible pile à ce moment-là), mais non confirmé.
- **Deuxième diagnostic ajouté** (toujours temporaire, aucun changement de comportement) dans `Refresh()` de `WSTATUS.SRC`, juste après la ligne qui active le partage (`SystemSet(SYS_PADCURSOR, player, 0, 4)`) : tant que le partage est actif (joueur maintient Objets), une ligne est journalisée **à chaque image** indiquant le joueur et ce que `SYS_MOUSELASTOBJECT` voit à cet instant : « rien », « soi-meme » (toujours sa propre fenêtre) ou « AUTRE_FENETRE » (la fenêtre de l'autre joueur, enfin détectée). Objectif : voir si le survol de la fenêtre cible est détecté à un moment donné pendant le trajet du curseur (et seulement perdu juste avant le lâcher), ou s'il n'est **jamais** détecté du tout (ce qui pointerait vers un problème géométrique/de position des fenêtres plutôt qu'un problème de timing).
- Build Linux + Windows : propres, sans erreur. `soulfu.exe` « up to date » (aucun .c modifié, hash inchangé). Lancement en bac à sable : démarre normalement jusqu'à la boucle principale, aucune erreur de compilation de script dans `LOGFILE.TXT`.
- `datafile.sdf` reconstruit. `soulfu.exe` inchangé au niveau C.

## 25/12 (suite 5) : tâche #19 résolue — ce n'était pas un bug, juste un geste mal compris
- Deuxième test demandé : l'utilisateur a refait l'essai en tenant la touche **Inventaire ("Objets")** enfoncée pendant **tout le trajet** du curseur, pas seulement au moment de ramasser l'objet — **et ça a marché** : le partage d'objets fonctionne normalement.
- **Conclusion : il n'y avait pas de bug.** Le code (`garbage_mode`/`SYS_PADCURSOR`/`pad_share_timer`) exige de tenir la touche Inventaire en continu du ramassage jusqu'au lâcher, pour que le curseur reste « partagé » (autorisé à traverser vers l'inventaire d'un autre joueur) ; si on la relâche avant de lâcher l'objet, le partage retombe et le dépôt échoue avec un bruit d'erreur — exactement les symptômes remontés au début de la tâche #19 (le joueur relâchait sans doute la touche trop tôt, ou ne l'avait tenue que pour amorcer le geste).
- Les deux diagnostics temporaires ajoutés dans `WSTATUS.SRC` (`SpecialDragDropStuff()` et `Refresh()`) ont été **entièrement retirés** — fichier revérifié identique (`git diff` vide) à l'état d'avant l'ouverture de cette investigation (commit `9d1484a`). Aucune trace du diagnostic ne reste dans le code.
- Build Linux + Windows propres, `soulfu.exe` inchangé, lancement en bac à sable sans erreur.
- **Tâche #19 (partage d'objets à la manette) considérée résolue** : le mécanisme fonctionne tel que conçu, à condition de tenir la touche Inventaire pendant tout le geste. Pas de changement de comportement nécessaire ; possibilité pour plus tard (si demandé) d'ajouter un indice visuel à l'écran rappelant de garder la touche enfoncée, mais rien n'a été fait dans ce sens pour l'instant (pas demandé).

## 25/12 (soir) : diagnostic complet, bugs prouvés, optimisation, nettoyage
- Demande de l'utilisateur : diagnostic de l'architecture, bugs, optimisation, code et scripts propres, rendu impeccable.

**À corriger dans les notes plus haut**
- Partage d'objets : il suffit de **garder Inventaire (L1) enfoncé** de la prise au dépôt. « + Action gauche », dit à l'utilisateur pendant l'enquête, était faux. Vérifié ici avec deux fausses manettes : l'objet passe d'un inventaire à l'autre.
- « Impossible de simuler plusieurs manettes ici » est **faux** : SDL sait créer des manettes sans `/dev/input`. Voir `notes/tests/manettes.sh`.
- CONFIG.DAT fait **2384** octets, pas 384 : les octets 384 à 2383 sont libres.
- VERSION.txt du commit 418ea11 donnait une taille fausse pour datafile.sdf (12551418 au lieu de 12548945) ; le sha256 était bon.

**Performances** (mesurées avant/après, même scène à 2 joueurs, rendu logiciel de ce bac à sable)
- Le jeu était compilé sans aucune optimisation. Les trois Makefile ont maintenant `OPT = -O2 -fno-strict-aliasing -fwrapv -fno-tree-vectorize` (les raisons sont écrites à côté ; ne pas enlever les trois derniers).
- 37 % du calcul du moteur partait dans `sdf_find_index_by_data()` (~1850 fichiers relus ~290 fois par image). Réponses gardées en mémoire et oubliées dès qu'un fichier change (`sdf_change_file_data()`, seul endroit qui modifie la table). Même idée pour `sdf_find_filetype()`.
- Fil principal : 9,4 → 6,9 ms par image ; démarrage : 2,1 → 0,9 s de calcul.

**Bugs du moteur corrigés**
- Débordement de pile au chargement des ciels (`display.c`, `skbx[6]` pour 6 lettres + le zéro), trouvé par AddressSanitizer.
- `SystemSet(SYS_FILEFTPFLAG)` écrivait à une adresse non initialisée ; la lecture avait le même défaut (`runsrc.c`).
- `StringGetNumber()` n'écrivait que la moitié du nombre en 64 bits.
- Journal : ligne de plus de 255 lettres = débordement (`vsnprintf`). JPEG abîmé : `free()` d'une mauvaise adresse. En-tête du datafile lu comme un texte sans fin. Eau, modèles : variables non initialisées.
- Attraper/lancer : si le coéquipier était décroché autrement que par un lancer, le porteur restait « montable » pour toujours. Mécanique sortie de `charact.c` vers `source/grab.c`.

**Bugs d'interface corrigés (dont trois causés par les réorganisations du 25/12)**
- La case « Porter un ami » (CFG_GRAB_THROW) avait disparu d'Options 2.
- Réglages : la note du bas était hors de l'écran et un titre dépassait. Les deux pages sont sur deux colonnes.
- Boutique : la hauteur ne comptait pas la ligne de faim. Une seule fonction donne maintenant la hauteur : `StatusLines()`. Sans mana, plus de ligne vide avant la faim.
- L'aide « L1 : fermer » ne s'affiche plus par-dessus la barre d'actions quand rien n'est ouvert ; aide du partage : « Garder L1 : donner », seulement à plusieurs ; compteur FPS plus petit, sous « Message » ; « Sauvegardé ! » et « Vider » tiennent dans leur cadre ; deux citations « NNous ».

**Architecture**
- `source/options.c` : seul endroit du moteur qui lit les options (`option_is_on()`, `config_byte()`), à la place de 15 recherches copiées.
- Tous les octets de CONFIG.DAT utilisés par le moteur et les réglages ont un nom `CFG_*`, même liste dans `soulfu.h` et `DEFINE.TXT`.
- Options 2 : une ligne `OptionBox()` par option dans `OptionsTwo()` ; largeur mesurée, donc bonne dans toutes les langues.
- `python3 notes/tests/verifier.py` : à lancer avant chaque commit (noms, octets en double, **case oubliée dans Options 2**).
- Pas fait, exprès : découper l'inclusion des .c dans soulfu.c, et refaire le rendu en OpenGL moderne. Gros risque pour aucun gain visible, à ne faire que si l'utilisateur le demande.

**Testé** : AddressSanitizer + UBSan sans aucune erreur sur 1, 2 et 4 manettes simulées avec monstres et actions au hasard (90 s chacun), 12 changements de salle, mort et retour, sauvegarde puis rechargement ; don d'objet ; attraper/lancer (inventaire ouvert, décroché, mort du porteur) ; les 20 cases d'Options 2 cliquées une à une avec l'octet vérifié ; réglages en français et anglais, 4:3 et 16:9 ; boutique forcée. Exe Windows sous wine : 2 manettes, combat, mort. **Pas testé** : vraies manettes, vraie carte graphique, réseau, vraies boutiques en ville.
- Sauvegarde d'avant cette livraison : `SoulFu-Projet\sauvegarde-avant-optimisation`.

## 25/12 : règles de difficulté et mission souls-like (demande de l'utilisateur)
- Mission : faire de SoulFu Mod un souls-like « donjon et dragon », une étape à la fois. Étape 1 : décortiquer les mécaniques (aucun changement du jeu), dans `notes/mecaniques/`. Étape 2 : technique et fluidité (demander avant tout gros chantier). Étape 3 : 5 à 10 idées classées, l'utilisateur en choisit une ; première à étudier : le verrouillage de cible, qui remplacera les deux aides à la visée.
- Une branche et une pull request par étape. Jamais de push sur `master` ni de fusion sans son accord. Une session par semaine, le samedi matin (heure de Madagascar). S'il reste une pull request à valider, la lui rappeler et ne pas en ouvrir une autre.
- **Règles de difficulté** : une seule difficulté, exigeante, pour tout le monde ; jamais de mode facile, de choix de difficulté ni de case qui adoucit le jeu. Dur mais juste : chaque mort doit pouvoir s'expliquer (attaques ennemies lisibles, coups évitables, commandes précises), pas de difficulté faite seulement en gonflant la vie et les dégâts des monstres. Mourir coûte quelque chose, qu'on peut récupérer en revenant. On progresse en apprenant les ennemis, pas seulement en montant de niveau. À plusieurs, le défi reste réel : à 4, le jeu ne doit pas devenir facile.
- Options 2 garde le confort (affichage, son, caméra, commandes), en français et en anglais. Les règles de combat n'y ont pas de case. Annulation d'attaque et attaque mémorisée : à rendre toujours actives, sans case (à faire dans une étape qu'il aura choisie, pas encore fait).
- Tout changement de difficulté se fait avec des chiffres avant/après, et l'utilisateur le teste avant la fusion.
- Avant chaque envoi : `python3 notes/tests/verifier.py`, puis une partie avec `notes/tests/manettes.sh` (1, 2 et 4 joueurs).

## 25/12 : étape 1a, tableaux des monstres (aucun changement du jeu)
- `notes/mecaniques/monstres.md` : règles communes (difficulté, apparition, défense, dégâts, étourdissement, poison, exp, butin), stats de 22 monstres sur 4 sous-types, attaques et comportement, monstres à valeurs fixes, zones et salles de boss, liste de ce qui est cassé, inutile, trop facile ou trop fort. Chaque valeur cite son fichier et sa ligne (commit `c658f42`).
- `notes/mecaniques/outils/calcul_monstres.py` recalcule le tableau des stats à partir des formules recopiées des scripts.
- Rien n'a été vérifié en jeu : ce sont des lectures du code.

## 25/12 : étape 1b, armes et armures (aucun changement du jeu)
- `notes/mecaniques/armes-armures.md` : règles des coups (force ÷ 10, recharge, critique, dans le dos, tête, combo, saut), 12 armes de mêlée, armes à distance et visée d'origine, boucliers et parade, 5 niveaux d'armure, 8 variantes, équipement de départ des 8 classes, puis ce qui est cassé, inutile, trop facile ou trop fort. Chaque valeur cite son fichier et sa ligne (commit `cf03577`).
- `notes/mecaniques/outils/calcul_armes.py` recalcule les tableaux à partir des valeurs recopiées des scripts.
- Rien n'a été vérifié en jeu : ce sont des lectures du code. Points principaux : parade gratuite et sans limite, armes de force bien plus fortes que les épées, dextérité 50 = recharge 0 pour toutes les armes, tir au hasard à dextérité 0 (visée d'origine du moteur), carquois dans le dos probablement jamais affiché.

## 26/12 : étape 1c, sorts (aucun changement du jeu)
- `notes/mecaniques/sorts.md` : règles communes (Intelligence demandée, charge = 50 + (Int − 10) × 5 plafonnée à 255, visée selon la dextérité, mana coûtée et bloquée, retour de mana, nombre de compagnons), puissance selon l'Intelligence, les 24 sorts (coût, effet, durée, source), sorts de départ, puis ce qui est cassé, inutile, trop fort ou trop facile. Chaque valeur cite son fichier et sa ligne (commit `bbf7d6b`).
- `notes/mecaniques/outils/calcul_sorts.py` recalcule le tableau de puissance.
- Rien n'a été vérifié en jeu. Points principaux : Hâte et Invisibilité sans durée, mur de flammes qui met à terre même bouclier levé, Int inutile au-delà de 51, compagnons comptés sur tous les joueurs (plus nombreux à 4), mana bloquée jamais rendue quand la Déviation se brise ou qu'un compagnon meurt (à vérifier), retour de mana très lent.

## 26/12 : étape 1d, stats, niveaux, classes, mort, soins et vertus (aucun changement du jeu)
- `notes/mecaniques/stats-classes.md` : rôle de chaque stat, stats de départ des 8 classes et leurs particularités, niveaux (expérience, badges demandés, points par niveau), mort (ville, Coupe de Wunnup, donjon), soins, blessures, poison, faim, 5 vertus et leurs badges, puis ce qui est cassé, inutile, trop fort ou trop dur. Chaque valeur cite son fichier et sa ligne (commit `b310614`).
- `notes/mecaniques/outils/calcul_classes.py` recalcule les stats de départ et le multiplicateur d'expérience.
- Rien n'a été vérifié en jeu. Points principaux : mort sans rien à récupérer (moitié des niveaux, 5 stats par niveau, jusqu'à 8 objets), expérience × 0,4 à × 2,4 selon l'Intelligence, D'warfe plus fort que les autres, nourriture qui ne soigne pas les héros, badges qui retirent des moyens mais sont obligatoires pour les niveaux 6 à 10, type d'autel de vertu jamais vérifié.

## 26/12 : étape 1e, formules (aucun changement du jeu), fin de l'étape 1
- `notes/mecaniques/formules.md` : le hasard (table fixe de 4096 octets, dés biaisés), l'ordre des calculs d'un coup, la défense, l'invincibilité après un coup, le partage de l'expérience, l'or et les prix, puis ce qui est cassé, trop facile à plusieurs ou injuste. Chaque valeur cite son fichier et sa ligne (commit `79b8104`).
- `notes/mecaniques/outils/calcul_formules.py` lit la vraie table `RANDOM.DAT` et recalcule les chances.
- Correction dans `armes-armures.md` : le critique à dex 50 vaut 15,2 %, pas 13 %, à cause du biais des dés.
- Rien n'a été vérifié en jeu. Points principaux : à plusieurs, chaque joueur reçoit la moitié de l'expérience de chaque monstre et l'or est multiplié par le nombre de joueurs ; étourdissement (60 images) plus long que l'invincibilité (20) ; surplus d'expérience perdu au passage de niveau.

## 26/12 : étape 2, diagnostic technique, construction en parallèle et vérification des PR
- `notes/technique/diagnostic.md` : mesures (démarrage 0,9 s, calcul du moteur 0,5 ms par image à 2 joueurs, 310 Mo dont 5 pour le jeu), état du langage de script, de ssc, du moteur, de SDL2 et d'OpenGL, et 8 améliorations classées par gain, risque et effort.
- `common.mk` : `$(SCRIPTRUN) &: $(SCRIPTSRC)` (cible groupée, GNU make 4.3). Avant, `make -j4` échouait 2 fois sur 3 (ssc lancé une fois par fichier en même temps) ; après, 0 échec sur 6. **`make -j` marche maintenant.**
- `.github/workflows/verification.yml` : chaque pull request est construite (`make -j`), passe `verifier.py` et lance le jeu 30 s sur écran virtuel. Ne remplace pas `manettes.sh`.
- Mesuré : deux constructions de suite donnent des `.RUN` différents (quelques octets par fichier) sans aucun changement. Ne pas comparer deux constructions octet par octet.
- À demander à l'utilisateur avant de faire : corriger ssc (sous-module d'un autre dépôt), rendu OpenGL moderne. Déconseillé : découper le moteur, SDL3.

## 26/12 : étape 3, idée 8 « boss à apprendre » : le dragon
- Choix de l'utilisateur parmi 9 idées (`notes/souls-like/idees.md`). Détail et chiffres : `notes/souls-like/boss-dragon.md`.
- `datadir/CDRAGON.SRC` (dragon de l'équipe des monstres seulement) : plongée annoncée (arrêt, cri, grand « ! », 0,8 s), plongée vers l'endroit visé à la fin de l'annonce, temps mort au sol 1,44 s, contact sans dégâts hors plongée, 2e phase à mi-vie (annonce 0,64 s, temps mort 0,96 s, plongées 35 % au lieu de 20 %, annoncée une fois, retenue dans `aimode`). Dégâts, vie, souffle inchangés. Réglages `DIVE_*` en tête du fichier. `AISwoopAndRise` (chauve-souris, Eye Bat) inchangé.
- Mesuré (`notes/tests/test-dragon.py`, pilote à appliquer sur une COPIE de charact.c) : avant 14 coups en 60 s sur un héros immobile, dont 7 au simple contact ; après, pas de côté au bon moment : 3 plongées sur 24 touchent ; trop tôt : 15 sur 22.
- Pas vérifié : vraies salles de boss, autres couleurs, vrai combat à l'épée, plusieurs joueurs, dragon monté. Aucun fichier C changé : seul `datafile.sdf` change.

## 27/12 : compilateur des scripts (ssc) recopié dans le dépôt et corrigé
- Demande de l'utilisateur (pas de PC pour tester le dragon) : avancer sur le langage des scripts. Détail : `notes/technique/compilateur.md`.
- `ssc/` n'est plus un sous-module : copie du commit `7911a13` de szymor, puis corrigée. Cloner : `git submodule update --init sdp slc` suffit (la ligne du début de ce fichier citant `ssc` est dépassée). `common.mk` refait ssc et tous les scripts quand `ssc/` change.
- Corrigé : `return a+5` renvoie maintenant `a+5` (avant : `a`) ; une variable nommée comme une constante est une erreur claire ; lignes jusqu'à 128 morceaux (avant 64, coupées sans message) ; `Cos(x)` existe (= `Sin(90.0+x)`, degrés). Les pièges notés plus haut (« return row+5 », « pas de cos() », « trop de parenthèses », « ne pas nommer une variable comme une constante ») sont donc réglés.
- Deux variables fantômes retirées (elles étaient déjà la variable de la fenêtre, rien ne change) : `testing` dans `WSCREEN.SRC`, `num_instrument` dans `WTRACKER.SRC`.
- Vérifié : les 258 scripts donnent le même code avec l'ancien et le nouveau ssc (`notes/tests/comparer-ssc.py`) ; `notes/tests/essais-ssc.py` (5 essais, lancé aussi sur chaque PR) ; manettes 1, 2 et 4 joueurs. Pas vérifié : construction Windows.

## 28/12 : serveur dédié, étape A (le jeu tourne sans fenêtre)
- Décision de l'utilisateur du 28/12 : serveur dédié UDP qui décide de tout, ENet, étapes A à E, une PR chacune. Il remplace le plan « par gestes » (rien n'en a été codé). Détail : `notes/technique/serveur.md`.
- `make serveur` fait `soulfu-serveur` ; `make -f Makefile.mingw64 soulfu-serveur.exe` pour Windows. Options : `--salle n`, `--duree s`, `--rapport s`.
- Tout ce qui est propre au serveur est entre `#ifdef SERVEUR` (`source/serveur.c`, `soulfu.c`, `display.c`, `runsrc.c`). **Garder ça** : vérifier qu'avec `gcc -E -P` le jeu normal reste identique à `master`. Le serveur ouvre `WSERVEUR` au lieu de `WSTART` et ne dessine pas le monde.
- Mesuré sous Linux : 62,5 pas/s, 0,03 à 0,1 ms de calcul par pas, environ 3 % d'un cœur, 103 Mo stables sur 10 min (salle 1 : 20 monstres qui bougent).
- `.github/workflows/verification.yml` lance aussi le serveur Linux 20 s, et construit `soulfu-serveur.exe`, le lance 20 s avec wine et le garde en téléchargement (« soulfu-serveur-windows »).
- Pas vérifié : un vrai Windows.

## 02/01 : serveur dédié, étape B (deux joueurs en ligne se voient bouger)
- Demande du 02/01 : « Continue d'avancer je testerais plus tard » : étape B commencée sans attendre son essai de l'étape A. Branche `claude/serveur-etape-b`, partie de la branche de la PR 13 (étape A), pull request à part.
- ENet 1.3.18 (MIT) copiée telle quelle dans `source/enet/`, compilée à part du moteur (`SRC` des trois Makefile ; `-lws2_32 -lwinmm` sous Windows). `source/enet/transport.c` est la seule partie qui parle à ENet ; le moteur n'en voit que `source/transport.h`.
- `source/reseau.c` : serveur (`#ifdef SERVEUR`) et joueur (jeu normal, seulement avec `--rejoindre`). `source/sha256.c` : mot de passe et empreinte de `datafile.sdf`. Détail, messages et mesures : `notes/technique/jeu-en-ligne.md`.
- Scripts : `WRESEAU.SRC` (côté joueur, et `CreateHero` partagé avec le serveur), `WSERVEUR.SRC` (crée et enlève les héros), `WSTART.SRC` (ouvre WRESEAU avec `--rejoindre`), `MAPGEN.SetupSeed(graine)` (même carte pour tous ; `Setup()` l'appelle avec la même graine qu'avant).
- `charact.c` : en serveur seulement, les touches d'un joueur en ligne arrivent déjà tournées selon sa caméra.
- Corrigé en passant : `sdf_read_line()` lisait un octet après la fin de DEFINE.TXT (trouvé par AddressSanitizer).
- **Piège des scripts** : une fonction qui finit par un `if` dont la condition est fausse exécute n'importe quoi après elle (milliers de « Invalid variable », puis plantage). Finir ces fonctions par `return 0`.
- **Piège du moteur** : `SystemGet` renvoie un `intptr_t` ; une fonction C qui renvoie une adresse (texte) doit renvoyer `intptr_t`, pas `int` (sinon plantage en 64 bits).
- `notes/tests/reseau.sh` (faux joueurs `bot-reseau.c`, relais `relais-udp.py` qui ajoute ping et pertes), `notes/tests/touche.py` (touches et clics sur l'écran virtuel sans xdotool). `manettes.sh` compile maintenant aussi `source/enet/*.c`.
- Testé sous Linux : 2 et 4 faux joueurs, 50/100/200 ms et 2 % de pertes, sécurité (mot de passe, version, paquets abîmés, rafale), le vrai jeu au clavier qui rejoint le serveur et voit un faux joueur marcher, AddressSanitizer sur le serveur et le jeu en ligne sans erreur, partie solo identique à l'étape A sur 3000 pas, manettes 1, 2 et 4. Pas testé : un vrai Windows, deux PC, une vraie manette en ligne.

