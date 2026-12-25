p='/home/claude/mod/source/charact.c'
s=open(p,'rb').read().decode('latin-1')

# Helper functions, placed right before character_local_player_control's own signature.
sig = 'void character_local_player_control(void)'
j = s.index(sig)
helpers = '''static const char* cf_on_label(unsigned char v) { return v==1 ? "OFF" : "ON"; }
static void GoPoof_test(unsigned char* e) { e[82]=0; e[80]=0; }

'''
s = s[:j] + helpers + s[j:]

# test-only driver: at the end of local player control
i = s.index(sig); i = s.index('{', i) + 1
drv='''
    {   /* TEST DRIVER RANGED */
        static int t=0; static int last=-1; unsigned short c=local_player_character[0]; char* m=getenv("SFTEST");
        if(m && c<MAX_CHARACTER && main_character_on[c]) {
            unsigned char* d=main_character_data[c]; int phase=t%300; int trial=t/300;
            unsigned char* cf=sdf_find_filetype("CONFIG",SDF_FILE_IS_DAT); if(cf) cf=sdf_index_get_data(cf);
            if(t==0) { fprintf(stderr,"T start facing %d\\n",*((unsigned short*)(d+56))); }
            d[82]=d[80];
            if(cf) cf[239]=(trial>=1)?1:0; /* trial 0: ranged aim on ; trial 1: ranged aim off */
            if(phase>=20 && phase<50) d[65]=ACTION_FIRE_READY; /* hold the "about to fire" action for several frames */
            {   static unsigned char* e=NULL; static int sf; float a;
                if(phase==20) { unsigned char* sc=sdf_find_filetype("CRAT",SDF_FILE_IS_RUN); if(!e && sc) { e=obj_spawn(CHARACTER,*((float*)d)+3,*((float*)(d+4)),*((float*)(d+8)),sdf_index_get_data(sc),MAX_CHARACTER); if(e) {e[78]=TEAM_MONSTER;} fprintf(stderr,"T spawned %d\\n",e!=NULL); } }
                if(e && phase==21) {
                    a=(*((unsigned short*)(d+56)))*2*PI/65536.0f + 0.55f;  /* about 31 degrees off, well inside the 60-degree cone */
                    *((float*)e)=*((float*)d)+cos(a)*12.0f;   /* 12 units away: beyond melee range (8), inside ranged range (16) */
                    *((float*)(e+4))=*((float*)(d+4))+sin(a)*12.0f;
                    *((float*)(e+8))=*((float*)(d+8));
                    e[80]=200;e[82]=200;e[81]=0;
                    sf=*((unsigned short*)(d+56));
                    fprintf(stderr,"T %3d trial %d (ranged aim %s) start facing %d\\n",phase,trial,cf_on_label(cf[239]),sf);
                }
                if(e && phase>21 && phase<60 && d[65]!=last) {
                    fprintf(stderr,"T %3d action %d facing %d\\n",phase,d[65],*((unsigned short*)(d+56)));
                }
                if(e && phase>=20 && phase<50 && (phase%5)==0) {
                    fprintf(stderr,"T %3d   (facing now %d)\\n",phase,*((unsigned short*)(d+56)));
                }
                if(e && phase==59) {
                    int turned=(int)((signed short)(*((unsigned short*)(d+56))-sf))*360/65536;
                    fprintf(stderr,"T %3d   RESULT trial %d turned %d deg\\n",phase,trial,turned);
                    GoPoof_test(e); e=NULL;
                }
            }
            last=d[65];
            t++;
        }
    }
'''
s = s[:i] + drv + s[i:]

open(p,'wb').write(s.encode('latin-1'))
print("patched")
