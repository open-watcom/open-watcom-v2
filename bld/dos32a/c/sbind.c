/****************************************************************************
*
*                            Open Watcom Project
*
* Copyright (c) 2026      The Open Watcom Contributors. All Rights Reserved.
*
*  ========================================================================
*
* Description:  ISO C implementation of the DOS/32A executable binder.
*
****************************************************************************/


#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include "sbind.h"


#define HEADER_SIZE         64U
#define SEARCH_BLOCK_SIZE   0x1000U
#define BUFFER_SIZE         0x10000U
#define OEM_INFO_SIZE       512U

extern char     *tempname;

static FILE             *exec_handle;
static unsigned char    exec_buffer[BUFFER_SIZE];
static long             exec_start;
static long             app_off_datapages;

static uint16_t read_u16_le( const unsigned char *data )
{
    return( (uint16_t)data[0] | ( (uint16_t)data[1] << 8 ) );
}

static uint32_t read_u32_le( const unsigned char *data )
{
    return( (uint32_t)data[0]
        | ( (uint32_t)data[1] << 8 )
        | ( (uint32_t)data[2] << 16 )
        | ( (uint32_t)data[3] << 24 ) );
}

static void write_u16_le( unsigned char *data, uint16_t value )
{
    data[0] = (unsigned char)value;
    data[1] = (unsigned char)( value >> 8 );
}

static void write_u32_le( unsigned char *data, uint32_t value )
{
    data[0] = (unsigned char)value;
    data[1] = (unsigned char)( value >> 8 );
    data[2] = (unsigned char)( value >> 16 );
    data[3] = (unsigned char)( value >> 24 );
}

static int seek_exec( long offset, int origin )
{
    return( fseek( exec_handle, offset, origin ) );
}

static size_t read_exec( void *data, size_t size )
{
    return( fread( data, 1, size, exec_handle ) );
}

static file_format read_exec_header( void *data, long offset )
{
    if( seek_exec( offset, SEEK_SET ) != 0 ) {
        return( -1 );
    }
    if( read_exec( data, HEADER_SIZE ) < HEADER_SIZE ) {
        return( -2 );
    }
    return( identify_format( data ) );
}

static int write_all( FILE *fp, const void *data, size_t size )
{
    return( fwrite( data, 1, size, fp ) == size ? 0 : -1 );
}

static int string_at( const unsigned char *data, size_t data_size,
                      size_t offset, const char *value )
{
    size_t length;

    length = strlen( value );
    if( offset > data_size || length > data_size - offset ) {
        return( 0 );
    }
    return( memcmp( data + offset, value, length ) == 0 );
}

int open_exec( const char *name )
{
    FILE    *fp;
    long    length;

    filesize = 0;
    fp = fopen( name, "r+b" );
    if( fp == NULL ) {
        /*
         * read-only check
         */
        fp = fopen( name, "rb" );
        if( fp != NULL
          && fclose( fp ) == 0 ) {
            return( -2 );
        }
    } else {
        if( fseek( fp, 0L, SEEK_END ) == 0 ) {
            length = ftell( fp );
            if( length != -1 ) {
                if( fseek( fp, 0L, SEEK_SET ) == 0 ) {
                    exec_handle = fp;
                    filesize = length;
                    return( 0 );
                }
            }
        }
        fclose( fp );
    }
    return( -1 );
}

void close_exec( void )
{
    if( exec_handle != NULL ) {
        fclose( exec_handle );
        exec_handle = NULL;
    }
}

static int search_for_linear_header( long start )
{
    long position;
    size_t count;
    size_t index;
    file_format filefmt;

    position = start;
    for( ;; ) {
        if( seek_exec( position, SEEK_SET ) != 0 ) {
            return( -1 );
        }
        count = read_exec( exec_buffer, SEARCH_BLOCK_SIZE );
        if( count < FORMAT_DATA_SIZE ) {
            return( -2 );
        }

        for( index = 0; index + FORMAT_DATA_SIZE <= count; index += 2 ) {
            filefmt = identify_format( exec_buffer + index );
            switch( filefmt ) {
            case FORMAT_LE:
            case FORMAT_LX:
                /*
                 * check endianity
                 */
                if( exec_buffer[index + 2] != 0 || exec_buffer[index + 3] != 0 )
                    break;
                /* fall through */
            case FORMAT_LC:
                exec_start = position + (long)index;
                app_off_datapages = 0;
                return( 0 );
            default:
                break;
            }
        }

        if( count < SEARCH_BLOCK_SIZE ) {
            return( -2 );
        }
        position += (long)count - 2L;
    }
}

int get_exec_start( void )
{
    long position;
    long previous;
    uint32_t next;
    uint16_t reloc_offset;
    uint16_t pages;
    uint16_t last_page;
    file_format filefmt;

    filefmt = read_exec_header( exec_buffer, 0L );
    if( filefmt < 0 )
        return( filefmt );

    if( filefmt == FORMAT_MZ ) {
        reloc_offset = read_u16_le( exec_buffer + 0x18 );
        next = read_u32_le( exec_buffer + 0x3c );
        if( reloc_offset == 0x40 && next != 0 ) {
            exec_start = (long)next;
            app_off_datapages = 0;
            return( 0 );
        }
    }

    position = 0;
    previous = 0;
    for( ;; ) {
        filefmt = read_exec_header( exec_buffer, position );
        if( filefmt < 0 )
            return( filefmt );

        if( filefmt != FORMAT_MZ && filefmt != FORMAT_BW ) {
            break;
        }

        pages = read_u16_le( exec_buffer + 0x04 );
        last_page = read_u16_le( exec_buffer + 0x02 );
        next = (uint32_t)pages * 512U + last_page;
        if( filefmt == FORMAT_MZ ) {
            if( next < 512U ) {
                return( -2 );
            }
            next -= 512U;
        }
        if( next == 0 ) {
            return( -2 );
        }
        previous = position;
        position += (long)next;
    }
    switch( filefmt ) {
    case FORMAT_LE:
    case FORMAT_LX:
    case FORMAT_LC:
        exec_start = position;
        app_off_datapages = previous;
        return( 0 );
    }
    return( search_for_linear_header( position ) );
}

file_format get_exec_type( void )
{
    file_format filefmt;

    filefmt = read_exec_header( exec_buffer, 0L );
    if( filefmt >= 0 ) {
        if( seek_exec( 0L, SEEK_SET ) == 0 ) {
            switch( filefmt ) {
            case FORMAT_MZ:
            case FORMAT_LE:
            case FORMAT_LX:
            case FORMAT_LC:
            case FORMAT_PE:
            case FORMAT_PMW1:
                break;
            case FORMAT_BW:
            case FORMAT_UNKNOWN:
            default:
                filefmt = -3;
                break;
            }
        } else {
            filefmt = -1;
        }
    }
    return( filefmt );
}

file_format get_exec_ext_type( void )
{
    file_format filefmt;

    filefmt = get_exec_start();
    if( filefmt >= 0 ) {
        filefmt = read_exec_header( exec_buffer, exec_start );
        if( filefmt >= 0 ) {
            switch( filefmt ) {
            case FORMAT_LE:
            case FORMAT_LX:
            case FORMAT_LC:
            case FORMAT_PE:
            case FORMAT_PMW1:
                break;
            case FORMAT_MZ:
            case FORMAT_BW:
            case FORMAT_UNKNOWN:
            default:
                filefmt = -2;
                break;
            }
        }
    }
    return( filefmt );
}

extender_type get_extender_type( void )
{
    size_t count;
    size_t header_size;

    if( seek_exec( 0L, SEEK_SET ) != 0 ) {
        return( -1 );
    }
    count = read_exec( exec_buffer, 0x400U );
    if( count < 0x0aU ) {
        return( -1 );
    }

    header_size = (size_t)read_u16_le( exec_buffer + 0x08 ) << 4;
    if( header_size <= 0x380U ) {
        if( string_at( exec_buffer, count, header_size + 0x1cU, "DOS/32A" ) ) {
            return( EXTENDER_DOS32A );
        }
        if( string_at( exec_buffer, count, header_size + 0x0cU, "STUB/32C" ) ) {
            return( EXTENDER_STUB32C );
        }
        if( string_at( exec_buffer, count, header_size, "STUB/32A" ) ) {
            return( EXTENDER_STUB32A );
        }
    }

    if( string_at( exec_buffer, count, 0x09aU, "DOS/32 Advanced." ) ) {
        return( EXTENDER_DOS32A );
    }
    if( string_at( exec_buffer, count, 0x06aU, "DOS/32 Advanced!" ) ) {
        return( EXTENDER_STUB32C );
    }
    if( string_at( exec_buffer, count, 0x040U, "DOS/32 Advanced stub file." ) ) {
        return( EXTENDER_STUB32A );
    }
    if( string_at( exec_buffer, count, 0x09cU, "DOS/32A" ) ) {
        return( EXTENDER_DOS32A );
    }
    if( string_at( exec_buffer, count, 0x06cU, "STUB/32C" ) ) {
        return( EXTENDER_STUB32C );
    }
    if( string_at( exec_buffer, count, 0x040U, "STUB/32A" ) ) {
        return( EXTENDER_STUB32A );
    }
    if( string_at( exec_buffer, count, 0x25aU, "DOS/4G" )
      || string_at( exec_buffer, count, 0x25cU, "DOS/4G" ) ) {
        return( EXTENDER_DOS4G );
    }
    if( string_at( exec_buffer, count, 0x055U, "PMODE/W" ) ) {
        return( EXTENDER_PMODEW );
    }
    return( EXTENDER_UNKNOWN );
}

int unbind_exec( void )
{
    unsigned char *memory;
    FILE *output;
    size_t size;
    uint32_t data_pages;
    long adjustment;

    if( filesize < 0 || (long)filesize < exec_start ) {
        return( -2 );
    }
    size = (size_t)filesize;
    memory = (unsigned char *)malloc( size == 0 ? 1 : size );
    if( memory == NULL ) {
        return( -1 );
    }

    if( seek_exec( 0L, SEEK_SET ) != 0
      || read_exec( memory, size ) != size ) {
        free( memory );
        return( -2 );
    }

    output = fopen( tempname, "wb" );
    if( output == NULL ) {
        free( memory );
        return( -3 );
    }

    if( ( Exec_Type == FORMAT_LE || Exec_Type == FORMAT_LX )
      && size - (size_t)exec_start >= 0x84U ) {
        data_pages = read_u32_le( memory + exec_start + 0x80 );
        adjustment = exec_start - app_off_datapages;
        write_u32_le( memory + exec_start + 0x80,
                      data_pages - (uint32_t)adjustment );
    }

    if( write_all( output, memory + exec_start, size - (size_t)exec_start ) != 0 ) {
        fclose( output );
        free( memory );
        return( -4 );
    }
    if( fclose( output ) != 0 ) {
        free( memory );
        return( -4 );
    }
    free( memory );
    return( 0 );
}

int bind_exec( FILE *stubhandle, FILE *exechandle, long stubsize, long execsize )
{
    unsigned char *memory;
    FILE *output;
    size_t total;
    size_t stub_size;
    size_t exec_size;
    size_t padding;
    uint16_t reloc_offset;
    uint16_t reloc_count;
    uint32_t data_pages;
    int write_error;

    if( stubsize < (long)HEADER_SIZE || execsize < 0 ) {
        return( -6 );
    }
    stub_size = (size_t)stubsize;
    exec_size = (size_t)execsize;
    if( stub_size > (size_t)-1 - exec_size - 0x1000U ) {
        return( -1 );
    }
    memory = (unsigned char *)malloc( stub_size + exec_size + 0x1000U );
    if( memory == NULL ) {
        return( -1 );
    }

    if( fseek( stubhandle, 0L, SEEK_SET ) != 0
      || fread( memory, 1, stub_size, stubhandle ) != stub_size ) {
        free( memory );
        return( -2 );
    }

    reloc_offset = read_u16_le( memory + 0x18 );
    if( reloc_offset > 0x40U || reloc_offset > stub_size ) {
        free( memory );
        return( -6 );
    }
    padding = 0x40U - reloc_offset;
    memmove( memory + 0x40U, memory + reloc_offset,
             stub_size - reloc_offset );
    memset( memory + reloc_offset, 0, padding );
    stub_size += padding;

    write_u16_le( memory + 0x02, (uint16_t)( stub_size & 0x1ffU ) );
    write_u16_le( memory + 0x04, (uint16_t)( ( stub_size >> 9 ) + 1U ) );
    reloc_count = read_u16_le( memory + 0x06 );
    write_u16_le( memory + 0x08,
                  (uint16_t)( ( (uint32_t)reloc_count * 4U + 0x4fU ) >> 4 ) );
    write_u16_le( memory + 0x18, 0x40U );
    write_u32_le( memory + 0x3c, (uint32_t)stub_size );

    if( fseek( exechandle, 0L, SEEK_SET ) != 0
      || fread( memory + stub_size, 1, exec_size, exechandle ) != exec_size ) {
        free( memory );
        return( -3 );
    }

    if( ( Main_Type == FORMAT_LE || Main_Type == FORMAT_LX
       || ( Main_Type == FORMAT_MZ && ( Exec_Type == FORMAT_LE || Exec_Type == FORMAT_LX ) ) )
      && exec_size >= 0x84U ) {
        data_pages = read_u32_le( memory + stub_size + 0x80 );
        write_u32_le( memory + stub_size + 0x80,
                      data_pages + (uint32_t)stub_size );
    }

    output = fopen( tempname, "wb" );
    if( output == NULL ) {
        free( memory );
        return( -4 );
    }
    total = stub_size + exec_size;
    write_error = write_all( output, memory, total );
    if( fclose( output ) != 0 ) {
        write_error = -1;
    }
    if( write_error != 0 ) {
        free( memory );
        return( -5 );
    }
    free( memory );
    return( 0 );
}

char *find_oem_info( void )
{
    size_t count;
    unsigned int object_count;
    unsigned int object;
    uint32_t compressed_size;

    if( seek_exec( exec_start, SEEK_SET ) != 0 ) {
        return( NULL );
    }
    if( read_exec( exec_buffer, 0x10U ) != 0x10U ) {
        return( NULL );
    }
    if( ( exec_buffer[5] & 0x80U ) == 0 ) {
        return( NULL );
    }

    object_count = exec_buffer[4];
    for( object = 0; object < object_count; ++object ) {
        if( read_exec( exec_buffer, 0x10U ) != 0x10U ) {
            return( NULL );
        }
        compressed_size = read_u32_le( exec_buffer + 4 );
        if( compressed_size > 0x7fffffffUL
          || seek_exec( (long)compressed_size, SEEK_CUR ) != 0 ) {
            return( NULL );
        }
    }

    if( read_exec( exec_buffer, 0x0cU ) != 0x0cU ) {
        return( NULL );
    }
    compressed_size = read_u32_le( exec_buffer + 4 );
    if( compressed_size > 0x7fffffffUL
      || seek_exec( (long)compressed_size, SEEK_CUR ) != 0 ) {
        return( NULL );
    }

    memset( exec_buffer, 0, OEM_INFO_SIZE + 1U );
    count = read_exec( exec_buffer, OEM_INFO_SIZE );
    if( count == 0 ) {
        return( NULL );
    }
    exec_buffer[OEM_INFO_SIZE] = 0;
    return( (char *)exec_buffer );
}
