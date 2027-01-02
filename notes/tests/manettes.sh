# Jouer sur un écran virtuel avec 1 à 4 fausses DualSense, sans matériel (SDL suffit, pas besoin de /dev/input)
#   . notes/tests/manettes.sh ; fabriquer ; N=2 ; cfg ; start ; go 200 104 ; b2 1 1 2 ; shot essai
# fabriquer      copie le projet dans $G, y ajoute le pilote, compile (SAN=1 : avec les détecteurs d'erreurs mémoire)
# cfg 243=1      remet CONFIG.DAT à neuf pour N manettes (LANGB=0 anglais, 1 français), octets changés ensuite
# start          lance le jeu ;  st : dernière ligne d'état ;  shot nom : capture $D/nom.png ;  san : erreurs trouvées
# go x y         amène le curseur commun (400 x 300) ;  goc joueur x y : le curseur d'un joueur en écran partagé
# b2 j boutons [attente] [durée]   appuie.  1 croix, 2 rond, 4 carré, 8 triangle, 16 create, 128 L3, 512 L1, 1024 R1
# p2 j lx ly rx ry boutons         garde une position ;  za : tout relâcher
export DISPLAY=:99 SDL_AUDIODRIVER=dummy N=${N:-2} D=${D:-/tmp/essai} G=${G:-/tmp/essai/jeu}
export HOME=$D/home ASAN_OPTIONS=detect_leaks=0:halt_on_error=0 PROJET=${PROJET:-$PWD}
LOG=$D/jeu.log
fabriquer(){ mkdir -p $G; cp -r $PROJET/source $PROJET/datadir $PROJET/datafile.sdf $G/; python3 $PROJET/notes/tests/pilote-manettes.py $G/source/input.c || return 1
 local o="-O2 -fno-strict-aliasing -fwrapv -fno-tree-vectorize"; [ -n "$SAN" ] && o="-g -O1 -fsanitize=address,undefined -fsanitize-recover=address -fno-sanitize=alignment,shift -fno-omit-frame-pointer"
 (cd $G && gcc $o -w -DDEVTOOL -o essai -Isource source/soulfu.c source/enet/*.c $(pkg-config --cflags --libs sdl2 ogg vorbis libjpeg gl) -lm); }
T=-32768
cfg(){ export DS=$N; pkill -x essai; sleep 1.5; mkdir -p $HOME/.soulfu; python3 - "$@" <<'P'
import sys,os
n=int(os.environ['DS']);d=bytearray(open(os.environ['G']+'/datadir/CONFIG.DAT','rb').read())
for i in range(4): d[279+32*i]=(2+i) if i<n else 0; d[287+32*i]=0
for i in list(range(92,97))+list(range(109,112))+list(range(233,256)):
  if i not in (93,95): d[i]=0
d[67]=int(os.environ.get('LANGB','1'));d[106]=1;d[72]=0;d[71]=3
for a in sys.argv[1:]:
  k,v=a.split('=');d[int(k)]=int(v)
open(os.environ['HOME']+'/.soulfu/CONFIG.DAT','wb').write(d)
P
}
start(){ pgrep Xvfb >/dev/null || { rm -f /tmp/.X99-lock; Xvfb :99 -screen 0 ${SCR:-1024x768x24} >/dev/null 2>&1 & sleep 2; }
 export DS=$N; pkill -x essai; sleep .5; rm -f /tmp/pad*; za; cd $G; ./essai > $LOG 2>&1 & PID=$!; cd $G; for k in $(seq 1 60); do sleep 1; grep -q "^S" $LOG && break; done; sleep ${INTRO:-9}; }
p2(){ f=/tmp/pad$1; [ $1 = 1 ] && f=/tmp/pad; echo "$2 $3 $4 $5 $T $T $6" > $f.t; mv $f.t $f; }
za(){ for q in 1 2 3 4; do p2 $q 0 0 0 0 0; done; }
b2(){ p2 $1 0 0 0 0 $2; sleep ${4:-.15}; p2 $1 0 0 0 0 0; sleep ${3:-.4}; }
st(){ grep -a "^S" $LOG | tail -1; }
shot(){ import -window root $D/$1.png; }
vec(){ python3 -c "
import math
dx,dy=$1,$2;m=math.hypot(dx,dy);f=min(1,max(.42,(m/150)**.5));print(int(dx/m*f*32767),int(dy/m*f*32767))"; }
go(){ local tx=$1 ty=$2 p=${3:-1} b=${4:-0} k; for k in $(seq 1 60); do set -- $(st | sed 's/.* x\([-0-9]*\) y\([-0-9]*\) .*/\1 \2/'); dx=$((tx-$1)); dy=$((ty-$2)); [ ${dx#-} -le 3 ] && [ ${dy#-} -le 3 ] && break; p2 $p 0 0 $(vec $dx $dy) $b; sleep .1; p2 $p 0 0 0 0 $b; sleep .28; done; }
goc(){ local pl=$1 tx=$2 ty=$3 b=${4:-0} k; for k in $(seq 1 60); do set -- $(st | sed "s/.* C$pl=\([-0-9]*\),\([-0-9]*\),.*/\1 \2/"); dx=$((tx-$1)); dy=$((ty-$2)); [ ${dx#-} -le 3 ] && [ ${dy#-} -le 3 ] && break; p2 $pl 0 0 $(vec $dx $dy) $b; sleep .1; p2 $pl 0 0 0 0 $b; sleep .28; done; }
san(){ grep -aE "runtime error|ERROR: Addr|SUMMARY" $LOG | sed 's/.*source/source/' | sort | uniq -c | sort -rn; }
