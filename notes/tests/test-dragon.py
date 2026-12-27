# Pilote de test : à appliquer sur une COPIE de source/charact.c, jamais dans la version livrée.
#   python3 notes/tests/test-dragon.py /chemin/copie/source/charact.c
# En jeu (ville), au bout de 3 s : retire les autres personnages, fait apparaître un dragon rouge à 12 du
# héros, garde le héros en vie (250 de vie remis à chaque image) et note chaque coup reçu (« T hit »), chaque changement d'état du dragon
# (« T etat ») et un bilan toutes les 60 s (« T bilan »).
# SFHALF=1 : le dragon garde la moitié de sa vie (2e phase).
# SFDODGE=n : dès que le dragon annonce sa plongée (état 250), le héros fait un pas de côté de 5 au bout de
# n images (temps de réaction), une seule fois par annonce.
import sys
p = sys.argv[1]
s = open(p, 'rb').read().decode('latin-1')
i = s.index('void character_local_player_control(void)'); i = s.index('{', i) + 1
drv = r'''
    {   /* TEST DRIVER (dragon) */
        static int t=0, hits=0, dmg=0, dives=0, warns=0, dodged=0, lastst=-1, warnt=-1, done=0;
        static unsigned char* e=NULL;
        unsigned short c=local_player_character[0]; int j; char* dg=getenv("SFDODGE");
        if(c<MAX_CHARACTER && main_character_on[c]) {
            unsigned char* d=main_character_data[c];
            if(t==190) {
                unsigned char* sc=sdf_find_filetype("CDRAGON",SDF_FILE_IS_RUN);
                for(j=0;j<MAX_CHARACTER;j++) if(j!=c && main_character_on[j]) main_character_on[j]=FALSE;
                if(sc) e=obj_spawn(CHARACTER,*((float*)d)+12.0f,*((float*)(d+4)),*((float*)(d+8))+3.0f,sdf_index_get_data(sc),MAX_CHARACTER);
                if(e) { e[78]=TEAM_MONSTER; *((float*)(e+12))=*((float*)e); *((float*)(e+16))=*((float*)(e+4)); *((unsigned short*)(e+176))=60; }
                fprintf(stderr,"T spawned %d\n",e!=NULL);
            }
            if(e && t>190) {
                if(d[80]==250 && d[82]<250) { hits++; dmg+=250-d[82]; fprintf(stderr,"T hit %d at %d (etat %d)\n",250-d[82],t-190,e[192]); }
                d[80]=250; d[82]=250; d[81]=0; e[82]=getenv("SFHALF")?e[80]/2:e[80];
                if(e[192]!=lastst) {
                    if(e[192]==254) dives++;
                    if(e[192]==250) { warns++; warnt=t; done=0; }
                    fprintf(stderr,"T etat %d -> %d at %d (phase %d, hauteur %.1f)\n",lastst,e[192],t-190,e[193],*((float*)(e+8))-*((float*)(d+8))); lastst=e[192];
                }
                if(dg && warnt>=0 && !done && t-warnt==atoi(dg)) {
                    float dx=*((float*)d)-*((float*)e), dy=*((float*)(d+4))-*((float*)(e+4)), m=sqrt(dx*dx+dy*dy);
                    if(m>0.1f) { *((float*)d)+=-dy/m*5.0f; *((float*)(d+4))+=dx/m*5.0f; dodged++; }
                    done=1;
                }
                if((t-190)%3750==3749) fprintf(stderr,"T bilan %d s : coups recus %d, degats %d, plongees %d, annonces %d, pas de cote %d\n",(t-190+1)/62,hits,dmg,dives,warns,dodged);
            }
            t++;
        }
    }
'''
s = s[:i] + drv + s[i:]
open(p, 'wb').write(s.encode('latin-1'))
