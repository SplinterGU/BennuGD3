#ifndef BGC_PS3_SAVEDATA_H
#define BGC_PS3_SAVEDATA_H

/* takes the title id from the path of the executable */
void bgc_ps3_savedata_start( const char *argv0 );

/* the save data folder, with the final '/'; created the first time. NULL if it could not be created. To be freed */
char *bgc_ps3_savedata_path( const char *organization, const char *application );

#endif
