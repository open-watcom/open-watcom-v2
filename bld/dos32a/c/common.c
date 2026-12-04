/****************************************************************************
*
*                            Open Watcom Project
*
* Copyright (c) 2026      The Open Watcom Contributors. All Rights Reserved.
*
*  ========================================================================
*
* Description:  Open Watcom banner for DOS32A definition
*
****************************************************************************/


#include <stdio.h>
#include <ctype.h>
#include <string.h>
#include "common.h"


file_format identify_format( const unsigned char *data )
{
    if( data[0] == 'M' && data[1] == 'Z' ) {
        return( FORMAT_MZ );
    }
    if( data[0] == 'B' && data[1] == 'W' ) {
        return( FORMAT_BW );
    }
    if( data[0] == 'L' && data[1] == 'E' ) {
        return( FORMAT_LE );
    }
    if( data[0] == 'L' && data[1] == 'X' ) {
        return( FORMAT_LX );
    }
    if( data[0] == 'L' && data[1] == 'C' ) {
        return( FORMAT_LC );
    }
    if( data[0] == 'P' && data[1] == 'E'
      && data[2] == '\0' && data[3] == '\0' ) {
        return( FORMAT_PE );
    }
    if( data[0] == 'P' && data[1] == 'M'
      && data[2] == 'W' && data[3] == '1' ) {
        return( FORMAT_PMW1 );
    }
    return( FORMAT_UNKNOWN );
}


bool opt_equals( const char *arg, const char *name )
{
    while( *arg != '\0' && *name != '\0' ) {
        if( tolower( (unsigned char)*arg ) != tolower( (unsigned char)*name ) ) {
            return( false );
        }
        ++arg;
        ++name;
    }
    return( *arg == '\0' && *name == '\0' );
}

bool opt_equals_value( const char **arg, const char *prefix )
{
    while( *prefix != '\0' ) {
        if( tolower( (unsigned char)**arg ) != tolower( (unsigned char)*prefix ) ) {
            return( false );
        }
        ( *arg )++;
        ++prefix;
    }
    return( true );
}

long GetFileSize( const char *name )
{
    FILE *fp;
    long size;

    size = 0;
    fp = fopen( name, "rb" );
    if( fp != NULL ) {
        if( fseek( fp, 0L, SEEK_END ) == 0 ) {
            size = ftell( fp );
            if( size == -1 ) {
                size = 0;
            }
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
