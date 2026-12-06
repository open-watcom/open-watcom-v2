/****************************************************************************
*
*                            Open Watcom Project
*
* Copyright (c) 2026      The Open Watcom Contributors. All Rights Reserved.
*
*  ========================================================================
*
* Description:  Low-level ISO C I/O functions for temp file
*
****************************************************************************/

#include <stdio.h>
#include <stdint.h>
#include "sfiletmp.h"


static FILE         *temp_handle = NULL;

#if 0
static int read_file( FILE *handle, void *data, size_t size )
{
    unsigned char   *cursor;
    size_t          remaining;

    cursor = (unsigned char *)data;
    remaining = size;
    while( remaining != 0 ) {
        size_t count;

        count = fread( cursor, 1, remaining, handle );
        if( count == 0 )
            return( -1 );
        cursor += count;
        remaining -= count;
    }
    return( 0 );
}
#endif

static int write_file( FILE *handle, const void *data, size_t size )
{
    const unsigned char *cursor;
    size_t              remaining;

    cursor = (const unsigned char *)data;
    remaining = size;
    while( remaining != 0 ) {
        size_t count;

        count = fwrite( cursor, 1, remaining, handle );
        if( count == 0 )
            return( -1 );
        cursor += count;
        remaining -= count;
    }
    return( 0 );
}

int seek_temp( long offset )
{
    if( fseek( temp_handle, offset, SEEK_SET ) )
        return( -1 );
    return( 0 );
}

size_t read_temp( void *data, size_t size )
{
    return( fread( data, 1, size, temp_handle ) );
}

int write_temp( const void *data, size_t size )
{
    return( write_file( temp_handle, data, size ) );
}

int create_temp( const char *fname )
{
    temp_handle = fopen( fname, "w+b" );
    if( temp_handle == NULL )
        return( -1 );
    return( 0 );
}

int close_temp( void )
{
    if( temp_handle != NULL ) {
        if( fclose( temp_handle ) ) {
            temp_handle = NULL;
            return( -1 );
        }
        temp_handle = NULL;
    }
    return( 0 );
}

