/****************************************************************************
*
*                            Open Watcom Project
*
* Copyright (c) 2026      The Open Watcom Contributors. All Rights Reserved.
*
*  ========================================================================
*
* Description:  Low-level ISO C I/O functions for exec file
*
****************************************************************************/

#include <stdio.h>
#include <stdint.h>
#include "sfileexc.h"


static FILE         *exec_handle = NULL;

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

int seek_exec( long offset )
{
    if( fseek( exec_handle, offset, SEEK_SET ) )
        return( -1 );
    return( 0 );
}

long tell_exec( void )
{
    return( ftell( exec_handle ) );
}

size_t read_exec( void *data, size_t size )
{
    return( fread( data, 1, size, exec_handle ) );
}

int write_exec( const void *data, size_t size )
{
    return( write_file( exec_handle, data, size ) );
}

int open_exec( const char *fname )
{
    exec_handle = fopen( fname, "rb" );
    if( exec_handle == NULL )
        return( -1 );
    return( 0 );
}

int open_exec_update( const char *fname )
{
    exec_handle = fopen( fname, "r+b" );
    if( exec_handle == NULL )
        return( -1 );
    return( 0 );
}

int close_exec( void )
{
    if( exec_handle != NULL ) {
        if( fclose( exec_handle ) ) {
            exec_handle = NULL;
            return( -1 );
        }
        exec_handle = NULL;
    }
    return( 0 );
}

