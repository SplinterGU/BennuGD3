/*
 * libbgdcore - PS3: the folder of the saved data of a game, /dev_hdd0/home/<user>/savedata/<TITLEID>-<APP>/.
 * The folder is created by the save data utility of the system, so it shows in the save data list of the console; the
 * program then reads and writes its files there with the normal file functions.
 */
#include <ctype.h>
#include <dirent.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sysmodule/sysmodule.h>
#include <sysutil/save.h>
#include <sysutil/sysutil.h>
#include "ps3_savedata.h"

#define HOME    "/dev_hdd0/home"
#define NO_ID   "BGD3"      /* a .self that is not installed has no title id */

static char title_id[10] = NO_ID;
static char dir_name[SYS_SAVE_MAX_DIRECTORY_NAME];

/* data of the callbacks: the system reads it after they return */
static sysSaveSystemFileParam param;
static char title[SYS_SAVE_MAX_TITLE], subtitle[SYS_SAVE_MAX_SUBTITLE];
static char marker_name[] = "BGD3.DAT";
static char marker_data[16] = "BGD3";
static char icon_name[] = "ICON0.PNG";
static char icon_data[256 * 1024];
static uint32_t icon_size;
static int files_written;

void bgc_ps3_savedata_start( const char *argv0 ) {
    static const char games[] = "/dev_hdd0/game/";
    if ( !argv0 || strncmp( argv0, games, sizeof games - 1 ) ) return;
    const char *id = argv0 + sizeof games - 1;
    if ( strlen( id ) > 9 && id[9] == '/' ) {
        memcpy( title_id, id, 9 );
        title_id[9] = '\0';
    }
}

static void status_cb( sysSaveCallbackResult *result, sysSaveStatusIn *in, sysSaveStatusOut *out ) {
    (void) in;
    memset( &param, 0, sizeof param );
    snprintf( param.title, sizeof param.title, "%s", title );
    snprintf( param.subtitle, sizeof param.subtitle, "%s", subtitle );
    out->setParam = &param;
    out->recreateMode = SYS_SAVE_RECREATE_MODE_OVERWRITE_NOT_CORRUPTED;
    result->result = SYS_SAVE_CALLBACK_RESULT_CONTINUE;
}

/* called until it answers DONE: a marker file (a save cannot be empty) and, if the game is installed, its icon */
static void file_cb( sysSaveCallbackResult *result, sysSaveFileIn *in, sysSaveFileOut *out ) {
    (void) in;
    if ( files_written == 0 ) {
        out->fileType = SYS_SAVE_FILETYPE_STANDARD_FILE;
        out->filename = marker_name;
        out->size = out->bufferSize = sizeof marker_data;
        out->buffer = marker_data;
    } else if ( files_written == 1 && icon_size ) {
        out->fileType = SYS_SAVE_FILETYPE_CONTENT_ICON0;
        out->filename = icon_name;
        out->size = out->bufferSize = icon_size;
        out->buffer = icon_data;
    } else {
        result->result = SYS_SAVE_CALLBACK_RESULT_DONE;
        return;
    }
    out->fileOperation = SYS_SAVE_FILE_OPERATION_WRITE;
    out->offset = 0;
    files_written++;
    result->result = SYS_SAVE_CALLBACK_RESULT_CONTINUE;
}

static void create_save( void ) {
    static char buffer[64 * 1024];
    sysSaveBufferSettings settings;
    char path[64];

    memset( &settings, 0, sizeof settings );
    settings.maxDirectories = 1;
    settings.maxFiles = 16;
    settings.bufferSize = sizeof buffer;
    settings.buffer = buffer;

    icon_size = 0;
    snprintf( path, sizeof path, "/dev_hdd0/game/%s/ICON0.PNG", title_id );
    FILE *f = fopen( path, "rb" );
    if ( f ) {
        size_t n = fread( icon_data, 1, sizeof icon_data, f );
        if ( n < sizeof icon_data ) icon_size = ( uint32_t ) n;
        fclose( f );
    }

    files_written = 0;
    sysModuleLoad( SYSMODULE_SAVEDATA );
    s32 r = sysSaveAutoSave2( SYS_SAVE_CURRENT_VERSION, dir_name, SYS_SAVE_ERROR_DIALOG_NONE, &settings,
                              status_cb, file_cb, 0xffffffffu /* no memory container */, NULL );
    if ( r ) fprintf( stderr, "save data %s: error 0x%08x\n", dir_name, ( unsigned ) r );
}

/* the id of the current user: the home whose name is the user name, or the only one there is */
static int current_user( char id[9] ) {
    char name[SYSUTIL_SYSTEMPARAM_CURRENT_USERNAME_SIZE] = "", other[SYSUTIL_SYSTEMPARAM_CURRENT_USERNAME_SIZE], path[64];
    int users = 0, found = 0;

    sysUtilGetSystemParamString( SYSUTIL_SYSTEMPARAM_ID_CURRENT_USERNAME, name, sizeof name );
    DIR *home = opendir( HOME );
    if ( !home ) return 0;
    struct dirent *e;
    while ( !found && ( e = readdir( home ) ) ) {
        if ( strlen( e->d_name ) != 8 || strspn( e->d_name, "0123456789" ) != 8 ) continue;
        if ( users++ == 0 ) memcpy( id, e->d_name, 9 );
        snprintf( path, sizeof path, HOME "/%.8s/localusername", e->d_name );
        FILE *f = fopen( path, "rb" );
        if ( !f ) continue;
        size_t n = fread( other, 1, sizeof other - 1, f );
        fclose( f );
        other[n] = '\0';
        other[strcspn( other, "\r\n" )] = '\0';
        if ( name[0] && !strcmp( name, other ) ) {
            memcpy( id, e->d_name, 9 );
            found = 1;
        }
    }
    closedir( home );
    return found || users == 1;
}

char *bgc_ps3_savedata_path( const char *organization, const char *application ) {
    char user[9], path[128];
    struct stat st;
    const char *app = application && *application ? application : "DATA";
    size_t n;

    /* <TITLEID>-<APP>, only A-Z 0-9 _ - */
    n = ( size_t ) snprintf( dir_name, sizeof dir_name, "%s-", title_id );
    for ( const char *p = app; *p && n < sizeof dir_name - 1; p++ ) {
        unsigned char c = ( unsigned char ) *p;
        if ( isalnum( c ) || c == '_' || c == '-' ) dir_name[n++] = ( char ) toupper( c );
    }
    dir_name[n] = '\0';

    if ( !current_user( user ) ) return NULL;
    snprintf( path, sizeof path, HOME "/%s/savedata/%s/PARAM.SFO", user, dir_name );
    if ( stat( path, &st ) ) {
        snprintf( title, sizeof title, "%s", app );
        snprintf( subtitle, sizeof subtitle, "%s", organization ? organization : "" );
        create_save();
        if ( stat( path, &st ) ) return NULL;
    }

    *strrchr( path, '/' ) = '\0';
    n = strlen( path );
    char *r = ( char * ) malloc( n + 2 );
    if ( r ) {
        memcpy( r, path, n );
        r[n] = '/';
        r[n + 1] = '\0';
    }
    return r;
}
