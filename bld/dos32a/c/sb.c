/****************************************************************************
*
*                            Open Watcom Project
*
* Copyright (c) 2026      The Open Watcom Contributors. All Rights Reserved.
*
*  ========================================================================
*
* Description:  DOS/32A executable bind utility front end.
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

#include <errno.h>
#include <stdint.h>
#include "watcom.h"
#include "common.h"
#include "sb.h"
#include "extender.h"
#include "sfileout.h"
#include "owbanner.h"

#include "clibext.h"


#define INFO_BUFFER_SIZE    0x400U
#define OEM_INFO_SIZE       512U

static long             filesize = 0;
static file_format      Main_Type = FORMAT_NONE;
static file_format      Exec_Type = FORMAT_NONE;
static long             exec_start = 0;
static long             app_off_datapages = 0;
static char             info_buffer[INFO_BUFFER_SIZE + 1U];

static const char   *filename = "";

static char    oldname[_MAX_PATH];
static char    newname[_MAX_PATH];
static char    newname2[_MAX_PATH];
static char    name_bn[_MAX_PATH];
static char    name_un[_MAX_PATH];

static char   *stubname;

static int     execargn = 1;
static long    oldfilesize = 0;
static long    newfilesize = 0;

static extender_type   Extender_Type = EXTENDER_NONE;

static bool    bind = false;
static bool    unbind = false;
static bool    overwrite = false;
static bool    quiet = false;
static bool    silent = true;
static bool    bind_name = false;
static bool    unbind_name = false;


/****************************************************************************/
static void print_with_prefix( const char *prefix, const char *format, va_list arglist )
{
    printf( "%s", prefix );
    vprintf( format, arglist );
}
static void print_prefix( const char *format, ... )
{
    va_list arglist;

    va_start( arglist, format );
    print_with_prefix( "SB/32A: ", format, arglist );
    va_end( arglist );
}
static void print_fatal_prefix( const char *format, ... )
{
    va_list arglist;

    va_start( arglist, format );
    print_with_prefix( "SB/32A fatal: ", format, arglist );
    va_end( arglist );
}
static void err_open( const char *str )
{
    print_fatal_prefix( "cannot open file \"%s\"\n", str );
    exit( 1 );
}
#if 0
static void err_rdonly( const char *str )
{
    print_fatal_prefix( "cannot open Read-Only file \"%s\"\n", str );
    exit( 1 );
}
#endif
static void err_seek( const char *str )
{
    print_fatal_prefix( "error seeking in file \"%s\"\n", str );
    exit( 1 );
}
static void err_read( const char *str )
{
    print_fatal_prefix( "error reading from file \"%s\"\n", str );
    exit( 1 );
}
static void err_support( const char *str )
{
    print_fatal_prefix( "unsupported exec format in file \"%s\"\n", str );
    exit( 1 );
}
static void err_dest( const char *str )
{
    print_fatal_prefix( "destination file \"%s\" already exists\n", str );
    exit( 1 );
}
static void err_mem( const char *str )
{
    print_fatal_prefix( "not enough memory to load file \"%s\"\n", str );
    exit( 1 );
}
static void err_crtmp( void )
{
    print_fatal_prefix( "error creating temp file\n" );
    exit( 1 );
}
static void err_wrtmp( void )
{
    print_fatal_prefix( "error writing to temp file\n" );
    exit( 1 );
}
static void err_rdstub( void )
{
    print_fatal_prefix( "error reading from stub file\n" );
    exit( 1 );
}
static void err_invstub( void )
{
    print_fatal_prefix( "invalid stub file format\n" );
    exit( 1 );
}
#if 0
static void err_nod32a( void )
{
    print_fatal_prefix( "cannot find file \"DOS32A.EXE\"\n" );
    exit( 1 );
}
#endif
static void err_nostub( const char *str )
{
    print_fatal_prefix( "cannot find file \"%s\"\n", str );
    exit( 1 );
}
static void err_arg( const char *str )
{
    print_fatal_prefix( "invalid or misplaced command or option \"%s\"\n", str );
    exit( 1 );
}
static void err_sameact( void )
{
    print_fatal_prefix( "cannot Bind and Unbind at the same time\n" );
    exit( 1 );
}
static void err_nametoolong( const char *name )
{
    print_fatal_prefix( "filename or path too long \"%s\"\n", name );
    exit( 1 );
}
#if 0
static void err_nullname( void )
{
    print_fatal_prefix( "you must specify a file name with /BN or /UN options\n" );
    exit( 1 );
}
static void err_environment( void )
{
    print_fatal_prefix( "DOS/32A environment variable is not set up properly\n" );
    printf( "You need to reinstall DOS/32 Advanced DOS Extender on this computer\n" );
    exit( 1 );
}

static void CheckEnvironment()
{
    if( getenv( "DOS32A" ) == NULL ) {
        err_environment();
    }
}
#endif

/****************************************************************************/
static void Print( const char *format, ... )
{
    va_list arglist;

    if( !quiet ) {
        va_start( arglist, format );
        vprintf( format, arglist );
        va_end( arglist );
    }
}

static void print_banner( void )
{
    Print(
        "SB/32A -- Bind Utility version " VERSION "\n"
        OWBANNER "\n"
        "Copyright (C) 1996-2006 by Narech K.\n"
    );
}

static void print_usage( void )
{
    if( !quiet ) {
        print_fatal_prefix( "%s",
            "syntax is SB [commands] [options] <execname.xxx>\n"
            "\n"
            "Commands:\n"
            "---------\n"
            "/B                 Bind DOS/32A to Linear Executable\n"
            "/BS                Bind STUB/32A to Linear Executable\n"
            "/BC                Bind STUB/32C to Linear Executable\n"
            "/R                 Replace existing Stub/Extender with DOS/32A\n"
            "/RS                Replace existing Stub/Extender with STUB/32A\n"
            "/RC                Replace existing Stub/Extender with STUB/32C\n"
            "/U                 Unbind Linear Executable from the existing Stub\n"
            "\n"
            "Options:\n"
            "--------\n"
            "/BNfilename.xxx    Specify destination file name when Binding\n"
            "/UNfilename.xxx    Specify destination file name when Unbinding\n"
            "/O                 Unconditionally Overwrite existing files\n"
            "/Q                 Quiet mode (partially disables console output)\n"
            "/S                 Silent mode (totally disables console output)\n"
            "/H or /?           This help\n"
        );
    }
}

static void ArgInit( int argc, char *argv[] )
{
    int n;
    const char *p;

    execargn = 1;

    if( argc >= 2 ) {
        for( n = 1; n < argc; n++ ) {
            p = argv[n];
            if( *p == '-' || *p == '/' ) {
                p++;
                if( opt_equals( p, "bs" ) ) {
                    bind = true;
                    stubname = "STUB32A.EXE";
                } else if( opt_equals( p, "bc" ) ) {
                    bind = true;
                    stubname = "STUB32C.EXE";
                } else if( opt_equals_value( &p, "bn" ) ) {
                    bind_name = true;
                    if( !PathCopy( name_bn, p ) ) {
                        err_nametoolong( p );
                    }
                } else if( opt_equals( p, "rs" ) ) {
                    bind = true;
                    stubname = "STUB32A.EXE";
                    overwrite = true;
                } else if( opt_equals( p, "rc" ) ) {
                    bind = true;
                    stubname = "STUB32C.EXE";
                    overwrite = true;
                } else if( opt_equals_value( &p, "un" ) ) {
                    unbind_name = true;
                    if( !PathCopy( name_un, p ) ) {
                        err_nametoolong( p );
                    }
                } else if( opt_equals( p, "b" ) ) {
                    bind = true;
                    stubname = "DOS32A.EXE";
                } else if( opt_equals( p, "r" ) ) {
                    bind = true;
                    stubname = "DOS32A.EXE";
                    overwrite = true;
                } else if( opt_equals( p, "u" ) ) {
                    unbind = true;
                } else if( opt_equals( p, "o" ) ) {
                    overwrite = true;
                } else if( opt_equals( p, "q" ) ) {
                    quiet = true;
                    silent = false;
                } else if( opt_equals( p, "s" ) ) {
                    quiet = true;
                    silent = true;
                } else if( opt_equals( p, "h" )
                  || opt_equals( p, "?" ) ) {
                    print_banner();
                    print_usage();
                    exit( 1 );
                } else {
                    print_banner();
                    err_arg( argv[n] );
                }
                execargn++;
            }
        }
    }
    print_banner();

    if( argc < 2 || execargn >= argc ) {
        print_usage();
        exit( 1 );
    }
    filename = argv[execargn];
}

static void MakeBackupName( const char *destination, char *backup )
{
    const char          *p;
    const char          *name;
    size_t              length;

    name = destination;

    for( p = destination; *p != '\0'; ++p ) {
        if( *p == '/' || *p == '\\' ) {
            name = p + 1;
        }
    }

    length = (size_t)( name - destination );

    if( length + sizeof( BACKUPNAME ) > _MAX_PATH ) {
        print_fatal_prefix( "backup filename too long\n" );
        exit( 1 );
    }

    memcpy( backup, destination, length );
    strcpy( backup + length, BACKUPNAME );
}

static void RemoveTemporary( const char *name )
{
    if( remove( name ) != 0 && errno != ENOENT ) {
        print_fatal_prefix( "cannot remove temporary file \"%s\"\n", name );
        exit( 1 );
    }
}
static void CleanupTemporary( const char *name )
{
    if( remove( name ) != 0 && errno != ENOENT ) {
        print_prefix( "warning: cannot remove temporary file \"%s\"\n", name );
    }
}

static void CommitOutput( const char *source, const char *destination )
{
    char                backup[_MAX_PATH];
    int                 rc;

    MakeBackupName( destination, backup );

    rc = CommitFile( source, destination, backup );

    switch( rc ) {
    case COMMIT_OK:
        break;
    case COMMIT_ERR_BACKUP:
        print_fatal_prefix( "backup file \"%s\" already exists or cannot be checked\n", backup );
        exit( 1 );
    case COMMIT_ERR_RENAME:
        print_fatal_prefix( "cannot backup destination file \"%s\"\n", destination );
        exit( 1 );
    case COMMIT_ERR_COPY:
        print_fatal_prefix( "cannot create destination file \"%s\"; check backup \"%s\"\n",
                            destination, backup );
        exit( 1 );
    case COMMIT_ERR_REMOVE:
        print_fatal_prefix( "cannot remove backup file \"%s\"\n", backup );
        exit( 1 );
    }

    CleanupTemporary( source );
}

static void OpenExec( void )
{
    int rc;

    if( !PathCopy( oldname, filename ) )
        err_nametoolong( filename );
    rc = open_exec( oldname );
    if( rc != 0 ) {
        if( FindExtension( oldname ) == NULL ) {
            if( !PathSetExtension( oldname, filename, ".exe" ) )
                err_nametoolong( filename );
            rc = open_exec( oldname );
            if( rc != 0 ) {
                if( !PathSetExtension( oldname, filename, ".le" ) )
                    err_nametoolong( filename );
                rc = open_exec( oldname );
                if( rc != 0 ) {
                    if( !PathSetExtension( oldname, filename, ".lx" ) )
                        err_nametoolong( filename );
                    rc = open_exec( oldname );
                    if( rc != 0 ) {
                        if( !PathSetExtension( oldname, filename, ".lc" ) )
                            err_nametoolong( filename );
                        rc = open_exec( oldname );
                    }
                }
            }
        }
    }
    if( rc == 0 ) {
        filesize = GetFileSize( oldname );
    } else {
        err_open( filename );
    }
}

static void CloseExec( void )
{
    close_exec();
}

static extender_type get_extender_type( void )
{
    size_t count;
    size_t header_size;
    const char *version;
    extender_type extender;

    if( seek_exec( 0L ) ) {
        return( -1 );
    }
    count = read_exec( info_buffer, INFO_BUFFER_SIZE );
    if( count < 0x0aU ) {
        return( -1 );
    }

    header_size = (size_t)MGET_LE_U16( info_buffer + 0x08 ) << 4;
    extender = check_extender_type( info_buffer, count, header_size, &version );
    return( extender );
}

static char *find_oem_info( void )
{
    size_t count;
    unsigned int object_count;
    unsigned int object;
    uint32_t compressed_size;
    long pos;

    if( seek_exec( exec_start ) ) {
        return( NULL );
    }
    if( read_exec( info_buffer, 0x10U ) != 0x10U ) {
        return( NULL );
    }
    if( ( info_buffer[5] & 0x80U ) == 0 ) {
        return( NULL );
    }
    pos = exec_start + 0x10U;
    object_count = info_buffer[4];
    for( object = 0; object < object_count; ++object ) {
        if( read_exec( info_buffer, 0x10U ) != 0x10U ) {
            return( NULL );
        }
        compressed_size = MGET_LE_U32( info_buffer + 4 );
        pos += 0x10U + compressed_size;
        if( compressed_size > 0x7fffffffUL
          || seek_exec( pos ) ) {
            return( NULL );
        }
    }

    if( read_exec( info_buffer, 0x0cU ) != 0x0cU ) {
        return( NULL );
    }
    compressed_size = MGET_LE_U32( info_buffer + 4 );
    pos += 0x0cU + compressed_size;
    if( compressed_size > 0x7fffffffUL
      || seek_exec( pos ) ) {
        return( NULL );
    }

    memset( info_buffer, 0, OEM_INFO_SIZE + 1U );
    count = read_exec( info_buffer, OEM_INFO_SIZE );
    if( count == 0 ) {
        return( NULL );
    }
    info_buffer[OEM_INFO_SIZE] = 0;
    return( info_buffer );
}

/****************************************************************************/
static file_format GetExecType( void )
{
    file_format filefmt;

    filefmt = get_exec_type();
    if( filefmt == -1 ) {
        err_seek( oldname );
    } else if( filefmt == -2 ) {
        err_read( oldname );
    } else if( filefmt == -3 ) {
        err_support( oldname );
    }

    return( filefmt );
}

static file_format FindExtExecType( void )
{
    file_format filefmt;

    filefmt = get_exec_ext_type( &exec_start, &app_off_datapages );
    if( filefmt == -1 ) {
        err_read( oldname );
    } else if( filefmt == -2 ) {
        return( FORMAT_NONE );
    }
    return( filefmt );
}

static extender_type GetExtenderType( void )
{
    extender_type   extender;

    extender = get_extender_type();
    if( extender == -1 ) {
        err_read( oldname );
    }
    return( extender );
}

static void DisplayOEMInfo( void )
{

    char *ptr;

    if( ( ptr = find_oem_info() ) == NULL ) {
        return;
    }

    Print( "\n" );
    Print( "Application OEM Information:\n" );

    Print( "-------------------------------------------------------------------------------\n" );
    Print( "%s\n", ptr );
    Print( "-------------------------------------------------------------------------------\n" );
}


static void CheckIfExists( const char *name )
{
    FILE *fp;

    fp = fopen( name, "rb" );
    if( fp != NULL ) {
        fclose( fp );
        if( !overwrite ) {
            err_dest( name );
        }
    }
}


static void CreateUnbound( void )
{
    int n;
    FILE *output;

    output = fopen( TEMPNAME, "wb" );
    if( output == NULL ) {
        err_crtmp();
    }
    n = unbind_exec( output, filesize, Exec_Type,
                     exec_start, app_off_datapages );
    if( fclose( output ) != 0
      && n == 0 ) {
        n = -4;
    }
    if( n != 0
      && n != -4 ) {
        CleanupTemporary( TEMPNAME );
    }
    if( n == -1 ) {
        err_mem( oldname );
    }
    if( n == -2 ) {
        err_read( oldname );
    }
    if( n == -4 ) {
        err_wrtmp();
    }
}

static void UnbindExec( void )
{
    Print( "\n" );
    Print( "  Unbinding file:   \"%s\"\n", oldname );
    Print( "Destination file:   \"%s\"\n", newname );
    CheckIfExists( newname );

    CreateUnbound();
    CommitOutput( TEMPNAME, newname );
    if( !quiet ) {
        WarnDos83Name( newname );
    }
    oldfilesize = GetFileSize( newname );
    if( !quiet ) {
        printf( "Destination size:   %ld bytes (%d%%)\n", oldfilesize, PERCENT( oldfilesize, filesize ) );
    }
}

static bool GetDOS32APathBin( char *buffer )
{
    char *p;
    char *envname;

#ifdef __UNIX__
    #define DOS32A_SUBDIR "/binw/"
    #define DOS32A_CURDIR "./"
#else
    #define DOS32A_SUBDIR "\\BINW\\"
    #define DOS32A_CURDIR ".\\"
#endif
    envname = getenv( "WATCOM" );
    if( envname == NULL )
        envname = getenv( "DOS32A" );
    if( envname != NULL ) {
        size_t  len;

        p = strchr( envname, ' ' );
        if( p == NULL ) {
            p = strchr( envname, 0 );
        }
        len = (size_t)( p - envname );
        if( len >= _MAX_PATH )
            return( false );
        strncpy( buffer, envname, len );
        buffer[len] = '\0';
        if( !PathAppend( buffer, DOS32A_SUBDIR ) ) {
            return( false );
        }
    } else {
        strcpy( buffer, DOS32A_CURDIR );
    }
    return( true );
    #undef DOS32A_SUBDIR
    #undef DOS32A_CURDIR
}

static void BindExec( void )
{
    int n;
    //        int m;
    long stubsize;
    long execsize;
    FILE *stubhandle;
    FILE *exechandle;
    FILE *output;
    const char *bind_input;
    file_format bind_type;

    CheckIfExists( newname2 );
    if( Main_Type == FORMAT_MZ ) {
        CreateUnbound();
        bind_input = TEMPNAME;
    } else {
        bind_input = oldname;
    }

    Print( "\n" );
    Print( "    Binding file:   \"%s\"\n", bind_input );
    Print( "Destination file:   \"%s\"\n", newname2 );

    stubhandle = fopen( stubname, "rb" );
    if( stubhandle == NULL ) {
        char stub_path[_MAX_PATH];

        if( !GetDOS32APathBin( stub_path ) )
            err_nametoolong( stubname );
        if( !PathAppend( stub_path, stubname ) )
            err_nametoolong( stubname );
        stubhandle = fopen( stub_path, "rb" );
        if( stubhandle == NULL ) {
            err_nostub( stub_path );
        }
    }
    stubsize = GetFpSize( stubhandle );
    if( stubsize == -1L ) {
        fclose( stubhandle );
        err_rdstub();
    }

    exechandle = fopen( bind_input, "rb" );
    if( exechandle == NULL ) {
        fclose( stubhandle );
        err_open( bind_input );
    }

    execsize = GetFpSize( exechandle );
    if( execsize == -1L ) {
        fclose( exechandle );
        fclose( stubhandle );
        err_read( bind_input );
    }

    output = fopen( TEMPNAME2, "wb" );
    if( output == NULL ) {
        fclose( exechandle );
        fclose( stubhandle );
        err_crtmp();
    }

    bind_type = Main_Type == FORMAT_MZ ? Exec_Type : Main_Type;
    n = bind_exec( stubhandle, exechandle, output,
                   stubsize, execsize, bind_type );
    if( fclose( output ) != 0
      && n == 0 ) {
        n = -5;
    }
    fclose( exechandle );
    fclose( stubhandle );
    close_exec();
    if( n != 0
      && n != -5 ) {
        CleanupTemporary( TEMPNAME2 );
    }
    switch( n ) {
    case -1:
        err_mem( bind_input );
    case -2:
        err_rdstub();
    case -3:
        err_read( bind_input );
    case -5:
        err_wrtmp();
    case -6:
        err_invstub();
    }

    if( Main_Type == FORMAT_MZ ) {
        CleanupTemporary( TEMPNAME );
    }
    CommitOutput( TEMPNAME2, newname2 );
    if( !quiet ) {
        WarnDos83Name( newname2 );
    }
    newfilesize = GetFileSize( newname2 );
    if( !quiet ) {
        printf( "Destination size:   %ld bytes (%d%%)\n", newfilesize, PERCENT( newfilesize, filesize ) );
    }
    if( !quiet ) {
        printf( "  Stub file used:   \"%s\"\n", stubname );
    }
}

/****************************************************************************/

int main( int argc, char *argv[] )
{
    file_format     filefmt;
    file_format     ext_filefmt;
    extender_type   extender;

    ArgInit( argc, argv );
    OpenExec();
    extender = EXTENDER_NONE;
    ext_filefmt = FORMAT_NONE;
    filefmt = GetExecType();
    if( filefmt == FORMAT_MZ ) {
        ext_filefmt = FindExtExecType();
        extender = GetExtenderType();
    }

    Main_Type = filefmt;        /* file format: LE, LX, LC, PE */
    Exec_Type = ext_filefmt;    /* same as filefmt when bound */
    Extender_Type = extender;   /* Stub/Extender type */

    Print( "\n" );
    Print( "Application Name:   \"%s\"\n", filename );
    Print( "Application Size:   %ld bytes\n", filesize );
    Print( "Application Type:  " );
    if( filefmt != FORMAT_MZ ) {
        if( filefmt == FORMAT_LE ) {
            Print( " Unbound LE-style file format Linear Executable" );
        }
        if( filefmt == FORMAT_LX ) {
            Print( " Unbound LX-style file format Linear Executable" );
        }
        if( filefmt == FORMAT_LC ) {
            Print( " Unbound LC-style file format Linear Executable" );
        }
        if( filefmt == FORMAT_PE ) {
            Print( " Unbound PE-style file format Linear Executable" );
        }
        if( filefmt == FORMAT_PMW1 ) {
            Print( " Unbound PMW1-style file format Linear Executable" );
        }
    } else {
        if( ext_filefmt == FORMAT_NONE ) {
            Print( " Standard DOS Executable\n" );
            CloseExec();
            exit( 127 );      /* signal error to SC compressor */
        }
        if( extender == EXTENDER_UNKNOWN ) {
            Print( " Unknown Stub File bound to\n" );
        }
        if( extender == EXTENDER_DOS32A ) {
            Print( " DOS/32 Advanced DOS Extender bound to\n" );
        }
        if( extender == EXTENDER_STUB32C ) {
            Print( " STUB/32C Configurable Stub File bound to\n" );
        }
        if( extender == EXTENDER_STUB32A ) {
            Print( " STUB/32A Standard Stub File bound to\n" );
        }
        if( extender == EXTENDER_DOS4G ) {
            Print( " DOS/4G DOS Extender bound to\n" );
        }
        if( extender == EXTENDER_PMODEW ) {
            Print( " PMODE/W DOS Extender bound to\n" );
        }

        if( ext_filefmt == FORMAT_LE ) {
            Print( "                    LE-style file format Linear Executable" );
        }
        if( ext_filefmt == FORMAT_LX ) {
            Print( "                    LX-style file format Linear Executable" );
        }
        if( ext_filefmt == FORMAT_LC ) {
            Print( "                    LC-style file format Linear Executable" );
        }
        if( ext_filefmt == FORMAT_PE ) {
            Print( "                    PE-style file format Portable Executable" );
        }
        if( ext_filefmt == FORMAT_PMW1 ) {
            Print( "                    PMW1-style file format Linear Executable" );
        }
    }
    Print( "\n" );

    if( filefmt == FORMAT_LC || ext_filefmt == FORMAT_LC ) {
        DisplayOEMInfo();
    }

    RemoveTemporary( TEMPNAME );
    RemoveTemporary( TEMPNAME2 );

    if( !unbind_name ) {
        if( Main_Type == FORMAT_LE || Exec_Type == FORMAT_LE ) {
            if( !PathSetExtension( newname, oldname, ".le" ) ) {
                err_nametoolong( oldname );
            }
        }
        if( Main_Type == FORMAT_LX || Exec_Type == FORMAT_LX ) {
            if( !PathSetExtension( newname, oldname, ".lx" ) ) {
                err_nametoolong( oldname );
            }
        }
        if( Main_Type == FORMAT_LC || Exec_Type == FORMAT_LC ) {
            if( !PathSetExtension( newname, oldname, ".lc" ) ) {
                err_nametoolong( oldname );
            }
        }
        if( Main_Type == FORMAT_PE || Exec_Type == FORMAT_PE ) {
            if( !PathSetExtension( newname, oldname, ".pe" ) ) {
                err_nametoolong( oldname );
            }
        }
        if( Main_Type == FORMAT_PMW1 || Exec_Type == FORMAT_PMW1 ) {
            if( !PathSetExtension( newname, oldname, ".pmw" ) ) {
                err_nametoolong( oldname );
            }
        }
    } else {
        PathCopy( newname, name_un );
    }

    if( !bind_name ) {
        if( !PathSetExtension( newname2, oldname, ".exe" ) ) {
            err_nametoolong( oldname );
        }
    } else {
        PathCopy( newname2, name_bn );
    }

    if( bind && unbind ) {
        err_sameact();
    }
    if( bind ) {
        BindExec();
        if( !silent ) {
            print_prefix( "File \"%s\" has been successfully bound\n", oldname );
        }
    } else if( filefmt == FORMAT_MZ ) {
        if( unbind ) {
            UnbindExec();
            if( !silent ) {
                print_prefix( "File \"%s\" has been successfully unbound\n", oldname );
            }
        }
    }
    CloseExec();
    return( 0 );
}
