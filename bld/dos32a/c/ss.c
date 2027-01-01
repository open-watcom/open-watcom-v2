/****************************************************************************
*
*                            Open Watcom Project
*
* Copyright (c) 2026      The Open Watcom Contributors. All Rights Reserved.
*
*  ========================================================================
*
* Description:  Portable command-line DOS/32A configuration utility.
*
****************************************************************************/

/*
 * Copyright (C) 1996-2006 by Narech K. All rights reserved.
 *
 * Redistribution  and  use  in source and  binary  forms, with or without
 * modification,  are permitted provided that the following conditions are
 * met:
 *
 * 1.  Redistributions  of  source code  must  retain  the above copyright
 * notice, this list of conditions and the following disclaimer.
 *
 * 2.  Redistributions  in binary form  must reproduce the above copyright
 * notice,  this  list of conditions and  the  following disclaimer in the
 * documentation and/or other materials provided with the distribution.
 *
 * 3. The end-user documentation included with the redistribution, if any,
 * must include the following acknowledgment:
 *
 * "This product uses DOS/32 Advanced DOS Extender technology."
 *
 * Alternately,  this acknowledgment may appear in the software itself, if
 * and wherever such third-party acknowledgments normally appear.
 *
 * 4.  Products derived from this software  may not be called "DOS/32A" or
 * "DOS/32 Advanced".
 *
 * THIS  SOFTWARE AND DOCUMENTATION IS PROVIDED  "AS IS" AND ANY EXPRESSED
 * OR  IMPLIED  WARRANTIES,  INCLUDING, BUT  NOT  LIMITED  TO, THE IMPLIED
 * WARRANTIES  OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE
 * DISCLAIMED.  IN  NO  EVENT SHALL THE  AUTHORS  OR  COPYRIGHT HOLDERS BE
 * LIABLE  FOR  ANY DIRECT, INDIRECT,  INCIDENTAL,  SPECIAL, EXEMPLARY, OR
 * CONSEQUENTIAL  DAMAGES  (INCLUDING, BUT NOT  LIMITED TO, PROCUREMENT OF
 * SUBSTITUTE  GOODS  OR  SERVICES;  LOSS OF  USE,  DATA,  OR  PROFITS; OR
 * BUSINESS  INTERRUPTION) HOWEVER CAUSED AND  ON ANY THEORY OF LIABILITY,
 * WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR
 * OTHERWISE)  ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF
 * ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 *
 */

#include <stdio.h>
#include <stdlib.h>
#include <stdarg.h>
#include <string.h>
#include <errno.h>
#include <limits.h>
#include "ss.h"
#include "common.h"

#include "clibext.h"


#define VERSION                 "9.1.2"
#define DOS32A_STATUS_MASK      0xC0
#define DOS32A_LOCKED           0x40
#define DOS32A_BETA             0x80


typedef enum {
    SOURCE_EXECUTABLE,
    SOURCE_DEFAULTS,
    SOURCE_D32
} source_kind;


typedef struct {
    source_kind source;
    char        source_name[_MAX_PATH];
    char        export_name[_MAX_PATH];
    bool        source_seen;
    bool        export_seen;
    bool        print_config;
    bool        modified;
    bool        config_modified;
    bool        unlock_seen;
    bool        action_seen;
} cli_options;


static struct header    id32;
static bool             quiet;
static bool             silent;


static void print_fatal_prefix( const char *format, ... )
{
    va_list arglist;

    fprintf( stderr, "SS/32A fatal: " );
    va_start( arglist, format );
    vfprintf( stderr, format, arglist );
    va_end( arglist );
}


static void print_prefix( const char *format, ... )
{
    va_list arglist;

    if( silent ) {
        return;
    }
    printf( "SS/32A: " );
    va_start( arglist, format );
    vprintf( format, arglist );
    va_end( arglist );
}


static void print_usage( FILE *fp )
{
    fputs(
        "SS/32A -- Configuration Utility version " VERSION "\n"
        "\n"
        "Usage: ss <executable> [operation ...] [--item=value ...]\n"
        "\n"
#ifdef __UNIX__
        "Operations:\n"
#else
        "Operations (both '-' and '/' prefixes are accepted):\n"
#endif
        "  -i, -info                 print the complete resulting configuration\n"
        "  -d, -defaults             start with the built-in defaults\n"
        "  -c=<file>, -config=<file> start with a 24-byte .d32 configuration\n"
        "  -e=<file>, -export=<file> export the resulting 24-byte configuration\n"
        "  -l, -lock                 set the executable's configuration lock\n",
        fp );
    fputs(
        "  -u, -unlock               clear the executable's configuration lock\n"
        "  -q, -quiet                suppress the banner\n"
        "  -s, -silent               suppress the banner and status messages\n"
        "  -h, -help, -?             show this help\n"
        "\n"
        "For compatibility, one positional .d32 name may be used instead of\n"
        "-config=<file>. Defaults, .d32 import and every --item=value are\n"
        "changes and cause one automatic write after successful validation.\n"
        "\n"
        "Kernel items:\n"
        "  --vcpi-dpmi-order=vcpi|dpmi\n"
        "  --xms-vcpi-order=xms|vcpi\n"
        "  --smart-page=on|off\n"
        "  --vcpi-xms=on|off\n"
        "  --trap-emulated-irqs=on|off\n"
        "  --check-memory-blocks=on|off\n",
        fp );
    fputs(
        "  --ignore-dos4g-api=on|off\n"
        "  --kernel-page-tables=<0..255>\n"
        "  --kernel-phys-tables=<0..255>\n"
        "  --kernel-callbacks=<8..255>\n"
        "  --kernel-selectors=<1..8176>\n"
        "  --kernel-rm-stacks=<1..255>\n"
        "  --kernel-pm-stacks=<1..255>\n"
        "  --kernel-rm-stack-size=<1..65535>\n"
        "  --kernel-pm-stack-size=<1..65535>\n"
        "  --max-ext-memory=none|all|<0..0x7ffffffe>\n"
        "\n"
        "Extender items:\n"
        "  --warnings=on|off\n"
        "  --sound=on|off\n",
        fp );
    fputs(
        "  --restore-rm-ints=on|off\n"
        "  --report-modified-rm-ints=on|off\n"
        "  --object-loading=<1..4>\n"
        "  --object-alignment=para|page\n"
        "  --clear-screen=on|off\n"
        "  --full-screen=on|off\n"
        "  --null-pointer-protection=on|off\n"
        "  --copyright-banner=on|off\n"
        "  --use-environment=on|off\n"
        "  --verbose=on|off\n"
        "  --transfer-buffer=<1024..65520, multiple of 16>\n",
        fp );
}


static bool is_header_id( const struct header *header )
{
    return( memcmp( &header->id, "ID32", 4 ) == 0 );
}


static const char *control_argument( const char *arg )
{
    if( !is_switch_char( arg[0] ) ) {
        return( NULL );
    }
    if( arg[0] == '-'
      && arg[1] == '-' ) {
        return( NULL );
    }
    return( arg + 1 );
}


static bool option_value( const char *arg, const char *prefix,
                          const char **value )
{
    const char *p;

    if( strlen( arg ) < strlen( prefix ) ) {
        return( false );
    }
    p = arg;
    if( opt_equals_value( &p, prefix ) ) {
        *value = p;
        return( true );
    }
    return( false );
}


static bool is_help_request( int argc, char *argv[] )
{
    int         i;
    const char  *p;

    for( i = 1; i < argc; ++i ) {
        p = control_argument( argv[i] );
        if( p != NULL ) {
            if( opt_equals( p, "h" )
              || opt_equals( p, "help" )
              || opt_equals( p, "?" ) ) {
                return( true );
            }
        }
    }
    return( false );
}


static void scan_output_options( int argc, char *argv[] )
{
    int         i;
    const char  *p;

    for( i = 2; i < argc; ++i ) {
        p = control_argument( argv[i] );
        if( p != NULL ) {
            if( opt_equals( p, "s" )
              || opt_equals( p, "silent" ) ) {
                silent = true;
                quiet = true;
            } else if( opt_equals( p, "q" )
              || opt_equals( p, "quiet" ) ) {
                quiet = true;
            }
        }
    }
}


static bool set_source( cli_options *options, source_kind source,
                        const char *name )
{
    if( options->source_seen ) {
        print_fatal_prefix( "only one configuration source may be specified\n" );
        return( false );
    }
    options->source_seen = true;
    options->source = source;
    options->action_seen = true;
    if( name != NULL
      && !PathCopy( options->source_name, name ) ) {
        print_fatal_prefix( "configuration file name is too long\n" );
        return( false );
    }
    return( true );
}


static bool parse_controls( int argc, char *argv[], cli_options *options )
{
    int         i;
    const char  *arg;
    const char  *p;
    const char  *value;

    memset( options, 0, sizeof( *options ) );
    options->source = SOURCE_EXECUTABLE;

    for( i = 2; i < argc; ++i ) {
        arg = argv[i];
        if( arg[0] == '-'
          && arg[1] == '-' ) {
            options->action_seen = true;
            continue;
        }
        p = control_argument( arg );
        if( p != NULL ) {
            if( opt_equals( p, "i" )
              || opt_equals( p, "info" )
              || opt_equals( p, "print" ) ) {
                options->print_config = true;
                options->action_seen = true;
                continue;
            }
            if( opt_equals( p, "d" )
              || opt_equals( p, "defaults" ) ) {
                if( !set_source( options, SOURCE_DEFAULTS, NULL ) ) {
                    return( false );
                }
                continue;
            }
            if( option_value( p, "c=", &value )
              || option_value( p, "config=", &value ) ) {
                if( !set_source( options, SOURCE_D32, value ) ) {
                    return( false );
                }
                continue;
            }
            if( option_value( p, "e=", &value )
              || option_value( p, "export=", &value ) ) {
                if( options->export_seen ) {
                    print_fatal_prefix( "only one export file may be specified\n" );
                    return( false );
                }
                if( !PathCopy( options->export_name, value ) ) {
                    print_fatal_prefix( "export file name is too long\n" );
                    return( false );
                }
                options->export_seen = true;
                options->action_seen = true;
                continue;
            }
            if( opt_equals( p, "l" )
              || opt_equals( p, "lock" )
              || opt_equals( p, "u" )
              || opt_equals( p, "unlock" ) ) {
                options->action_seen = true;
                continue;
            }
            if( opt_equals( p, "q" )
              || opt_equals( p, "quiet" )
              || opt_equals( p, "s" )
              || opt_equals( p, "silent" ) ) {
                continue;
            }
            if( arg[0] == '-' ) {
                print_fatal_prefix( "unknown option \"%s\"\n", arg );
                return( false );
            }
            /* An unrecognized slash-prefixed argument can be a path. */
        }
        if( !set_source( options, SOURCE_D32, arg ) ) {
            return( false );
        }
    }
    if( !options->action_seen ) {
        print_fatal_prefix( "no operation or configuration item was specified\n" );
        return( false );
    }
    return( true );
}


static bool GetDOS32APathD32( char *buffer )
{
    const char  *envname;
    const char  *p;
    size_t      len;

#ifdef __UNIX__
    const char  *subdir = "/d32/";
    const char  *curdir = "./";
#else
    const char  *subdir = "\\D32\\";
    const char  *curdir = ".\\";
#endif

    envname = getenv( "DOS32A" );
    if( envname == NULL ) {
        return( PathCopy( buffer, curdir ) );
    }
    p = strchr( envname, ' ' );
    if( p == NULL ) {
        p = envname + strlen( envname );
    }
    len = (size_t)( p - envname );
    if( len >= _MAX_PATH ) {
        return( false );
    }
    memcpy( buffer, envname, len );
    buffer[len] = '\0';
    return( PathAppend( buffer, subdir ) );
}


static FILE *open_config_file( const char *name, char *resolved )
{
    FILE        *fp;
    char        with_ext[_MAX_PATH];
    char        envname[_MAX_PATH];

    if( !PathCopy( resolved, name ) ) {
        return( NULL );
    }
    fp = fopen( resolved, "rb" );
    if( fp != NULL ) {
        return( fp );
    }

    if( !PathCopy( with_ext, name )
      || !PathAppend( with_ext, ".d32" ) ) {
        return( NULL );
    }
    if( !PathCopy( resolved, with_ext ) ) {
        return( NULL );
    }
    fp = fopen( resolved, "rb" );
    if( fp != NULL ) {
        return( fp );
    }

    if( !GetDOS32APathD32( envname )
      || !PathAppend( envname, with_ext )
      || !PathCopy( resolved, envname ) ) {
        return( NULL );
    }
    return( fopen( resolved, "rb" ) );
}


static bool load_config_file( const char *name )
{
    FILE            *fp;
    long            size;
    unsigned char   data[SS_CONFIG_SIZE];
    unsigned char   status;
    char            resolved[_MAX_PATH];

    fp = open_config_file( name, resolved );
    if( fp == NULL ) {
        print_fatal_prefix( "cannot open configuration file \"%s\"\n", name );
        return( false );
    }
    size = GetFpSize( fp );
    if( size != SS_CONFIG_SIZE ) {
        fclose( fp );
        print_fatal_prefix( "configuration file \"%s\" has %ld bytes; expected %d\n",
            resolved, size, SS_CONFIG_SIZE );
        return( false );
    }
    if( fread( data, 1, sizeof( data ), fp ) != sizeof( data ) ) {
        fclose( fp );
        print_fatal_prefix( "cannot read configuration file \"%s\"\n", resolved );
        return( false );
    }
    if( fclose( fp ) != 0 ) {
        print_fatal_prefix( "cannot close configuration file \"%s\"\n", resolved );
        return( false );
    }
    if( memcmp( data, "ID32", 4 ) != 0 ) {
        print_fatal_prefix( "\"%s\" is not a DOS/32A configuration file\n",
            resolved );
        return( false );
    }

    status = id32.dos32a_misc2 & DOS32A_STATUS_MASK;
    memcpy( &id32, data, sizeof( data ) );
    id32.dos32a_misc2 = ( id32.dos32a_misc2 & ~DOS32A_STATUS_MASK ) | status;
    return( true );
}


static void restore_defaults( void )
{
    id32.kernel_misc = 0x3F;
    id32.kernel_pagetables = 64;
    id32.kernel_phystables = 2;
    id32.kernel_callbacks = 16;
    id32.kernel_selectors = 256;
    id32.kernel_rmstacks = 8;
    id32.kernel_pmstacks = 8;
    id32.kernel_rmstacklen = 0x20;
    id32.kernel_pmstacklen = 0x20;
    id32.kernel_maxextmem = UINT32_C( 0xFFFFFFFF );
    id32.dos32a_misc = 0x3F;
    id32.dos32a_misc2 = ( id32.dos32a_misc2 & DOS32A_STATUS_MASK ) | 0x09;
    id32.dos32a_lowbufsize = 0x0200;
}


static bool parse_number( const char *text, unsigned long maximum,
                          unsigned long *number )
{
    char            *end;
    unsigned long   value;

    if( text[0] == '\0'
      || text[0] == '-' ) {
        return( false );
    }
    errno = 0;
    value = strtoul( text, &end, 0 );
    if( errno == ERANGE
      || *end != '\0'
      || value > maximum ) {
        return( false );
    }
    *number = value;
    return( true );
}


static bool parse_boolean( const char *text, bool *state )
{
    if( opt_equals( text, "on" )
      || opt_equals( text, "yes" )
      || opt_equals( text, "true" )
      || opt_equals( text, "1" ) ) {
        *state = true;
        return( true );
    }
    if( opt_equals( text, "off" )
      || opt_equals( text, "no" )
      || opt_equals( text, "false" )
      || opt_equals( text, "0" ) ) {
        *state = false;
        return( true );
    }
    return( false );
}


static bool set_boolean_item( const char *name, const char *value,
                              uint8_t *field, uint8_t mask )
{
    bool state;

    if( !parse_boolean( value, &state ) ) {
        print_fatal_prefix( "invalid value \"%s\" for --%s; expected on or off\n",
            value, name );
        return( false );
    }
    if( state ) {
        *field |= mask;
    } else {
        *field &= (uint8_t)~mask;
    }
    return( true );
}


static bool apply_item( const char *argument )
{
    const char      *arg;
    const char      *value;
    unsigned long   number;
    unsigned long   paragraphs;

    arg = argument + 2;

    if( option_value( arg, "vcpi-dpmi-order=", &value ) ) {
        if( opt_equals( value, "vcpi" ) ) {
            id32.kernel_misc |= 0x01;
        } else if( opt_equals( value, "dpmi" ) ) {
            id32.kernel_misc &= (uint8_t)~0x01;
        } else {
            print_fatal_prefix( "invalid --vcpi-dpmi-order value; expected vcpi or dpmi\n" );
            return( false );
        }
    } else if( option_value( arg, "xms-vcpi-order=", &value ) ) {
        if( opt_equals( value, "xms" ) ) {
            id32.kernel_misc |= 0x02;
        } else if( opt_equals( value, "vcpi" ) ) {
            id32.kernel_misc &= (uint8_t)~0x02;
        } else {
            print_fatal_prefix( "invalid --xms-vcpi-order value; expected xms or vcpi\n" );
            return( false );
        }
    } else if( option_value( arg, "smart-page=", &value ) ) {
        return( set_boolean_item( "smart-page", value, &id32.kernel_misc, 0x04 ) );
    } else if( option_value( arg, "vcpi-xms=", &value ) ) {
        return( set_boolean_item( "vcpi-xms", value, &id32.kernel_misc, 0x08 ) );
    } else if( option_value( arg, "trap-emulated-irqs=", &value ) ) {
        return( set_boolean_item( "trap-emulated-irqs", value, &id32.kernel_misc, 0x10 ) );
    } else if( option_value( arg, "check-memory-blocks=", &value ) ) {
        return( set_boolean_item( "check-memory-blocks", value, &id32.kernel_misc, 0x20 ) );
    } else if( option_value( arg, "ignore-dos4g-api=", &value ) ) {
        return( set_boolean_item( "ignore-dos4g-api", value, &id32.kernel_misc, 0x80 ) );
    } else if( option_value( arg, "kernel-page-tables=", &value ) ) {
        if( !parse_number( value, 255, &number ) ) {
            print_fatal_prefix( "invalid --kernel-page-tables value; expected 0..255\n" );
            return( false );
        }
        id32.kernel_pagetables = (uint8_t)number;
    } else if( option_value( arg, "kernel-phys-tables=", &value ) ) {
        if( !parse_number( value, 255, &number ) ) {
            print_fatal_prefix( "invalid --kernel-phys-tables value; expected 0..255\n" );
            return( false );
        }
        id32.kernel_phystables = (uint8_t)number;
    } else if( option_value( arg, "kernel-callbacks=", &value ) ) {
        if( !parse_number( value, 255, &number )
          || number < 8 ) {
            print_fatal_prefix( "invalid --kernel-callbacks value; expected 8..255\n" );
            return( false );
        }
        id32.kernel_callbacks = (uint8_t)number;
    } else if( option_value( arg, "kernel-selectors=", &value ) ) {
        if( !parse_number( value, 8176, &number )
          || number == 0 ) {
            print_fatal_prefix( "invalid --kernel-selectors value; expected 1..8176\n" );
            return( false );
        }
        id32.kernel_selectors = (uint16_t)number;
    } else if( option_value( arg, "kernel-rm-stacks=", &value ) ) {
        if( !parse_number( value, 255, &number )
          || number == 0 ) {
            print_fatal_prefix( "invalid --kernel-rm-stacks value; expected 1..255\n" );
            return( false );
        }
        id32.kernel_rmstacks = (uint8_t)number;
    } else if( option_value( arg, "kernel-pm-stacks=", &value ) ) {
        if( !parse_number( value, 255, &number )
          || number == 0 ) {
            print_fatal_prefix( "invalid --kernel-pm-stacks value; expected 1..255\n" );
            return( false );
        }
        id32.kernel_pmstacks = (uint8_t)number;
    } else if( option_value( arg, "kernel-rm-stack-size=", &value ) ) {
        if( !parse_number( value, 65535, &number )
          || number == 0 ) {
            print_fatal_prefix( "invalid --kernel-rm-stack-size value; expected 1..65535\n" );
            return( false );
        }
        id32.kernel_rmstacklen = (uint16_t)number;
    } else if( option_value( arg, "kernel-pm-stack-size=", &value ) ) {
        if( !parse_number( value, 65535, &number )
          || number == 0 ) {
            print_fatal_prefix( "invalid --kernel-pm-stack-size value; expected 1..65535\n" );
            return( false );
        }
        id32.kernel_pmstacklen = (uint16_t)number;
    } else if( option_value( arg, "max-ext-memory=", &value ) ) {
        if( opt_equals( value, "all" ) ) {
            id32.kernel_maxextmem = UINT32_C( 0xFFFFFFFF );
        } else if( opt_equals( value, "none" ) ) {
            id32.kernel_maxextmem = 0;
        } else {
            if( !parse_number( value, ULONG_MAX, &number )
              || ( number >= 0x7FFFFFFFUL
              && number != 0xFFFFFFFFUL ) ) {
                print_fatal_prefix( "invalid --max-ext-memory value; use none, all, or 0..0x7ffffffe\n" );
                return( false );
            }
            id32.kernel_maxextmem = (uint32_t)number;
        }
    } else if( option_value( arg, "warnings=", &value ) ) {
        return( set_boolean_item( "warnings", value, &id32.dos32a_misc, 0x01 ) );
    } else if( option_value( arg, "sound=", &value ) ) {
        return( set_boolean_item( "sound", value, &id32.dos32a_misc, 0x02 ) );
    } else if( option_value( arg, "restore-rm-ints=", &value ) ) {
        return( set_boolean_item( "restore-rm-ints", value, &id32.dos32a_misc, 0x04 ) );
    } else if( option_value( arg, "report-modified-rm-ints=", &value ) ) {
        return( set_boolean_item( "report-modified-rm-ints", value, &id32.dos32a_misc, 0x08 ) );
    } else if( option_value( arg, "object-loading=", &value ) ) {
        if( !parse_number( value, 4, &number )
          || number == 0 ) {
            print_fatal_prefix( "invalid --object-loading value; expected 1..4\n" );
            return( false );
        }
        id32.dos32a_misc = ( id32.dos32a_misc & 0xCF ) | (uint8_t)( ( number - 1 ) << 4 );
    } else if( option_value( arg, "object-alignment=", &value ) ) {
        if( opt_equals( value, "page" ) ) {
            id32.dos32a_misc2 |= 0x04;
        } else if( opt_equals( value, "para" ) ) {
            id32.dos32a_misc2 &= (uint8_t)~0x04;
        } else {
            print_fatal_prefix( "invalid --object-alignment value; expected para or page\n" );
            return( false );
        }
    } else if( option_value( arg, "clear-screen=", &value ) ) {
        return( set_boolean_item( "clear-screen", value, &id32.dos32a_misc, 0x40 ) );
    } else if( option_value( arg, "full-screen=", &value ) ) {
        return( set_boolean_item( "full-screen", value, &id32.dos32a_misc2, 0x02 ) );
    } else if( option_value( arg, "null-pointer-protection=", &value ) ) {
        return( set_boolean_item( "null-pointer-protection", value, &id32.dos32a_misc, 0x80 ) );
    } else if( option_value( arg, "copyright-banner=", &value ) ) {
        if( id32.dos32a_misc2 & DOS32A_BETA ) {
            print_fatal_prefix( "--copyright-banner is not editable in a beta extender\n" );
            return( false );
        }
        return( set_boolean_item( "copyright-banner", value, &id32.dos32a_misc2, 0x08 ) );
    } else if( option_value( arg, "use-environment=", &value ) ) {
        return( set_boolean_item( "use-environment", value, &id32.dos32a_misc2, 0x01 ) );
    } else if( option_value( arg, "verbose=", &value ) ) {
        return( set_boolean_item( "verbose", value, &id32.dos32a_misc2, 0x10 ) );
    } else if( option_value( arg, "transfer-buffer=", &value ) ) {
        if( !parse_number( value, 65520, &number )
          || number < 1024
          || ( number & 0x0F ) != 0 ) {
            print_fatal_prefix( "invalid --transfer-buffer value; expected 1024..65520 and a multiple of 16\n" );
            return( false );
        }
        paragraphs = number >> 4;
        id32.dos32a_lowbufsize = (uint16_t)paragraphs;
    } else {
        print_fatal_prefix( "unknown configuration item \"%s\"\n", argument );
        return( false );
    }
    return( true );
}


static bool apply_changes( int argc, char *argv[], cli_options *options )
{
    int         i;
    const char  *p;

    for( i = 2; i < argc; ++i ) {
        if( argv[i][0] == '-'
          && argv[i][1] == '-' ) {
            if( !apply_item( argv[i] ) ) {
                return( false );
            }
            options->modified = true;
            options->config_modified = true;
            continue;
        }
        p = control_argument( argv[i] );
        if( p != NULL ) {
            if( opt_equals( p, "l" )
              || opt_equals( p, "lock" ) ) {
                id32.dos32a_misc2 |= DOS32A_LOCKED;
                options->modified = true;
            } else if( opt_equals( p, "u" )
              || opt_equals( p, "unlock" ) ) {
                id32.dos32a_misc2 &= (uint8_t)~DOS32A_LOCKED;
                options->modified = true;
                options->unlock_seen = true;
            }
        }
    }
    return( true );
}


static bool validate_config( void )
{
    if( !is_header_id( &id32 ) ) {
        print_fatal_prefix( "invalid DOS/32A header signature\n" );
        return( false );
    }
    if( id32.kernel_misc & 0x40 ) {
        print_fatal_prefix( "kernel miscellaneous byte contains reserved bit 0x40\n" );
        return( false );
    }
    if( id32.kernel_selectors == 0
      || id32.kernel_selectors > 8176 ) {
        print_fatal_prefix( "kernel selector count must be in range 1..8176\n" );
        return( false );
    }
    if( id32.kernel_callbacks < 8 ) {
        print_fatal_prefix( "kernel callback count must be in range 8..255\n" );
        return( false );
    }
    if( id32.kernel_rmstacks == 0 ) {
        print_fatal_prefix( "real-mode stack count must not be zero\n" );
        return( false );
    }
    if( id32.kernel_pmstacks == 0 ) {
        print_fatal_prefix( "protected-mode stack count must not be zero\n" );
        return( false );
    }
    if( id32.kernel_rmstacklen == 0 ) {
        print_fatal_prefix( "real-mode stack size must not be zero\n" );
        return( false );
    }
    if( id32.kernel_pmstacklen == 0 ) {
        print_fatal_prefix( "protected-mode stack size must not be zero\n" );
        return( false );
    }
    if( id32.kernel_pagetables == 0
      && ( id32.kernel_misc & 0x04 ) == 0 ) {
        print_fatal_prefix( "zero VCPI page tables require smart-page mode\n" );
        return( false );
    }
    if( id32.kernel_maxextmem >= UINT32_C( 0x7FFFFFFF )
      && id32.kernel_maxextmem != UINT32_C( 0xFFFFFFFF ) ) {
        print_fatal_prefix( "maximum extended memory is non-canonical; use 'all' instead\n" );
        return( false );
    }
    if( id32.dos32a_misc2 & 0x20 ) {
        print_fatal_prefix( "DOS/32A second miscellaneous byte contains reserved bit 0x20\n" );
        return( false );
    }
    if( id32.dos32a_lowbufsize < 0x40
      || id32.dos32a_lowbufsize > 0x0FFF ) {
        print_fatal_prefix( "DOS transfer buffer must be 1024..65520 bytes\n" );
        return( false );
    }
    return( true );
}


static const char *on_off( bool state )
{
    return( state ? "on" : "off" );
}


static void show_config( void )
{
    unsigned long maxext;

    printf( "DOS/32A configuration\n" );
    printf( "---------------------\n" );
    printf( "signature                    %.4s\n", (const char *)&id32.id );
    printf( "version                      %u.%02u (0x%04X)\n",
        (unsigned)( id32.dos32a_version >> 8 ),
        (unsigned)( id32.dos32a_version & 0xFF ),
        (unsigned)id32.dos32a_version );
    printf( "locked                       %s\n", on_off( ( id32.dos32a_misc2 & DOS32A_LOCKED ) != 0 ) );
    printf( "beta                         %s\n", on_off( ( id32.dos32a_misc2 & DOS32A_BETA ) != 0 ) );
    printf( "kernel-misc                  0x%02X\n", (unsigned)id32.kernel_misc );
    printf( "vcpi-dpmi-order              %s\n", ( id32.kernel_misc & 0x01 ) ? "vcpi" : "dpmi" );
    printf( "xms-vcpi-order               %s\n", ( id32.kernel_misc & 0x02 ) ? "xms" : "vcpi" );
    printf( "smart-page                   %s\n", on_off( ( id32.kernel_misc & 0x04 ) != 0 ) );
    printf( "vcpi-xms                     %s\n", on_off( ( id32.kernel_misc & 0x08 ) != 0 ) );
    printf( "trap-emulated-irqs           %s\n", on_off( ( id32.kernel_misc & 0x10 ) != 0 ) );
    printf( "check-memory-blocks          %s\n", on_off( ( id32.kernel_misc & 0x20 ) != 0 ) );
    printf( "ignore-dos4g-api             %s\n", on_off( ( id32.kernel_misc & 0x80 ) != 0 ) );
    printf( "kernel-page-tables           %u\n", (unsigned)id32.kernel_pagetables );
    printf( "kernel-phys-tables           %u\n", (unsigned)id32.kernel_phystables );
    printf( "kernel-callbacks              %u\n", (unsigned)id32.kernel_callbacks );
    printf( "kernel-selectors              %u\n", (unsigned)id32.kernel_selectors );
    printf( "kernel-rm-stacks              %u\n", (unsigned)id32.kernel_rmstacks );
    printf( "kernel-pm-stacks              %u\n", (unsigned)id32.kernel_pmstacks );
    printf( "kernel-rm-stack-size          %u paragraphs\n", (unsigned)id32.kernel_rmstacklen );
    printf( "kernel-pm-stack-size          %u paragraphs\n", (unsigned)id32.kernel_pmstacklen );
    maxext = (unsigned long)id32.kernel_maxextmem;
    if( id32.kernel_maxextmem == UINT32_C( 0xFFFFFFFF ) ) {
        printf( "max-ext-memory               all\n" );
    } else if( id32.kernel_maxextmem == 0 ) {
        printf( "max-ext-memory               none\n" );
    } else {
        printf( "max-ext-memory               %lu bytes\n", maxext );
    }
    printf( "dos32a-misc                  0x%02X\n", (unsigned)id32.dos32a_misc );
    printf( "dos32a-misc2                 0x%02X\n", (unsigned)id32.dos32a_misc2 );
    printf( "warnings                     %s\n", on_off( ( id32.dos32a_misc & 0x01 ) != 0 ) );
    printf( "sound                        %s\n", on_off( ( id32.dos32a_misc & 0x02 ) != 0 ) );
    printf( "restore-rm-ints              %s\n", on_off( ( id32.dos32a_misc & 0x04 ) != 0 ) );
    printf( "report-modified-rm-ints      %s\n", on_off( ( id32.dos32a_misc & 0x08 ) != 0 ) );
    printf( "object-loading               %u\n", (unsigned)( ( ( id32.dos32a_misc & 0x30 ) >> 4 ) + 1 ) );
    printf( "object-alignment             %s\n", ( id32.dos32a_misc2 & 0x04 ) ? "page" : "para" );
    printf( "clear-screen                 %s\n", on_off( ( id32.dos32a_misc & 0x40 ) != 0 ) );
    printf( "full-screen                  %s\n", on_off( ( id32.dos32a_misc2 & 0x02 ) != 0 ) );
    printf( "null-pointer-protection      %s\n", on_off( ( id32.dos32a_misc & 0x80 ) != 0 ) );
    printf( "copyright-banner             %s%s\n",
        on_off( ( id32.dos32a_misc2 & 0x08 ) != 0 ),
        ( id32.dos32a_misc2 & DOS32A_BETA ) ? " (not editable for beta)" : "" );
    printf( "use-environment              %s\n", on_off( ( id32.dos32a_misc2 & 0x01 ) != 0 ) );
    printf( "verbose                      %s\n", on_off( ( id32.dos32a_misc2 & 0x10 ) != 0 ) );
    printf( "transfer-buffer              %lu bytes\n", (unsigned long)id32.dos32a_lowbufsize << 4 );
}


static bool export_config( const char *name, const char *target_name )
{
    FILE    *fp;
    char    path[_MAX_PATH];
    bool    failed;

    if( !PathSetExtension( path, name, ".d32" ) ) {
        print_fatal_prefix( "export file name is too long\n" );
        return( false );
    }
    if( strcmp( path, target_name ) == 0 ) {
        print_fatal_prefix( "export file must not be the target executable\n" );
        return( false );
    }
    fp = fopen( path, "wb" );
    if( fp == NULL ) {
        print_fatal_prefix( "cannot create configuration file \"%s\"\n", path );
        return( false );
    }
    failed = fwrite( &id32, 1, SS_CONFIG_SIZE, fp ) != SS_CONFIG_SIZE;
    if( fclose( fp ) != 0 ) {
        failed = true;
    }
    if( failed ) {
        print_fatal_prefix( "cannot write configuration file \"%s\"\n", path );
        return( false );
    }
    print_prefix( "Configuration file \"%s\" has been created\n", path );
    return( true );
}


static bool read_executable( const char *argument, char *resolved )
{
    int n;

    if( !PathCopy( resolved, argument ) ) {
        print_fatal_prefix( "executable file name is too long\n" );
        return( false );
    }
    n = ReadHeader( resolved, &id32 );
    if( n == 1 ) {
        if( !PathCopy( resolved, argument )
          || !PathAppend( resolved, ".exe" ) ) {
            print_fatal_prefix( "executable file name is too long\n" );
            return( false );
        }
        n = ReadHeader( resolved, &id32 );
    }
    if( n == 1 ) {
        print_fatal_prefix( "cannot open file \"%s\"\n", argument );
        return( false );
    }
    if( n == 2 ) {
        print_fatal_prefix( "cannot read 128-byte DOS/32A header from \"%s\"\n",
            resolved );
        return( false );
    }
    if( n == 3 ) {
        print_fatal_prefix( "unsupported executable format in file \"%s\"\n",
            resolved );
        return( false );
    }
    if( !is_header_id( &id32 ) ) {
        print_fatal_prefix( "\"%s\" is not a DOS/32A executable\n", resolved );
        CloseFile();
        return( false );
    }
    return( true );
}


int main( int argc, char *argv[] )
{
    cli_options options;
    char        executable[_MAX_PATH];
    bool        was_locked;
    int         result;

    if( is_help_request( argc, argv ) ) {
        print_usage( stdout );
        return( 0 );
    }
    if( argc < 2 ) {
        print_usage( stderr );
        return( 1 );
    }

    scan_output_options( argc, argv );
    if( !parse_controls( argc, argv, &options ) ) {
        return( 1 );
    }
    if( !quiet ) {
        printf( "SS/32A -- Configuration Utility version " VERSION "\n" );
        printf( "Copyright (C) 1996-2006 by Narech K.\n" );
    }

    if( !read_executable( argv[1], executable ) ) {
        return( 1 );
    }
    was_locked = ( id32.dos32a_misc2 & DOS32A_LOCKED ) != 0;

    result = 1;
    if( options.source == SOURCE_DEFAULTS ) {
        restore_defaults();
        options.modified = true;
        options.config_modified = true;
    } else if( options.source == SOURCE_D32 ) {
        if( !load_config_file( options.source_name ) ) {
            goto done;
        }
        options.modified = true;
        options.config_modified = true;
    }

    if( !apply_changes( argc, argv, &options ) ) {
        goto done;
    }
    if( was_locked
      && options.config_modified
      && !options.unlock_seen ) {
        print_fatal_prefix( "configuration in file \"%s\" is locked; use -unlock in the same operation\n",
            executable );
        goto done;
    }
    if( !validate_config() ) {
        goto done;
    }

    if( options.export_seen
      && !export_config( options.export_name, executable ) ) {
        goto done;
    }
    if( options.print_config ) {
        show_config();
    }
    if( options.modified ) {
        if( WriteHeader( &id32 ) != 0 ) {
            print_fatal_prefix( "could not write 128-byte DOS/32A header to \"%s\"\n",
                executable );
            goto done;
        }
        print_prefix( "File \"%s\" has been successfully configured\n",
            executable );
    }
    result = 0;

done:
    CloseFile();
    return( result );
}
