p='/home/claude/lin/source/charact.c'
s=open(p,'rb').read().decode('latin-1')
# test-only driver: at the end of local player control
i=s.index('void character_local_player_control(void)'); i=s.index('{',i)+1
drv='''
    {   /* TEST DRIVER */
        static int t=0; static int last=-1; unsigned short c=local_player_character[0]; char* m=getenv("SFTEST");
        if(m && c<MAX_CHARACTER && main_character_on[c]) {
            unsigned char* d=main_character_data[c]; int phase=t%300; int trial=t/300; int b = (trial&1)?0:2;
            if(t==0) { fprintf(stderr,"T start eq %d %d %d %d dex %d\\n",d[242],d[243],d[244],d[245],d[212]); }
            d[242]=48; d[243]=atoi(m); d[244]=1; d[82]=d[80]; 
            { unsigned char* cf=sdf_find_filetype("CONFIG",SDF_FILE_IS_DAT); cf=sdf_index_get_data(cf); cf[111]=(trial>=2 && trial<4)?1:0; if(trial>=6) cf[111]=0; }
            if(phase==60) { fprintf(stderr,"T --- trial %d press %s cancel=%s\\n",trial,trial>=4&&trial<6?"none":(b?"jump":"shield"),(trial>=2&&trial<4)?"off":"on"); character_button_function(c,BUTTON_PRESS_AND_HOLD,1,1); }
            if(phase==65 && !(trial>=4&&trial<6)) character_button_function(c,BUTTON_PRESS_AND_HOLD,b,100);
            if(d[65]!=last && phase>=55 && phase<200) fprintf(stderr,"T %3d action %d struck %d vz %.2f\\n",phase-60,d[65],attack_struck[c],*((float*)(d+32)));
            {   static unsigned char* e=NULL; static int hp0; static int sf; float a; int k;
                if(phase==20) { unsigned char* sc=sdf_find_filetype("CRAT",SDF_FILE_IS_RUN); if(!e && sc) { e=obj_spawn(CHARACTER,*((float*)d)+3,*((float*)(d+4)),*((float*)(d+8)),sdf_index_get_data(sc),MAX_CHARACTER); if(e) {e[78]=TEAM_MONSTER;} fprintf(stderr,"T spawned %d\\n",e!=NULL);} }
                if(e) {
                    a=(*((unsigned short*)(d+56)))*2*PI/65536.0f;
                    if(phase==58) { a+=0.7f; *((float*)e)=*((float*)d)+cos(a)*3.0f; *((float*)(e+4))=*((float*)(d+4))+sin(a)*3.0f; *((float*)(e+8))=*((float*)(d+8)); e[80]=200;e[82]=200;e[81]=0; hp0=200; sf=*((unsigned short*)(d+56)); }
                    if(phase>58 && phase<100) { k=(d-main_character_data[0]); (void)k; if(e[82]!=hp0) { fprintf(stderr,"T %3d   HIT -%d hp (frozen me=%d turned %d deg)\\n",phase-60,hp0-e[82],hit_freeze[c],(int)((signed short)(*((unsigned short*)(d+56))-sf))*360/65536); hp0=e[82]; if(getenv("SFSTOP")) usleep(1500000);} }
                }
            }
            last=d[65];
            { static int ls=0; if(ls==0 && attack_struck[c]) fprintf(stderr,"T %3d   STRIKE\\n",phase-60); ls=attack_struck[c]; }
            t++;
        }
    }
'''
s=s[:i]+drv+s[i:]

open(p,'wb').write(s.encode('latin-1'))
