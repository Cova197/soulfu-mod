// <ZZ> This file contains functions to show a little health bar above enemies that were just hit...
//          health_bar_hit()            When a character loses hits (see damage_character())
//          health_bar_update_all()     Once per game update
//          health_bar_draw_all()       After drawing the world
// Byte 235 of CONFIG.DAT turns it off (1 = off)

#define HEALTH_BAR_TIME 180         // Game frames to show the bar after the last hit (62.5 per second)
#define HEALTH_BAR_FADE 30          // Game frames to fade out
#define HEALTH_BAR_WAIT 25          // Game frames before the pale part (what was just lost) shrinks
#define HEALTH_BAR_SHRINK 0.025f    // How fast it shrinks, for each game frame (1.0 is the whole bar)
#define HEALTH_BAR_WIDTH 1.3f       // Half of the width, in feet...  More for big enemies
#define HEALTH_BAR_MAX_WIDTH 3.0f
#define HEALTH_BAR_HEIGHT 0.13f     // Half of the height
#define HEALTH_BAR_BORDER 0.07f
#define HEALTH_BAR_ABOVE 0.8f       // Distance above the head
#define HEALTH_BAR_NEAR 0.85f       // Bar is drawn closer to the camera (at the same size), so nearby fighters do not cover it

static unsigned char health_bar_timer[MAX_CHARACTER];
static unsigned char health_bar_wait[MAX_CHARACTER];
static float health_bar_lost[MAX_CHARACTER];                // Percent of hits shown by the pale part
static float health_bar_z[MAX_CHARACTER];                   // Height above the feet...  Doesn't jump when enemy falls down

//-----------------------------------------------------------------------------------------------
void health_bar_forget(unsigned short character)
{
    // A new character is in this slot...
    health_bar_timer[character] = 0;
}

//-----------------------------------------------------------------------------------------------
void health_bar_hit(unsigned short character, unsigned char start_hits)
{
    unsigned char* character_data = main_character_data[character];

    // Only for enemies...  Not for players and their helpers, or for crates, doors and shopkeepers...
    if(character_data[78] != TEAM_MONSTER && character_data[78] != TEAM_EVIL) return;
    if(character_data[80] == 0 || character_data[80] == 255) return;

    if(health_bar_timer[character] == 0)
    {
        health_bar_lost[character] = start_hits / (float) character_data[80];
        health_bar_z[character] = (float) character_data[175];
    }
    health_bar_timer[character] = HEALTH_BAR_TIME;
    health_bar_wait[character] = HEALTH_BAR_WAIT;
}

//-----------------------------------------------------------------------------------------------
void health_bar_update_all(void)
{
    unsigned short i;
    float percent;

    repeat(i, MAX_CHARACTER)
    {
        if(health_bar_timer[i] > 0)
        {
            if(!main_character_on[i] || main_character_data[i][80] == 0)
            {
                health_bar_timer[i] = 0;
                continue;
            }
            health_bar_timer[i]--;
            // Defeated characters lose their height at once, while they are still falling...
            if(main_character_data[i][82] > 0) health_bar_z[i] += (((float) main_character_data[i][175]) - health_bar_z[i])*0.1f;


            // Shrink the pale part...
            percent = main_character_data[i][82] / (float) main_character_data[i][80];
            if(health_bar_wait[i] > 0)
            {
                health_bar_wait[i]--;
            }
            else
            {
                health_bar_lost[i] -= HEALTH_BAR_SHRINK;
                // Defeated, so no need to wait any longer...
                if(main_character_data[i][82] == 0 && health_bar_lost[i] <= 0.0f && health_bar_timer[i] > HEALTH_BAR_FADE)
                {
                    health_bar_timer[i] = HEALTH_BAR_FADE;
                }
            }
            if(health_bar_lost[i] < percent) health_bar_lost[i] = percent;
        }
    }
}

//-----------------------------------------------------------------------------------------------
static void health_bar_box(float* center_xyz, float left, float right, float half_height, unsigned char red, unsigned char green, unsigned char blue, unsigned char alpha)
{
    // Draws a rectangle that faces the camera...  Left and right are distances from the center
    unsigned char color[4];
    float side, up;
    unsigned char i;

    if(right <= left) return;
    color[0] = red;  color[1] = green;  color[2] = blue;  color[3] = alpha;
    display_color_alpha(color);
    display_start_fan();
    repeat(i, 4)
    {
        side = ((i == 0 || i == 3) ? left : right)*HEALTH_BAR_NEAR;
        up = ((i < 2) ? half_height : -half_height)*HEALTH_BAR_NEAR;
        display_vertex_xyz(center_xyz[X] + rotate_camera_matrix[0]*side + rotate_camera_matrix[2]*up,
                           center_xyz[Y] + rotate_camera_matrix[4]*side + rotate_camera_matrix[6]*up,
                           center_xyz[Z] + rotate_camera_matrix[8]*side + rotate_camera_matrix[10]*up);
    }
    display_end();
}

//-----------------------------------------------------------------------------------------------
void health_bar_draw_all(void)
{
    unsigned short i;
    unsigned char* character_data;
    unsigned char* config = sdf_find_filetype("CONFIG", SDF_FILE_IS_DAT);
    float center_xyz[3];
    float width, percent;
    int fade;

    if(config && ((unsigned char*) sdf_index_get_data(config))[CFG_ENEMY_HEALTH] == 1) return;    // Turned off

    display_texture_off();
    display_shade_off();
    display_blend_trans();
    display_zbuffer_on();
    display_zbuffer_write_off();
    display_cull_off();
    repeat(i, MAX_CHARACTER)
    {
        if(health_bar_timer[i] > 0 && main_character_on[i])
        {
            character_data = main_character_data[i];
            // Don't show where a hidden enemy is, and don't show full bars (healed, training dummy)...
            if(character_data[79] < 128 || character_data[80] == 0 || character_data[82] >= character_data[80]) continue;

            fade = (health_bar_timer[i] < HEALTH_BAR_FADE) ? (health_bar_timer[i]*255)/HEALTH_BAR_FADE : 255;
            width = *((float*) (character_data+160));
            if(width < HEALTH_BAR_WIDTH) width = HEALTH_BAR_WIDTH;
            if(width > HEALTH_BAR_MAX_WIDTH) width = HEALTH_BAR_MAX_WIDTH;
            center_xyz[X] = ((float*) character_data)[X];
            center_xyz[Y] = ((float*) character_data)[Y];
            center_xyz[Z] = ((float*) character_data)[Z] + health_bar_z[i] + HEALTH_BAR_ABOVE;
            center_xyz[X] = camera_xyz[X] + (center_xyz[X]-camera_xyz[X])*HEALTH_BAR_NEAR;
            center_xyz[Y] = camera_xyz[Y] + (center_xyz[Y]-camera_xyz[Y])*HEALTH_BAR_NEAR;
            center_xyz[Z] = camera_xyz[Z] + (center_xyz[Z]-camera_xyz[Z])*HEALTH_BAR_NEAR;
            percent = character_data[82] / (float) character_data[80];

            health_bar_box(center_xyz, -width-HEALTH_BAR_BORDER, width+HEALTH_BAR_BORDER, HEALTH_BAR_HEIGHT+HEALTH_BAR_BORDER, 0, 0, 0, (unsigned char) ((fade*220)>>8));
            health_bar_box(center_xyz, width*(2.0f*percent - 1.0f), width*(2.0f*health_bar_lost[i] - 1.0f), HEALTH_BAR_HEIGHT, 255, 224, 160, (unsigned char) fade);
            if(*((unsigned short*) (character_data+40)) > 0)
            {
                // Poisoned...
                health_bar_box(center_xyz, -width, width*(2.0f*percent - 1.0f), HEALTH_BAR_HEIGHT, 64, 192, 0, (unsigned char) fade);
            }
            else
            {
                health_bar_box(center_xyz, -width, width*(2.0f*percent - 1.0f), HEALTH_BAR_HEIGHT, 224, 0, 0, (unsigned char) fade);
            }
        }
    }
    display_texture_on();
    display_zbuffer_write_on();
    display_cull_on();
}
