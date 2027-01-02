//    SoulFu - 3D Rogue-like dungeon crawler
//    Copyright (C) 2007 Aaron Bishop
//
//    This program is free software: you can redistribute it and/or modify
//    it under the terms of the GNU General Public License as published by
//    the Free Software Foundation, either version 3 of the License, or
//    (at your option) any later version.
//
//    This program is distributed in the hope that it will be useful,
//    but WITHOUT ANY WARRANTY; without even the implied warranty of
//    MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
//    GNU General Public License for more details.
//
//    You should have received a copy of the GNU General Public License
//    along with this program.  If not, see <http://www.gnu.org/licenses/>.
//
//    web:   http://www.aaronbishopgames.com
//    email: aaron@aaronbishopgames.com

// Stuff for SDL


#ifdef __ANDROID__
    #include <GL/gl.h>
    #include <SDL.h>
    #include <unistd.h>
    #include <GLES/gl.h>
    #include <GLES/glext.h>
    #include <stdbool.h>
#else
    #include <SDL2/SDL.h>
    #include <SDL2/SDL_opengl.h>
#endif
// SDL2_net not available on all systems; stub it out for now
// #include <SDL2/SDL_net.h>
#ifndef _SDL_NET_H
#define _SDL_NET_H
typedef struct { unsigned int host; unsigned short port; } IPaddress;
typedef void* TCPsocket;
typedef void* UDPsocket;
typedef struct { int channel; unsigned char* data; int len; int maxlen; int status; IPaddress address; } UDPpacket;
static inline int SDLNet_Init(void) { return -1; }
static inline void SDLNet_Quit(void) {}
static inline UDPsocket SDLNet_UDP_Open(unsigned short port) { (void)port; return NULL; }
static inline void SDLNet_UDP_Close(UDPsocket sock) { (void)sock; }
static inline int SDLNet_UDP_Send(UDPsocket sock, int ch, UDPpacket* p) { (void)sock; (void)ch; (void)p; return 0; }
static inline int SDLNet_UDP_Recv(UDPsocket sock, UDPpacket* p) { (void)sock; (void)p; return 0; }
static inline UDPpacket* SDLNet_AllocPacket(int size) { (void)size; return NULL; }
static inline void SDLNet_FreePacket(UDPpacket* p) { (void)p; }
static inline int SDLNet_ResolveHost(IPaddress* addr, const char* host, unsigned short port) { (void)addr; (void)host; (void)port; return -1; }
static inline const char* SDLNet_ResolveIP(IPaddress* addr) { (void)addr; return ""; }
static inline TCPsocket SDLNet_TCP_Open(IPaddress* addr) { (void)addr; return NULL; }
static inline void SDLNet_TCP_Close(TCPsocket sock) { (void)sock; }
static inline int SDLNet_TCP_Send(TCPsocket sock, const void* data, int len) { (void)sock; (void)data; (void)len; return 0; }
static inline int SDLNet_TCP_Recv(TCPsocket sock, void* data, int maxlen) { (void)sock; (void)data; (void)maxlen; return 0; }
static inline const char* SDLNet_GetError(void) { return "SDL_net not available"; }
#endif

#define EXECUTABLE_VERSION   "1.x BFTD"

unsigned short onscreen_draw_count;

#include "soulfu.h"

#include "logfile.c"
#include "gameseed.c"
#include "common.c"
#include "datafile.c"
#include "options.c"
#include "random.c"
#include "object.c"
#include "dcodejpg.c"
#include "dcodepcx.c"
#include "dcodeogg.c"
#include "dcodeddd.c"
#include "skybox.c"
#include "display.c"
#include "sound.c"
#include "input.c"
#include "tool.c"
#include "dcodesrc.c"
#include "page.c"
#include "message.c"
#include "render.c"
#include "volume.c"
#include "room.c"
#include "map.c"
#include "water.c"
#include "damage.c"
#include "experi.c"
#include "item.c"
#include "particle.c"
#include "charact.c"
#include "grab.c"
#include "network.c"
#include "runsrc.c"
#include "smooth.c"
#include "healthbar.c"
#include "splitscreen.c"
#include "serveur.c"
#include "reseau.c"
static void apply_live_options(void);
static unsigned char pad_cursor_color[MAX_LOCAL_PLAYER][3] = { {255, 160, 160}, {160, 200, 255}, {170, 255, 170}, {255, 240, 130} };
static void draw_fps(void);

#ifndef _LIB
//-----------------------------------------------------------------------------------------------
void main_loop(void)
{
  int i, j;
  float x, y, brx, bry;
  char* alt_text;
  unsigned char smooth;
  int split_i;


  log_message("INFO:   Starting main loop");
  display_zbuffer_on();
  display_cull_on();


  // Loop as long as escape isn't pressed
  main_game_frame = 0;
  main_video_frame = 0;
  main_video_frame_skipped = 0;
  quitgame=FALSE;
  while(quitgame == FALSE)
  {
    main_timer_start();     // Game timer...


    // Draw the world, if we're actually playing the game...
    color_temp[0] = 0;  color_temp[1] = 0;  color_temp[2] = 0;
    if(play_game_active)
    {
      if(map_current_room < MAX_MAP_ROOM)
      {
        if(map_room_data[map_current_room][13] & MAP_ROOM_FLAG_OUTSIDE)
        {
          color_temp[0] = 64;  color_temp[1] = 64;  color_temp[2] = 255;
        }
      }
      display_clear_buffers();



      if(key_pressed[SDL_SCANCODE_F9])
      {
        pause_active=!pause_active;
        DEBUG_STRING[0] = 0;
      }
      // !!!BAD!!!
      // !!!BAD!!!
      // !!!BAD!!!
      //            #ifdef DEVTOOL
      //                if(key_pressed[SDLK_SPACE])
      //                {
      //                    if(network_on)
      //                    {
      //                        network_send_room_update();
      //                    }
      //                }
      //                if(key_pressed[SDLK_F8])
      //                {
      //                    log_message("INFO:   Dumping all particle information...");
      //                    repeat(i, MAX_PARTICLE)
      //                    {
      //                        if(main_particle_on[i])
      //                        {
      //                            obj_get_script_name(main_particle_script_start[i], DEBUG_STRING);
      //                            log_message("INFO:     Particle %d is of type %s.RUN", i, DEBUG_STRING);
      //                            DEBUG_STRING[0] = 0;
      //                        }
      //                        else
      //                        {
      //                            log_message("INFO:     Particle %d is off", i);
      //                        }
      //                    }
      //                }
      //            #endif
      // !!!BAD!!!
      // !!!BAD!!!
      // !!!BAD!!!

      // Move characters around...
      split_update();
      smooth = smooth_active();
      if(!smooth)
      {
        smooth_forget_all();
        split_smooth_remember();
      }
      main_frame_skip = 0;
      if(main_timer_length >= 16)
      {
        // Only do up to 4 updates per drawn frame to ensure that the game doesn' get totally
        // hosed from being too slow to update (and constantly has more and more frames
        // to catch up on...)
        while(main_timer_length >= 16 && main_frame_skip < 4)
        {
          if(smooth)
          {
            smooth_begin_update();
            split_smooth_remember();
          }
#ifdef SERVEUR
          serveur_pas_debut();
#endif
#ifndef SERVEUR
          if(reseau_client_actif) reseau_client_avant_pas();     // En ligne : c'est le serveur qui fait bouger les héros
          else
#endif
          character_local_player_control();
          if(!pause_active)
          {
            if(global_luck_timer > 0)
            {
              global_luck_timer--;
            }
            grab_update_all();
            character_update_all();
            character_collide_all();
            particle_update_all();
            health_bar_update_all();
#ifndef SERVEUR
            if(reseau_client_actif) reseau_client_apres_pas();
#endif
            character_bone_frame_all();
            character_refresh_items_all();
          }
          else
          {
#ifndef SERVEUR
            if(reseau_client_actif) reseau_client_apres_pas();
#endif
            character_bone_frame_all();
          }


#ifdef SERVEUR
          serveur_reseau_apres_pas();
          serveur_pas_fin();
#endif
          main_timer_length-=16;
          main_game_frame++;
          if(smooth)
          {
            // Camera moves at the same speed as the game, so it doesn't depend on the screen...
            main_frame_skip++;
            i = main_frame_skip;
            main_frame_skip = 1;
            split_camera_position(1, 0.95f, 0.99f);
            main_frame_skip = i;
            smooth_end_update();
          }
          else
          {
            main_frame_skip++;
          }
        }
      }
      else
      {
#ifndef SERVEUR
        if(!reseau_client_actif)
#endif
        character_local_player_control();
        character_bone_frame_all();
      }



#ifndef SERVEUR
      onscreen_draw_count = 0;


      // Figure out the camera position...
      if(smooth) smooth_draw_start();
      else split_camera_position(main_frame_skip, 0.95f, 0.99f);


      // Draw the world once for each part of the screen...
      repeat(split_i, split_count)
      {
      split_draw_begin(split_i);
      if(smooth) smooth_camera_start();


      // Rotate the camera...
      display_look_at(camera_xyz, target_xyz);
      // Remember camera facing for automap...  Use side, because fore can look down and
      // that screws up the scaling...
      map_side_xy[X] = camera_side_xyz[X];
      map_side_xy[Y] = camera_side_xyz[Y];
      split_see_through(TRUE);


/* Skyboxcode by MiR 2008 */
if(map_room_data[map_current_room][13] & MAP_ROOM_FLAG_OUTSIDE) {
            //if (SKYBOX_ON>0) {
                display_texture_on();
                //if (SKYBOX_ON<10) {
                    LoadSkyBoxTextures(g_skyTexID,g_skyTexIDs[1]);
                    DrawSkyBox(g_skyTexID);
                //}
            }
/* End skybox code */
      // Draw the world scene...
      drawing_world = TRUE;
      room_draw(roombuffer);
      if(volumetric_shadows_on)
      {
        volume_shadow_draw_all();
      }
      else
      {
        character_shadow_draw_all();
      }
      character_draw_all_prime();
      character_draw_all(FALSE, FALSE);
      if(room_water_type == WATER_TYPE_WATER)
      {
        particle_draw_below_water();
      }
      water_draw_room(roombuffer);
      character_draw_all(TRUE, FALSE);
      if(room_water_type == WATER_TYPE_WATER)
      {
        particle_draw_above_water();
      }
      else
      {
        particle_draw_below_water();
        particle_draw_above_water();
      }
      character_draw_all(FALSE, TRUE);
      health_bar_draw_all();
      if(smooth) smooth_camera_end();
      split_draw_end();
      }
      split_select(0);
      if(smooth) smooth_draw_end();
#endif






      //sprintf(DEBUG_STRING, "%d chars drawn", onscreen_draw_count);


      // Draw axis arrows...
      //            #ifdef DEVTOOL
      //                if(debug_active)
      //                {
      //                    display_blend_off();
      //                    display_texture_off();
      //                    render_axis();
      //                    display_marker(blue, 0.0f, 0.0f, 6.0f, 1.0f);  // 6ft height marker...
      //                    display_marker(green, 0.0f, 6.0f, 0.1f, 1.0f);  // Y axis marker
      //                    display_marker(red, 6.0f, 0.0f, 0.1f, 1.0f);  // X axis marker
      //                }
      //            #endif
    }
    else
    {
      // Game isn't active, but still run our timers so the window scripts
      // work right...
      pause_active = FALSE;
      split_update();
      display_clear_buffers();
      character_bone_frame_clear();
      smooth_forget_all();
      main_frame_skip = 0;
      while(main_timer_length >= 16)
      {
        main_frame_skip++;
        main_timer_length-=16;
      }
    }
    main_video_frame_skipped+=main_frame_skip;



    // Draw window stuff...
    drawing_world = FALSE;
    glLoadMatrixf(window_camera_matrix);
    display_zbuffer_off();
    display_texture_on();
    display_blend_trans();
    display_cull_on();
    if(play_game_active) split_draw_borders();


    promotion_count = 0;
    repeat(i, main_used_window_count)
    {
#ifdef DEVTOOL
      if(i < 0)
      {
        log_message("ERROR:  ");
        log_message("ERROR:  ");
        log_message("ERROR:  Window Poof Count, i == %d", i);
        log_message("ERROR:  ");
        log_message("ERROR:  ");
        exit(0);
      }
#endif
      j = main_window_order[i];
      main_window_poof_count = 0;
      window3d_order = MAX_WINDOW - ((unsigned char) i);
      split_i = pad_window_cursor(j);
      pad_cursor_swap(split_i);
      fast_run_script(main_window_script_start[j], FAST_FUNCTION_REFRESH, main_window_data[j]);
      pad_cursor_swap(split_i);
#ifdef DEVTOOL
      if(current_object_data != main_window_data[j])
      {
        sprintf(DEBUG_STRING, "Window current object corrupted...");
        log_message("ERROR:  Window current object corrupted...");
      }
#endif
      i-=main_window_poof_count;
    }
    repeat(i, promotion_count)
    {
      promote_window(promotion_buffer[i]);
    }






    // Handle funky enchantment targeting clicks...
    if(enchant_cursor_active)
    {
      // Constantly check for dead character...
      enchant_cursor_active = FALSE;
      if(enchant_cursor_character < MAX_CHARACTER)
      {
        if(main_character_on[enchant_cursor_character])
        {
          if(main_character_data[enchant_cursor_character][82] > 0)
          {
            enchant_cursor_active = TRUE;
          }
        }
      }
    }
    if(mouse_draw && enchant_cursor_active)
    {
      // Is player still alive?
      if(mouse_pressed[BUTTON0])
      {
        // Was it clicked on a character?
        if(mouse_current_object==NULL && mouse_current_item < MAX_CHARACTER)
        {
          // Figger out who the target is...
          enchant_cursor_target = mouse_current_item;
          enchant_cursor_target_item = 0;  // Means character itself...
          call_enchantment_function();
          if(return_int)
          {
            // Revert to normal cursor if EnchantUsage() returns TRUE
            enchant_cursor_active = FALSE;
          }
        }
      }
    }



    // Handle input changes...
    input_update();
#ifdef SERVEUR
    serveur_reseau_service();       // Touches reçues des joueurs en ligne (reseau.c)
#else
    reseau_client_service();        // Ne fait rien sans --rejoindre
#endif


    // Draw the selection box
#ifdef DEVTOOL
    selection_close_type = 0;
    if(select_pick_on && mouse_down[BUTTON0] == 0)
    {
      select_pick_on = FALSE;
    }
    if(select_move_on && mouse_down[BUTTON0] == 0)
    {
      select_move_on = FALSE;
      selection_close_type = BORDER_MOVE;
    }
    if(selection_box_on)
    {
      // It's on...
      render_box();

      // Close if button released
      if(mouse_down[BUTTON0]==0)
      {
        selection_box_on = FALSE;
        selection_close_type = BORDER_SELECT;
        // Ensure that top left is less than bottom right...
        if(selection_box_tl[X] > selection_box_br[X])
        {
          x = selection_box_tl[X];
          selection_box_tl[X] = selection_box_br[X];
          selection_box_br[X] = x;
        }
        if(selection_box_tl[Y] > selection_box_br[Y])
        {
          y = selection_box_tl[Y];
          selection_box_tl[Y] = selection_box_br[Y];
          selection_box_br[Y] = y;
        }

      }
    }
#endif





    // Draw the cursor...
    display_pick_texture(texture_ascii);
    if(mouse_idle_timer > 1800 && mouse_alpha > 0)
    {
      mouse_alpha--;
    }
    if(mouse_idle_timer < 30 && mouse_alpha < 255)
    {
      mouse_alpha++;
      mouse_alpha = (mouse_alpha + mouse_alpha + mouse_alpha + 255)>>2;
    }
    color_temp[0] = 255;  color_temp[1] = 255;  color_temp[2] = 255;  color_temp[3] = mouse_alpha;
    display_color_alpha(color_temp);
    // First the one of the mouse, then the ones of the players (see gamepad.c)...
    for(split_i = -1; split_i < MAX_LOCAL_PLAYER; split_i++)
    {
    if(split_i >= 0 && !(play_game_active && pad_cursor_on[split_i])) continue;
    if(split_i < 0 && pad_mouse_is_hidden()) continue;
    pad_cursor_swap(split_i);
    if(split_i >= 0)
    {
      display_pick_texture(texture_ascii);
      display_color(pad_cursor_color[split_i]);
    }
    if(mouse_draw || split_i >= 0)
    {
      x = mouse_x;
      y = mouse_y;

      // Draw the cursor
      if(enchant_cursor_active && split_i < 0)
      {
        display_string(cursor_target, x-7.5f, y-7.5f, 15);
      }
      else
      {
        if(mouse_down[BUTTON0])
        {
          // Draw a click cursor...
          display_string(cursor_click, x, y, 15);
        }
        else
        {
          // Draw a normal cursor...
          display_string(cursor_normal, x, y, 15);
        }
      }


      // Draw the alternate text...
      if(mouse_text[0])
      {
        x+=12.0f;
        y+=12.0f;
        alt_text = mouse_text;
        brx = x+script_window_scale*(strlen(alt_text)+1);
        bry = y+(script_window_scale*1.2f);
        if(brx > virtual_x)
        {
          x = virtual_x - (brx-x);
          brx = virtual_x;
        }
        display_color_alpha(whiter);
        display_mouse_text_box(x, y, brx, bry, texture_winalt);
        display_color(white);
        display_pick_texture(texture_ascii);
        display_string(alt_text, x+(script_window_scale*.5f), y+(script_window_scale*0.1f), script_window_scale);
        if(mouse_text_timer == 0 && split_i < 0)
        {
          mouse_text[0] = 0;
        }
      }
    }
    pad_cursor_swap(split_i);
    }


    // Draw the debug string
    display_color(white);
    if(compiler_error)
    {
      //            display_string("Compiler error...  See logfile.txt", 0, 290.0f, 10.0f);
    }
    else
    {
#ifdef DEVTOOL
      if(key_down[SDL_SCANCODE_F11])
      {
        sprintf(DEBUG_STRING, "Obj == %p, Item == %u", (void*) mouse_last_object, mouse_last_item);
      }
      if(!pause_active)
      {
        display_string(DEBUG_STRING, 0, 290.0f, 10.0f);
      }
#endif
    }
    //#ifndef DEVTOOL
    //        display_string("DEVTOOL OFF", 290.0f, 290.0f, 10.0f);
    //#endif

    if(pause_active && play_game_active)
    {
      unsigned char *translated_paused[LANGUAGE_MAX] = {
        "-Paused-",
        "-Pause-",
        "-Pausado-",
        "-Percepito-",
        "-Paused-",
        "-Pauza-"
      };
      int len = strlen(translated_paused[user_language]);
      display_string(translated_paused[user_language], (virtual_x - (len * 15.0f)) / 2, 15.0f, 15.0f);
    }

#ifdef DEVTOOL
    //        if(!pause_active)
    //        {
    //            if(play_game_active)
    //            {
    //                display_string("Play", 0.0, 0.0f, 10.0f);
    //            }
    //            if(main_game_active)
    //            {
    //                display_string("Main", 50.0, 0.0f, 10.0f);
    //            }
    //        }
#endif



    // Do fade out effect...
    display_texture_off();
    display_blend_off();
#ifdef DEVTOOL
#ifdef SHOW_JOYSTICK_POSITIONS
    repeat(i, MAX_LOCAL_PLAYER)
    {
      x = (virtual_x/(MAX_LOCAL_PLAYER+1)) * (i+1);
      y = 275.0f;

      display_color(white);
      display_start_line();
      display_vertex_xy(x-2.0f, y);
      display_vertex_xy(x+2.0f, y);
      display_end();
      display_start_line();
      display_vertex_xy(x, y-2.0f);
      display_vertex_xy(x, y+2.0f);
      display_end();

      display_color(instrument_color[i]);
      display_start_line();
      display_vertex_xy(x, y);
      x+=player_device_xy[i][X]*25.0f;
      y+=player_device_xy[i][Y]*25.0f;
      display_vertex_xy(x, y);
      display_end();
    }
#endif
#endif
    display_shade_on();
    display_fade();
    display_shade_off();
    display_zbuffer_on();
    draw_fps();


#ifdef __ANDROID__
    render_mobile_touch_overlay();
#endif
    // Display everything once it's drawn...
    apply_live_options();
    display_swap();


    // Reset our input...  Do once per display
    input_reset_window_key_pressed();
    input_read();
    fill_music();
    fill_sound_buffer();
    // !!!BAD!!!
    // !!!BAD!!!
    // !!!BAD!!!
    //        network_listen();
    // !!!BAD!!!
    // !!!BAD!!!
    // !!!BAD!!!


    // Handle camera controls...
    input_camera_controls();



    main_video_frame++;
#ifdef DEVTOOL
    if(key_pressed[SDL_SCANCODE_F10])
    {
      debug_active = (debug_active+1)&1;
    }
    //            if(key_pressed[SDLK_F4])
    //            {
    //                display_start_fade(FADE_TYPE_FULL, FADE_OUT, 0, 0, black);
    //            }
    //            if(key_pressed[SDLK_F3])
    //            {
    //                display_start_fade(FADE_TYPE_WARNING, FADE_OUT, 0, 0, cyan);
    //            }
    //            if(key_pressed[SDLK_F2])
    //            {
    //                display_start_fade(FADE_TYPE_CIRCLE, FADE_OUT, 200.0f, 150.0f, black);
    //            }
#endif
#ifdef SERVEUR
    serveur_boucle();
#endif
    main_timer_end();
  }
}

// Ugly hack to test if we can open a file using STDIO.
char file_can_open(const char *filename, const char *mode)
{
  FILE *f = fopen(filename, mode);

  if(!f) return FALSE;
  fclose(f);
  return TRUE;
}

char* get_path_from_home(const char *filename)
{
  static char path[1024];
  path[0] = '\0';

  // Try HOME first, then XDG_CONFIG_HOME on Linux, then USERPROFILE on Windows
  char *home = getenv("HOME");
#ifndef _WIN32
  if (!home) {
    home = getenv("XDG_CONFIG_HOME");
    if (home) {
      // Use XDG_CONFIG_HOME/soulfu instead of XDG_CONFIG_HOME/.soulfu
      snprintf(path, sizeof(path)-1, "%s/soulfu", home);
      if (mkdir(path, 0755) != 0 && errno != EEXIST) {
        log_message("ERROR: Could not create directory %s", path);
        return NULL;
      }
      snprintf(path, sizeof(path)-1, "%s/soulfu/%s", home, filename);
      return path;
    }
  }
#else
  if (!home) {
    home = getenv("USERPROFILE");
  }
#endif

  if(home && filename)
  {
    // Check total path length won't exceed buffer
    size_t needed = strlen(home) + strlen(filename) + 10; // +10 for "/.soulfu/"
    if (needed >= sizeof(path)) {
      log_message("ERROR: Path too long for %s", filename);
      return NULL;
    }

    // Create .soulfu directory
    snprintf(path, sizeof(path)-1, "%s/.soulfu", home);
#ifdef _WIN32
    if (mkdir(path) != 0 && errno != EEXIST) {
#else
    if (mkdir(path, 0755) != 0 && errno != EEXIST) {
#endif
      log_message("ERROR: Could not create directory %s", path);
      return NULL;
    }

    // Create full path
    snprintf(path, sizeof(path)-1, "%s/.soulfu/%s", home, filename);
    return path;
  }
  return NULL;
}

//-----------------------------------------------------------------------------------------------
#ifdef __MINGW32__
#undef main
#endif

//-----------------------------------------------------------------------------------------------
// Options from CONFIG.DAT that take effect while the game runs: 68/72 screen, 105 v-sync,
// 107 master volume, 108 mute in background
static void apply_live_options(void)
{
    static int last_size = -1, last_full = -1, last_vsync = 0;
    unsigned char* config = sdf_find_filetype("CONFIG", SDF_FILE_IS_DAT);
    int size, full, volume, w, h;
    if(!config) return;
    config = sdf_index_get_data(config);

    size = config[CFG_SCREEN_SIZE] & (MAX_SCREEN_SIZES-1);
    full = config[CFG_FULL_SCREEN] ? 1 : 0;
#ifndef __ANDROID__
    if(last_size >= 0 && (full != last_full || (!full && size != last_size)))
    {
        SDL_SetWindowFullscreen(main_window, full ? SDL_WINDOW_FULLSCREEN_DESKTOP : 0);
        if(!full && screen_sizes_xy[size][0] > 0)
        {
            SDL_SetWindowSize(main_window, screen_sizes_xy[size][0], screen_sizes_xy[size][1]);
            SDL_SetWindowPosition(main_window, SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED);
        }
        SDL_SetWindowGrab(main_window, full ? SDL_TRUE : SDL_FALSE);
        display_full_screen = full;
        SDL_GetWindowSize(main_window, &w, &h);
        display_handle_resize(w, h);
        circle_xyz[1][0] = virtual_x;
        circle_xyz[2][0] = virtual_x;
    }
#endif
    last_size = size;
    last_full = full;

    if(config[CFG_VSYNC] && config[CFG_VSYNC] != last_vsync)
    {
        SDL_GL_SetSwapInterval(config[CFG_VSYNC] == 2 ? 1 : 0);
        last_vsync = config[CFG_VSYNC];
    }

    volume = config[CFG_VOLUME] ? config[CFG_VOLUME] : 255;
    volume = (volume <= 1) ? 0 : volume+1;
    if(config[CFG_MUTE_BACKGROUND] && !(SDL_GetWindowFlags(main_window) & SDL_WINDOW_INPUT_FOCUS)) volume = 0;
    option_master_volume = volume;
}

//-----------------------------------------------------------------------------------------------
static void draw_fps(void)
{
    static unsigned int last_time = 0, frames = 0, fps = 0;
    unsigned char text[16];
    unsigned int now = SDL_GetTicks();
    frames++;
    if(now - last_time >= 500)
    {
        fps = frames*1000/(now - last_time);
        frames = 0;
        last_time = now;
    }
    if(!config_byte(CFG_SHOW_FPS)) return;
    sprintf((char*) text, "%u FPS", fps);
    // Draw in its own 2D screen space, whatever the current view is...
    glPushAttrib(GL_ALL_ATTRIB_BITS);
    int win_w, win_h; SDL_GL_GetDrawableSize(main_window, &win_w, &win_h);
    glViewport(0, 0, win_w, win_h);
    glMatrixMode(GL_PROJECTION);  glPushMatrix();  glLoadIdentity();
    glOrtho(0.0, 300.0 * win_w / win_h, 300.0, 0.0, -1.0, 1.0);
    glMatrixMode(GL_MODELVIEW);   glPushMatrix();  glLoadIdentity();
    display_zbuffer_off();
    display_cull_off();
    glDisable(GL_SCISSOR_TEST);
    display_shade_off();
    display_texture_on();
    display_blend_trans();
    { unsigned char bright[3] = {255, 255, 0}; display_color(bright); }
    display_pick_texture(texture_ascii);
    display_string(text, 4.0f, 17.0f, 6.0f);     // Small, and under the tab of the messages
    glMatrixMode(GL_PROJECTION);  glPopMatrix();
    glMatrixMode(GL_MODELVIEW);   glPopMatrix();
    glPopAttrib();
}

int main(int argc, char *argv[])
{
  int i;
  unsigned char* script;
  unsigned char* config;
  unsigned char bit_depth;
  unsigned char z_depth;    
  unsigned char full_screen;
  unsigned char screen_size;
  unsigned char* data;
  char *userconf, configfile[1024];
  char config_loaded = FALSE;

#ifdef __ANDROID__
  // Change current working directory to Android internal storage directory
  const char* internal_path = SDL_AndroidGetInternalStoragePath();
  if (internal_path && *internal_path) {
      chdir(internal_path);
  }
#endif
#ifdef SERVEUR
  serveur_args(argc, argv);
  serveur_reseau_args(argc, argv);
  serveur_hints();
#else
  reseau_client_args(argc, argv);
#endif
  open_logfile();
  log_message("INFO:   ------------------------------------------");
  if(!get_mainbuffer()) { log_message("ERROR:  get_mainbuffer() failed");  exit(1); }
  if(!sdf_load(SDF_PATH)) {
    log_message("ERROR:  sdf_load() failed");
    exit(1);
  }
#ifdef SERVEUR
  serveur_reseau_demarrer();    // Seulement avec --motdepasse
#endif


  // !!!BAD!!!
  // !!!BAD!!!
  // !!!BAD!!!
  //    network_setup();
  // !!!BAD!!!
  // !!!BAD!!!
  // !!!BAD!!!
  display_kanji_setup();
  data = sdf_find_filetype("VERSION", SDF_FILE_IS_DAT);
  if(data)
  {
    data = sdf_index_get_data(data);
  }
  log_message("INFO:   SoulFu version %s", EXECUTABLE_VERSION);
  generate_game_seed();
  log_message("INFO:   ------------------------------------------");


  // Make sure the game is turned off...
  play_game_active = FALSE;
  main_game_active = FALSE;


  // Try to not break it too bad...
  // XXX: We need a standard place to save output sdf files from the DevTool.
#ifdef DEVTOOL
  //sdf_save("backup.sdf");
#endif


  // Load the config file from disk, if there is one...
  // XXX: Better fallback to the builtin if any of the loaded configs
  //      are corrupt.
  userconf = get_path_from_home("CONFIG.DAT");
  if(userconf) {
    strcpy(configfile, userconf);
    if(file_can_open(configfile, "r")) {
      if(sdf_add_file("CONFIG.DAT", configfile)) config_loaded = TRUE;
    }
  } else strcpy(configfile, "CONFIG.DAT");

  if(!config_loaded && file_can_open("CONFIG.DAT", "r"))
  {
    sdf_add_file("CONFIG.DAT", "CONFIG.DAT");
    // If we loaded from local fallback but have a home dir path,
    // ensure the config dir exists so we can save there on exit
    if(userconf) {
      char dirpath[1024];
      strncpy(dirpath, configfile, sizeof(dirpath)-1);
      dirpath[sizeof(dirpath)-1] = '\0';
      // Find last '/' to get directory
      char* lastslash = strrchr(dirpath, '/');
      if(lastslash) {
        *lastslash = '\0';
        #ifdef _WIN32
        if(mkdir(dirpath) == 0) {
        #else
        if(mkdir(dirpath, 0755) == 0) {
        #endif
          log_message("INFO:   Created config directory %s", dirpath);
        }
      }
    } else {
      // No home dir path available, save to local file
      strcpy(configfile, "CONFIG.DAT");
    }
  }
   

  // Read the display settings from the config file...
  config = sdf_find_filetype("CONFIG", SDF_FILE_IS_DAT);
  if(config)
  {
    config = sdf_index_get_data(config);
    screen_size = (*(config+CFG_SCREEN_SIZE)) & (MAX_SCREEN_SIZES-1);
    bit_depth = *(config+CFG_COLOR_BITS);
    z_depth = *(config+CFG_Z_BITS);
    if(z_depth < 16) z_depth = 16;  // SDL2 needs explicit depth buffer request (0 means none)
    if(z_depth > 24) z_depth = 24;  // Most GPUs (especially Intel) only support up to 24-bit depth
    volumetric_shadows_on = (*(config+CFG_SHADOWS_INTRO))&1;
    full_screen = *(config+CFG_FULL_SCREEN);
    mip_map_active = (*(config+CFG_MIP_MAP));
    fast_and_ugly_active = (*(config+CFG_FAST_AND_UGLY));
    log_message("INFO:   Config file read okay...");

#ifdef __ANDROID__
    SDL_SetHint(SDL_HINT_ACCELEROMETER_AS_JOYSTICK, "0");
    SDL_SetHint(SDL_HINT_TOUCH_MOUSE_EVENTS, "0");
    SDL_SetHint(SDL_HINT_ANDROID_TRAP_BACK_BUTTON, "1");
#endif

    // Auto-detect resolution only for fresh/default config (screen_size 0 = 320x200)
    if (screen_size == 0)
    {
        SDL_DisplayMode desktop_mode;
        if (SDL_Init(SDL_INIT_VIDEO) == 0 && SDL_GetDesktopDisplayMode(0, &desktop_mode) == 0)
        {
            int best = screen_size;
            int s;
            for (s = 0; s < MAX_SCREEN_SIZES; s++)
            {
                if (screen_sizes_xy[s][0] > 0 &&
                    screen_sizes_xy[s][0] <= (unsigned short)desktop_mode.w &&
                    screen_sizes_xy[s][1] <= (unsigned short)desktop_mode.h &&
                    screen_sizes_xy[s][0] > screen_sizes_xy[best][0])
                {
                    best = s;
                }
            }
            log_message("INFO:   Auto-detected resolution %dx%d for %dx%d display",
                screen_sizes_xy[best][0], screen_sizes_xy[best][1],
                desktop_mode.w, desktop_mode.h);
            screen_size = best;
            // Write back so settings menu shows the correct resolution
            // and subsequent saves preserve it instead of re-triggering auto-detect
            *(config+CFG_SCREEN_SIZE) = screen_size;
        }
    }

    if(!display_setup(screen_sizes_xy[screen_size][X], screen_sizes_xy[screen_size][Y], bit_depth, z_depth, full_screen)) { log_message("ERROR:  display_setup() failed");  exit(1); }
  }
  else
  {
    log_message("ERROR:  No config file present");
    exit(1);
  }


  // Draw a please wait type of thing onscreen...
  display_loadin(0.0f);


  //    sdf_add_file("DEFINE.TXT", NULL);  // !!!BAD!!!  Allow me to constantly update the global defines

  sine_table_setup();
  if(!random_setup(game_seed)) { log_message("ERROR:  random_setup() failed");  exit(1); }
  if(!src_define_setup()) { log_message("ERROR:  src_define_setup() failed"); exit(1); }


#ifdef DEVTOOL
  //    sdf_delete_all_files(SDF_FILE_IS_RUN, NULL);
  //sdf_list_all_files(SDF_FILE_IS_SRC, NULL, FALSE);
  //sdf_list_all_files(SDF_FILE_IS_SRF, NULL, FALSE);
  //sdf_list_all_files(SDF_FILE_IS_DDD, NULL, FALSE);
  //sdf_list_all_files(SDF_FILE_IS_JPG, NULL, FALSE);
  //sdf_list_all_files(SDF_FILE_IS_PCX, NULL, FALSE);
  //sdf_list_all_files(SDF_FILE_IS_OGG, NULL, FALSE);
  //sdf_list_all_files(SDF_FILE_IS_MUS, NULL, FALSE);
  //    sdf_list_all_files(SDF_FILE_IS_SRC, NULL, TRUE);
  //    sdf_list_all_files(SDF_FILE_IS_OGG, NULL, TRUE);
#endif

  // Decode all of the files...
  sdf_decode(SDF_ALL, TRUE);

  ddd_magic_update_thing(SDF_ALL);
  display_loadin(0.50f);
  render_crunch_all(SDF_ALL);
  display_loadin(0.60f);
  sdf_flag_clear(SDF_FLAG_WAS_UPDATED);

  // set-up the messaging system
  message_reset();
  message_setup();


  // go through all compilation stages for the script files in the archive
  compiler_error = FALSE;
  // headerizing and compilerizing should be already done
  //for(i=SRC_HEADERIZE; i<=SRC_FUNCTIONIZE; i++)
  for(i=SRC_FUNCTIONIZE; i<=SRC_FUNCTIONIZE; i++)
  {
    src_compile_archive(i);
    display_loadin(0.60f + 0.1f*i);
  };


  damage_setup();
  input_setup();
  sound_setup();
  page_setup();
  render_shadow_setup();
  item_type_setup();
  water_setup();
  water_drown_delay_setup();
  character_action_setup();
  display_load_all_textures();
  display_loadin(1.00f);



  // Flag certain files to not be updated...  (This is outdated sorta stuff...  No longer do FTP stuff...)
  sdf_flag_set("RANDOM.DAT", SDF_FLAG_NO_UPDATE);
  sdf_flag_set("CONFIG.DAT", SDF_FLAG_NO_UPDATE);





  // Start by spawning the first window object...  Main menu/Title...
  obj_setup();
  promotion_count = 0;
#ifdef SERVEUR
  script = sdf_find_filetype("WSERVEUR", SDF_FILE_IS_RUN);   // Serveur dédié : pas de menu, la carte directement
#else
  script = sdf_find_filetype("WSTART", SDF_FILE_IS_RUN);
#endif
  if(script)
  {
    script = sdf_index_get_data(script);
    obj_spawn(WINDOW, virtual_x / 2, virtual_y / 2, 0, script, MAX_WINDOW);
    repeat(i, promotion_count)
    {
      promote_window(promotion_buffer[i]);
    }
  }


  // !!!BAD!!!
  // !!!BAD!!!  SUPER BAD!!!  Used to get rid of all script texts for final release...
  // !!!BAD!!!
  //    sdf_delete_all_files(SDF_FILE_IS_SRC, NULL);
  // !!!BAD!!!
  // !!!BAD!!!
  // !!!BAD!!!



  // Do the main loop...
  main_loop();


  // Export the config file to disk, so we don't need to save the whole datafile
  sdf_export_file("CONFIG.DAT", configfile);



  return 0;
}

//-----------------------------------------------------------------------------------------------
#endif

unsigned char update_performed=FALSE;   // Do any files need decompressing?
unsigned short global_block_keyboard_timer = 0;
float script_matrix[12];
unsigned char player_device_type[MAX_LOCAL_PLAYER];  // None, Keyboard, Joystick 1, Joystick 2, Joystick 3, Joystick 4...
unsigned short player_device_button[MAX_LOCAL_PLAYER][MAX_PLAYER_DEVICE_BUTTON];  // Either keyboard scan codes or joystick button numbers...
unsigned char player_device_sprint[MAX_LOCAL_PLAYER];
unsigned char player_device_grab[MAX_LOCAL_PLAYER];
unsigned char player_device_button_pressed[MAX_LOCAL_PLAYER][4];  // One if button was just pressed, zero if not...
unsigned char player_device_button_unpressed[MAX_LOCAL_PLAYER][4];  // One if button was just let up, zero if not...
unsigned char player_device_button_pressed_copy[MAX_LOCAL_PLAYER][4];
unsigned char player_device_inventory_toggle[MAX_LOCAL_PLAYER];  // TRUE if player pressed the inventory button (and script should toggle the gem)...
unsigned char player_device_inventory_down[MAX_LOCAL_PLAYER];   // TRUE if player is holding the inventory button...
unsigned char player_device_controls_active[MAX_LOCAL_PLAYER];  // FALSE if player controls don't actually move character...  But script can still read 'em...  Used to access inventory...
float player_device_xy[MAX_LOCAL_PLAYER][2];
unsigned char enchant_cursor_active = FALSE;
unsigned short enchant_cursor_character;
unsigned short enchant_cursor_itemindex;
unsigned short enchant_cursor_target;
unsigned char enchant_cursor_target_item;
unsigned char global_render_light_color_rgb[3];
float global_render_light_offset_xy[2];
unsigned short local_player_character[MAX_LOCAL_PLAYER];
unsigned char input_active = FALSE;
unsigned char user_language = 0;
int user_language_phrases = 0;
unsigned char bad_string[] = "Bad";        // Used as return on language failures...
unsigned char* language_file[LANGUAGE_MAX];
unsigned char* kanji_data;
unsigned char drawing_world = FALSE;
unsigned short num_onscreen_joint;
unsigned char onscreen_joint_active = FALSE;
unsigned short onscreen_joint_character;
unsigned char* onscreen_joint_character_data;
unsigned char volumetric_shadows_on = FALSE;
unsigned char global_button_handled = FALSE;
unsigned char debug_active = FALSE;
unsigned char color_temp[4];
unsigned char black[4] = {0, 0, 0, 128};
unsigned char red[4] = {255, 0, 0, 128};
unsigned char line_color[4] = {0, 0, 0, 128};
unsigned char dark_red[4] = {150, 0, 0, 128};
unsigned char green[4] = {0, 255, 0, 128};
unsigned char dark_green[4] = {0, 70, 0, 200};
unsigned char light_green[4] = {160, 255, 160, 128};
unsigned char blue[4] = {0, 0, 255, 128};
unsigned char cyan[4] = {0, 255, 255, 128};
unsigned char magenta[4] = {255, 0, 255, 128};
unsigned char grey[4] = {128, 128, 128, 128};
unsigned char white[4] = {255, 255, 255, 80};
unsigned char shadow_color[4] = {255, 255, 255, 255};
unsigned char gold[4] = {230, 198, 25, 128};
unsigned char brown[4] = {84, 30, 9, 200};
unsigned char bronze[4] = {244, 180, 119, 128};
unsigned char yellow[4] = {255, 255, 0, 128};
unsigned char med_yellow[4] = {210, 200, 5, 128};
unsigned char dark_yellow[4] = {170, 143, 5, 128};
unsigned char faded_yellow[4] = {255, 255, 0, 64};
unsigned char whiter[4] = {255, 255, 255, 180};
unsigned char whitest[4] = {255, 255, 255, 255};
unsigned char instrument_color[8][4] = 
{
  {255,   0,   0, 128},
  {  0, 255,   0, 128},
  {  0,   0, 255, 128},
  {255, 128, 255, 128},
  {128, 255, 255, 128},
  {255, 255, 128, 128},
  {255, 192, 192, 128},
  {255, 255, 255, 128}
};

unsigned short map_room_door_spin = 0;  // For telling players their new spin on room change...
unsigned char* current_object_data;  // Should be filled before run_script...
unsigned short current_object_item;  // Ditto
unsigned char quitgame;
unsigned int main_game_frame;        // Should update at a rate of GAME_FRAMES_PER_SECOND (but only when game is running...)
unsigned int main_video_frame;       // Number of times the screen has been drawn...
unsigned int main_video_frame_skipped;  // Should update at a rate of GAME_FRAMES_PER_SECOND (even when game isn't active...)
unsigned short main_frame_skip = 0;  // Number of game frames in last update...
unsigned char* random_table = NULL;  // The random number table
unsigned char main_game_active;         // TRUE if the local machine has joined or started a game
unsigned char play_game_active;         // TRUE if the local players are actually playing (ie characters are spawned and runnin' around)
unsigned char pause_active = FALSE;     // TRUE if game simulation is paused (F9 or escape menu)
unsigned char paying_customer = FALSE;  // Is the local machine a paying customer?
unsigned char update_active = FALSE;    // For updating files in the datafile...
unsigned int time_since_i_got_heartbeat;// Frames since I got a heartbeat from somebody...
unsigned int time_since_i_sent_heartbeat;// Frames since I sent a heartbeat from somebody...
unsigned char mip_map_active = FALSE;
unsigned char fast_and_ugly_active = FALSE;
unsigned short screen_sizes_xy[MAX_SCREEN_SIZES][2] =
{
  {320, 200},
  {320, 240},
  {640, 400},
  {640, 480},
  {800, 600},
  {1024, 768},
  {1280, 720},
  {1280, 1024},
  {1366, 768},
  {1600, 1200},
  {1920, 1080},
  {2560, 1440},
  {3840, 2160},
  {0, 0},
  {0, 0},
  {0, 0}
};
int screen_x=400;                       // The x screen size
int screen_y=300;                       // The y screen size
// virtual screen size 400x300 is true only for aspect ratio 4:3
// for wider screen virtual_x will be larger (e.g. 533.1 for 16:9)
float virtual_x = 400.0f;
float virtual_y = 300.0f;
float script_window_x;
float script_window_y;
float script_window_scale = 6.0f;
unsigned char global_room_changed;
float room_water_level = -2.0f;
unsigned char room_water_type = WATER_TYPE_WATER;
unsigned char room_metal_box_item = 0;
float window3d_x;
float window3d_y;
float window3d_w;
float window3d_h;
float window3d_camera_xyz[3];
float window3d_target_xyz[3];
unsigned char window3d_order;
char run_string[MAX_STRING][MAX_STRING_SIZE];   //
char number_string[MAX_STRING_SIZE];            //
unsigned char* temp_character_bone_frame[MAX_CHARACTER];
unsigned char temp_character_bone_number[8];
unsigned char temp_character_frame_event;
float global_bump_normal_xyz[3];
unsigned short global_bump_flags;
unsigned short global_bump_char;
unsigned char global_bump_abort;
unsigned char cursor_click[2] = { 10, 0 };
unsigned char cursor_normal[2] = { 9, 0 };
unsigned char cursor_target[2] = {178, 0};
unsigned short character_collision_list[MAX_CHARACTER];
unsigned short num_character_collision_list = 0;
unsigned short character_door_collision_list[MAX_CHARACTER];
unsigned short num_character_door_collision_list = 0;
int fast_run_offset;
unsigned char looking_for_fast_function = FALSE;
unsigned char fast_function_found = FALSE;
