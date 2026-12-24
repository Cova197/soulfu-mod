# test-only: input buffer driver, apply to a COPY of source/charact.c
import sys
p=sys.argv[1]
s=open(p,'rb').read().decode('latin-1')
i=s.index('void character_local_player_control(void)'); i=s.index('{',i)+1
s=s[:i]+'''
    {   /* TEST DRIVER: first tap at 60, second tap G frames before the weapon is ready */
        static int t=0, last=-1, ready=0; unsigned short c=local_player_character[0]; char* m=getenv("SFTEST");
        static const int gap[8]={10,10,30,5,10,15,10,2}; static const int off[8]={0,1,0,0,0,0,0,0};
        /* trial 4: shield tapped after the attack; trial 6: button held (option off) */
        if(m && c<MAX_CHARACTER && main_character_on[c]) {
            unsigned char* d=main_character_data[c]; int ph=t%300, tr=t/300, left;
            unsigned char* cf=sdf_index_get_data(sdf_find_filetype("CONFIG",SDF_FILE_IS_DAT));
            if(tr<8) {
            d[242]=48; d[243]=atoi(m); d[244]=1; d[82]=d[80]; if(getenv("SFDEX")) d[212]=atoi(getenv("SFDEX"));
            cf[96]=off[tr]|(tr==6);
            if(ph==60) { fprintf(stderr,"T --- item %s trial %d gap %d buffer %s%s dex %d\\n",m,tr,gap[tr],cf[96]?"off":"on",tr==4?" +shield":tr==6?" HELD":"",d[212]); character_button_function(c,BUTTON_PRESS_AND_HOLD,1,2); ready=0; }
            left=*((unsigned short*)(d+196));
            if(ph>65 && !ready && ((left>0 && left==gap[tr]) || (left==0 && ph==60+20))) { ready=ph; fprintf(stderr,"T %3d tap (reload left %d, action %d)\\n",ph-60,left,d[65]); character_button_function(c,BUTTON_PRESS_AND_HOLD,1,tr==6?60:2); }
            if(tr==4 && ready && ph==ready+4) character_button_function(c,BUTTON_PRESS_AND_HOLD,0,20);
            if(ph>=60 && ph<290 && d[65]!=last) fprintf(stderr,"T %3d action %d reload %d\\n",ph-60,d[65],left);
            last=d[65]; }
            t++;
        }
    }
'''+s[i:]
open(p,'wb').write(s.encode('latin-1'))
