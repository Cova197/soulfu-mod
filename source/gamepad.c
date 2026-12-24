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
static unsigned char pad_cursor_last[MAX_JOYSTICK]; // In the inventory, TRUE if the cursor was moved after the left stick
unsigned char player_device_page[MAX_LOCAL_PLAYER]; // TRUE if player just pressed the sprint button, to change the inventory page
unsigned char pad_last_click = FALSE;           // TRUE if the last click came from a gamepad
static unsigned char pad_hold_joystick = 0;     // Joystick (+1) that's holding the mouse button, 0 for nobody
static unsigned char pad_clicked[MAX_JOYSTICK]; // Button that has just clicked a window, so it doesn't attack too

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
        if(button == PAD_BACK) window_key_pressed[SDL_SCANCODE_F1] = TRUE;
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
static void pad_cursor_update(void)
{
    // Moves the cursor with the right stick, and clicks with the A button (cross).  Called by input_update()
    static Uint32 last_time = 0;
    static unsigned char last_menu[MAX_JOYSTICK];
    Uint32 now = SDL_GetTicks();
    float seconds = (now-last_time) * 0.001f;
    float x, y, speed;
    unsigned char menu, items;
    int i, j, player;

    last_time = now;
    if(seconds > 0.05f) seconds = 0.05f;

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
        if(joystick_pad[i] == NULL) continue;

        // Any gamepad works in the main menu, but only the ones that play during the game...
        player = MAX_LOCAL_PLAYER;
        repeat(j, MAX_LOCAL_PLAYER)
        {
            if(player_device_type[j] == i + PLAYER_DEVICE_JOYSTICK_1) player = j;
        }
        if(play_game_active && player == MAX_LOCAL_PLAYER) continue;

        // Is there something to click on?
        items = play_game_active && !pause_active && pad_items_timer[player] > 0;
        menu = !play_game_active || pause_active || enchant_cursor_active || global_block_keyboard_timer > 0 || pad_menu_timer > 0 || items;
        if(menu != last_menu[i] || !play_game_active) pad_cursor_flip[i] = FALSE;
        last_menu[i] = menu;
        if(play_game_active && joystick_button_pressed[i][PAD_R3] && !pad_button_is_bound(i, PAD_R3))
        {
            pad_cursor_flip[i] = !pad_cursor_flip[i];
            mouse_idle_timer = 0;
        }
        if(menu == pad_cursor_flip[i]) continue;
        pad_cursor_mode[i] = TRUE;

        // Slow near the middle to aim, fast at the edge...  Doesn't depend on the speed of the screen
        x = joystick_rstick_xy[i][X];
        y = joystick_rstick_xy[i][Y];
        if(x != 0.0f || y != 0.0f)
        {
            speed = (float) sqrt(x*x + y*y) * PAD_CURSOR_SPEED * mouse_speed_factor(104) * seconds;
            mouse_x += x*speed;
            mouse_y += y*speed;
            clip(0.0f, mouse_x, virtual_x);
            clip(0.0f, mouse_y, virtual_y);
            mouse_idle_timer = 0;
            pad_cursor_last[i] = TRUE;
        }
        else if(items)
        {
            // The inventory can also be used with the left stick or the d-pad...  Then the cursor doesn't click
            if(player_device_xy[player][X] != 0.0f || player_device_xy[player][Y] != 0.0f) pad_cursor_last[i] = FALSE;
        }
        if(items && !pad_cursor_last[i]) continue;

        // Click...
        if(joystick_button_pressed[i][PAD_A] && !mouse_down[BUTTON0] && (mouse_last_object || enchant_cursor_active || !play_game_active))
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
    }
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
