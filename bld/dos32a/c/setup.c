/****************************************************************************
*
*                            Open Watcom Project
*
* Copyright (c) 2026      The Open Watcom Contributors. All Rights Reserved.
*
*  ========================================================================
*
* Description:  Portable file access for the DOS/32A SS utility.
*
****************************************************************************/

#include <stdio.h>
#include "ss.h"


static FILE     *ss_file;
static long     ss_header_offset;

static void close_on_error( void )
{
    if( ss_file != NULL ) {
        fclose( ss_file );
        ss_file = NULL;
    }
}

int ReadHeader( const char *name, void *header )
{
    unsigned char   mz_header[64];
    unsigned long   paragraphs;

    CloseFile();
    ss_file = fopen( name, "r+b" );
    if( ss_file == NULL ) {
        return( 1 );
    }
    if( fread( mz_header, 1, sizeof( mz_header ), ss_file ) != sizeof( mz_header ) ) {
        close_on_error();
        return( 2 );
    }
    if( mz_header[0] != 'M' || mz_header[1] != 'Z' ) {
        close_on_error();
        return( 3 );
    }

    paragraphs = (unsigned long)mz_header[8]
               | ( (unsigned long)mz_header[9] << 8 );
    ss_header_offset = (long)( paragraphs << 4 );
    if( fseek( ss_file, ss_header_offset, SEEK_SET ) != 0 ) {
        close_on_error();
        return( 2 );
    }
    if( fread( header, 1, SS_HEADER_SIZE, ss_file ) != SS_HEADER_SIZE ) {
        close_on_error();
        return( 2 );
    }
    return( 0 );
}

int WriteHeader( const void *header )
{
    if( ss_file == NULL ) {
        return( 1 );
    }
    if( fseek( ss_file, ss_header_offset, SEEK_SET ) != 0 ) {
        return( 1 );
    }
    if( fwrite( header, 1, SS_HEADER_SIZE, ss_file ) != SS_HEADER_SIZE ) {
        return( 1 );
    }
    if( fflush( ss_file ) != 0 ) {
        return( 1 );
    }
    return( 0 );
}

void CloseFile( void )
{
    if( ss_file != NULL ) {
        fclose( ss_file );
        ss_file = NULL;
    }
}
