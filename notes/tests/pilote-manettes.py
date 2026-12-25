#!/usr/bin/env python3
"""Ajoute de fausses manettes à une COPIE du jeu, jamais au projet :  pilote-manettes.py <copie>/source/input.c
Appelé par manettes.sh.  La copie obéit à DS (nombre de manettes), /tmp/pad, /tmp/pad2... (6 axes puis les boutons),
/tmp/kill (numéro du joueur à battre, à partir de 0) et /tmp/drop (décroche le joueur 2), et écrit son état
sur stderr : lignes S (positions, curseurs, vie) et A (actions, attraper/lancer)."""
import sys
p = sys.argv[1]
if "/mod/" in p or not p.endswith("source/input.c"):
    sys.exit("Donner le input.c d'une copie")
s=open(p,'rb').read().decode('latin-1')
a="    SDL_JoystickEventState(SDL_ENABLE);\n"
s=s.replace(a,'''    if(getenv("DS")) repeat(i, atoi(getenv("DS"))) { SDL_VirtualJoystickDesc d; SDL_zero(d); d.version=SDL_VIRTUAL_JOYSTICK_DESC_VERSION; d.type=SDL_JOYSTICK_TYPE_GAMECONTROLLER; d.naxes=6; d.nbuttons=21; d.vendor_id=0x054c; d.product_id=0x0ce6; d.name="DualSense Wireless Controller"; SDL_JoystickAttachVirtualEx(&d); }
'''+a,1)
i=s.index("    // Handle events that we've gotten since last update...")
s=s[:i]+r'''    { static int n=0; int g; char name[20]; repeat(g,4) { int a[6],b,k; FILE* f; SDL_Joystick* J=joystick_structure[g]; sprintf(name,g?"/tmp/pad%d":"/tmp/pad",g+1); f=fopen(name,"r");
      if(f) { if(fscanf(f,"%d %d %d %d %d %d %d",&a[0],&a[1],&a[2],&a[3],&a[4],&a[5],&b)==7 && J) { repeat(k,6) SDL_JoystickSetVirtualAxis(J,k,a[k]); repeat(k,21) SDL_JoystickSetVirtualButton(J,k,(b>>k)&1); } fclose(f); } }
      if((n++&15)==0) { fprintf(stderr,"S t%u x%.0f y%.0f split%d play%d frame%d",SDL_GetTicks(),mouse_x,mouse_y,split_count,play_game_active,main_game_frame); repeat(g,4) { unsigned short c=local_player_character[g]; int v=split_view_of_player(g); extern unsigned short camera_rotation_xy[]; if(c<MAX_CHARACTER) fprintf(stderr," | P%d on%d pos%.1f,%.1f side%.2f,%.2f tgt%.1f,%.1f hp%d",g+1,main_character_on[c],((float*)main_character_data[c])[0],((float*)main_character_data[c])[1],split_map_side(v)[0],split_map_side(v)[1],split_target(v)[0],split_target(v)[1],main_character_data[c][82]); if(c<MAX_CHARACTER) fprintf(stderr," C%d=%.0f,%.0f, on%d R%d L%d", g+1, pad_cursor[g].x, pad_cursor[g].y, pad_cursor_on[g], main_character_data[c][243], main_character_data[c][242]); } fprintf(stderr,"\n"); } }
'''+s[i:]
open(p,'wb').write(s.encode('latin-1'))
s=open(p,'rb').read().decode('latin-1')
s=s.replace('fprintf(stderr,"\\n"); } }','''fprintf(stderr,"\\n"); }
  { static int last[4]={-1,-1,-1,-1}; FILE* f; repeat(g,4) { unsigned short c=local_player_character[g]; if(c<MAX_CHARACTER && main_character_on[c]) { unsigned char* d=main_character_data[c]; int key=d[65]|(*((unsigned short*)(d+164))<<8)|((*((unsigned short*)(d+60))&512)<<20)|(*((unsigned short*)(d+106))<<16); static float top[4]; float z=((float*)d)[2]; if(z>top[g]) top[g]=z; if(key!=last[g]) { fprintf(stderr,"A f%d P%d action%d mount%d rider%d mountable%d z%.1f top%.1f\\n",main_game_frame,g+1,d[65],*((unsigned short*)(d+164)),*((unsigned short*)(d+106)),(*((unsigned short*)(d+60))&512)!=0,z,top[g]); last[g]=key; top[g]=z; } } }
    f=fopen("/tmp/drop","r"); if(f) { unsigned short c=local_player_character[1]; fclose(f); remove("/tmp/drop"); if(c<MAX_CHARACTER) { *((unsigned short*)(main_character_data[c]+164))=65535; main_character_data[c][65]=1; main_character_data[c][66]=1; fprintf(stderr,"A drop\\n"); } }
    f=fopen("/tmp/kill","r"); if(f) { int who=0; fscanf(f,"%d",&who); fclose(f); remove("/tmp/kill"); { unsigned short c=local_player_character[who]; if(c<MAX_CHARACTER) { damage_character(c, 0, 60000, 0, 1); fprintf(stderr,"A kill P%d\\n",who+1); } } } }
}''',1)
open(p,'wb').write(s.encode('latin-1'))
