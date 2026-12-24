// <ZZ> This file contains functions to show movement smoothly on any screen...
//      The game itself always runs at 62.5 updates per second (16 msec each).  Without this, a drawn frame shows
//      the last update, so things move in little jumps if the screen isn't at that same speed.  With this, a
//      drawn frame shows a mix of the last two updates.  Only what's drawn is changed:  the real positions are put
//      back right after drawing, so collisions, damage and scripts aren't affected.
//          smooth_begin_update()   Before each game update
//          smooth_end_update()     After each game update
//          smooth_draw_start()     Before drawing the world
//          smooth_draw_end()       After drawing the world
// Byte 234 of CONFIG.DAT turns it off (1 = off)

#define SMOOTH_BUFFER_SIZE (4*MEG)
#define SMOOTH_MAX_MOVE 5.0f            // Things that move more than this in one update are teleported, not moving
#define SMOOTH_MIN_TURN 0.7f            // Cosine of the largest turn that's mixed bone by bone
#define SMOOTH_PARTICLE_FLOATS 6        // Position and last position
#define SMOOTH_MATRIX_FLOATS 9

typedef struct
{
    // State after a game update...
    unsigned char* bones;
    int bone_offset[MAX_CHARACTER];
    int bone_size[MAX_CHARACTER];
    unsigned char* base_model[MAX_CHARACTER];
    unsigned char character_on[MAX_CHARACTER];
    float character_xyz[MAX_CHARACTER][3];
    float character_matrix[MAX_CHARACTER][SMOOTH_MATRIX_FLOATS];
    unsigned char particle_on[MAX_PARTICLE];
    float particle_xyz[MAX_PARTICLE][SMOOTH_PARTICLE_FLOATS];
} SMOOTH_STATE;

static SMOOTH_STATE smooth_state[2];
static SMOOTH_STATE* smooth_last = &smooth_state[0];     // Update before the last one
static SMOOTH_STATE* smooth_current = &smooth_state[1];  // Last update

static unsigned char* smooth_draw_bones = NULL;
static unsigned char* smooth_real_bone_frame[MAX_CHARACTER];
static unsigned char smooth_character_changed[MAX_CHARACTER];
static float smooth_real_character_xyz[MAX_CHARACTER][3];
static float smooth_real_character_matrix[MAX_CHARACTER][SMOOTH_MATRIX_FLOATS];
static unsigned char smooth_particle_changed[MAX_PARTICLE];
static float smooth_real_particle_xyz[MAX_PARTICLE][SMOOTH_PARTICLE_FLOATS];

static float smooth_last_camera_xyz[3];
static float smooth_last_target_xyz[3];
static float smooth_real_camera_xyz[3];
static float smooth_real_target_xyz[3];
static unsigned char smooth_drawing = FALSE;

//-----------------------------------------------------------------------------------------------
unsigned char smooth_active(void)
{
    unsigned char* config = sdf_find_filetype("CONFIG", SDF_FILE_IS_DAT);
    if(config && ((unsigned char*) sdf_index_get_data(config))[CFG_SMOOTH_MOTION] == 1) return FALSE;    // Turned off
    if(smooth_draw_bones == NULL)
    {
        smooth_state[0].bones = malloc(SMOOTH_BUFFER_SIZE);
        smooth_state[1].bones = malloc(SMOOTH_BUFFER_SIZE);
        smooth_draw_bones = malloc(SMOOTH_BUFFER_SIZE);
        if(!smooth_state[0].bones || !smooth_state[1].bones || !smooth_draw_bones)
        {
            free(smooth_state[0].bones);
            free(smooth_state[1].bones);
            free(smooth_draw_bones);
            smooth_draw_bones = NULL;
            return FALSE;
        }
    }
    return TRUE;
}

//-----------------------------------------------------------------------------------------------
void smooth_forget_character(unsigned short character)
{
    // A new character is in this slot, so don't mix it with the old one...
    smooth_last->character_on[character] = FALSE;
    smooth_current->character_on[character] = FALSE;
}

//-----------------------------------------------------------------------------------------------
void smooth_forget_particle(unsigned short particle)
{
    smooth_last->particle_on[particle] = FALSE;
    smooth_current->particle_on[particle] = FALSE;
}

//-----------------------------------------------------------------------------------------------
void smooth_forget_all(void)
{
    // Used when the option is turned off, or when we aren't playing...
    memset(smooth_state[0].character_on, 0, sizeof(smooth_state[0].character_on));
    memset(smooth_state[1].character_on, 0, sizeof(smooth_state[1].character_on));
    memset(smooth_state[0].particle_on, 0, sizeof(smooth_state[0].particle_on));
    memset(smooth_state[1].particle_on, 0, sizeof(smooth_state[1].particle_on));
}

//-----------------------------------------------------------------------------------------------
static unsigned char* smooth_get_base_model(unsigned char* character_data)
{
    // Returns the base model used by a character's current frame, or NULL...  Same steps as render_generate_model_world_data()
    unsigned char* data = model_slot_get_ptr(character_data+256);
    unsigned char* data_start = data;
    unsigned char* frame_data;
    unsigned char num_base_model;
    unsigned short num_bone_frame;
    unsigned short frame = *((unsigned short*) (character_data+178));

    if(data == NULL) return NULL;
    data+=3;
    num_base_model = *data;  data++;
    num_bone_frame = *((unsigned short*) data);  data+=2;
    data+=(ACTION_MAX<<1);
    data+=(MAX_DDD_SHADOW_TEXTURE);
    if(frame >= num_bone_frame) frame = 0;
    frame_data = *((unsigned char**) (data+(num_base_model*20*DETAIL_LEVEL_MAX)+(frame*BONE_FRAME_ENTRY_SIZE)));
    return rdy_read_ptr(data+(frame_data[2]*20), data_start);
}

//-----------------------------------------------------------------------------------------------
static int smooth_get_bone_size(unsigned char* base_model, unsigned char* bones)
{
    // Returns the number of bytes written by render_generate_model_world_data()
    unsigned char* read = bones;
    int i;
    read += (*((unsigned short*) (base_model+4)))*12;    // Joints
    read += (*((unsigned short*) (base_model+6)))*24;    // Bone normals
    repeat(i, MAX_DDD_SHADOW_TEXTURE)
    {
        read += (*read) ? 33 : 1;
    }
    return (int) (read-bones);
}

//-----------------------------------------------------------------------------------------------
void smooth_begin_update(void)
{
    SMOOTH_STATE* swap = smooth_last;
    smooth_last = smooth_current;
    smooth_current = swap;
}

//-----------------------------------------------------------------------------------------------
void smooth_end_update(void)
{
    // Remember where everything is...
    unsigned short i;
    int used, size;
    unsigned char* data;

    used = 0;
    repeat(i, MAX_CHARACTER)
    {
        smooth_current->character_on[i] = FALSE;
        if(main_character_on[i] && temp_character_bone_frame[i])
        {
            data = main_character_data[i];
            smooth_current->base_model[i] = smooth_get_base_model(data);
            if(smooth_current->base_model[i])
            {
                size = smooth_get_bone_size(smooth_current->base_model[i], temp_character_bone_frame[i]);
                if(used+size <= SMOOTH_BUFFER_SIZE)
                {
                    memcpy(smooth_current->bones+used, temp_character_bone_frame[i], size);
                    smooth_current->bone_offset[i] = used;
                    smooth_current->bone_size[i] = size;
                    used += (size+7)&~7;    // Keep floats aligned
                    memcpy(smooth_current->character_xyz[i], data, sizeof(smooth_current->character_xyz[i]));
                    memcpy(smooth_current->character_matrix[i], data+108, sizeof(smooth_current->character_matrix[i]));
                    smooth_current->character_on[i] = TRUE;
                }
            }
        }
    }
    repeat(i, MAX_PARTICLE)
    {
        smooth_current->particle_on[i] = main_particle_on[i];
        if(main_particle_on[i])
        {
            memcpy(smooth_current->particle_xyz[i], main_particle_data[i], sizeof(smooth_current->particle_xyz[i]));
        }
    }
}

//-----------------------------------------------------------------------------------------------
static void smooth_mix(unsigned char* write, unsigned char* last, unsigned char* current, int count, float amount)
{
    // Mixes floats that may not be aligned...  Amount is 0.0 for last, 1.0 for current...
    float a, b;
    while(count > 0)
    {
        memcpy(&a, last, 4);
        memcpy(&b, current, 4);
        a += (b-a)*amount;
        memcpy(write, &a, 4);
        write+=4;  last+=4;  current+=4;
        count--;
    }
}

//-----------------------------------------------------------------------------------------------
static unsigned char smooth_is_near(float* a_xyz, float* b_xyz)
{
    float distance_xyz[3];
    distance_xyz[X] = a_xyz[X]-b_xyz[X];
    distance_xyz[Y] = a_xyz[Y]-b_xyz[Y];
    distance_xyz[Z] = a_xyz[Z]-b_xyz[Z];
    return (dot_product(distance_xyz, distance_xyz) < SMOOTH_MAX_MOVE*SMOOTH_MAX_MOVE);
}

//-----------------------------------------------------------------------------------------------
static void smooth_draw_character(unsigned short i, float amount, int* used)
{
    unsigned char* data = main_character_data[i];
    unsigned char* base_model;
    unsigned char* write;
    unsigned char* real;
    unsigned char* last;
    float* last_front_xyz;
    float* real_front_xyz;
    float offset_xyz[3];
    float value;
    int size, num_bone_float, num_joint_float, j, k;
    unsigned char same_pose;

    if(!main_character_on[i] || !temp_character_bone_frame[i] || !smooth_last->character_on[i]) return;
    if(!smooth_is_near(smooth_last->character_xyz[i], (float*) data)) return;
    base_model = smooth_get_base_model(data);
    if(base_model == NULL) return;
    real = temp_character_bone_frame[i];
    size = smooth_get_bone_size(base_model, real);
    if(*used+size > SMOOTH_BUFFER_SIZE) return;


    // Remember the real values...
    smooth_real_bone_frame[i] = real;
    memcpy(smooth_real_character_xyz[i], data, sizeof(smooth_real_character_xyz[i]));
    memcpy(smooth_real_character_matrix[i], data+108, sizeof(smooth_real_character_matrix[i]));
    smooth_character_changed[i] = TRUE;


    // Mix the position...
    smooth_mix(data, (unsigned char*) smooth_last->character_xyz[i], (unsigned char*) smooth_real_character_xyz[i], 3, amount);
    offset_xyz[X] = ((float*) data)[X] - smooth_real_character_xyz[i][X];
    offset_xyz[Y] = ((float*) data)[Y] - smooth_real_character_xyz[i][Y];
    offset_xyz[Z] = ((float*) data)[Z] - smooth_real_character_xyz[i][Z];


    // Mix the bones...
    write = smooth_draw_bones + *used;
    *used += (size+7)&~7;
    memcpy(write, real, size);
    temp_character_bone_frame[i] = write;
    last = smooth_last->bones + smooth_last->bone_offset[i];
    num_joint_float = (*((unsigned short*) (base_model+4)))*3;
    num_bone_float = (*((unsigned short*) (base_model+6)))*6;
    last_front_xyz = smooth_last->character_matrix[i]+3;
    real_front_xyz = smooth_real_character_matrix[i]+3;
    same_pose = (base_model == smooth_last->base_model[i]) && (dot_product(last_front_xyz, real_front_xyz) > SMOOTH_MIN_TURN);
    if(same_pose)
    {
        smooth_mix(data+108, (unsigned char*) smooth_last->character_matrix[i], (unsigned char*) smooth_real_character_matrix[i], SMOOTH_MATRIX_FLOATS, amount);
        smooth_mix(write, last, real, num_bone_float+num_joint_float, amount);
    }
    else
    {
        // Different model or sudden turn...  Only move it, bones don't need to be changed...
        repeat(j, num_joint_float)
        {
            ((float*) write)[num_bone_float+j] += offset_xyz[j%3];
        }
    }


    // Move the shadow corners...
    write += (num_bone_float+num_joint_float)*4;
    repeat(j, MAX_DDD_SHADOW_TEXTURE)
    {
        if(*write)
        {
            write++;
            repeat(k, 8)
            {
                memcpy(&value, write, 4);
                value += offset_xyz[k&1];
                memcpy(write, &value, 4);
                write+=4;
            }
        }
        else
        {
            write++;
        }
    }
}

//-----------------------------------------------------------------------------------------------
void smooth_camera_remember(void)
{
    // Used before each game update, or to forget the movement...  Done for each view, see splitscreen.c
    memcpy(smooth_last_camera_xyz, camera_xyz, sizeof(smooth_last_camera_xyz));
    memcpy(smooth_last_target_xyz, target_xyz, sizeof(smooth_last_target_xyz));
}

//-----------------------------------------------------------------------------------------------
static float smooth_get_amount(void)
{
    // How far are we into the next update?
    float amount = (main_timer_length + main_timer_fraction) / 16.0f;
    return (amount > 1.0f) ? 1.0f : amount;
}

//-----------------------------------------------------------------------------------------------
void smooth_camera_start(void)
{
    float amount = smooth_get_amount();
    memcpy(smooth_real_camera_xyz, camera_xyz, sizeof(smooth_real_camera_xyz));
    memcpy(smooth_real_target_xyz, target_xyz, sizeof(smooth_real_target_xyz));
    if(smooth_is_near(smooth_last_target_xyz, target_xyz) && smooth_is_near(smooth_last_camera_xyz, camera_xyz))
    {
        smooth_mix((unsigned char*) camera_xyz, (unsigned char*) smooth_last_camera_xyz, (unsigned char*) smooth_real_camera_xyz, 3, amount);
        smooth_mix((unsigned char*) target_xyz, (unsigned char*) smooth_last_target_xyz, (unsigned char*) smooth_real_target_xyz, 3, amount);
    }
}

//-----------------------------------------------------------------------------------------------
void smooth_camera_end(void)
{
    memcpy(camera_xyz, smooth_real_camera_xyz, sizeof(smooth_real_camera_xyz));
    memcpy(target_xyz, smooth_real_target_xyz, sizeof(smooth_real_target_xyz));
}

//-----------------------------------------------------------------------------------------------
void smooth_draw_start(void)
{
    unsigned short i;
    int used;
    float amount;

    amount = smooth_get_amount();


    // Characters
    used = 0;
    repeat(i, MAX_CHARACTER)
    {
        smooth_character_changed[i] = FALSE;
        smooth_draw_character(i, amount, &used);
    }


    // Particles
    repeat(i, MAX_PARTICLE)
    {
        smooth_particle_changed[i] = FALSE;
        if(main_particle_on[i] && smooth_last->particle_on[i])
        {
            if(smooth_is_near(smooth_last->particle_xyz[i], (float*) main_particle_data[i]))
            {
                memcpy(smooth_real_particle_xyz[i], main_particle_data[i], sizeof(smooth_real_particle_xyz[i]));
                smooth_mix(main_particle_data[i], (unsigned char*) smooth_last->particle_xyz[i], (unsigned char*) smooth_real_particle_xyz[i], SMOOTH_PARTICLE_FLOATS, amount);
                smooth_particle_changed[i] = TRUE;
            }
        }
    }


    smooth_drawing = TRUE;
}

//-----------------------------------------------------------------------------------------------
void smooth_draw_end(void)
{
    // Put the real values back...
    unsigned short i;

    if(!smooth_drawing) return;
    smooth_drawing = FALSE;
    repeat(i, MAX_CHARACTER)
    {
        if(smooth_character_changed[i])
        {
            temp_character_bone_frame[i] = smooth_real_bone_frame[i];
            memcpy(main_character_data[i], smooth_real_character_xyz[i], sizeof(smooth_real_character_xyz[i]));
            memcpy(main_character_data[i]+108, smooth_real_character_matrix[i], sizeof(smooth_real_character_matrix[i]));
        }
    }
    repeat(i, MAX_PARTICLE)
    {
        if(smooth_particle_changed[i])
        {
            memcpy(main_particle_data[i], smooth_real_particle_xyz[i], sizeof(smooth_real_particle_xyz[i]));
        }
    }
}
