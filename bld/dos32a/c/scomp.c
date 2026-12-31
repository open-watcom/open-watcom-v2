/****************************************************************************
*
*                            Open Watcom Project
*
* Copyright (c) 2026      The Open Watcom Contributors. All Rights Reserved.
*
*  ========================================================================
*
* Description:  C implementation of the DOS/32A executable compressor.
*
****************************************************************************/

#include <limits.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "common.h"
#include "scglob.h"
#include "scomp.h"
#include "watcom.h"
#include "sfileexc.h"
#include "sfiletmp.h"
#include "encode.h"


#if SIZE_MAX < UINT32_MAX
    #error Unsupported platform: size_t cannot represent 32-bit data sizes
#endif

#define LC_SPECVER          0x04U
#define OBJECT_HEADER_SIZE  0x18U
#define LC_OBJECT_HDR_SIZE  0x10U
#define LC_FIXUPS_HDR_SIZE  0x0cU

encode_type             app_enc_status;

static char             sc_buffer[SC_BUFFER_SIZE];

static char             *exec_buffer;
static char             *temp_buffer;

static int              tmp_cur_object;
static uint32_t         app_off_objects;
static uint32_t         app_off_objpagetab;
static uint32_t         app_off_fixpagetab;
static uint32_t         app_off_fixrectab;
static uint32_t         app_off_datapages;
static uint32_t         app_siz_fixrectab;
static uint32_t         app_siz_lastpage;
static uint32_t         app_off_pageshift;
static uint32_t         app_obj_virtsize;
static uint32_t         obj_old_size;
static uint32_t         obj_new_size;
static int              app_num_objects;
static uint32_t         app_num_pages;
static bool             app_obj_iscode;
static bool             app_obj_is32bit;

static const char       str_reading[] = "Reading...\b\b\b\b\b\b\b\b\b\b";
static const char       str_writing[] = "Writing...\b\b\b\b\b\b\b\b\b\b";
static const char       str_nothing[] = "          \b\b\b\b\b\b\b\b\b\b";

typedef struct {
    const unsigned char *source;
    unsigned char       *destination;
    uint32_t            source_size;
    uint32_t            destination_size;
    uint32_t            source_position;
    uint32_t            destination_position;
} compress_io;

static compress_io  io;

static int get_byte( void )
{
    if( io.source_position >= io.source_size ) {
        return( EOF );
    }
    return( io.source[io.source_position++] );
}

static int put_byte( int value )
{
    if( io.destination_position >= io.destination_size ) {
        return( -1 );
    }
    io.destination[io.destination_position++] = (unsigned char)value;
    return( 0 );
}

static int alloc_exec_buffer( size_t size )
{
    size_t  alloc_size;

    alloc_size = size + LC_OBJECT_HDR_SIZE;
    if( alloc_size < size )
        return( -1 );
    exec_buffer = malloc( alloc_size );
    return( exec_buffer == NULL ? -1 : 0 );
}

static void free_exec_buffer( void )
{
    free( exec_buffer );
    exec_buffer = NULL;
}

static int alloc_temp_buffer( size_t size )
{
    size_t  alloc_size;

    alloc_size = size + LC_OBJECT_HDR_SIZE;
    if( alloc_size < size )
        return( -1 );
    temp_buffer = malloc( alloc_size );
    return( temp_buffer == NULL ? -1 : 0 );
}

static void free_temp_buffer( void )
{
    free( temp_buffer );
    temp_buffer = NULL;
}

static void print_reading( void )
{
    if( !quiet
      && !nocount ) {
        fputs( str_reading, stdout );
    }
}

static void print_writing( void )
{
    if( !quiet
      && !nocount ) {
        fputs( str_writing, stdout );
    }
}

static void print_nothing( void )
{
    if( !quiet
      && !nocount ) {
        fputs( str_nothing, stdout );
    }
}

static int compress_data( const char *source, char *destination,
                          uint32_t source_size, uint32_t destination_size,
                          uint32_t *result_size )
{
    uint32_t    compressed_size;

    app_enc_status = ENCTYPE_ENCODED;
    if( encode
      && ( !smart
      || source_size != 0 ) ) {
        io.source = (const unsigned char *)source;
        io.destination = (unsigned char *)destination;
        io.source_size = source_size;
        io.destination_size = destination_size;
        io.source_position = 0;
        io.destination_position = 0;
        if( CompressData( get_byte, put_byte ) != 0 ) {
            return( -1 );
        }
        compressed_size = io.destination_position;
        if( !smart
          || compressed_size <= source_size ) {
            *result_size = compressed_size;
            return( 0 );
        }
    }
    if( source_size > destination_size ) {
        return( -1 );
    }
    if( source_size != 0 ) {
        memcpy( destination, source, source_size );
    }
    app_enc_status = ENCTYPE_STORED;
    *result_size = source_size;
    return( 0 );
}

static uint32_t find_last_byte( uint32_t size )
{
    if( strip ) {
        while( size != 0 && exec_buffer[size - 1] == 0 ) {
            --size;
        }
    }
    return( size );
}

int create_lc_header( void )
{
    char            *source;
    char            *destination;
    int             value;

    if( seek_exec( 0 ) )
        return( -1 );
    if( read_exec( sc_buffer, 0xa8U ) != 0xa8U )
        return( -2 );

    source = sc_buffer;
    destination = sc_buffer + 0x100U;

    memset( destination, 0, LC_OBJECT_HDR_SIZE );
    destination[0] = 'L';
    destination[1] = 'C';
    destination[4] = (unsigned char)MGET_LE_U32( source + 0x44U );
    destination[5] = LC_SPECVER;
    destination[6] = (unsigned char)MGET_LE_U32( source + 0x18U );
    destination[7] = (unsigned char)MGET_LE_U32( source + 0x20U );
    MPUT_LE_32( destination + 0x08U, MGET_LE_U32( source + 0x1cU ) );
    MPUT_LE_32( destination + 0x0cU, MGET_LE_U32( source + 0x24U ) );

    if( MGET_LE_U32( source + 0x10U ) & 0x2000U )
        return( -4 );

    value = MGET_LE_U32( source + 0x44U );
    if( value > APP_MAXOBJECTS )
        return( -5 );
    app_num_objects = value;
    app_num_pages = MGET_LE_U32( source + 0x14U );
    app_off_objects = MGET_LE_U32( source + 0x40U );
    app_off_objpagetab = MGET_LE_U32( source + 0x48U );
    app_off_fixpagetab = MGET_LE_U32( source + 0x68U );
    app_off_fixrectab = MGET_LE_U32( source + 0x6cU );
    app_off_datapages = MGET_LE_U32( source + 0x80U );
    app_siz_fixrectab = MGET_LE_U32( source + 0x30U );
    app_siz_lastpage = MGET_LE_U32( source + 0x2cU );

    if( Exec_Type == FORMAT_LE ) {
        app_off_pageshift = 0x0fffU;
    } else {
        value = MGET_LE_U32( source + 0x2cU ) & 31U;
        app_off_pageshift = ( 1U << value ) - 1U;
    }

    if( write_temp( destination, LC_OBJECT_HDR_SIZE ) != 0 )
        return( -3 );
    return( 0 );
}

static int create_lc_object( int object )
{
    char            *source;
    uint32_t        virtual_size;
    uint32_t        page_count;
    uint32_t        read_size;
    uint32_t        aligned_size;
    uint32_t        temp_size;
    uint32_t        compressed_size;
    uint32_t        flags;
    uint32_t        value;
    int             result;

    tmp_cur_object = object;
    app_enc_status = ENCTYPE_STORED;
    app_obj_iscode = false;
    app_obj_is32bit = false;
    exec_buffer = NULL;
    temp_buffer = NULL;

    print_reading();

    if( seek_exec( app_off_objects ) )
        return( -1 );
    if( read_exec( sc_buffer, OBJECT_HEADER_SIZE ) != OBJECT_HEADER_SIZE )
        return( -2 );
    app_off_objects += OBJECT_HEADER_SIZE;

    if( seek_exec( app_off_datapages ) )
        return( -1 );

    source = sc_buffer;
    virtual_size = MGET_LE_U32( source + 0x00U );
    page_count = MGET_LE_U32( source + 0x10U );
    app_obj_virtsize = virtual_size;

    if( alloc_exec_buffer( virtual_size ) != 0 )
        return( -3 );
    memset( exec_buffer, 0, virtual_size );

    read_size = 0;
    if( page_count != 0 ) {
        value = page_count << 12;
        read_size = value < virtual_size ? value : virtual_size;

        /*
         * The last page of an LE file may be short. It usually belongs to
         * the last object, but objects without any pages can follow it.
         */
        if( tmp_cur_object == app_num_objects
          || ( Exec_Type == FORMAT_LE
          && MGET_LE_U32( source + 0x0cU ) + page_count - 1U == app_num_pages ) ) {
            if( Exec_Type == FORMAT_LE ) {
                read_size = ( page_count - 1U ) * 0x1000U + app_siz_lastpage;
            } else {
                read_size = page_count << 12;
                if( read_size >= app_obj_virtsize ) {
                    read_size = app_obj_virtsize;
                }
            }
        }

        /*
         * Valid input must not require reading beyond the allocated object buffer.
         * This check only guards against invalid or corrupted input data.
         */
        if( read_size > virtual_size ) {
            free_exec_buffer();
            return( -5 );
        }
        if( read_exec( exec_buffer, read_size ) != read_size ) {
            free_exec_buffer();
            return( -2 );
        }

        aligned_size = read_size;
        if( aligned_size & app_off_pageshift ) {
            aligned_size = ( aligned_size & ~app_off_pageshift ) + app_off_pageshift + 1U;
        }
        app_off_datapages += aligned_size;
    }

    obj_old_size = read_size;
    if( read_size > ( UINT32_MAX - LC_OBJECT_HDR_SIZE ) / 2U ) {
        free_exec_buffer();
        return( -3 );
    }
    temp_size = read_size * 2U + LC_OBJECT_HDR_SIZE;
    if( alloc_temp_buffer( temp_size ) != 0 ) {
        free_exec_buffer();
        return( -3 );
    }
    memset( temp_buffer, 0, temp_size );

    compressed_size = 0;
    if( read_size != 0 ) {
        read_size = find_last_byte( read_size );

        print_nothing();

        if( compress_data( exec_buffer, temp_buffer + LC_OBJECT_HDR_SIZE,
                           read_size, temp_size - LC_OBJECT_HDR_SIZE,
                           &compressed_size ) != 0 ) {
            result = -3;
            goto done;
        }
    }

    print_writing();

    obj_new_size = compressed_size;
    value = virtual_size;
    if( app_enc_status == ENCTYPE_STORED ) {
        value |= 0x80000000UL;
    }
    MPUT_LE_32( temp_buffer + 0x00U, value );
    MPUT_LE_32( temp_buffer + 0x04U, compressed_size );

    flags = MGET_LE_U32( source + 0x08U );
    MPUT_LE_16( temp_buffer + 0x08U, (uint16_t)flags );
    MPUT_LE_16( temp_buffer + 0x0aU, 0 );

    value = MGET_LE_U32( source + 0x0cU );
    if( value & 0xffff0000UL ) {
        result = -5;
        goto done;
    }
    MPUT_LE_16( temp_buffer + 0x0cU, (uint16_t)value );

    value = page_count;
    if( value & 0xffff0000UL ) {
        result = -5;
        goto done;
    }
    MPUT_LE_16( temp_buffer + 0x0eU, (uint16_t)value );

    if( write_temp( temp_buffer, compressed_size + LC_OBJECT_HDR_SIZE ) != 0 ) {
        result = -4;
        goto done;
    }

    app_obj_iscode = ( (flags & 0x0004U) != 0 );
    app_obj_is32bit = ( (flags & 0x2000U) != 0 );

    print_nothing();

    result = 0;

done:
    free_temp_buffer();
    free_exec_buffer();
    return( result );
}

int create_lc_objects( int *failed_object )
{
    int         object;
    int         result;

    for( object = 1; object <= app_num_objects; object++ ) {
        result = create_lc_object( object );
        if( result != 0 ) {
            if( failed_object != NULL ) {
                *failed_object = object;
            }
            return( result );
        }
    }
    return( 0 );
}

int create_lc_fixups( void )
{
    uint32_t    temp_size;
    uint32_t    source_size;
    uint32_t    compressed_size;
    uint32_t    value;
    int         result;

    app_enc_status = ENCTYPE_STORED;
    exec_buffer = NULL;
    temp_buffer = NULL;

    print_reading();

    source_size = app_siz_fixrectab;
    if( alloc_exec_buffer( source_size ) != 0 )
        return( -3 );
    memset( exec_buffer, 0, source_size );

    if( seek_exec( app_off_fixpagetab ) ) {
        result = -1;
        goto done;
    }
    if( read_exec( exec_buffer, source_size ) != source_size ) {
        result = -2;
        goto done;
    }

    obj_old_size = source_size;
    if( source_size > ( UINT32_MAX - LC_FIXUPS_HDR_SIZE ) / 2U ) {
        result = -3;
        goto done;
    }
    temp_size = source_size * 2U + LC_FIXUPS_HDR_SIZE;
    if( alloc_temp_buffer( temp_size ) != 0 ) {
        result = -3;
        goto done;
    }
    memset( temp_buffer, 0, temp_size );

    source_size = find_last_byte( source_size );

    print_nothing();

    if( compress_data( exec_buffer, temp_buffer + LC_FIXUPS_HDR_SIZE,
                       source_size, temp_size - LC_FIXUPS_HDR_SIZE,
                       &compressed_size ) != 0 ) {
        result = -3;
        goto done;
    }
    obj_new_size = compressed_size;

    print_writing();

    value = app_siz_fixrectab;
    if( app_enc_status == ENCTYPE_STORED ) {
        value |= 0x80000000UL;
    }
    MPUT_LE_32( temp_buffer + 0x00U, value );
    MPUT_LE_32( temp_buffer + 0x04U, compressed_size );
    MPUT_LE_32( temp_buffer + 0x08U,
        app_off_fixrectab - app_off_fixpagetab );

    if( write_temp( temp_buffer,
                       compressed_size + LC_FIXUPS_HDR_SIZE ) != 0 ) {
        result = -4;
        goto done;
    }

    print_nothing();
    result = 0;

done:
    free_temp_buffer();
    free_exec_buffer();
    return( result );
}

int write_oem_temp( const void *data, size_t size )
{
    if( write_temp( data, size ) != 0 )
        return( -1 );
    if( seek_temp( 0 ) )
        return( -1 );
    if( read_temp( sc_buffer, LC_OBJECT_HDR_SIZE ) != LC_OBJECT_HDR_SIZE )
        return( -1 );
    if( seek_temp( 0 ) )
        return( -1 );

    sc_buffer[5] |= 0x80U;
    if( write_temp( sc_buffer, LC_OBJECT_HDR_SIZE ) != 0 )
        return( -1 );
    return( 0 );
}
