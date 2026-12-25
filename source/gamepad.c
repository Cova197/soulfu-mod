// Gamepads...  Included by input.c
//
// SDL knows the layout of most gamepads (Xbox, PlayStation, Switch...), so those are read through SDL_GameController and
// always get the same button numbers, whatever the brand.  Reading them as plain joysticks doesn't work, because
// each brand has its own axis order (the left trigger of a DualSense is where the right stick of an Xbox pad is).
// Anything that SDL doesn't know still goes through the joystick events in input_read()...
#define PAD_A             1     // Cross
#define PAD_BACK          5     // Create
#define PAD_START         7     // Options
#define PAD_L3            8
#define PAD_R3            9
#define PAD_DPAD         20     // Up, down, left, right
#define PAD_RSTICK_LEFT  24
#define PAD_RSTICK_UP    25
#define PAD_L2           26
#define PAD_RSTICK_RIGHT 27
#define PAD_RSTICK_DOWN  28
#define PAD_R2           29

#define PAD_STICK_DEAD   0.20f  // Worn sticks don't rest in the exact middle
#define PAD_STICK_FULL   0.95f  // ...and don't always reach the edge
#define PAD_CURSOR_SPEED 380.0f // Window units per second (the screen is 400 wide)
#define PAD_TAP_TIME     250    // Milliseconds...  A shorter press on the sprint button keeps sprinting

SDL_GameController* joystick_pad[MAX_JOYSTICK]; // NULL if SDL doesn't know the layout
float joystick_rstick_xy[MAX_JOYSTICK][2];      // Right stick, -1.0 to 1.0
unsigned char pad_cursor_mode[MAX_JOYSTICK];    // TRUE if the right stick moves the cursor, FALSE if it turns the camera
static unsigned char pad_cursor_flip[MAX_JOYSTICK]; // R3 swaps the two
static unsigned char pad_menu_timer = 0;        // Set by windows that need the cursor while playing (training room)
static unsigned char pad_items_timer[MAX_LOCAL_PLAYER]; // Same thing, for the inventory of a player
static unsigned char pad_share_timer[MAX_LOCAL_PLAYER]; // Set while a player wants to share an item (cursor reaches every player's inventory)
static unsigned char pad_cursor_last[MAX_JOYSTICK]; // In the inventory, TRUE if the cursor was moved after the left stick
unsigned char player_device_page[MAX_LOCAL_PLAYER]; // TRUE if player just pressed the sprint button, to change the inventory page
unsigned char pad_last_click = FALSE;           // TRUE if the last click came from a gamepad
static unsigned char pad_hold_joystick = 0;     // Joystick (+1) that's holding the mouse button, 0 for nobody
static unsigned char pad_clicked[MAX_JOYSTICK]; // Button that has just clicked a window, so it doesn't attack too

// With several players, each gamepad has its own cursor for the inventory and for the training menu...  The one of the
// mouse is still used by everything else.  They're swapped while the window of a player is running (see main_loop())
typedef struct
{
    float x, y, last_x, last_y;
    unsigned char down[MAX_MOUSE_BUTTON];
    unsigned char pressed[MAX_MOUSE_BUTTON];
    unsigned char unpressed[MAX_MOUSE_BUTTON];
    unsigned char* last_object;
    unsigned char* current_object;
    unsigned char* last_click_object;
    unsigned short last_item;
    unsigned short current_item;
    unsigned char last_click;
    char text[MAX_STRING_SIZE];
} PAD_CURSOR;
static PAD_CURSOR pad_cursor[MAX_LOCAL_PLAYER];
static unsigned char pad_cursor_on[MAX_LOCAL_PLAYER];       // TRUE if this player is using his own cursor
static int pad_menu_player = 0;                             // Player who opened the training menu
#define PAD_WINDOW_PLAYER 16                                // Spot of the player number in the data of WSTATUS (stat02h)

//-------------------------------------------------------------------------------------------
static void pad_open(int i)
{
    joystick_pad[i] = NULL;
    joystick_rstick_xy[i][X] = 0.0f;
    joystick_rstick_xy[i][Y] = 0.0f;
#ifndef __ANDROID__
    if(SDL_IsGameController(i)) joystick_pad[i] = SDL_GameControllerOpen(i);
    log_message("INFO:       %s", joystick_pad[i] ? "Known gamepad" : "Unknown layout, read as a plain joystick");
#endif
}

//-------------------------------------------------------------------------------------------
static void pad_close(int i)
{
    if(joystick_pad[i]) SDL_GameControllerClose(joystick_pad[i]);
    joystick_pad[i] = NULL;
}

//-------------------------------------------------------------------------------------------
static unsigned char pad_button_is_bound(int joystick, unsigned short button)
{
    int i, j;
    repeat(i, MAX_LOCAL_PLAYER)
    {
        if(player_device_type[i] == joystick + PLAYER_DEVICE_JOYSTICK_1)
        {
            repeat(j, MAX_PLAYER_DEVICE_BUTTON)
            {
                if(player_device_button[i][j] == button) return TRUE;
            }
        }
    }
    return FALSE;
}

//-------------------------------------------------------------------------------------------
static void pad_set_button(int i, unsigned short button, unsigned char down)
{
    int j;
    if(down == joystick_button_down[i][button]) return;
    joystick_button_down[i][button] = down;
    if(!down)
    {
        joystick_button_unpressed[i][button] = TRUE;
        return;
    }
    joystick_button_pressed[i][button] = TRUE;
    last_btn_pressed = button;

    // So that a keyboard isn't needed to pause or to open the training menu...
    if(play_game_active && !pad_button_is_bound(i, button))
    {
        if(button == PAD_START) window_key_pressed[SDL_SCANCODE_ESCAPE] = TRUE;
        if(button == PAD_BACK)
        {
            window_key_pressed[SDL_SCANCODE_F1] = TRUE;
            repeat(j, MAX_LOCAL_PLAYER) { if(player_device_type[j] == i + PLAYER_DEVICE_JOYSTICK_1) pad_menu_player = j; }
        }
    }
}

//-------------------------------------------------------------------------------------------
static void pad_read_stick(int i, SDL_GameControllerAxis axis, float* x, float* y)
{
    // Round dead zone, so the direction stays exact near the middle and along the sides...
    float size, scale;
    *x = SDL_GameControllerGetAxis(joystick_pad[i], axis) / 32767.0f;
    *y = SDL_GameControllerGetAxis(joystick_pad[i], axis+1) / 32767.0f;
    size = (float) sqrt((*x)*(*x) + (*y)*(*y));
    scale = 0.0f;
    if(size > PAD_STICK_DEAD)
    {
        scale = (size-PAD_STICK_DEAD) / (PAD_STICK_FULL-PAD_STICK_DEAD);
        if(scale > 1.0f) scale = 1.0f;
        scale = scale / size;
    }
    *x *= scale;
    *y *= scale;
}

//-------------------------------------------------------------------------------------------
static void pad_set_axis_button(int i, unsigned short button, float value)
{
    // Needs a clear push, and doesn't flicker when it's half way...
    pad_set_button(i, button, value > (joystick_button_down[i][button] ? 0.30f : 0.50f));
}

//-------------------------------------------------------------------------------------------
static void pad_read_all(void)
{
    // Called once per drawn frame, after the events...
    int i, j;
    float x, y;
    static const unsigned char number[] = { 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, PAD_DPAD, PAD_DPAD+1, PAD_DPAD+2, PAD_DPAD+3, 12, 13, 14, 15, 16, 17 };

    repeat(i, MAX_JOYSTICK)
    {
        if(joystick_pad[i] == NULL) continue;
        pad_read_stick(i, SDL_CONTROLLER_AXIS_LEFTX, &joystick_position_xy[i][X], &joystick_position_xy[i][Y]);
        pad_read_stick(i, SDL_CONTROLLER_AXIS_RIGHTX, &x, &y);
        joystick_rstick_xy[i][X] = x;
        joystick_rstick_xy[i][Y] = y;
        pad_set_axis_button(i, PAD_RSTICK_LEFT, -x);
        pad_set_axis_button(i, PAD_RSTICK_RIGHT, x);
        pad_set_axis_button(i, PAD_RSTICK_UP, -y);
        pad_set_axis_button(i, PAD_RSTICK_DOWN, y);
        pad_set_axis_button(i, PAD_L2, SDL_GameControllerGetAxis(joystick_pad[i], SDL_CONTROLLER_AXIS_TRIGGERLEFT) / 32767.0f);
        pad_set_axis_button(i, PAD_R2, SDL_GameControllerGetAxis(joystick_pad[i], SDL_CONTROLLER_AXIS_TRIGGERRIGHT) / 32767.0f);
        repeat(j, (int) sizeof(number))
        {
            pad_set_button(i, number[j], SDL_GameControllerGetButton(joystick_pad[i], (SDL_GameControllerButton) j) != 0);
        }
    }
}

//-------------------------------------------------------------------------------------------
static int pad_num_player(void)
{
    int i, count = 0;
    repeat(i, MAX_LOCAL_PLAYER)
    {
        if(player_device_type[i] && local_player_character[i] < MAX_CHARACTER) count++;
    }
    return count;
}

//-------------------------------------------------------------------------------------------
int pad_first_player(unsigned char keyboard)
{
    // First player with a keyboard, or first player...  For whoever opens the training menu
    int i, first = -1;
    repeat(i, MAX_LOCAL_PLAYER)
    {
        if(player_device_type[i] == PLAYER_DEVICE_KEYBOARD) return i;
        if(player_device_type[i] && first < 0) first = i;
    }
    return (first < 0) ? 0 : first;
}

//-------------------------------------------------------------------------------------------
static unsigned char* pad_find_window(char* name, int player)
{
    // Returns the data of a window, or NULL...  Player is -1 if it doesn't matter
    unsigned char* script = sdf_find_filetype(name, SDF_FILE_IS_RUN);
    int i, j;
    if(script == NULL) return NULL;
    script = sdf_index_get_data(script);
    repeat(i, main_used_window_count)
    {
        j = main_window_order[i];
        if(main_window_script_start[j] == script && (player < 0 || main_window_data[j][PAD_WINDOW_PLAYER] == player)) return main_window_data[j];
    }
    return NULL;
}

//-------------------------------------------------------------------------------------------
unsigned char pad_is_sharing(void);

int pad_window_cursor(int window)
{
    // Returns the player whose own cursor is used by a window, or -1 for the cursor of the mouse...
    static char* name[2] = { "WSTATUS", "WTRAIN" };
    unsigned char* script;
    float x, y;
    int i, player;
    if(!play_game_active || pause_active || pad_num_player() < 2) return -1;
    if(pad_is_sharing()) return -1;  // Reach any player's inventory with the shared cursor (see pad_cursor_update)...
    repeat(i, 2)
    {
        script = sdf_find_filetype(name[i], SDF_FILE_IS_RUN);
        if(script && main_window_script_start[window] == sdf_index_get_data(script))
        {
            if(i && player_device_type[pad_first_player(TRUE)] == PLAYER_DEVICE_KEYBOARD && !mouse_look && (mouse_x != mouse_last_x || mouse_y != mouse_last_y) && !mouse_down[0] && !mouse_down[1] && !mouse_down[2])
            {
                // Mouse can always use the training menu, even if it was opened with a gamepad...
                x = (mouse_x - ((float*) main_window_data[window])[X]) / script_window_scale;
                y = (mouse_y - ((float*) main_window_data[window])[Y]) / script_window_scale;
                if(x > -13.0f && x < 13.0f && y > -2.0f && y < 23.5f && pad_menu_timer > 0) pad_menu_player = pad_first_player(TRUE);
            }
            player = i ? pad_menu_player : main_window_data[window][PAD_WINDOW_PLAYER];
            if(player >= 0 && player < MAX_LOCAL_PLAYER && player_device_type[player] >= PLAYER_DEVICE_JOYSTICK_1) return player;
        }
    }
    return -1;
}

//-------------------------------------------------------------------------------------------
void pad_cursor_swap(int player)
{
    // Exchanges the cursor of the mouse with the one of a player...  Has to be called again to put it back
    #define PAD_SWAP(TYPE, A, B) { TYPE swap_temp;  memcpy(&swap_temp, &(A), sizeof(TYPE));  memcpy(&(A), &(B), sizeof(TYPE));  memcpy(&(B), &swap_temp, sizeof(TYPE)); }
    PAD_CURSOR* c;
    int i;
    if(player < 0) return;
    c = &pad_cursor[player];
    PAD_SWAP(float, c->x, mouse_x);
    PAD_SWAP(float, c->y, mouse_y);
    PAD_SWAP(float, c->last_x, mouse_last_x);
    PAD_SWAP(float, c->last_y, mouse_last_y);
    repeat(i, MAX_MOUSE_BUTTON)
    {
        PAD_SWAP(unsigned char, c->down[i], mouse_down[i]);
        PAD_SWAP(unsigned char, c->pressed[i], mouse_pressed[i]);
        PAD_SWAP(unsigned char, c->unpressed[i], mouse_unpressed[i]);
    }
    PAD_SWAP(unsigned char*, c->last_object, mouse_last_object);
    PAD_SWAP(unsigned char*, c->current_object, mouse_current_object);
    PAD_SWAP(unsigned char*, c->last_click_object, mouse_last_click_object);
    PAD_SWAP(unsigned short, c->last_item, mouse_last_item);
    PAD_SWAP(unsigned short, c->current_item, mouse_current_item);
    PAD_SWAP(unsigned char, c->last_click, pad_last_click);
    repeat(i, MAX_STRING_SIZE) { PAD_SWAP(char, c->text[i], mouse_text[i]); }
}

//-------------------------------------------------------------------------------------------
static void pad_cursor_move(int i, float* x, float* y, float seconds, float* area)
{
    // Slow near the middle to aim, fast at the edge...  Doesn't depend on the speed of the screen
    float speed = (float) sqrt(joystick_rstick_xy[i][X]*joystick_rstick_xy[i][X] + joystick_rstick_xy[i][Y]*joystick_rstick_xy[i][Y]);
    speed = speed * PAD_CURSOR_SPEED * mouse_speed_factor(CFG_CURSOR_SPEED) * seconds;
    *x += joystick_rstick_xy[i][X]*speed;
    *y += joystick_rstick_xy[i][Y]*speed;
    clip(area[0], *x, (area[0]+area[2]));
    clip(area[1], *y, (area[1]+area[3]));
}

//-------------------------------------------------------------------------------------------
static void pad_cursor_update(void)
{
    // Moves the cursors with the right stick, and clicks with the A button (cross).  Called by input_update()
    static Uint32 last_time = 0;
    static unsigned char last_menu[MAX_JOYSTICK];
    Uint32 now = SDL_GetTicks();
    float seconds = (now-last_time) * 0.001f;
    float screen_area[4], area[4];
    unsigned char kind, menu, items, training, target, shared, own, share;
    unsigned char* window;
    PAD_CURSOR* c;
    int i, j, player, num_player;

    last_time = now;
    if(seconds > 0.05f) seconds = 0.05f;
    screen_area[0] = 0.0f;  screen_area[1] = 0.0f;  screen_area[2] = virtual_x;  screen_area[3] = virtual_y;
    num_player = play_game_active ? pad_num_player() : 0;


    // Start of a new frame for the cursors of the players...  Same as input_update() does for the mouse
    repeat(j, MAX_LOCAL_PLAYER)
    {
        c = &pad_cursor[j];
        if(c->pressed[BUTTON0]) c->last_click_object = c->current_object;
        c->last_object = c->current_object;
        c->last_item = c->current_item;
        c->current_object = NULL;
        c->current_item = NO_ITEM;
        c->last_x = c->x;
        c->last_y = c->y;
        c->last_click = TRUE;
        repeat(i, MAX_MOUSE_BUTTON) { c->pressed[i] = FALSE;  c->unpressed[i] = FALSE; }
        c->text[0] = 0;
        pad_cursor_on[j] = FALSE;
    }


    // Let go of the click, even if the cursor has left the window...
    if(pad_hold_joystick > 0 && !joystick_button_down[pad_hold_joystick-1][PAD_A])
    {
        mouse_unpressed[BUTTON0] = TRUE;
        mouse_down[BUTTON0] = FALSE;
        pad_hold_joystick = 0;
    }

    repeat(i, MAX_JOYSTICK)
    {
        pad_clicked[i] = 0;
        pad_cursor_mode[i] = FALSE;

        // Any gamepad works in the main menu, but only the ones that play during the game...
        player = MAX_LOCAL_PLAYER;
        repeat(j, MAX_LOCAL_PLAYER)
        {
            if(player_device_type[j] == i + PLAYER_DEVICE_JOYSTICK_1) player = j;
        }
        c = (player < MAX_LOCAL_PLAYER) ? &pad_cursor[player] : NULL;
        if(c && c->down[BUTTON0] && (joystick_pad[i] == NULL || !joystick_button_down[i][PAD_A]))
        {
            c->unpressed[BUTTON0] = TRUE;
            c->down[BUTTON0] = FALSE;
        }
        if(joystick_pad[i] == NULL) continue;
        if(play_game_active && player == MAX_LOCAL_PLAYER) continue;


        // Is there something to click on?
        items = play_game_active && !pause_active && pad_items_timer[player] > 0;
        training = play_game_active && !pause_active && pad_menu_timer > 0 && (num_player < 2 || pad_menu_player == player);
        target = play_game_active && enchant_cursor_active && (num_player < 2 || local_player_character[player] == enchant_cursor_character);
        shared = !play_game_active || pause_active || target || global_block_keyboard_timer > 0;
        share = items && pad_share_timer[player] > 0;
        own = (num_player > 1) && !shared && (items || training) && !share;
        menu = shared || items || training;
        kind = (shared ? 1 : 0) | (items ? 2 : 0) | (training ? 4 : 0) | (target ? 8 : 0) | (own ? 16 : 0);
        if(kind != last_menu[i])
        {
            pad_cursor_flip[i] = FALSE;
            if(menu && play_game_active && (items || training || target))
            {
                // Put the cursor on what was just opened, so it doesn't have to be looked for...
                split_get_area(split_view_of_player(player), area);
                area[0] += area[2]*0.5f;
                area[1] += area[3]*(target ? 0.5f : 0.8f);
                window = NULL;
                if(training && !target) window = pad_find_window("WTRAIN", -1);
                if(window)
                {
                    area[0] = ((float*) window)[X];
                    area[1] = ((float*) window)[Y] + 60.0f;
                }
                if(own)
                {
                    c->x = area[0];  c->last_x = area[0];
                    c->y = area[1];  c->last_y = area[1];
                }
                else if(num_player < 2 || target)
                {
                    mouse_x = area[0];  mouse_last_x = area[0];
                    mouse_y = area[1];  mouse_last_y = area[1];
                }
            }
        }
        last_menu[i] = kind;
        if(!play_game_active) pad_cursor_flip[i] = FALSE;
        if(play_game_active && joystick_button_pressed[i][PAD_R3] && !pad_button_is_bound(i, PAD_R3))
        {
            pad_cursor_flip[i] = !pad_cursor_flip[i];
            mouse_idle_timer = 0;
        }
        if(menu == pad_cursor_flip[i]) continue;
        pad_cursor_mode[i] = TRUE;
        if(own) pad_cursor_on[player] = TRUE;


        if(joystick_rstick_xy[i][X] != 0.0f || joystick_rstick_xy[i][Y] != 0.0f)
        {
            if(own)
            {
                split_get_area(split_view_of_player(player), area);
                pad_cursor_move(i, &c->x, &c->y, seconds, training ? screen_area : area);
            }
            else
            {
                pad_cursor_move(i, &mouse_x, &mouse_y, seconds, screen_area);
                mouse_idle_timer = 0;
            }
            pad_cursor_last[i] = TRUE;
        }
        else if(items)
        {
            // The inventory can also be used with the left stick or the d-pad...  Then the cursor doesn't click
            if(player_device_xy[player][X] != 0.0f || player_device_xy[player][Y] != 0.0f) pad_cursor_last[i] = FALSE;
        }
        if(items && !shared && !pad_cursor_last[i]) continue;


        // Click...
        if(!joystick_button_pressed[i][PAD_A]) continue;
        if(own)
        {
            if(c->last_object && !c->down[BUTTON0])
            {
                c->pressed[BUTTON0] = TRUE;
                c->down[BUTTON0] = TRUE;
                pad_clicked[i] = PAD_A;
            }
        }
        else if(!mouse_down[BUTTON0] && (mouse_last_object || target || !play_game_active))
        {
            mouse_pressed[BUTTON0] = TRUE;
            mouse_down[BUTTON0] = TRUE;
            mouse_idle_timer = 0;
            pad_last_click = TRUE;
            pad_hold_joystick = (unsigned char) (i+1);
            pad_clicked[i] = PAD_A;
        }
    }
    if(pad_menu_timer > 0) pad_menu_timer--;
    repeat(i, MAX_LOCAL_PLAYER)
    {
        if(pad_items_timer[i] > 0) pad_items_timer[i]--;
        else repeat(j, MAX_JOYSTICK) { if(player_device_type[i] == j + PLAYER_DEVICE_JOYSTICK_1) pad_cursor_last[j] = FALSE; }
        if(pad_share_timer[i] > 0) pad_share_timer[i]--;
    }
}

//-------------------------------------------------------------------------------------------
unsigned char pad_is_sharing(void)
{
    // TRUE while any player is holding the item-sharing gesture, so every open inventory
    // uses the plain mouse cursor instead of each player's own one (see pad_window_cursor)...
    int i;
    repeat(i, MAX_LOCAL_PLAYER) { if(pad_share_timer[i] > 0) return TRUE; }
    return FALSE;
}

//-------------------------------------------------------------------------------------------
unsigned char pad_mouse_is_hidden(void)
{
    // The cursor of the mouse is only in the way when everybody plays with a gamepad...
    int i;
    if(!play_game_active || pause_active || enchant_cursor_active || global_block_keyboard_timer > 0 || mouse_idle_timer < 60) return FALSE;
    if(pad_num_player() < 1) return FALSE;
    repeat(i, MAX_LOCAL_PLAYER)
    {
        if(player_device_type[i] == PLAYER_DEVICE_KEYBOARD) return FALSE;
        if(player_device_type[i] >= PLAYER_DEVICE_JOYSTICK_1 && !pad_cursor_on[i])
        {
            if(joystick_pad[(player_device_type[i]-PLAYER_DEVICE_JOYSTICK_1) & (MAX_JOYSTICK-1)] == NULL) return FALSE;
            if(pad_cursor_mode[(player_device_type[i]-PLAYER_DEVICE_JOYSTICK_1) & (MAX_JOYSTICK-1)]) return FALSE;
        }
    }
    return TRUE;
}

//-------------------------------------------------------------------------------------------
static unsigned char pad_sprint(int player, int joystick, unsigned short button)
{
    // Hold the button to sprint, or just tap it to sprint until the stick is let go (or until the next tap)
    static unsigned char keep[MAX_LOCAL_PLAYER];
    static unsigned char stopped[MAX_LOCAL_PLAYER];
    static Uint32 press_time[MAX_LOCAL_PLAYER];
    float x = joystick_position_xy[joystick][X];
    float y = joystick_position_xy[joystick][Y];
    unsigned char moving = (x*x + y*y) > 0.04f;

    if(joystick_button_pressed[joystick][button])
    {
        stopped[player] = keep[player];
        keep[player] = FALSE;
        press_time[player] = SDL_GetTicks();
    }
    if(joystick_button_unpressed[joystick][button])
    {
        if(!stopped[player] && SDL_GetTicks() - press_time[player] < PAD_TAP_TIME) keep[player] = TRUE;
        stopped[player] = FALSE;
    }
    if(!moving) keep[player] = FALSE;
    return moving && (keep[player] || (joystick_button_down[joystick][button] && !stopped[player]));
}

//-------------------------------------------------------------------------------------------
static const char* pad_button_name(int key, int joystick, int french)
{
    // Name that's written on the gamepad...  NULL if it isn't known
    static const char* playstation[] = { "Cross", "Circle", "Square", "Triangle", "Create", "PS", "Options", "L3", "R3", "L1", "R1" };
    static const char* playstation_fr[] = { "Croix", "Rond", "Carr\xe9", "Triangle", "Create", "PS", "Options", "L3", "R3", "L1", "R1" };
    static const char* xbox[] = { "A", "B", "X", "Y", "Back", "Guide", "Start", "L3", "R3", "LB", "RB" };
    int kind;

    if(joystick < 0 || joystick >= MAX_JOYSTICK || joystick_pad[joystick] == NULL) return NULL;
    kind = SDL_GameControllerGetType(joystick_pad[joystick]);
    if(kind == SDL_CONTROLLER_TYPE_PS3 || kind == SDL_CONTROLLER_TYPE_PS4 || kind == SDL_CONTROLLER_TYPE_PS5)
    {
        if(key == PAD_L2) return "L2";
        if(key == PAD_R2) return "R2";
        if(key == 17) return french ? "Pav\xe9 tactile" : "Touchpad";
        if(key >= 1 && key <= 11) return french ? playstation_fr[key-1] : playstation[key-1];
    }
    else
    {
        if(key == PAD_L2) return "LT";
        if(key == PAD_R2) return "RT";
        if(key >= 1 && key <= 11) return xbox[key-1];
    }
    return NULL;
}
