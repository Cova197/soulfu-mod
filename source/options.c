// <ZZ> This file is the only place where the engine reads the options of CONFIG.DAT while the game runs...
//      The byte numbers are the CFG_* names of soulfu.h (same list in DEFINE.TXT for the scripts)
//          config_byte()    Value of an option, or 0 if there's no CONFIG.DAT
//          option_is_on()   For the options that are on by default:  1 means off, anything else means on

//-----------------------------------------------------------------------------------------------
unsigned char config_byte(int offset)
{
    unsigned char* config = sdf_find_filetype("CONFIG", SDF_FILE_IS_DAT);
    if(config == NULL) return 0;
    config = sdf_index_get_data(config);
    return config ? config[offset] : 0;
}

//-----------------------------------------------------------------------------------------------
unsigned char option_is_on(int offset)
{
    return config_byte(offset) != 1;
}
