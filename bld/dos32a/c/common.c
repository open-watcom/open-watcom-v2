/****************************************************************************
*
*                            Open Watcom Project
*
* Copyright (c) 2026      The Open Watcom Contributors. All Rights Reserved.
*
*  ========================================================================
*
* Description:  Open Watcom global functions for DOS32A code
*
****************************************************************************/

#include <stdio.h>
#include <ctype.h>
#include <string.h>
#include <errno.h>
#include "common.h"

#include "clibext.h"


file_format identify_format( const char *data )
{
    if( ((unsigned char *)data)[0] == 'M'
      && ((unsigned char *)data)[1] == 'Z' ) {
        return( FORMAT_MZ );
    }
    if( ((unsigned char *)data)[0] == 'B'
      && ((unsigned char *)data)[1] == 'W' ) {
        return( FORMAT_BW );
    }
    if( ((unsigned char *)data)[0] == 'L'
      && ((unsigned char *)data)[1] == 'E' ) {
        return( FORMAT_LE );
    }
    if( ((unsigned char *)data)[0] == 'L'
      && ((unsigned char *)data)[1] == 'X' ) {
        return( FORMAT_LX );
    }
    if( ((unsigned char *)data)[0] == 'L'
      && ((unsigned char *)data)[1] == 'C' ) {
        return( FORMAT_LC );
    }
    if( ((unsigned char *)data)[0] == 'P'
      && ((unsigned char *)data)[1] == 'E'
      && ((unsigned char *)data)[2] == '\0'
      && ((unsigned char *)data)[3] == '\0' ) {
        return( FORMAT_PE );
    }
    if( ((unsigned char *)data)[0] == 'P'
      && ((unsigned char *)data)[1] == 'M'
      && ((unsigned char *)data)[2] == 'W'
      && ((unsigned char *)data)[3] == '1' ) {
        return( FORMAT_PMW1 );
    }
    return( FORMAT_UNKNOWN );
}

bool is_switch_char( char c )
{
#ifdef __UNIX__
    return( c == '-' );
#else
    return( c == '-' || c == '/' );
#endif
}

bool opt_equals( const char *arg, const char *name )
{
    while( *arg != '\0' && *name != '\0' ) {
        if( tolower( *(unsigned char *)arg ) != tolower( *(unsigned char *)name ) ) {
            return( false );
        }
        ++arg;
        ++name;
    }
    return( *arg == '\0' && *name == '\0' );
}

bool opt_equals_value( const char **arg, const char *prefix )
{
    const char  *p;

    p = *arg;
    while( *prefix != '\0' ) {
        if( tolower( *(unsigned char *)p ) != tolower( *(unsigned char *)prefix ) ) {
            return( false );
        }
        ++p;
        ++prefix;
    }
    if( *p != '\0' ) {
        *arg = p;
        return( true );
    }
    return( false );
}

long GetFileSize( const char *name )
{
    FILE    *fp;
    long    size;

    size = 0;
    fp = fopen( name, "rb" );
    if( fp != NULL ) {
        if( fseek( fp, 0L, SEEK_END ) == 0 ) {
            size = ftell( fp );
        }
        fclose( fp );
    }
    return( size );
}

long GetFpSize( FILE *fp )
{
    long    size;

    if( fseek( fp, 0L, SEEK_END ) == 0 ) {
        size = ftell( fp );
        if( size != -1L ) {
            if( fseek( fp, 0L, SEEK_SET ) == 0 ) {
                return( size );
            }
        }
    }
    return( -1 );
}

char *FindExtension( const char *filename )
{
    const char          *ext;

    ext = NULL;

    while( *filename != '\0' ) {
        if( *filename == '/' || *filename == '\\' ) {
            ext = NULL;
        } else if( *filename == '.' ) {
            ext = filename;
        }
        ++filename;
    }

    return( (char *)ext );
}

bool PathCopy( char *dst, const char *src )
{
    size_t              len;

    len = strlen( src );
    if( len >= _MAX_PATH ) {
        return( false );
    }

    memcpy( dst, src, len + 1 );
    return( true );
}

bool PathAppend( char *dst, const char *suffix )
{
    size_t              len;
    size_t              suffix_len;

    len = strlen( dst );
    suffix_len = strlen( suffix );

    if( len >= _MAX_PATH || suffix_len >= _MAX_PATH - len ) {
        return( false );
    }

    memcpy( dst + len, suffix, suffix_len + 1 );
    return( true );
}

bool PathSetExtension( char *dst, const char *src, const char *extension )
{
    const char          *ext;
    size_t              len;
    size_t              ext_len;

    ext = FindExtension( src );
    if( ext == NULL ) {
        len = strlen( src );
    } else {
        len = (size_t)( ext - src );
    }

    ext_len = strlen( extension );

    if( len >= _MAX_PATH || ext_len >= _MAX_PATH - len ) {
        return( false );
    }

    memmove( dst, src, len );
    memcpy( dst + len, extension, ext_len + 1 );

    return( true );
}
