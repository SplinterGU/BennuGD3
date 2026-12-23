/*
 *  Copyright (C) SplinterGU (Fenix/BennuGD) (Since 2006)
 *  Copyright (C) 2002-2006 Fenix Team (Fenix)
 *  Copyright (C) 1999-2002 José Luis Cebrián Pagüe (Fenix)
 *
 *  This file is part of Bennu Game Development
 *
 *  This software is provided 'as-is', without any express or implied
 *  warranty. In no event will the authors be held liable for any damages
 *  arising from the use of this software.
 *
 *  Permission is granted to anyone to use this software for any purpose,
 *  including commercial applications, and to alter it and redistribute it
 *  freely, subject to the following restrictions:
 *
 *     1. The origin of this software must not be misrepresented; you must not
 *     claim that you wrote the original software. If you use this software
 *     in a product, an acknowledgment in the product documentation would be
 *     appreciated but is not required.
 *
 *     2. Altered source versions must be plainly marked as such, and must not be
 *     misrepresented as being the original software.
 *
 *     3. This notice may not be removed or altered from any source
 *     distribution.
 *
 */

/* --------------------------------------------------------------------------- */

#include <bgdcore/gfx.h>
#include <bgdcore/text.h>
#include "gfx_priv.h"
#include <stdlib.h>
#include <string.h>

/* --------------------------------------------------------------------------- */

typedef struct _text {
    int64_t id;
    int64_t on;                /* 1 - Text; 2 - VarSTR; 3 - VarINT; 4 - VarFLOAT; 5 - VarWORD; 6 - VarBYTE */
    int64_t fontid;
    int64_t x;
    int64_t y;
    int64_t z;
    int64_t alignment;
    int64_t region;

    Uint8 alpha;
    Uint8 color_r;
    Uint8 color_g;
    Uint8 color_b;

    int64_t objectid;

    char * text;
    const void * var;     /* CHANGED TO VOID to allow diff. data types */

    /* Internals, for speed up */
    int64_t _x;
    int64_t _y;

} TEXT;

/* --------------------------------------------------------------------------- */

TEXT bgc_gfx_texts[BGC_MAX_TEXTS];

int64_t bgc_gfx_text_nextid = 1;
int64_t bgc_gfx_text_count  = 0;

/* --------------------------------------------------------------------------- */

static uint8_t ansi_colors_4[][3] = {
    { 0x00, 0x00, 0x00 }, { 0x80, 0x00, 0x00 }, { 0x00, 0x80, 0x00 }, { 0x80, 0x80, 0x00 }, { 0x00, 0x00, 0x80 }, { 0x80, 0x00, 0x80 }, { 0x00, 0x80, 0x80 }, { 0xc0, 0xc0, 0xc0 },
    { 0x80, 0x80, 0x80 }, { 0xff, 0x00, 0x00 }, { 0x00, 0xff, 0x00 }, { 0xff, 0xff, 0x00 }, { 0x00, 0x00, 0xff }, { 0xff, 0x00, 0xff }, { 0x00, 0xff, 0xff }, { 0xff, 0xff, 0xff }
};

static uint8_t ansi_colors_8[][3] = {
    { 0x00, 0x00, 0x00 }, { 0x80, 0x00, 0x00 }, { 0x00, 0x80, 0x00 }, { 0x80, 0x80, 0x00 },
    { 0x00, 0x00, 0x80 }, { 0x80, 0x00, 0x80 }, { 0x00, 0x80, 0x80 }, { 0xc0, 0xc0, 0xc0 },
    { 0x80, 0x80, 0x80 }, { 0xff, 0x00, 0x00 }, { 0x00, 0xff, 0x00 }, { 0xff, 0xff, 0x00 },
    { 0x00, 0x00, 0xff }, { 0xff, 0x00, 0xff }, { 0x00, 0xff, 0xff }, { 0xff, 0xff, 0xff },
    { 0x00, 0x00, 0x00 }, { 0x00, 0x00, 0x5f }, { 0x00, 0x00, 0x87 }, { 0x00, 0x00, 0xaf },
    { 0x00, 0x00, 0xd7 }, { 0x00, 0x00, 0xff }, { 0x00, 0x5f, 0x00 }, { 0x00, 0x5f, 0x5f },
    { 0x00, 0x5f, 0x87 }, { 0x00, 0x5f, 0xaf }, { 0x00, 0x5f, 0xd7 }, { 0x00, 0x5f, 0xff },
    { 0x00, 0x87, 0x00 }, { 0x00, 0x87, 0x5f }, { 0x00, 0x87, 0x87 }, { 0x00, 0x87, 0xaf },
    { 0x00, 0x87, 0xd7 }, { 0x00, 0x87, 0xff }, { 0x00, 0xaf, 0x00 }, { 0x00, 0xaf, 0x5f },
    { 0x00, 0xaf, 0x87 }, { 0x00, 0xaf, 0xaf }, { 0x00, 0xaf, 0xd7 }, { 0x00, 0xaf, 0xff },
    { 0x00, 0xd7, 0x00 }, { 0x00, 0xd7, 0x5f }, { 0x00, 0xd7, 0x87 }, { 0x00, 0xd7, 0xaf },
    { 0x00, 0xd7, 0xd7 }, { 0x00, 0xd7, 0xff }, { 0x00, 0xff, 0x00 }, { 0x00, 0xff, 0x5f },
    { 0x00, 0xff, 0x87 }, { 0x00, 0xff, 0xaf }, { 0x00, 0xff, 0xd7 }, { 0x00, 0xff, 0xff },
    { 0x5f, 0x00, 0x00 }, { 0x5f, 0x00, 0x5f }, { 0x5f, 0x00, 0x87 }, { 0x5f, 0x00, 0xaf },
    { 0x5f, 0x00, 0xd7 }, { 0x5f, 0x00, 0xff }, { 0x5f, 0x5f, 0x00 }, { 0x5f, 0x5f, 0x5f },
    { 0x5f, 0x5f, 0x87 }, { 0x5f, 0x5f, 0xaf }, { 0x5f, 0x5f, 0xd7 }, { 0x5f, 0x5f, 0xff },
    { 0x5f, 0x87, 0x00 }, { 0x5f, 0x87, 0x5f }, { 0x5f, 0x87, 0x87 }, { 0x5f, 0x87, 0xaf },
    { 0x5f, 0x87, 0xd7 }, { 0x5f, 0x87, 0xff }, { 0x5f, 0xaf, 0x00 }, { 0x5f, 0xaf, 0x5f },
    { 0x5f, 0xaf, 0x87 }, { 0x5f, 0xaf, 0xaf }, { 0x5f, 0xaf, 0xd7 }, { 0x5f, 0xaf, 0xff },
    { 0x5f, 0xd7, 0x00 }, { 0x5f, 0xd7, 0x5f }, { 0x5f, 0xd7, 0x87 }, { 0x5f, 0xd7, 0xaf },
    { 0x5f, 0xd7, 0xd7 }, { 0x5f, 0xd7, 0xff }, { 0x5f, 0xff, 0x00 }, { 0x5f, 0xff, 0x5f },
    { 0x5f, 0xff, 0x87 }, { 0x5f, 0xff, 0xaf }, { 0x5f, 0xff, 0xd7 }, { 0x5f, 0xff, 0xff },
    { 0x87, 0x00, 0x00 }, { 0x87, 0x00, 0x5f }, { 0x87, 0x00, 0x87 }, { 0x87, 0x00, 0xaf },
    { 0x87, 0x00, 0xd7 }, { 0x87, 0x00, 0xff }, { 0x87, 0x5f, 0x00 }, { 0x87, 0x5f, 0x5f },
    { 0x87, 0x5f, 0x87 }, { 0x87, 0x5f, 0xaf }, { 0x87, 0x5f, 0xd7 }, { 0x87, 0x5f, 0xff },
    { 0x87, 0x87, 0x00 }, { 0x87, 0x87, 0x5f }, { 0x87, 0x87, 0x87 }, { 0x87, 0x87, 0xaf },
    { 0x87, 0x87, 0xd7 }, { 0x87, 0x87, 0xff }, { 0x87, 0xaf, 0x00 }, { 0x87, 0xaf, 0x5f },
    { 0x87, 0xaf, 0x87 }, { 0x87, 0xaf, 0xaf }, { 0x87, 0xaf, 0xd7 }, { 0x87, 0xaf, 0xff },
    { 0x87, 0xd7, 0x00 }, { 0x87, 0xd7, 0x5f }, { 0x87, 0xd7, 0x87 }, { 0x87, 0xd7, 0xaf },
    { 0x87, 0xd7, 0xd7 }, { 0x87, 0xd7, 0xff }, { 0x87, 0xff, 0x00 }, { 0x87, 0xff, 0x5f },
    { 0x87, 0xff, 0x87 }, { 0x87, 0xff, 0xaf }, { 0x87, 0xff, 0xd7 }, { 0x87, 0xff, 0xff },
    { 0xaf, 0x00, 0x00 }, { 0xaf, 0x00, 0x5f }, { 0xaf, 0x00, 0x87 }, { 0xaf, 0x00, 0xaf },
    { 0xaf, 0x00, 0xd7 }, { 0xaf, 0x00, 0xff }, { 0xaf, 0x5f, 0x00 }, { 0xaf, 0x5f, 0x5f },
    { 0xaf, 0x5f, 0x87 }, { 0xaf, 0x5f, 0xaf }, { 0xaf, 0x5f, 0xd7 }, { 0xaf, 0x5f, 0xff },
    { 0xaf, 0x87, 0x00 }, { 0xaf, 0x87, 0x5f }, { 0xaf, 0x87, 0x87 }, { 0xaf, 0x87, 0xaf },
    { 0xaf, 0x87, 0xd7 }, { 0xaf, 0x87, 0xff }, { 0xaf, 0xaf, 0x00 }, { 0xaf, 0xaf, 0x5f },
    { 0xaf, 0xaf, 0x87 }, { 0xaf, 0xaf, 0xaf }, { 0xaf, 0xaf, 0xd7 }, { 0xaf, 0xaf, 0xff },
    { 0xaf, 0xd7, 0x00 }, { 0xaf, 0xd7, 0x5f }, { 0xaf, 0xd7, 0x87 }, { 0xaf, 0xd7, 0xaf },
    { 0xaf, 0xd7, 0xd7 }, { 0xaf, 0xd7, 0xff }, { 0xaf, 0xff, 0x00 }, { 0xaf, 0xff, 0x5f },
    { 0xaf, 0xff, 0x87 }, { 0xaf, 0xff, 0xaf }, { 0xaf, 0xff, 0xd7 }, { 0xaf, 0xff, 0xff },
    { 0xd7, 0x00, 0x00 }, { 0xd7, 0x00, 0x5f }, { 0xd7, 0x00, 0x87 }, { 0xd7, 0x00, 0xaf },
    { 0xd7, 0x00, 0xd7 }, { 0xd7, 0x00, 0xff }, { 0xd7, 0x5f, 0x00 }, { 0xd7, 0x5f, 0x5f },
    { 0xd7, 0x5f, 0x87 }, { 0xd7, 0x5f, 0xaf }, { 0xd7, 0x5f, 0xd7 }, { 0xd7, 0x5f, 0xff },
    { 0xd7, 0x87, 0x00 }, { 0xd7, 0x87, 0x5f }, { 0xd7, 0x87, 0x87 }, { 0xd7, 0x87, 0xaf },
    { 0xd7, 0x87, 0xd7 }, { 0xd7, 0x87, 0xff }, { 0xd7, 0xaf, 0x00 }, { 0xd7, 0xaf, 0x5f },
    { 0xd7, 0xaf, 0x87 }, { 0xd7, 0xaf, 0xaf }, { 0xd7, 0xaf, 0xd7 }, { 0xd7, 0xaf, 0xff },
    { 0xd7, 0xd7, 0x00 }, { 0xd7, 0xd7, 0x5f }, { 0xd7, 0xd7, 0x87 }, { 0xd7, 0xd7, 0xaf },
    { 0xd7, 0xd7, 0xd7 }, { 0xd7, 0xd7, 0xff }, { 0xd7, 0xff, 0x00 }, { 0xd7, 0xff, 0x5f },
    { 0xd7, 0xff, 0x87 }, { 0xd7, 0xff, 0xaf }, { 0xd7, 0xff, 0xd7 }, { 0xd7, 0xff, 0xff },
    { 0xff, 0x00, 0x00 }, { 0xff, 0x00, 0x5f }, { 0xff, 0x00, 0x87 }, { 0xff, 0x00, 0xaf },
    { 0xff, 0x00, 0xd7 }, { 0xff, 0x00, 0xff }, { 0xff, 0x5f, 0x00 }, { 0xff, 0x5f, 0x5f },
    { 0xff, 0x5f, 0x87 }, { 0xff, 0x5f, 0xaf }, { 0xff, 0x5f, 0xd7 }, { 0xff, 0x5f, 0xff },
    { 0xff, 0x87, 0x00 }, { 0xff, 0x87, 0x5f }, { 0xff, 0x87, 0x87 }, { 0xff, 0x87, 0xaf },
    { 0xff, 0x87, 0xd7 }, { 0xff, 0x87, 0xff }, { 0xff, 0xaf, 0x00 }, { 0xff, 0xaf, 0x5f },
    { 0xff, 0xaf, 0x87 }, { 0xff, 0xaf, 0xaf }, { 0xff, 0xaf, 0xd7 }, { 0xff, 0xaf, 0xff },
    { 0xff, 0xd7, 0x00 }, { 0xff, 0xd7, 0x5f }, { 0xff, 0xd7, 0x87 }, { 0xff, 0xd7, 0xaf },
    { 0xff, 0xd7, 0xd7 }, { 0xff, 0xd7, 0xff }, { 0xff, 0xff, 0x00 }, { 0xff, 0xff, 0x5f },
    { 0xff, 0xff, 0x87 }, { 0xff, 0xff, 0xaf }, { 0xff, 0xff, 0xd7 }, { 0xff, 0xff, 0xff },
    { 0x08, 0x08, 0x08 }, { 0x12, 0x12, 0x12 }, { 0x1c, 0x1c, 0x1c }, { 0x26, 0x26, 0x26 },
    { 0x30, 0x30, 0x30 }, { 0x3a, 0x3a, 0x3a }, { 0x44, 0x44, 0x44 }, { 0x4e, 0x4e, 0x4e },
    { 0x58, 0x58, 0x58 }, { 0x62, 0x62, 0x62 }, { 0x6c, 0x6c, 0x6c }, { 0x76, 0x76, 0x76 },
    { 0x80, 0x80, 0x80 }, { 0x8a, 0x8a, 0x8a }, { 0x94, 0x94, 0x94 }, { 0x9e, 0x9e, 0x9e },
    { 0xa8, 0xa8, 0xa8 }, { 0xb2, 0xb2, 0xb2 }, { 0xbc, 0xbc, 0xbc }, { 0xc6, 0xc6, 0xc6 },
    { 0xd0, 0xd0, 0xd0 }, { 0xda, 0xda, 0xda }, { 0xe4, 0xe4, 0xe4 }, { 0xee, 0xee, 0xee }
};

/* --------------------------------------------------------------------------- */

#define get_number(v)       v = 0; while( *text >= '0' && *text <= '9' ) v = v * 10 + ( *text++ ) - '0'; if ( *text == ';' ) text++;

#define ANSI_END()          { stop = 1; break; }

#define RESET_COLOR()       { current_color[ 0 ] = original_color[ 0 ]; current_color[ 1 ] = original_color[ 1 ]; current_color[ 2 ] = original_color[ 2 ]; }
#define SET_COLOR(value)    { current_color[ 0 ] = value[ 0 ]; current_color[ 1 ] = value[ 1 ]; current_color[ 2 ] = value[ 2 ]; }

#define PARSE_ANSI() \
    if ( *text == '\e' && *( text + 1 ) == '[' ) { /* Ansi secuence */ \
        text += 2, stop = 0; \
        while ( *text && !stop ) { \
            switch ( *text ) { \
                case 'm': text++; ANSI_END() \
                case ';': text++; break; \
                case '0': RESET_COLOR(); text++; break; \
                case '3': \
                    text++; \
                    if ( *text >= '0' && *text <= '7' ) { /* Normal colors \e[31 to \e[37 */ \
                        idx = *text++ - '0'; SET_COLOR( ansi_colors_4[ idx ] ); break; \
                    } else if ( *text == '8' && *( text + 1 ) == ';' ) { /* Ansi colors \e[38; */ \
                        text += 2; \
                        switch ( *text ) { \
                            case '2': /* 24 bits mode \e[38;2;r;g;b */ \
                                text++; if ( *text != ';' ) ANSI_END() text++; get_number(current_color[0]); get_number(current_color[1]); get_number(current_color[2]); SET_COLOR( current_color ); break; \
                            case '5': /* 8 bits mode \e[38;5;colorindex */ \
                                text++; if ( *text != ';' ) ANSI_END() text++; get_number(idx); if ( idx > 255 ) ANSI_END(); SET_COLOR( ansi_colors_8[ idx ] ); break; \
                            default: ANSI_END() \
                        } \
                    } else if ( *text == '9' ) { /* default color \e[39; */ \
                        text++; RESET_COLOR(); break; \
                    } else ANSI_END() \
                    break; \
                case '9': \
                    text++; \
                    if ( *text >= '0' && *text <= '7' ) { /* Light colors \e[91 to \e[97 */ \
                        idx = 8 + *text++ - '0'; SET_COLOR( ansi_colors_4[ idx ] ); break; \
                    } else ANSI_END() \
                    break; \
                default: ANSI_END() \
            } \
        } \
        if ( !*text ) break; \
    }

#define SKIP_ANSI() \
    if ( *text == '\e' && *( text + 1 ) == '[' ) { /* Ansi secuence */ \
        text += 2, stop = 0; \
        while ( *text && !stop ) { \
            switch ( *text ) { \
                case 'm': text++; ANSI_END() \
                case ';': text++; break; \
                case '0': text++; break; \
                case '3': \
                    text++; \
                    if ( *text >= '0' && *text <= '7' ) { /* Normal colors \e[31 to \e[37 */ \
                        text++; break; \
                    } else if ( *text == '8' && *( text + 1 ) == ';' ) { /* Ansi colors \e[38; */ \
                        text += 2; \
                        switch ( *text ) { \
                            case '2': /* 24 bits mode \e[38;2;r;g;b */ \
                                text++; if ( *text != ';' ) ANSI_END() text++; get_number(dummy); get_number(dummy); get_number(dummy); break; \
                            case '5': /* 8 bits mode \e[38;5;colorindex */ \
                                text++; if ( *text != ';' ) ANSI_END() text++; get_number(dummy); if ( dummy > 255 ) ANSI_END() break; \
                            default: ANSI_END() \
                        } \
                    } else if ( *text == '9' ) { /* default color \e[39; */ \
                        text++; break; \
                    } else ANSI_END() \
                    break; \
                case '9': \
                    text++; \
                    if ( *text >= '0' && *text <= '7' ) { /* Light colors \e[91 to \e[97 */ \
                        text++; break; \
                    } else ANSI_END() \
                    break; \
                default: ANSI_END() \
            } \
        } \
        if ( !*text ) break; \
    }

#define WRITE_TEXT_FNT_CHARMAP(enc) \
                while ( *text ) { \
                    PARSE_ANSI() \
                    current_char = enc; \
                    fntclip = &f->glyph[current_char].fontsource; \
                    bgc_gfx_blit( dest, clip, x + f->glyph[current_char].xoffset, y + f->glyph[current_char].yoffset, flags, 0, 100, 100, 0, 0, /*BGC_POINT_UNDEFINED, BGC_POINT_UNDEFINED,*/ f->fontmap, fntclip, alpha, current_color[ 0 ], current_color[ 1 ], current_color[ 2 ], blend_mode, custom_blend_mode ); \
                    x += f->glyph[current_char].xadvance; \
                    text++; \
                }

#define WRITE_TEXT_FNT_MAP(enc) \
                while ( *text ) { \
                    PARSE_ANSI() \
                    current_char = enc; \
                    ch = f->glyph[current_char].glymap; \
                    if ( ch ) bgc_gfx_blit( dest, clip, x + f->glyph[current_char].xoffset, y + f->glyph[current_char].yoffset, flags, 0, 100, 100, 0, 0, /*BGC_POINT_UNDEFINED, BGC_POINT_UNDEFINED,*/ ch, NULL, alpha, current_color[ 0 ], current_color[ 1 ], current_color[ 2 ], blend_mode, custom_blend_mode ); \
                    x += f->glyph[current_char].xadvance; \
                    text++; \
                }

/* --------------------------------------------------------------------------- */

int64_t bgc_gfx_text_height_no_margin( int64_t fontid, const unsigned char * text );

/* --------------------------------------------------------------------------- */
/*
 *  FUNCTION : get_text
 *
 *  Returns the character string of a given text
 *  (may be the representation of a integer or float value)
 *
 *  PARAMS :
 *  text   Pointer to the text object
 *
 *  RETURN VALUE :
 *      String contained within the text
 *
 */

static const char * get_text( TEXT * text ) {
    static char buffer[384];

    switch ( text->on ) {
        case BGC_TEXT_TEXT:
            return text->text;

        case BGC_TEXT_STRING:
            return bgc__gfx_string_get( *( int64_t * )text->var );

        case BGC_TEXT_INT:
            bgc__gfx_ntoa( buffer, *( int64_t * )text->var );
            return buffer;

        case BGC_TEXT_QWORD:
            bgc__gfx_utoa( buffer, *( int64_t * )text->var );
            return buffer;

        case BGC_TEXT_INT32:
            bgc__gfx_ntoa( buffer, *( int32_t * )text->var );
            return buffer;

        case BGC_TEXT_DWORD:
            bgc__gfx_utoa( buffer, *( uint32_t * )text->var );   /* unsigned: a DWORD can be >= 2^31 */
            return buffer;

        case BGC_TEXT_DOUBLE: {
                char * aux = buffer + ( sprintf( buffer, "%lf", *( double * )text->var ) - 1 );
                while ( *aux == '0' && *( aux - 1 ) != '.' ) *aux-- = '\0';
                return buffer;
            }

        case BGC_TEXT_FLOAT: {
                char * aux = buffer + ( sprintf( buffer, "%f", *( float * )text->var ) - 1 );
                while ( *aux == '0' && *( aux - 1 ) != '.' ) *aux-- = '\0';
                return buffer;
            }

        case BGC_TEXT_BYTE:
            bgc__gfx_utoa( buffer, *( uint8_t * )text->var );
            return buffer;

        case BGC_TEXT_SBYTE:
            bgc__gfx_ntoa( buffer, *( int8_t * )text->var );
            return buffer;

        case BGC_TEXT_CHAR:
            *buffer = *( uint8_t * )text->var;
            *( buffer + 1 ) = '\0';
            return buffer;

        case BGC_TEXT_WORD:
            bgc__gfx_utoa( buffer, *( uint16_t * )text->var );
            return buffer;

        case BGC_TEXT_SHORT:
            bgc__gfx_ntoa( buffer, *( int16_t * )text->var );
            return buffer;

        case BGC_TEXT_CHARARRAY:
            return ( const char * )( text->var );

        case BGC_TEXT_POINTER:
            bgc__gfx_ptoa( buffer, *( void ** ) text->var );
            return buffer;
    }

    return NULL;
}

/* --------------------------------------------------------------------------- */
/*
 *  FUNCTION : info_text
 *
 *  Returns information about a text object
 *
 *  PARAMS :
 *  text   Pointer to the text object
 *  bbox   Region to update with the text bounding box
 *
 *  RETURN VALUE :
 *      1 if the text has changed since last frame
 *
 */

static int info_text( void * what, bgc_region * bbox, int64_t * z, int64_t * drawme ) {
    TEXT * text = ( TEXT * ) what;
    const char * str = get_text( text );
//    bgc_region prev = *bbox;
    bgc_font * font;
//    int64_t changed = 0;

    * drawme = 0;

    // Splinter
    if ( !str || !*str ) return 0;

    if ( !( font = bgc_gfx_font_get( text->fontid ) ) ) return 0 ;

    * drawme = 1;

    * z = text->z;

    /* Calculate the text dimensions */

    text->_x = text->x;
    text->_y = text->y;

//    text->_height = bgc_gfx_text_height_no_margin( text->fontid, ( const unsigned char * ) str );

    /* Update the font's maxheight (if needed) */

    if ( !font->maxheight ) {
        int64_t c;
        if ( font->fontmap ) {
            for ( c = 0; c < 256; c++ ) {
                if ( font->maxheight < ( int64_t )font->glyph[c].fontsource.h + font->glyph[c].yoffset )
                    font->maxheight = ( int64_t )font->glyph[c].fontsource.h + font->glyph[c].yoffset;
            }
        } else {
            for ( c = 0; c < 256; c++ ) {
                if ( !font->glyph[c].glymap ) continue;
                if ( font->maxheight < ( int64_t )font->glyph[c].glymap->height + font->glyph[c].yoffset )
                    font->maxheight = ( int64_t )font->glyph[c].glymap->height + font->glyph[c].yoffset;
            }
        }
    }

    /* Adjust top-left coordinates for text alignment */

    int64_t width;

    switch ( text->alignment ) {
        case BGC_ALIGN_TOP:             // 1
        case BGC_ALIGN_CENTER:          // 4
        case BGC_ALIGN_BOTTOM:          // 7
            width = bgc_gfx_text_width( text->fontid, ( const unsigned char * ) str );
            text->_x -= width / 2;
            break;

        case BGC_ALIGN_TOP_RIGHT:       // 2
        case BGC_ALIGN_CENTER_RIGHT:    // 5
        case BGC_ALIGN_BOTTOM_RIGHT:    // 8
            width = bgc_gfx_text_width( text->fontid, ( const unsigned char * ) str );
            text->_x -= width - 1;
            break;
    }

    switch ( text->alignment ) {
        case BGC_ALIGN_CENTER_LEFT:     // 3
        case BGC_ALIGN_CENTER:          // 4
        case BGC_ALIGN_CENTER_RIGHT:    // 5
            text->_y -= font->maxheight / 2;
            break;

        case BGC_ALIGN_BOTTOM_LEFT:     // 6
        case BGC_ALIGN_BOTTOM:          // 7
        case BGC_ALIGN_BOTTOM_RIGHT:    // 8
            text->_y -= font->maxheight - 1;
            break;
    }

    return 1;
}

/* --------------------------------------------------------------------------- */
/*
 *  FUNCTION : bgc_gfx_draw_text
 *
 *  Draws a text object
 *
 *  PARAMS :
 *  text   Pointer to the text object
 *  clip   Clipping region
 *
 *  RETURN VALUE :
 *      None
 *
 */

void bgc_gfx_draw_text( void * what, bgc_region * clip ) {
    TEXT * text = ( TEXT * ) what;
    const char * str = get_text( text );
    bgc_region region;

    // Splinter
    if ( !str || !*str ) return;

    if ( !bgc_gfx_font_get( text->fontid ) ) {
        bgc_gfx_text_destroy( text->id );
        return;
    }

    if ( text->region > 0 && text->region < BGC_MAX_REGIONS ) {
        region = bgc_gfx_regions[ text->region ];
    } else {
        region = bgc_gfx_regions[ 0 ];
    }

    if ( clip ) bgc_gfx_region_union( &region, clip );

    /* Draw the text */
    if ( !bgc_gfx_text_put( 0, what, &region, text->fontid, text->_x, text->_y, ( const unsigned char * ) str ) ) bgc_gfx_text_destroy( text->id );
}

/* --------------------------------------------------------------------------- */
/*
 *  FUNCTION : bgc_gfx_text_new2
 *
 *  Create a new text, using a fixed text string
 *
 *  PARAMS :
 *  fontid      Font number
 *  x, y, z     Screen coordinates
 *  alignment   Alignment
 *  text        Pointer to text
 *
 *  RETURN VALUE :
 *      None
 *
 */

int64_t bgc_gfx_text_new2( int64_t fontid, int64_t x, int64_t y, int64_t z, int64_t alignment, const char * text ) {
    int64_t textid = bgc_gfx_text_nextid;

    if ( bgc_gfx_text_nextid == BGC_MAX_TEXTS ) {
        for ( textid = 1; textid < BGC_MAX_TEXTS; textid++ ) if ( !bgc_gfx_texts[textid].on ) break;
        if ( textid == BGC_MAX_TEXTS ) return 0; // error ("Too many bgc_gfx_texts!");
    } else
        bgc_gfx_text_nextid++;

    bgc_gfx_text_count++;

    bgc_gfx_texts[textid].id = textid;
    bgc_gfx_texts[textid].on = BGC_TEXT_TEXT;
    bgc_gfx_texts[textid].fontid = fontid;
    bgc_gfx_texts[textid].x = x;
    bgc_gfx_texts[textid].y = y;
    bgc_gfx_texts[textid].z = z;
    bgc_gfx_texts[textid].alignment = alignment;
    bgc_gfx_texts[textid].text = text ? strdup( text ) : NULL;
    bgc_gfx_texts[textid].region = bgc_gfx_state.text.region;

    bgc_gfx_texts[textid].alpha = bgc_gfx_state.text.alpha;
    bgc_gfx_texts[textid].color_r = bgc_gfx_state.text.color_r;
    bgc_gfx_texts[textid].color_g = bgc_gfx_state.text.color_g;
    bgc_gfx_texts[textid].color_b = bgc_gfx_state.text.color_b;

    bgc_gfx_texts[textid].objectid = bgc_gfx_new_object( bgc_gfx_texts[textid].z, info_text, bgc_gfx_draw_text, &bgc_gfx_texts[textid] );

    return textid;
}

/* --------------------------------------------------------------------------- */
/*
 *  FUNCTION : bgc_gfx_text_new
 *
 *  Create a new text, using a fixed text string
 *
 *  PARAMS :
 *  fontid     Font number
 *  x, y       Screen coordinates
 *  alignment  Alignment
 *  text       Pointer to text
 *
 *  RETURN VALUE :
 *      None
 *
 */

int64_t bgc_gfx_text_new( int64_t fontid, int64_t x, int64_t y, int64_t alignment, const char * text ) {
    return bgc_gfx_text_new2( fontid, x, y, bgc_gfx_state.text.z, alignment, text );
}

/* --------------------------------------------------------------------------- */

int64_t bgc_gfx_text_new_var( int64_t fontid, int64_t x, int64_t y, int64_t alignment, const void * var, int64_t type ) {
    int64_t textid = bgc_gfx_text_new( fontid, x, y, alignment, 0 );
    if ( !textid ) return 0;
    bgc_gfx_texts[textid].on = type;
    if ( type > BGC_TEXT_TEXT ) bgc_gfx_texts[textid].var = var;
    return textid;
}

/* --------------------------------------------------------------------------- */

int64_t bgc_gfx_text_new_var2( int64_t fontid, int64_t x, int64_t y, int64_t z, int64_t alignment, const void * var, int64_t type ) {
    int64_t textid = bgc_gfx_text_new2( fontid, x, y, z, alignment, 0 );
    if ( !textid ) return 0;
    bgc_gfx_texts[textid].on = type;
    if ( type > BGC_TEXT_TEXT ) bgc_gfx_texts[textid].var = var;
    return textid;
}

/* --------------------------------------------------------------------------- */

void bgc_gfx_text_move( int64_t textid, int64_t x, int64_t y ) {
    if ( textid > 0 && textid < bgc_gfx_text_nextid && bgc_gfx_texts[textid].on ) {
        bgc_gfx_texts[textid].x = x;
        bgc_gfx_texts[textid].y = y;
    }
}

/* --------------------------------------------------------------------------- */

void bgc_gfx_text_move2( int64_t textid, int64_t x, int64_t y, int64_t z ) {
    if ( textid > 0 && textid < bgc_gfx_text_nextid && bgc_gfx_texts[textid].on ) {
        bgc_gfx_texts[textid].x = x;
        bgc_gfx_texts[textid].y = y;
        bgc_gfx_texts[textid].z = z;
    }
}

/* --------------------------------------------------------------------------- */

void bgc_gfx_text_destroy( int64_t textid ) {
    if ( !textid ) {
        for ( textid = 1; textid < bgc_gfx_text_nextid; textid++ ) {
            if ( bgc_gfx_texts[textid].on ) {
                bgc_gfx_destroy_object( bgc_gfx_texts[textid].objectid );
                free( bgc_gfx_texts[textid].text );
                bgc_gfx_texts[textid].on = 0;
            }
        }
        bgc_gfx_text_count = 0;
        bgc_gfx_text_nextid = 1;
        return;
    }
    if ( textid > 0 && textid < bgc_gfx_text_nextid ) {
        if ( !bgc_gfx_texts[textid].on ) return;

        bgc_gfx_destroy_object( bgc_gfx_texts[textid].objectid );
        free( bgc_gfx_texts[textid].text );
        bgc_gfx_texts[textid].on = 0;
        if ( textid == bgc_gfx_text_nextid - 1 ) {
            while ( bgc_gfx_text_nextid > 1 && !bgc_gfx_texts[bgc_gfx_text_nextid-1].on ) bgc_gfx_text_nextid--;
        }
        bgc_gfx_text_count--;
    }
}

/* --------------------------------------------------------------------------- */

/* The glyphs of a font are Latin-1 (or CP850) ones. A string with UTF-8 sequences is converted before drawing it, whatever the
   font; a font of charset UTF8 holds Latin-1 glyphs. Returns the charset to draw with; *tmp, if set, is the converted text,
   to be freed by the caller. */
static int64_t text_charset( const bgc_font * f, const unsigned char ** text, char ** tmp ) {
    *tmp = NULL;
    if ( bgc_text_has_utf8( ( const char * ) *text ) ) {
        *tmp = bgc_text_utf8_to_latin1( ( const char * ) *text );
        if ( *tmp ) *text = ( const unsigned char * ) *tmp;
    }
    return f->charset == BGC_CHARSET_UTF8 ? BGC_CHARSET_ISO8859 : f->charset;
}

/* --------------------------------------------------------------------------- */

int64_t bgc_gfx_text_width( int64_t fontid, const unsigned char * text ) {
    int stop = 0, dummy;
    int64_t l = 0;
    bgc_font * f;

    if ( !text || !*text ) return 0;
    if ( !( f = bgc_gfx_font_get( fontid ) ) ) return 0; // Incorrect font type

    char * tmp;
    int64_t charset = text_charset( f, &text, &tmp );

    switch ( charset ) {
        case BGC_CHARSET_ISO8859:
            while ( *text ) {
                SKIP_ANSI();
//                l += f->glyph[cp850_to_iso8859_1[*text++]].xadvance;
                l += f->glyph[*text++].xadvance;
            }
            break;

        case BGC_CHARSET_CP850:
            while ( *text ) {
                SKIP_ANSI();
                l += f->glyph[bgc_iso8859_1_to_cp850[*text++]].xadvance;
            }
            break;
    }

    free( tmp );
    return l;
}

/* --------------------------------------------------------------------------- */

int64_t bgc_gfx_text_margintop( int64_t fontid, const unsigned char * text ) {
    int64_t minyoffset = 0x7FFFFFFF, t;
    bgc_font * f;

    if ( !text || !*text ) return 0;
    if ( !( f = bgc_gfx_font_get( fontid ) ) ) return 0; // Incorrect font type

    char * tmp;
    int64_t charset = text_charset( f, &text, &tmp );

    switch ( charset ) {
        case BGC_CHARSET_ISO8859:
            while ( *text ) {
//                if ( minyoffset > ( t = f->glyph[cp850_to_iso8859_1[*text]].yoffset ) ) minyoffset = t;
                if ( minyoffset > ( t = f->glyph[*text].yoffset ) ) minyoffset = t;
                text++;
            }
            break;

        case BGC_CHARSET_CP850:
            while ( *text ) {
                if ( minyoffset > ( t = f->glyph[bgc_iso8859_1_to_cp850[*text]].yoffset ) ) minyoffset = t;
                text++;
            }
            break;
    }

    free( tmp );
    return minyoffset;
}

/* --------------------------------------------------------------------------- */

int64_t bgc_gfx_text_height_no_margin( int64_t fontid, const unsigned char * text ) {
    int64_t l = 0, t;
    bgc_font * f;

    if ( !text || !*text ) return 0;
    if ( !( f = bgc_gfx_font_get( fontid ) ) ) return 0; // Incorrect font type

    char * tmp;
    int64_t charset = text_charset( f, &text, &tmp );

    if ( f->fontmap ) {
        switch ( charset ) {
            case BGC_CHARSET_ISO8859:
                while ( *text ) {
//                    if ( l < ( t = f->glyph[cp850_to_iso8859_1[*text]].yoffset + ( int64_t )f->glyph[cp850_to_iso8859_1[*text]].fontsource.h ) ) l = t;
                    if ( l < ( t = f->glyph[*text].yoffset + ( int64_t )f->glyph[*text].fontsource.h ) ) l = t;
                    text++;
                }
                break;

            case BGC_CHARSET_CP850:
                while ( *text ) {
                    if ( l < ( t = f->glyph[bgc_iso8859_1_to_cp850[*text]].yoffset + ( int64_t )f->glyph[bgc_iso8859_1_to_cp850[*text]].fontsource.h ) ) l = t;
                    text++;
                }
                break;
        }
    }
    else {
        switch ( charset ) {
            case BGC_CHARSET_ISO8859:
                while ( *text ) {
//                    if ( f->glyph[cp850_to_iso8859_1[*text]].glymap && l < ( t = f->glyph[cp850_to_iso8859_1[*text]].yoffset + ( int64_t )f->glyph[cp850_to_iso8859_1[*text]].glymap->height ) ) l = t;
                    if ( f->glyph[*text].glymap && l < ( t = f->glyph[*text].yoffset + ( int64_t )f->glyph[*text].glymap->height ) ) l = t;
                    text++;
                }
                break;

            case BGC_CHARSET_CP850:
                while ( *text ) {
                    if ( f->glyph[bgc_iso8859_1_to_cp850[*text]].glymap && l < ( t = f->glyph[bgc_iso8859_1_to_cp850[*text]].yoffset + ( int64_t )f->glyph[bgc_iso8859_1_to_cp850[*text]].glymap->height ) ) l = t;
                    text++;
                }
                break;
        }
    }
    free( tmp );
    return l;
}

/* --------------------------------------------------------------------------- */

int64_t bgc_gfx_text_height( int64_t fontid, const unsigned char * text ) {
    int64_t l = bgc_gfx_text_height_no_margin( fontid, text );
    if ( l ) l -= bgc_gfx_text_margintop( fontid, text );
    return l;
}

/* --------------------------------------------------------------------------- */

int64_t bgc_gfx_text_put( bgc_graph * dest, void * ptext, bgc_region * clip, int64_t fontid, int64_t x, int64_t y, const unsigned char * text ) {
    bgc_font * f;
    uint8_t current_char, alpha;
    int64_t flags;
    bgc_rect * fntclip = NULL;
    int stop = 0, idx;
    int8_t current_color[3] = { 0, 0, 0 };
    int8_t original_color[3] = { 0, 0, 0 };

    if ( !text || !*text ) return -1;
    if ( !( f = bgc_gfx_font_get( fontid ) ) ) return 0; // Incorrect font type

    if ( ptext ) {
        alpha = ( ( TEXT * ) ptext )->alpha;
        original_color[ 0 ] = current_color[ 0 ] = ( ( TEXT * ) ptext )->color_r;
        original_color[ 1 ] = current_color[ 1 ] = ( ( TEXT * ) ptext )->color_g;
        original_color[ 2 ] = current_color[ 2 ] = ( ( TEXT * ) ptext )->color_b;
    } else {
        alpha = bgc_gfx_state.text.alpha;
        original_color[ 0 ] = current_color[ 0 ] = bgc_gfx_state.text.color_r;
        original_color[ 1 ] = current_color[ 1 ] = bgc_gfx_state.text.color_g;
        original_color[ 2 ] = current_color[ 2 ] = bgc_gfx_state.text.color_b;
    }

    flags = bgc_gfx_state.text.flags;
    int64_t blend_mode = bgc_gfx_state.text.blendmode;
    bgc_custom_blendmode * custom_blend_mode = (&bgc_gfx_state.text.custom_blendmode);

    if ( !dest ) {
        bgc_gfx_shader_activate( ( bgc_shader * ) ( intptr_t ) bgc_gfx_state.text.shader );
        bgc_shader_parameters * shader_params = ( bgc_shader_parameters * ) ( intptr_t ) bgc_gfx_state.text.shader_params;
        if ( shader_params ) bgc_gfx_shader_apply_parameters( shader_params );
    }
    else
        bgc_gfx_shader_deactivate();

    char * tmp;
    int64_t charset = text_charset( f, &text, &tmp );

    if ( f->fontmap ) {
        switch ( charset ) {
            case BGC_CHARSET_ISO8859:
//                WRITE_TEXT_FNT_CHARMAP(cp850_to_iso8859_1[*text]);
                WRITE_TEXT_FNT_CHARMAP(*text);
                break;

            case BGC_CHARSET_CP850:
                WRITE_TEXT_FNT_CHARMAP(bgc_iso8859_1_to_cp850[*text]);
                break;
        }
    } else {
        bgc_graph * ch;

        switch ( charset ) {
            case BGC_CHARSET_ISO8859:
//                WRITE_TEXT_FNT_MAP(cp850_to_iso8859_1[*text]);
                WRITE_TEXT_FNT_MAP(*text);
                break;

            case BGC_CHARSET_CP850:
                WRITE_TEXT_FNT_MAP(bgc_iso8859_1_to_cp850[*text]);
                break;
        }
    }

    free( tmp );
    return 1;
}

/* --------------------------------------------------------------------------- */

bgc_graph * bgc_gfx_text_bitmap( int64_t fontid, const char * text, int64_t alignment ) {
    bgc_graph * gr;
    int64_t x, y;

    // Splinter
    if ( !text || !*text ) return NULL;
    if ( !bgc_gfx_font_get( fontid ) ) return NULL; // Incorrect font type

    gr = bgc_gfx_bitmap_new_syslib( bgc_gfx_text_width( fontid, ( const unsigned char * ) text ), bgc_gfx_text_height( fontid, ( const unsigned char * ) text ) );
    if ( !gr ) return NULL;

    if ( !bgc_gfx_text_put( gr, NULL, 0, fontid, 0, -bgc_gfx_text_margintop( fontid, ( const unsigned char * ) text ), ( const unsigned char * ) text ) ) {
        bgc_gfx_bitmap_destroy( gr );
        return NULL;
    }

    switch ( alignment ) {
        case BGC_ALIGN_TOP_LEFT:    // 0
        case BGC_ALIGN_TOP:         // 1
        case BGC_ALIGN_TOP_RIGHT:   // 2
            y = 0;
            break;

        case BGC_ALIGN_CENTER_LEFT: // 3
        case BGC_ALIGN_CENTER:      // 4
        case BGC_ALIGN_CENTER_RIGHT:// 5
            y = gr->height / 2;
            break;

        default:
            y = gr->height - 1;
            break;

    }

    switch ( alignment ) {
        case BGC_ALIGN_TOP_LEFT:    // 0
        case BGC_ALIGN_CENTER_LEFT: // 3
        case BGC_ALIGN_BOTTOM_LEFT: // 6
            x = 0;
            break;

        case BGC_ALIGN_TOP:         // 1
        case BGC_ALIGN_CENTER:      // 4
        case BGC_ALIGN_BOTTOM:      // 7
            x = gr->width / 2;
            break;

        default:
            x = gr->width - 1;
            break;

    }

    bgc_gfx_bitmap_add_cpoint( gr, x, y );
    return gr;
}

/* --------------------------------------------------------------------------- */

int64_t bgc_gfx_text_in_bitmap( bgc_graph * gr, int64_t fontid, int64_t x, int64_t y, const char * text, int64_t alignment ) {
    int64_t dx, dy, tw, th;

    // Splinter
    if ( !text || !*text ) return 0;
    if ( !bgc_gfx_font_get( fontid ) ) return 0; // Incorrect font type

    tw = bgc_gfx_text_width( fontid, ( const unsigned char * ) text );
    th = bgc_gfx_text_height( fontid, ( const unsigned char * ) text );

    switch ( alignment ) {
        case BGC_ALIGN_TOP_LEFT:    // 0
        case BGC_ALIGN_TOP:         // 1
        case BGC_ALIGN_TOP_RIGHT:   // 2
            dy = 0;
            break;

        case BGC_ALIGN_CENTER_LEFT: // 3
        case BGC_ALIGN_CENTER:      // 4
        case BGC_ALIGN_CENTER_RIGHT:// 5
            dy = - th / 2;
            break;

        default:
            dy = - th - 1;
            break;

    }

    switch ( alignment ) {
        case BGC_ALIGN_TOP_LEFT:    // 0
        case BGC_ALIGN_CENTER_LEFT: // 3
        case BGC_ALIGN_BOTTOM_LEFT: // 6
            dx = 0;
            break;

        case BGC_ALIGN_TOP:         // 1
        case BGC_ALIGN_CENTER:      // 4
        case BGC_ALIGN_BOTTOM:      // 7
            dx = - tw / 2;
            break;

        default:
            dx = - tw - 1;
            break;

    }

    return bgc_gfx_text_put( gr, NULL, 0, fontid, x + dx, y + dy -bgc_gfx_text_margintop( fontid, ( const unsigned char * ) text ), ( const unsigned char * ) text );
}

/* --------------------------------------------------------------------------- */

void bgc_gfx_text_setrgba( int64_t textid, uint8_t r, uint8_t g, uint8_t b, uint8_t a ) {
    if ( textid > 0 && textid < bgc_gfx_text_nextid && bgc_gfx_texts[textid].on ) {
        bgc_gfx_texts[textid].color_r    = r;
        bgc_gfx_texts[textid].color_g    = g;
        bgc_gfx_texts[textid].color_b    = b;
        bgc_gfx_texts[textid].alpha      = a;
    }
}

/* --------------------------------------------------------------------------- */

int64_t bgc_gfx_text_getrgba( int64_t textid, uint8_t * r, uint8_t * g, uint8_t * b, uint8_t * a ) {
    if ( textid > 0 && textid < bgc_gfx_text_nextid && bgc_gfx_texts[textid].on ) {
        if ( r ) * r = bgc_gfx_texts[textid].color_r;
        if ( g ) * g = bgc_gfx_texts[textid].color_g;
        if ( b ) * b = bgc_gfx_texts[textid].color_b;
        if ( a ) * a = bgc_gfx_texts[textid].alpha;
        return 0;
    }
    return -1;
}

/* --------------------------------------------------------------------------- */
/* For direct text use                                                         */
/* --------------------------------------------------------------------------- */

void * bgc_gfx_text_alloc() {
    TEXT * t = ( TEXT * ) malloc( sizeof( TEXT ) );
    if ( !t ) return NULL;

    t->id = -1;
    t->on = BGC_TEXT_TEXT;
    t->fontid = -1;
    t->x = 0;
    t->y = 0;
    t->z = 0;
    t->alignment = 0;
    t->text = NULL;
    t->region = bgc_gfx_state.text.region;

    t->alpha = bgc_gfx_state.text.alpha;
    t->color_r = bgc_gfx_state.text.color_r;
    t->color_g = bgc_gfx_state.text.color_g;
    t->color_b = bgc_gfx_state.text.color_b;

    return ( void * ) t;
}

/* --------------------------------------------------------------------------- */

void bgc_gfx_text_setrgba_ptext( void * t, uint8_t r, uint8_t g, uint8_t b, uint8_t a ) {
    TEXT * text = ( TEXT * ) ( intptr_t ) t;
    if ( !text ) return;
    text->color_r = r;
    text->color_g = g;
    text->color_b = b;
    text->alpha   = a;
}

/* --------------------------------------------------------------------------- */

int64_t bgc_gfx_text_getrgba_ptext( void * t, uint8_t * r, uint8_t * g, uint8_t * b, uint8_t * a ) {
    TEXT * text = ( TEXT * ) ( intptr_t ) t;
    if ( !text ) return -1;
    if ( r ) * r = text->color_r;
    if ( g ) * g = text->color_g;
    if ( b ) * b = text->color_b;
    if ( a ) * a = text->alpha;
    return 0;
}

/* --------------------------------------------------------------------------- */

