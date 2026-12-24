# test-only: combo driver, apply to a COPY of source/charact.c.  SFTEST=item  SFDEX=dex
import sys
R=sys.argv[1].rstrip('/')   # copie du projet
p=R+'/source/charact.c'
s=open(p,'rb').read().decode('latin-1')
i=s.index('void character_local_player_control(void)'); i=s.index('{',i)+1
s=s[:i]+r'''
    {   /* trials: 0 rhythm, 1 held button, 2 too slow, 3 miss (dummy away), 4 option off, 5 mash */
        static int t=0,last=-1,lh=0,lr=0,lastb=0,prevx=0; unsigned short c=local_player_character[0]; char* m=getenv("SFTEST"); int n,e=-1;
        static const char* nm[6]={"rhythm","held","slow","miss","option off","mash"};
        if(m && c<MAX_CHARACTER && main_character_on[c]) {
            unsigned char* d=main_character_data[c]; int PL=1860, ph=t%PL, tr=(t/PL)?4:0, left; float dist=0;
            unsigned char* cf=sdf_index_get_data(sdf_find_filetype("CONFIG",SDF_FILE_IS_DAT));
            unsigned char* du=sdf_find_filetype("CDUMMY",SDF_FILE_IS_RUN); du=sdf_index_get_data(du);
            for(n=0;n<MAX_CHARACTER;n++) if(main_character_on[n] && main_character_script_start[n]==du) e=n;
            if(e>=0 && t<2*PL) {
              unsigned char* q=main_character_data[e];
              d[243]=atoi(m); d[82]=d[80]; if(getenv("SFDEX")) d[87]=atoi(getenv("SFDEX")); d[86]=0;
              cf[92]=(tr==4); 
              if(ph==0) { fprintf(stderr,"T == item %s dex %d trial %d %s\n",m,d[87],tr,nm[tr]); last=-1; lastb=-99; }
              if(ph<60) { *((float*)q)=tr==3?20.0f:4.0f; *((float*)(q+4))=0; *((float*)d)=0; *((float*)(d+4))=0; *((float*)(d+24))=0; *((float*)(d+28))=0; *((unsigned short*)(d+56))=0; *((unsigned short*)(d+196))=0; memset(d+198,0,1);
                 *((unsigned short*)(q+60)) |= 0; }
              left=*((unsigned short*)(d+196));
              if(ph>=60 && ph<1800) {
                 int go=0;
                 if(tr==1) { if(ph==60) character_button_function(c,BUTTON_PRESS_AND_HOLD,1,255); if(ph==310) character_button_function(c,BUTTON_PRESS_AND_HOLD,1,200);}
                 else if(tr==5) go=(ph%7==0);
                 else if(tr==2) go=(left==0 && ph-lastb>125);
                 else go=(left==8 && ph-lastb>15)||(left==0 && (d[65]==1||d[65]==2) && ph-lastb>15);
                 if(go) { character_button_function(c,BUTTON_PRESS_AND_HOLD,1,2); lastb=ph; }
              }
              if(q[82]<lh) fprintf(stderr,"T %3d     HIT %d  step %d freeze %d\n",ph-60,lh-q[82],combo_step[c],hit_freeze[e]);
              lh=q[82];
              if(ph>=60 && d[65]!=last) fprintf(stderr,"T %3d gf %d action %d step %d reload %d  dummy vx %.2f x %.1f\n",ph-60,(int)main_game_frame,d[65],combo_step[c],left,*((float*)(q+24)),*((float*)q));
              last=d[65]; t++;
            }
        }
    }
'''+s[i:]
open(p,'wb').write(s.encode('latin-1'))

p=R+'/source/damage.c'
s=open(p,'rb').read().decode('latin-1')
s=s.replace("            // Run the damage event on the target\n",'            fprintf(stderr,"D %d char %d dmg %d by %d step %d\\n",(int)main_game_frame,character,start_hits-character_data[82],global_attacker,global_attacker<MAX_CHARACTER?combo_step[global_attacker]:-1);\n            // Run the damage event on the target\n',1)
open(p,'wb').write(s.encode('latin-1'))
