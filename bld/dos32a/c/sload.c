/****************************************************************************
*
*                            Open Watcom Project
*
* Copyright (c) 2026      The Open Watcom Contributors. All Rights Reserved.
*
*  ========================================================================
*
* Description:  C implementation of DOS/32A executable pre-relocation.
*
****************************************************************************/

#include <limits.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "common.h"
#include "scglob.h"
#include "sload.h"
#include "watcom.h"
#include "sfileexc.h"


#define HEADER_SIZE             0xa8U
#define OBJECT_HEADER_SIZE      0x18U
#define PAGE_SIZE               0x1000U

#define ERR_OPEN_EXEC           0x3001
#define ERR_APP_FILE            0x3002
#define ERR_EXEC_FORMAT         0x3004
#define ERR_NOT_LOADABLE        0x3005
#define ERR_TOO_MANY_OBJECTS    0x4001
#define ERR_OBJECT_MEMORY       0x4003
#define ERR_FIXUP_MEMORY        0x4004
#define ERR_FIXUP_DATA          0x4005
#define ERR_FIXUP_OVERFLOW      0x4006


typedef struct {
    uint32_t        page_count;
    uint32_t        page_index;
    uint32_t        flags;
    uint32_t        file_offset;
    uint32_t        file_size;
    uint32_t        linear_base;
    size_t          alloc_size;
    unsigned char   *data;
} object_info;

static int              relocated_fixups;
static long             app_obj_seekattr[APP_MAXOBJECTS + 1];
static file_format      app_filefmt;
static int              app_num_objects;
static uint32_t         app_num_pages;
static uint32_t         app_off_objects;
static uint32_t         app_off_objpagetab;
static uint32_t         app_off_fixpagetab;
static uint32_t         app_off_fixrectab;
static uint32_t         app_off_datapages;
static uint32_t         app_off_pageshift;
static uint32_t         app_siz_fixrecstab;
static uint32_t         app_siz_lastpage;
static uint32_t         fixrectab_offset;
static size_t           fixup_buffer_size;
static unsigned char    *fixup_buffer;
static object_info      objects[APP_MAXOBJECTS + 1];

static unsigned char    progress_count;
static char             progress_char = '-';
static const char       progress_text[] = "[-]\b\b\b";

static void clear_struct( void )
{
    int             object;

    app_filefmt = FORMAT_UNKNOWN;
    app_num_objects = 0;
    app_num_pages = 0;
    app_off_objects = 0;
    app_off_objpagetab = 0;
    app_off_fixpagetab = 0;
    app_off_fixrectab = 0;
    app_off_datapages = 0;
    app_off_pageshift = 0;
    app_siz_fixrecstab = 0;
    app_siz_lastpage = 0;
    fixrectab_offset = 0;
    fixup_buffer_size = 0;
    fixup_buffer = NULL;
    memset( objects, 0, sizeof( objects ) );
    memset( app_obj_seekattr, 0, sizeof( app_obj_seekattr ) );
    for( object = 0; object <= APP_MAXOBJECTS; ++object ) {
        objects[object].data = NULL;
    }
}

static void free_resources( void )
{
    int             object;

    free( fixup_buffer );
    fixup_buffer = NULL;
    fixup_buffer_size = 0;
    for( object = 1; object <= APP_MAXOBJECTS; ++object ) {
        free( objects[object].data );
        objects[object].data = NULL;
        objects[object].alloc_size = 0;
    }
}

static void show_progress( void )
{
    char text[sizeof( progress_text )];

    if( quiet
      || nocount )
        return;
    progress_count = (unsigned char)( progress_count + 1U );
    progress_count &= 3U;
    if( progress_count != 0 )
        return;

    memcpy( text, progress_text, sizeof( text ) );
    text[1] = progress_char;
    fputs( text, stdout );

    if( progress_char == '-' ) {
        progress_char = '\\';
    } else if( progress_char == '\\' ) {
        progress_char = '|';
    } else if( progress_char == '|' ) {
        progress_char = '/';
    } else {
        progress_char = '-';
    }
}

static int load_header( void )
{
    unsigned char   header[HEADER_SIZE];
    int             value;
    uint32_t        shift;

    if( seek_exec( 0 )
      || read_exec( header, sizeof( header ) ) != sizeof( header ) )
        return( ERR_APP_FILE );
    if( MGET_LE_U16( header + 0x10U ) & 0x2000U )
        return( ERR_NOT_LOADABLE );

    value = MGET_LE_U32( header + 0x44U );
    if( value > APP_MAXOBJECTS )
        return( ERR_TOO_MANY_OBJECTS );
    if( value == 0 )
        return( ERR_APP_FILE );
    app_num_objects = value;
    app_num_pages = MGET_LE_U32( header + 0x14U );

    app_off_objects = MGET_LE_U32( header + 0x40U );
    app_off_objpagetab = MGET_LE_U32( header + 0x48U );
    app_off_fixpagetab = MGET_LE_U32( header + 0x68U );
    app_off_fixrectab = MGET_LE_U32( header + 0x6cU );
    app_off_datapages += MGET_LE_U32( header + 0x80U );
    app_siz_fixrecstab = MGET_LE_U32( header + 0x30U );
    app_siz_lastpage = MGET_LE_U32( header + 0x2cU );
    switch( app_filefmt ) {
    case FORMAT_LE:
        app_off_pageshift = 0x0fffU;
        break;
    case FORMAT_LX:
        shift = MGET_LE_U32( header + 0x2cU ) & 31U;
        app_off_pageshift = ( 1U << shift ) - 1U;
        break;
    default:
        break;
    }
    return( 0 );
}

static int load_object( int object )
{
    unsigned char   header[OBJECT_HEADER_SIZE];
    object_info     *info;
    uint32_t        virtual_size;
    uint32_t        read_size;
    uint32_t        aligned_size;
    uint32_t        pages_size;
    size_t          alloc_size;

    info = &objects[object];
    if( seek_exec( app_off_objects )
      || read_exec( header, sizeof( header ) ) != sizeof( header ) ) {
        return( ERR_APP_FILE );
    }
    app_off_objects += OBJECT_HEADER_SIZE;

    info->file_offset = app_off_datapages;
    virtual_size = MGET_LE_U32( header + 0x00U );
    info->flags = MGET_LE_U32( header + 0x08U ) & 0x0000ffffUL;
    info->page_index = MGET_LE_U32( header + 0x0cU );
    info->page_count = MGET_LE_U32( header + 0x10U );

    read_size = 0;
    pages_size = info->page_count << 12;
    if( info->page_count != 0 ) {
        read_size = pages_size < virtual_size ? pages_size : virtual_size;
        /*
         * The last page of an LE file may be short. It usually belongs to
         * the last object, but objects without any pages can follow it.
         */
        if( object == app_num_objects
          || ( app_filefmt == FORMAT_LE
          && info->page_index + info->page_count - 1U == app_num_pages ) ) {
            switch( app_filefmt ) {
            case FORMAT_LE:
                read_size = ( info->page_count - 1U ) * PAGE_SIZE + app_siz_lastpage;
                break;
            case FORMAT_LX:
                read_size = pages_size;
                break;
            default:
                break;
            }
        }
    }

    alloc_size = virtual_size;
    if( alloc_size < read_size )
        alloc_size = read_size;
    info->alloc_size = alloc_size;
    if( alloc_size != 0 ) {
        info->data = (unsigned char *)calloc( alloc_size, 1 );
        if( info->data == NULL )
            return( ERR_OBJECT_MEMORY );
        info->linear_base = (uint32_t)(uintptr_t)info->data;
    }

    if( read_size != 0 ) {
        if( seek_exec( app_off_datapages )
          || read_exec( info->data, read_size ) != read_size ) {
            return( ERR_APP_FILE );
        }
        info->file_size = read_size;
        aligned_size = read_size;
        if( aligned_size & app_off_pageshift ) {
            aligned_size = ( aligned_size & ~app_off_pageshift ) + app_off_pageshift + 1U;
        }
        app_off_datapages += aligned_size;
    }
    return( 0 );
}

static int preload_fixups( void )
{
    size_t size;

    size = app_siz_fixrecstab;
    if( size == 0 )
        size = 1;
    fixup_buffer = (unsigned char *)malloc( size );
    if( fixup_buffer == NULL )
        return( ERR_FIXUP_MEMORY );
    fixup_buffer_size = app_siz_fixrecstab;

    if( seek_exec( app_off_fixpagetab ) )
        return( ERR_APP_FILE );
    if( app_siz_fixrecstab != 0
      && read_exec( fixup_buffer, app_siz_fixrecstab ) != app_siz_fixrecstab ) {
        return( ERR_APP_FILE );
    }
    if( app_off_fixrectab < app_off_fixpagetab )
        return( ERR_APP_FILE );
    fixrectab_offset = app_off_fixrectab - app_off_fixpagetab;
    if( fixrectab_offset > fixup_buffer_size )
        return( ERR_APP_FILE );
    return( 0 );
}

static int read_fixup_page( uint32_t index, uint32_t *start, uint32_t *end )
{
    size_t offset;

    if( index == 0 )
        return( ERR_FIXUP_DATA );
    offset = (size_t)( index - 1U ) * 4U;
    if( offset > fixup_buffer_size
      || fixup_buffer_size - offset < 8U ) {
        return( ERR_FIXUP_DATA );
    }
    *start = MGET_LE_U32( fixup_buffer + offset );
    *end = MGET_LE_U32( fixup_buffer + offset + 4U );
    if( *start > *end
      || *end > fixup_buffer_size - fixrectab_offset ) {
        return( ERR_FIXUP_DATA );
    }
    return( 0 );
}

static int patch_data( int object, size_t offset, size_t size )
{
    object_info *info;
    long        old_position;

    info = &objects[object];
    if( size > info->alloc_size
      || offset > info->alloc_size - size )
        return( ERR_FIXUP_DATA );

    memset( info->data + offset, 0, size );
    old_position = tell_exec();
    if( old_position == -1L ) {
        return( ERR_APP_FILE );
    }
    if( offset > UINT32_MAX - info->file_offset )
        return( ERR_APP_FILE );
    if( seek_exec( info->file_offset + (uint32_t)offset )
      || write_exec( info->data + offset, size ) != 0
      || seek_exec( old_position ) ) {
        return( ERR_APP_FILE );
    }
    return( 0 );
}

static int check_range( const object_info *current, uint16_t source_flags, uint32_t value )
{
    if( (current->flags & 0x1000U) == 0
      && (source_flags & 0x0010U) == 0 ) {
        return( 0 );
    }
    if( (source_flags & 0x0010U) != 0
      && (value & 0xffff0000UL) != 0 ) {
        return( ERR_FIXUP_OVERFLOW );
    }
    return( 0 );
}

static int apply_one_fixup( int current_object, uint32_t page,
                            uint16_t source_flags, int16_t source_offset,
                            int target_object, uint32_t target_offset )
{
    object_info *current;
    object_info *target;
    int64_t     signed_offset;
    size_t      destination;
    uint32_t    target_address;
    uint32_t    source_address;
    uint32_t    relative;
    uint32_t    range_value;
    unsigned    fixup_type;
    int         result;

    current = &objects[current_object];
    target = &objects[target_object];
    signed_offset = (int64_t)page * PAGE_SIZE + source_offset;
    if( signed_offset < 0
      || (uint64_t)signed_offset > SIZE_MAX )
        return( ERR_FIXUP_DATA );
    destination = (size_t)signed_offset;
    fixup_type = source_flags & 0x000fU;

    ++app_obj_seekattr[current_object];
    target_address = target->linear_base + target_offset;
    source_address = current->linear_base + (uint32_t)destination;

    switch( fixup_type ) {
    case 0x00:
        return( patch_data( current_object, destination, 1 ) );
    case 0x02:
        range_value = ( target_object - 1 ) * 16U;
        result = check_range( current, source_flags, range_value );
        if( result != 0 )
            return( result );
        return( patch_data( current_object, destination, 2 ) );
    case 0x03:
        result = check_range( current, source_flags, target_offset );
        if( result != 0 )
            return( result );
        return( patch_data( current_object, destination, 4 ) );
    case 0x05:
        return( patch_data( current_object, destination, 2 ) );
    case 0x06:
        result = patch_data( current_object, destination, 4 );
        if( result != 0 )
            return( result );
        result = check_range( current, source_flags, 0 );
        if( result != 0 )
            return( result );
        return( patch_data( current_object, destination + 4U, 2 ) );
    case 0x07:
        return( patch_data( current_object, destination, 4 ) );
    case 0x08:
        relative = target_address - ( source_address + 4U );
        if( (current->flags & 0x2000U) == 0 ) {
            if( ( ( relative + 0x8002U ) >> 16 ) != 0 )
                return( ERR_FIXUP_OVERFLOW );
            return( patch_data( current_object, destination, 2 ) );
        }
        return( patch_data( current_object, destination, 4 ) );
    case 0x01:
    case 0x04:
    default:
        return( ERR_FIXUP_DATA );
    }
}

static int apply_fixups( int current_object, uint32_t page,
                         uint32_t start, uint32_t end )
{
    size_t      position;
    size_t      limit;
    uint16_t    source_flags;
    int16_t     source_offset;
    int         target_object;
    uint32_t    target_offset;
    unsigned    fixup_type;
    int         result;

    position = fixrectab_offset + start;
    limit = fixrectab_offset + end;
    if( position > limit
      || limit > fixup_buffer_size )
        return( ERR_FIXUP_DATA );

    while( position < limit ) {
        show_progress();
        ++relocated_fixups;
        if( limit - position < 5U )
            return( ERR_FIXUP_DATA );

        source_flags = MGET_LE_U16( fixup_buffer + position );
        source_offset = MGET_LE_S16( fixup_buffer + position + 2U );
        if( source_flags & 0x0f20U )
            return( ERR_FIXUP_DATA );

        if( source_flags & 0x4000U ) {
            if( limit - position < 6U )
                return( ERR_FIXUP_DATA );
            target_object = MGET_LE_U16( fixup_buffer + position + 4U );
            position += 6U;
        } else {
            target_object = fixup_buffer[position + 4U];
            position += 5U;
        }
        if( target_object == 0
          || target_object > app_num_objects )
            return( ERR_FIXUP_DATA );

        fixup_type = source_flags & 0x000fU;
        target_offset = 0;
        if( fixup_type != 0x02U ) {
            if( source_flags & 0x1000U ) {
                if( limit - position < 4U )
                    return( ERR_FIXUP_DATA );
                target_offset = MGET_LE_U32( fixup_buffer + position );
                position += 4U;
            } else {
                if( limit - position < 2U )
                    return( ERR_FIXUP_DATA );
                target_offset = MGET_LE_U16( fixup_buffer + position );
                position += 2U;
            }
        }

        result = apply_one_fixup( current_object, page, source_flags,
                                  source_offset, target_object,
                                  target_offset );
        if( result != 0 ) {
            return( result );
        }
    }
    return( 0 );
}

static int relocate_le_object( int object )
{
    object_info     *info;
    unsigned char   page_entry[4];
    uint32_t        page;
    uint32_t        fixup_index;
    uint32_t        start;
    uint32_t        end;
    uint32_t        page_table_offset;
    int             result;

    info = &objects[object];
    if( info->page_index == 0 )
        return( ERR_FIXUP_DATA );
    page_table_offset = app_off_objpagetab + ( info->page_index - 1U ) * 4U;
    if( seek_exec( page_table_offset ) )
        return( ERR_APP_FILE );

    for( page = 0; page < info->page_count; ++page ) {
        if( read_exec( page_entry, sizeof( page_entry ) ) != sizeof( page_entry ) )
            return( ERR_APP_FILE );
        fixup_index = ( (uint32_t)page_entry[1] << 8 ) | page_entry[2];
        if( fixup_index == 0 )
            continue;
        result = read_fixup_page( fixup_index, &start, &end );
        if( result != 0 )
            return( result );
        if( start != end ) {
            result = apply_fixups( object, page, start, end );
            if( result != 0 ) {
                return( result );
            }
        }
    }
    return( 0 );
}

static int relocate_lx_object( int object )
{
    object_info *info;
    uint32_t    page;
    uint32_t    fixup_index;
    uint32_t    start;
    uint32_t    end;
    int         result;

    info = &objects[object];
    if( info->page_index == 0 )
        return( ERR_FIXUP_DATA );
    fixup_index = info->page_index;
    for( page = 0; page < info->page_count; ++page, ++fixup_index ) {
        result = read_fixup_page( fixup_index, &start, &end );
        if( result != 0 )
            return( result );
        if( start != end ) {
            result = apply_fixups( object, page, start, end );
            if( result != 0 ) {
                return( result );
            }
        }
    }
    return( 0 );
}

static int relocate_object( int object )
{
    if( objects[object].page_count == 0 )
        return( 0 );
    switch( app_filefmt ) {
    case FORMAT_LE:
        return( relocate_le_object( object ) );
    case FORMAT_LX:
        return( relocate_lx_object( object ) );
    default:
        break;
    }
    return( 0 );
}

static int load_application( void )
{
    int         object;
    int         result;

    result = load_header();
    if( result != 0 )
        return( result );

    for( object = 1; object <= app_num_objects; ++object ) {
        show_progress();
        result = load_object( object );
        if( result != 0 ) {
            return( result );
        }
    }

    result = preload_fixups();
    if( result != 0 )
        return( result );
    for( object = 1; object <= app_num_objects; ++object ) {
        result = relocate_object( object );
        if( result != 0 ) {
            return( result );
        }
    }
    return( 0 );
}

int relocate_exec( char *name )
{
    int             result;
    char            header[64];
    file_format     filefmt;

    clear_struct();
    relocated_fixups = 0;
    if( open_exec_update( name ) < 0 ) {
        result = ERR_OPEN_EXEC;
    } else {
        if( read_exec( header, sizeof( header ) ) != sizeof( header ) ) {
            result = ERR_APP_FILE;
        } else {
            filefmt = identify_format( header );
            if( filefmt == FORMAT_LE
              || filefmt == FORMAT_LX ) {
                app_off_datapages = 0;
                if( seek_exec( 0 )
                  || read_exec( header, FORMAT_DATA_SIZE ) != FORMAT_DATA_SIZE ) {
                    result = ERR_APP_FILE;
                } else {
                    filefmt = identify_format( header );
                    switch( filefmt ) {
                    case FORMAT_LE:
                    case FORMAT_LX:
                        app_filefmt = filefmt;
                        result = load_application();
                        break;
                    default:
                        result = ERR_EXEC_FORMAT;
                        break;
                    }
                }
            } else {
                result = ERR_EXEC_FORMAT;
            }
            free_resources();
        }
        close_exec();
    }
    return( result );
}
