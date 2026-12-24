// <ZZ> This file contains functions to give each local player a part of the screen...
//      The camera is made of a lot of global variables (see display.c).  Each view keeps its own copy of them, and
//      split_select() puts the ones of a view in the globals.  The rest of the code doesn't know that there's more
//      than one.  View 0 is always the one in the globals, except while another view is being used...
//          split_update()              Once per drawn frame, before the game updates
//          split_camera_position()     Instead of display_camera_position()
//          split_draw_begin()          Before drawing the world for a view
//          split_draw_end()            After
//      2 players are side by side, the third one is below, and 4 players have a quarter of the screen each.
// Byte 233 of CONFIG.DAT turns it off (1 = off)

#define SPLIT_BORDER 0.75f      // Half of the width of the black lines between the views

typedef struct
{
    unsigned short rotation_xy[2];
    int rotation_add_xy[2];
    float distance;
    float to_distance;
    float camera[3];
    float target[3];
    float map_side[2];
    float last_camera[3];       // For smooth motion...
    float last_target[3];
} SPLIT_VIEW;

int split_count = 1;                                // Number of views...  1 is the usual shared camera
static SPLIT_VIEW split_view[MAX_LOCAL_PLAYER];
static int split_player[MAX_LOCAL_PLAYER];          // Local player of each view
static int split_current = 0;                       // View that's in the global variables
static float split_real_virtual_xy[2];
static float split_real_mouse_xy[4];
static unsigned char* split_real_mouse_object;
static float split_real_projection[16];
static unsigned char split_real_alpha[MAX_CHARACTER];

//-----------------------------------------------------------------------------------------------
static void split_copy(SPLIT_VIEW* view, unsigned char save)
{
    #define SPLIT_COPY(A, B) { if(save) { memcpy(A, B, sizeof(A)); } else { memcpy(B, A, sizeof(A)); } }
    SPLIT_COPY(view->rotation_xy, camera_rotation_xy);
    SPLIT_COPY(view->rotation_add_xy, camera_rotation_add_xy);
    SPLIT_COPY(view->camera, camera_xyz);
    SPLIT_COPY(view->target, target_xyz);
    SPLIT_COPY(view->map_side, map_side_xy);
    SPLIT_COPY(view->last_camera, smooth_last_camera_xyz);
    SPLIT_COPY(view->last_target, smooth_last_target_xyz);
    if(save) { view->distance = camera_distance;  view->to_distance = camera_to_distance; }
    else     { camera_distance = view->distance;  camera_to_distance = view->to_distance; }
}

//-----------------------------------------------------------------------------------------------
void split_select(int view)
{
    if(split_count < 2 || view == split_current || view < 0 || view >= split_count) return;
    split_copy(&split_view[split_current], TRUE);
    split_current = view;
    split_copy(&split_view[view], FALSE);
}

//-----------------------------------------------------------------------------------------------
int split_view_of_player(int player)
{
    int i;
    repeat(i, split_count)
    {
        if(split_count > 1 && split_player[i] == player) return i;
    }
    return 0;
}

//-----------------------------------------------------------------------------------------------
int split_view_of_character(unsigned short character)
{
    // For a player, or for something that a player is riding...  0 for the others
    unsigned short rider;
    int i;
    if(split_count < 2 || character >= MAX_CHARACTER) return 0;
    rider = *((unsigned short*) (main_character_data[character]+106));
    repeat(i, split_count)
    {
        if(local_player_character[split_player[i]] == character) return i;
        if(rider < MAX_CHARACTER && local_player_character[split_player[i]] == rider) return i;
    }
    return 0;
}

//-----------------------------------------------------------------------------------------------
int split_view_near(float* xyz)
{
    // View that's the closest to something, for sounds...
    float distance_xyz[3];
    float* view_target;
    float distance, best = 0.0f;
    int i, best_view = 0;
    if(split_count < 2) return 0;
    repeat(i, split_count)
    {
        view_target = (i == split_current) ? target_xyz : split_view[i].target;
        distance_xyz[X] = xyz[X]-view_target[X];
        distance_xyz[Y] = xyz[Y]-view_target[Y];
        distance_xyz[Z] = xyz[Z]-view_target[Z];
        distance = dot_product(distance_xyz, distance_xyz);
        if(i == 0 || distance < best) { best = distance;  best_view = i; }
    }
    return best_view;
}

//-----------------------------------------------------------------------------------------------
float* split_target(int view)
{
    return (split_count < 2 || view == split_current) ? target_xyz : split_view[view].target;
}

//-----------------------------------------------------------------------------------------------
float* split_map_side(int view)
{
    return (split_count < 2 || view == split_current) ? map_side_xy : split_view[view].map_side;
}

//-----------------------------------------------------------------------------------------------
void split_get_area(int view, float* area)
{
    // Left, top, width and height of a view, in window units (300 high)
    area[0] = 0.0f;  area[1] = 0.0f;  area[2] = virtual_x;  area[3] = virtual_y;
    if(split_count < 2) return;
    if(split_count > 2)
    {
        area[3] *= 0.5f;
        if(view > 1) area[1] = area[3];
        if(split_count == 3 && view == 2) return;
    }
    area[2] *= 0.5f;
    if(view & 1) area[0] = area[2];
}

//-----------------------------------------------------------------------------------------------
void split_camera_position(unsigned short times_to_slog, float slog_weight, float slog_z_weight)
{
    int i;
    signed short shake = screen_shake_timer;

    display_camera_player = -1;
    if(split_count < 2)
    {
        display_camera_position(times_to_slog, slog_weight, slog_z_weight);
        return;
    }
    repeat(i, split_count)
    {
        // The shake must only be counted once...
        screen_shake_timer = shake;
        split_select(i);
        display_camera_player = split_player[i];
        display_camera_position(times_to_slog, slog_weight, slog_z_weight);
    }
    display_camera_player = -1;
    split_select(0);
}

//-----------------------------------------------------------------------------------------------
void split_camera_reset(void)
{
    // Puts the camera right on the players...
    int i;
    repeat(i, split_count)
    {
        split_select(i);
        target_xyz[X] = 0.0f;
        target_xyz[Y] = 0.0f;
        target_xyz[Z] = 5.0f;
    }
    split_select(0);
    split_camera_position(1, 0.0f, 0.0f);
}

//-----------------------------------------------------------------------------------------------
void split_set_zoom(float distance)
{
    int i;
    clip(MIN_CAMERA_DISTANCE, distance, MAX_CAMERA_DISTANCE);
    repeat(i, split_count)
    {
        split_select(i);
        camera_to_distance = distance;
    }
    split_select(0);
}

//-----------------------------------------------------------------------------------------------
void split_set_spin(unsigned short spin)
{
    // Doors turn the camera...  Turn all of the views by the same amount, so they stay as they were chosen
    unsigned short turn = spin - camera_rotation_xy[X];
    int i;
    repeat(i, split_count)
    {
        split_select(i);
        camera_rotation_xy[X] += turn;
    }
    split_select(0);
}

//-----------------------------------------------------------------------------------------------
void split_smooth_remember(void)
{
    // Remembers the cameras before a game update (or forgets the movement)...
    int i;
    repeat(i, split_count)
    {
        split_select(i);
        smooth_camera_remember();
    }
    split_select(0);
}

//-----------------------------------------------------------------------------------------------
void split_update(void)
{
    // Finds out who's playing, and changes the views if needed...
    unsigned char* config = sdf_find_filetype("CONFIG", SDF_FILE_IS_DAT);
    int player[MAX_LOCAL_PLAYER];
    int count = 0;
    int i;
    SPLIT_VIEW start;
    unsigned char changed;

    if(play_game_active)
    {
        repeat(i, MAX_LOCAL_PLAYER)
        {
            // Defeated players keep their view...
            if(player_device_type[i] && local_player_character[i] < MAX_CHARACTER)
            {
                player[count] = i;
                count++;
            }
        }
    }
    if(count < 2 || (config && ((unsigned char*) sdf_index_get_data(config))[CFG_SPLIT_SCREEN] == 1)) count = 1;


    changed = (count != split_count);
    repeat(i, count) { if(count > 1 && player[i] != split_player[i]) changed = TRUE; }
    if(!changed) return;


    // Start all of the views from the one we had...
    split_select(0);
    split_copy(&start, TRUE);
    split_count = count;
    split_current = 0;
    if(count > 1)
    {
        repeat(i, count)
        {
            split_view[i] = start;
            split_player[i] = player[i];
        }
        split_camera_position(1, 0.0f, 0.0f);
        split_smooth_remember();
    }
}

//-----------------------------------------------------------------------------------------------
static void split_see_through(unsigned char start)
{
    // Doors and trees are see-through when the camera is behind them (see CDOOR.SRC and CTREE.SRC)...  Has to be done again for each view
    static unsigned char* script[2] = {NULL, NULL};
    unsigned char* index;
    float* front;
    float value;
    int i, j;

    repeat(j, 2)
    {
        index = sdf_find_filetype(j ? "CTREE" : "CDOOR", SDF_FILE_IS_RUN);
        script[j] = index ? sdf_index_get_data(index) : NULL;
    }
    repeat(i, MAX_CHARACTER)
    {
        if(!main_character_on[i]) continue;
        repeat(j, 2)
        {
            if(script[j] == NULL || main_character_script_start[i] != script[j]) continue;
            if(start)
            {
                split_real_alpha[i] = main_character_data[i][79];
                front = (float*) (main_character_data[i]+120);
                value = (front[Y]*map_side_xy[X] - front[X]*map_side_xy[Y])*200.0f + 192.0f;
                clip((j ? 128.0f : 64.0f), value, 255.0f);
                main_character_data[i][79] = (unsigned char) value;
            }
            else
            {
                main_character_data[i][79] = split_real_alpha[i];
            }
        }
    }
}

//-----------------------------------------------------------------------------------------------
void split_draw_begin(int view)
{
    // Everything that depends on the size of the screen is changed to the size of the view, until split_draw_end()
    float area[4];
    float scale, frustum_x, frustum_y;
    int left, bottom, right, top;

    if(split_count < 2) return;
    split_select(view);
    split_get_area(view, area);
    left   = (int) (area[0]*screen_x/virtual_x + 0.5f);
    right  = (int) ((area[0]+area[2])*screen_x/virtual_x + 0.5f);
    top    = (int) (area[1]*screen_y/virtual_y + 0.5f);
    bottom = (int) ((area[1]+area[3])*screen_y/virtual_y + 0.5f);
    display_viewport(left, screen_y-bottom, right-left, bottom-top);


    // Other views aren't touched by lines and points...
    glScissor(left, screen_y-bottom, right-left, bottom-top);
    glEnable(GL_SCISSOR_TEST);


    // Views are always 300 units high, so characters are shown with the same height in all of them...
    split_real_virtual_xy[X] = virtual_x;
    split_real_virtual_xy[Y] = virtual_y;
    scale = virtual_y/area[3];
    virtual_x = area[2]*scale;


    // Cursor only touches characters in the view that it's in...
    split_real_mouse_xy[0] = mouse_x;
    split_real_mouse_xy[1] = mouse_y;
    split_real_mouse_xy[2] = mouse_last_x;
    split_real_mouse_xy[3] = mouse_last_y;
    split_real_mouse_object = mouse_last_object;
    if(mouse_x < area[0] || mouse_y < area[1] || mouse_x >= area[0]+area[2] || mouse_y >= area[1]+area[3])
    {
        if(mouse_last_object == NULL) mouse_last_object = main_window_data[0];
    }
    mouse_x = (mouse_x-area[0])*scale;
    mouse_y = (mouse_y-area[1])*scale;
    mouse_last_x = (mouse_last_x-area[0])*scale;
    mouse_last_y = (mouse_last_y-area[1])*scale;


    glGetFloatv(GL_PROJECTION_MATRIX, split_real_projection);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    frustum_x = virtual_x / 1000.0f;
    frustum_y = virtual_y / 1000.0f;
    glFrustum(-frustum_x, frustum_x, -frustum_y, frustum_y, ZNEAR, MAX_TERRAIN_DISTANCE);
    glMatrixMode(GL_MODELVIEW);
}

//-----------------------------------------------------------------------------------------------
void split_draw_end(void)
{
    if(split_count < 2) return;
    split_see_through(FALSE);
    virtual_x = split_real_virtual_xy[X];
    virtual_y = split_real_virtual_xy[Y];
    mouse_x = split_real_mouse_xy[0];
    mouse_y = split_real_mouse_xy[1];
    mouse_last_x = split_real_mouse_xy[2];
    mouse_last_y = split_real_mouse_xy[3];
    mouse_last_object = split_real_mouse_object;
    glDisable(GL_SCISSOR_TEST);
    display_viewport(0, 0, screen_x, screen_y);
    glMatrixMode(GL_PROJECTION);
    glLoadMatrixf(split_real_projection);
    glMatrixMode(GL_MODELVIEW);


    // Same settings as at the start of a frame, for the next view...
    display_shade_on();
    display_zbuffer_on();
    display_blend_off();
}

//-----------------------------------------------------------------------------------------------
static void split_draw_line(float left, float top, float right, float bottom)
{
    display_start_fan();
        display_vertex_xy(left, top);
        display_vertex_xy(right, top);
        display_vertex_xy(right, bottom);
        display_vertex_xy(left, bottom);
    display_end();
}

//-----------------------------------------------------------------------------------------------
void split_draw_borders(void)
{
    // Black lines between the views...  Window camera has to be setup already
    float x = virtual_x*0.5f;
    float y = virtual_y*0.5f;

    if(split_count < 2) return;
    display_texture_off();
    display_cull_off();
    display_color(black);
    split_draw_line(x-SPLIT_BORDER, 0.0f, x+SPLIT_BORDER, (split_count == 3) ? y : virtual_y);
    if(split_count > 2) split_draw_line(0.0f, y-SPLIT_BORDER, virtual_x, y+SPLIT_BORDER);
    display_cull_on();
    display_texture_on();
}
