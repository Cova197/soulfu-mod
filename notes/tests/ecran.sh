# Aide pour jouer sur un écran virtuel :  . notes/tests/ecran.sh  puis  lancer ; click 512 423 ; shot /tmp/a.png
# Paquets : xvfb xdotool imagemagick libsdl2-dev libsdl2-net-dev libvorbis-dev libjpeg-dev
export DISPLAY=:99 SDL_AUDIODRIVER=dummy
lancer(){ pgrep Xvfb >/dev/null || { Xvfb :99 -screen 0 1024x768x24 >/dev/null 2>&1 & sleep 2; }; pkill -x soulfu; sleep 1; ./soulfu > /tmp/game.log 2>&1 & sleep 12; }
# Plein écran : la flèche avance de 1,6 pixel par pixel de souris
click(){ xdotool mousemove_relative -- -1500 -1500; sleep 0.12; xdotool mousemove_relative -- $(( ($1+4)*10/16 )) $(( ($2+4)*10/16 )); sleep 0.15; xdotool mousedown 1; sleep 0.12; xdotool mouseup 1; sleep 0.2; }
key(){ xdotool keydown $1; sleep 0.1; xdotool keyup $1; }
shot(){ import -window root $1; }
