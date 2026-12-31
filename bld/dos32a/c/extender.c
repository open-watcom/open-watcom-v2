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

#include <string.h>
#include "bool.h"
#include "common.h"
#include "extender.h"


static bool string_at( const char *data, size_t data_size, size_t header_size, const char *value )
{
    size_t length;

    length = strlen( value );
    if( header_size > data_size
      || length > data_size - header_size ) {
        return( false );
    }
    return( memcmp( data + header_size, value, length ) == 0 );
}

extender_type check_extender_type( const char *data, size_t data_size, size_t header_size, const char **version )
{
    if( string_at( data, data_size, header_size + 0x1cU, "DOS/32A" ) ) {
        *version = data + header_size + 0x24U;
        /*
         * version 8.x has one more zero byte before the version string
         */
        if( **version == '\0' ) {
            ++*version;
        }
        return( EXTENDER_DOS32A );
    }
    if( string_at( data, data_size, header_size + 0x0cU, "STUB/32C" ) ) {
        *version = data + header_size + 0x15U;
        return( EXTENDER_STUB32C );
    }
    if( string_at( data, data_size, header_size, "STUB/32A" ) ) {
        *version = data + header_size + 0x09U;
        return( EXTENDER_STUB32A );
    }
    if( string_at( data, data_size, 0x09cU, "DOS/32A" ) ) {
        *version = data + 0xA5;
        return( EXTENDER_DOS32A );
    }
    if( string_at( data, data_size, 0x07cU, "DOS/32A" ) ) {
        *version = data + 0x85;
        return( EXTENDER_DOS32A );
    }
    if( string_at( data, data_size, 0x06cU, "STUB/32C" ) ) {
        *version = data + 0x75;
        return( EXTENDER_STUB32C );
    }
    if( string_at( data, data_size, 0x04cU, "STUB/32C" ) ) {
        *version = data + 0x55;
        return( EXTENDER_STUB32C );
    }
    if( string_at( data, data_size, 0x040U, "STUB/32A" ) ) {
        *version = data + 0x49;
        return( EXTENDER_STUB32A );
    }
    if( string_at( data, data_size, 0x020U, "STUB/32A" ) ) {
        *version = data + 0x29;
        return( EXTENDER_STUB32A );
    }
    if( string_at( data, data_size, 0x09aU, "DOS/32 Advanced." ) ) {
        *version = NULL;
        return( EXTENDER_DOS32A );
    }
    if( string_at( data, data_size, 0x06aU, "DOS/32 Advanced!" ) ) {
        *version = NULL;
        return( EXTENDER_STUB32C );
    }
    if( string_at( data, data_size, 0x040U, "DOS/32 Advanced stub file." ) ) {
        *version = NULL;
        return( EXTENDER_STUB32A );
    }
    if( string_at( data, data_size, 0x25aU, "DOS/4G" )
      || string_at( data, data_size, 0x25cU, "DOS/4G" ) ) {
        *version = NULL;
        return( EXTENDER_DOS4G );
    }
    if( string_at( data, data_size, 0x055U, "PMODE/W" ) ) {
        *version = NULL;
        return( EXTENDER_PMODEW );
    }
    *version = NULL;
    return( EXTENDER_UNKNOWN );
}
