// <ZZ> This file contains functions to grab a teammate and to throw them upward...
//      Local player to local player only, out of combat only (both are standing or walking).  Reuses the
//      mount/rider system (same one as CKITTEN.SRC), so the carried teammate follows by itself, and
//      their controls are ignored until they're thrown.
//          grab_update_all()   Once per game update, before the characters are updated
// Byte CFG_GRAB_THROW of CONFIG.DAT turns it off (1 = off)

#define GRAB_RANGE 3.0f                 // How far a teammate can be
#define GRAB_BONE 10                    // Bone that carries the teammate, same as CKITTEN.SRC
#define GRAB_THROW_SPEED 1.3f           // Upward speed of the throw...  Goes higher than the best double jump (IJUMP.SRC)
#define GRAB_THROW_STRENGTH 0.012f      // More speed for each point of Strength...
#define GRAB_MAX_STRENGTH 50            // ...up to this one

#define GRAB_MOUNT(DATA) (*((unsigned short*) ((DATA)+164)))
#define GRAB_RIDER(DATA) (*((unsigned short*) ((DATA)+106)))
#define GRAB_FLAGS(DATA) (*((unsigned short*) ((DATA)+60)))

static unsigned char grab_was_held[MAX_LOCAL_PLAYER];
static unsigned char grab_carrying[MAX_LOCAL_PLAYER];   // TRUE from the grab to the throw
static unsigned short grab_carrier[MAX_LOCAL_PLAYER];   // Character that did the grab

//-----------------------------------------------------------------------------------------------
static unsigned char grab_is_free(unsigned char* data)
{
    // TRUE if a character isn't fighting, riding, or carrying somebody...
    if(GRAB_MOUNT(data) < MAX_CHARACTER || GRAB_RIDER(data) < MAX_CHARACTER) return FALSE;
    if(data[82] == 0) return FALSE;
    return (data[65] == ACTION_STAND || data[65] == ACTION_WALK) && (data[66] == ACTION_STAND || data[66] == ACTION_WALK);
}

//-----------------------------------------------------------------------------------------------
static unsigned short grab_find_teammate(unsigned short self)
{
    // Returns the nearest teammate that can be carried, or MAX_CHARACTER...
    unsigned char* me = main_character_data[self];
    unsigned char* other;
    unsigned short found = MAX_CHARACTER;
    unsigned short character;
    float best = GRAB_RANGE*GRAB_RANGE;
    float dx, dy, dz, distance;
    int i;

    repeat(i, MAX_LOCAL_PLAYER)
    {
        character = local_player_character[i];
        if(character >= MAX_CHARACTER || character == self || !main_character_on[character]) continue;
        other = main_character_data[character];
        if(other[78] != me[78] || !(GRAB_FLAGS(other) & CHAR_CAN_RIDE_MOUNT) || !grab_is_free(other)) continue;
        dx = ((float*) other)[X] - ((float*) me)[X];
        dy = ((float*) other)[Y] - ((float*) me)[Y];
        dz = ((float*) other)[Z] - ((float*) me)[Z];
        distance = dx*dx + dy*dy + dz*dz;
        if(distance < best)
        {
            best = distance;
            found = character;
        }
    }
    return found;
}

//-----------------------------------------------------------------------------------------------
static void grab_teammate(unsigned short self, unsigned short teammate)
{
    unsigned char* me = main_character_data[self];
    unsigned char* rider = main_character_data[teammate];

    GRAB_MOUNT(rider) = self;
    rider[65] = ACTION_RIDE;
    rider[66] = ACTION_RIDE;
    rider[64] = GRAB_BONE;
    rider[67] = EVENT_MOUNTED;
    fast_run_script(main_character_script_start[teammate], FAST_FUNCTION_EVENT, rider);
    GRAB_RIDER(me) = teammate;
    GRAB_FLAGS(me) |= CHAR_CAN_BE_MOUNTED;
}

//-----------------------------------------------------------------------------------------------
static void grab_throw(unsigned short self, unsigned short teammate)
{
    // Starts exactly like the jump of IJUMP.SRC (ACTION_JUMP_BEGIN and CHAR_FALL_ON), so the landing is
    // found the same way, and STANDARD.SRC puts the teammate back to ACTION_STAND.  No push to the side:
    // the teammate steers in the air like after any jump...
    unsigned char* me = main_character_data[self];
    unsigned char* rider = main_character_data[teammate];
    unsigned char strength = (me[86] > GRAB_MAX_STRENGTH) ? GRAB_MAX_STRENGTH : me[86];

    GRAB_MOUNT(rider) = 65535;
    GRAB_RIDER(me) = 65535;
    rider[65] = ACTION_JUMP_BEGIN;
    rider[66] = ACTION_JUMP;
    rider[67] = EVENT_DISMOUNTED;
    fast_run_script(main_character_script_start[teammate], FAST_FUNCTION_EVENT, rider);
    *((float*) (rider+32)) = GRAB_THROW_SPEED + strength*GRAB_THROW_STRENGTH;
    GRAB_FLAGS(rider) |= CHAR_FALL_ON;
    GRAB_FLAGS(rider) &= (65535-CHAR_ON_PLATFORM);
}

//-----------------------------------------------------------------------------------------------
static void grab_update(int player)
{
    unsigned short self = local_player_character[player];
    unsigned short teammate;
    unsigned char on = (self < MAX_CHARACTER && main_character_on[self]);
    unsigned char held = option_is_on(CFG_GRAB_THROW) && player_device_grab[player];
    unsigned char pressed = held && !grab_was_held[player];

    grab_was_held[player] = held;
    if(grab_carrying[player])
    {
        if(!on || self != grab_carrier[player])
        {
            // Player left, or has another body...
            grab_carrying[player] = FALSE;
            return;
        }
        teammate = GRAB_RIDER(main_character_data[self]);
        if(teammate < MAX_CHARACTER && main_character_on[teammate] && GRAB_MOUNT(main_character_data[teammate]) == self)
        {
            if(held) return;
            grab_throw(self, teammate);
        }
        // Thrown, or the teammate is gone some other way (defeated, teleported...)  Nobody else can climb on us
        GRAB_FLAGS(main_character_data[self]) &= (65535-CHAR_CAN_BE_MOUNTED);
        grab_carrying[player] = FALSE;
        return;
    }
    if(pressed && on && player_device_controls_active[player] && grab_is_free(main_character_data[self]))
    {
        teammate = grab_find_teammate(self);
        if(teammate < MAX_CHARACTER)
        {
            grab_teammate(self, teammate);
            grab_carrying[player] = TRUE;
            grab_carrier[player] = self;
        }
    }
}

//-----------------------------------------------------------------------------------------------
void grab_update_all(void)
{
    int i;
    repeat(i, MAX_LOCAL_PLAYER) { grab_update(i); }
}
