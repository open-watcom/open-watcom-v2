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

int CopyFile( const char *src_name, const char *dst_name )
{
    char            buffer[16384];
    FILE            *src;
    FILE            *dest;
    size_t          count;
    int             rc;

    src = fopen( src_name, "rb" );
    if( src == NULL ) {
        return( -1 );
    }
    dest = fopen( dst_name, "wb" );
    if( dest == NULL ) {
        fclose( src );
        return( -2 );
    }
    rc = 0;
    while( (count = fread( buffer, 1, sizeof( buffer ), src )) != 0 ) {
        if( fwrite( buffer, 1, count, dest ) != count ) {
            rc = -2;
            break;
        }
    }
    if( ferror( src ) ) {
        rc = -1;
    }
    if( fclose( src ) != 0 && rc == 0 ) {
        rc = -1;
    }
    if( fclose( dest ) != 0 && rc == 0 ) {
        rc = -2;
    }
    return( rc );
}

int CommitFile( const char *source, const char *destination, const char *backup )
{
    FILE                *fp;
    bool                replaced;

    fp = fopen( backup, "rb" );
    if( fp != NULL ) {
        fclose( fp );
        return( COMMIT_ERR_BACKUP );
    }
    if( errno != ENOENT ) {
        return( COMMIT_ERR_BACKUP );
    }
    replaced = false;
    if( rename( destination, backup ) == 0 ) {
        replaced = true;
    } else if( errno != ENOENT ) {
        return( COMMIT_ERR_RENAME );
    }
    if( CopyFile( source, destination ) != 0 ) {
        return( COMMIT_ERR_COPY );
    }
    if( replaced ) {
        if( remove( backup ) != 0 ) {
            return( COMMIT_ERR_REMOVE );
        }
    }
    return( COMMIT_OK );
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

void WarnDos83Name( const char *filename )
{
    const char          *name;
    const char          *p;
    const char          *ext;
    size_t              length;
    bool                valid_ext;

    ext = NULL;
    name = p = filename;
    while( *p != '\0' ) {
        if( *p == '/' || *p == '\\' ) {
            name = p + 1;
            ext = NULL;
        } else if( *p == '.' ) {
            valid_ext = ( ext == NULL );
            ext = p;
        }
        ++p;
    }
    if( ext == NULL ) {
        valid_ext = true;
        length = p - name;
    } else {
        if( p - ext > 4 ) {
            valid_ext = false;
        }
        length = ext - name;
    }
    if( length > 0 && length <= 8 && valid_ext )
        return;
    printf( "Warning: output filename \"%s\" is not DOS 8.3 compatible\n", filename );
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
