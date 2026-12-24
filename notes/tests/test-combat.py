p='mod/'
def sub(f,old,new):
    s=open(p+f,'rb').read().decode('latin-1')
    if '\r\n' in s: old,new=old.replace('\n','\r\n'),new.replace('\n','\r\n')
    assert s.count(old)==1,(f,old,s.count(old))
    open(p+f,'wb').write(s.replace(old,new).encode('latin-1'))
f='source/charact.c'
sub(f,'// Aim assist: during a melee attack,','''// Attack cancel: once the blow has been struck, a player can jump or raise a shield without waiting
// for the end of the swing.  Attacking again still has to wait for the weapon's reload time.
#define CANCEL_DELAY 4          // Game frames to wait after the last strike of the swing
unsigned char attack_struck[MAX_CHARACTER];     // 0 = not struck yet, otherwise 1 + frames since the strike

static unsigned char attack_cancel_allowed(unsigned short self, unsigned char button)
{
    unsigned char* me = main_character_data[self];
    unsigned char* config;
    unsigned char item = me[242+button];
    int k;

    if(me[65] < ACTION_BASH_LEFT || me[65] > ACTION_SLASH_RIGHT) return FALSE;
    if(attack_struck[self] <= CANCEL_DELAY) return FALSE;
    if(item == 1)                                       // ITEM_JUMP...  Only from the ground
    {
        if(!((*((unsigned short*) (me+60))) & (CHAR_ON_GROUND | CHAR_ON_PLATFORM))) return FALSE;
    }
    else if(!(button == 0 && item >= 48 && item <= 55)) // ITEM_SHIELD, ITEM_MIRROR_SHIELD...  Left hand
    {
        return FALSE;
    }
    for(k = 0; k < MAX_LOCAL_PLAYER && local_player_character[k] != self; k++) { }
    if(k == MAX_LOCAL_PLAYER) return FALSE;
    config = sdf_find_filetype("CONFIG", SDF_FILE_IS_DAT);
    if(config && ((unsigned char*) sdf_index_get_data(config))[111] == 1) return FALSE;   // Turned off
    return TRUE;
}

// Aim assist: during a melee attack,''')
sub(f,'''                            character_data[67] = (unsigned char) j;
                            fast_run_script(main_character_script_start[i], FAST_FUNCTION_BUTTONEVENT, character_data);
''','''                            // Let the item think that the character is ready again...  Goes back to the attack if it wasn't used
                            cancelled_action = 0;
                            if(!frozen && attack_cancel_allowed(i, (unsigned char) j))
                            {
                                cancelled_action = character_data[65];
                                character_data[65] = ACTION_STAND;
                            }
                            character_data[67] = (unsigned char) j;
                            fast_run_script(main_character_script_start[i], FAST_FUNCTION_BUTTONEVENT, character_data);
                            if(cancelled_action && character_data[65] == ACTION_STAND)
                            {
                                character_data[65] = cancelled_action;
                            }
''')
sub(f,'    unsigned short facing_before, aim_facing;\n','    unsigned short facing_before, aim_facing;\n    unsigned char cancelled_action;\n')
sub(f,'''            // Do frame events and callback...
            if((''','''            // Remember when the blow of the current attack was struck...
            if(character_data[65] < ACTION_BASH_LEFT || character_data[65] > ACTION_SLASH_RIGHT || action != character_data[65])
            {
                attack_struck[i] = 0;
            }
            else if(!frozen)
            {
                if(frame_event_flags & 8) attack_struck[i] = 1;
                else if(attack_struck[i] > 0 && attack_struck[i] < 255) attack_struck[i]++;
            }


            // Do frame events and callback...
            if((''')
sub('datadir/WSETTING.SRC','''    old = FileReadByte("FILE:CONFIG.DAT", 107)
    if(old == 0)
      old = 255
''','''    old = 1
    if(FileReadByte("FILE:CONFIG.DAT", 111) == 1)
      old = 0
    new = WindowYesBox(old, 0.5, 8.0)
    WindowString(WHITE, 2.0, 8.0, "Attack cancel")
    if(new != old)
      FileWriteByte("FILE:CONFIG.DAT", 111, 1-new)

    old = FileReadByte("FILE:CONFIG.DAT", 107)
    if(old == 0)
      old = 255
''')
