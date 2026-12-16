/****************************************************************************
*
*                            Open Watcom Project
*
* Copyright (c) 2026      The Open Watcom Contributors. All Rights Reserved.
*
*  ========================================================================
*
* Description:  WHEN YOU FIGURE OUT WHAT THIS FILE DOES, PLEASE DESCRIBE IT HERE!
*
****************************************************************************/

#include <stdio.h>
#include <errno.h>
#include "bool.h"
#include "sfileout.h"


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

void WarnDos83Name( const char *filename )
{
    const char          *name;
    const char          *p;
    const char          *ext;
    size_t              length;
    bool                valid_ext;

    ext = NULL;
    valid_ext = true;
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
