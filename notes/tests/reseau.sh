#!/bin/bash
# Essais du jeu en ligne (étape B), sans écran : le serveur dédié et de faux joueurs (bot-reseau.c).
# Lancer depuis la racine du dépôt, après "make serveur" :  bash notes/tests/reseau.sh
# 1. deux joueurs, puis 50, 100 et 200 ms de ping ajouté avec 2 % de paquets perdus (relais-udp.py) ;
# 2. quatre joueurs ; 3. sécurité : mauvais mot de passe, autre version, paquets abîmés, trop de paquets.
set -u
cd "$(dirname "$0")/../.."
gcc -O2 -Isource -o /tmp/bot-reseau notes/tests/bot-reseau.c source/enet/*.c -lm || exit 1
BOT=/tmp/bot-reseau
MDP=essai-$$
serveur(){ ./soulfu-serveur --motdepasse $MDP --duree $1 --rapport $2 > /tmp/reseau-serveur.log 2>&1 & sleep 3; }
resume(){ grep -h "reseau :\|refuse\|coupe" /tmp/reseau-serveur.log | grep -v "0 joueurs" | tail -${1:-1}; }

for PING in 0 50 100 200; do
  PORT=17859
  if [ $PING -gt 0 ]; then
    serveur 40 32
    python3 notes/tests/relais-udp.py --ping $PING --pertes 2 --gigue 10 --duree 36 > /tmp/reseau-relais.log 2>&1 &
    PORT=17860; sleep 1
  else
    serveur 40 32
  fi
  $BOT --serveur 127.0.0.1:$PORT --motdepasse $MDP --mode marche --duree 32 --nom Alice > /tmp/reseau-a.log 2>&1 &
  sleep 1
  $BOT --serveur 127.0.0.1:$PORT --motdepasse $MDP --mode regarde --duree 30 --nom Bob > /tmp/reseau-b.log 2>&1
  sleep 9
  echo "=== 2 joueurs, ping ajoute $PING ms, pertes $([ $PING -gt 0 ] && echo 2 || echo 0) %"
  resume
  [ $PING -gt 0 ] && cat /tmp/reseau-relais.log
  grep -h "resultat\|retard" /tmp/reseau-a.log
  grep -h "resultat\|joueur 1 vu" /tmp/reseau-b.log
done

echo "=== 4 joueurs"
serveur 36 30
for N in 1 2 3; do $BOT --motdepasse $MDP --mode marche --duree 30 --nom J$N > /tmp/reseau-4-$N.log 2>&1 & sleep 0.5; done
$BOT --motdepasse $MDP --mode regarde --duree 28 --nom J4 > /tmp/reseau-4-4.log 2>&1
sleep 8
resume
grep -h "resultat" /tmp/reseau-4-*.log

echo "=== securite"
serveur 40 36
$BOT --motdepasse mauvais --mode regarde --duree 4 > /tmp/reseau-s1.log 2>&1
$BOT --motdepasse $MDP --faux-jeu --mode regarde --duree 4 > /tmp/reseau-s2.log 2>&1
$BOT --motdepasse $MDP --mode pirate --duree 6 > /tmp/reseau-s3.log 2>&1
$BOT --motdepasse $MDP --mode rafale --duree 6 > /tmp/reseau-s4.log 2>&1
$BOT --motdepasse $MDP --mode marche --duree 8 --nom Apres > /tmp/reseau-s5.log 2>&1
sleep 10
echo "mauvais mot de passe : $(grep -h 'refuse\|resultat' /tmp/reseau-s1.log | head -1)"
echo "autre version        : $(grep -h 'refuse\|resultat' /tmp/reseau-s2.log | head -1)"
echo "paquets abimes       : $(grep -h 'refuse\|deconnecte' /tmp/reseau-s3.log | head -1)"
echo "trop de paquets      : $(grep -h 'refuse\|deconnecte' /tmp/reseau-s4.log | head -1)"
echo "joueur normal apres  : $(grep -h 'resultat' /tmp/reseau-s5.log)"
grep -h "refuse\|arret" /tmp/reseau-serveur.log
