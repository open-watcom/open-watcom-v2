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

#include "common.h"
#include "scglob.h"
#include "sc.h"
#include "owbanner.h"
#include "sfileexc.h"
#include "sfiletmp.h"
#include "sfileout.h"
#include "sbind.h"

#include "clibext.h"


#define PERCENT(a,b)    (int)(((a) * 100) / (b))

file_format Exec_Type = FORMAT_NONE;
bool        bind = true;
bool        smart = true;           // auto-encode depending on size
bool        strip = true;           // chop off post-zeroes
bool        encode = true;          // encode Objects
bool        advanced = true;        // pre-relocate exec
bool        verbose = false;
bool        verbxtra = false;       // display extra info
bool        quiet = false;
bool        silent = true;
bool        nocount = false;

static const char   *filename = "";

static char         oldname[_MAX_PATH];
static char         newname[_MAX_PATH];
static char         infname[_MAX_PATH];

static int          execargn = 1;
static long         oldfilesize = 0;
static long         newfilesize = 0;

static extender_type    bindtype = EXTENDER_DOS32A;

static char     *execstyle[] = {
    "UNKNOWN",
    #define pick(e) #e,
    FORMATS( pick )
    #undef pick
};
static char     *stubnames[] = {
    "UNKNOWN",
    #define pick(e,i,f,o) #f,
    EXTENDERS( pick )
    #undef pick
};
#if 0
static char     *encodetype[] = {
    #define pick(e,t) #t,
    ENCODETYPES( pick )
    #undef pick
};
#endif

/****************************************************************************/
static void DeleteTempFiles( void )
{
    close_temp();
    close_exec();
    remove( TEMPNAME1 );
    remove( TEMPNAME2 );
}
static void print_with_prefix( const char *prefix, const char *format, va_list arglist )
{
    printf( "%s", prefix );
    vprintf( format, arglist );
}
static void print_prefix( const char *format, ... )
{
    va_list arglist;

    va_start( arglist, format );
    print_with_prefix( "SC/32A: ", format, arglist );
    va_end( arglist );
}
static void print_fatal_prefix( const char *format, ... )
{
    va_list arglist;

    va_start( arglist, format );
    print_with_prefix( "SC/32A fatal: ", format, arglist );
    va_end( arglist );
}
static void err_open( char *str )
{
    print_fatal_prefix( "cannot open file \"%s\"\n", str );
    DeleteTempFiles();
    exit( 1 );
}
static void err_seek( char *str )
{
    print_fatal_prefix( "error seeking in file \"%s\"\n", str );
    DeleteTempFiles();
    exit( 1 );
}
static void err_read( char *str )
{
    print_fatal_prefix( "error reading from file \"%s\"\n", str );
    DeleteTempFiles();
    exit( 1 );
}
static void err_write( char *str )
{
    print_fatal_prefix( "error writing to file \"%s\"\n", str );
    DeleteTempFiles();
    exit( 1 );
}
static void err_temp( char *str )
{
    print_fatal_prefix( "error creating temp file \"%s\"\n", str );
    DeleteTempFiles();
    exit( 1 );
}
static void err_remove( const char *str )
{
    print_fatal_prefix( "cannot remove temporary file \"%s\"\n", str );
    DeleteTempFiles();
    exit( 1 );
}
static void err_mem( void )
{
    print_fatal_prefix( "not enough extended memory\n" );
    DeleteTempFiles();
    exit( 1 );
}
static void err_support( char *str )
{
    print_fatal_prefix( "unsupported exec format in file \"%s\"\n", str );
    DeleteTempFiles();
    exit( 1 );
}
static void err_arg( char *str )
{
    print_fatal_prefix( "invalid or misplaced command or option \"%s\"\n", str );
    DeleteTempFiles();
    exit( 1 );
}
static void err_rdstub( const char *str )
{
    print_fatal_prefix( "error reading from stub file \"%s\"\n", str );
    DeleteTempFiles();
    exit( 1 );
}
static void err_invstub( const char *str )
{
    print_fatal_prefix( "invalid stub file format \"%s\"\n", str );
    DeleteTempFiles();
    exit( 1 );
}
static void err_nostub( const char *str )
{
    print_fatal_prefix( "cannot find stub file \"%s\"\n", str );
    DeleteTempFiles();
    exit( 1 );
}
static void err_formlc( char *str )
{
    print_fatal_prefix( "application \"%s\" is already LC-encoded\n", str );
    DeleteTempFiles();
    exit( 1 );
}
static void err_formpe( char *str )
{
    print_fatal_prefix( "compression of PE-style application \"%s\" is not supported\n", str );
    DeleteTempFiles();
    exit( 1 );
}
static void err_formpmw1( char *str )
{
    print_fatal_prefix( "cannot compress PMW1-compressed application \"%s\"\n", str );
    DeleteTempFiles();
    exit( 1 );
}
static void err_linker( char *str )
{
    print_fatal_prefix( "application \"%s\" was incorrectly linked\n", str );
    DeleteTempFiles();
    exit( 1 );
}
static void err_lcobjhdr( char *str )
{
    print_fatal_prefix( "overflow in object header when encoding \"%s\"\n", str );
    DeleteTempFiles();
    exit( 1 );
}
static void err_objects( char *str )
{
    print_fatal_prefix( "too many Objects in application \"%s\"\n", str );
    DeleteTempFiles();
    exit( 1 );
}
static void err_relocator( int n )
{
    print_fatal_prefix( "an error (#%04X) had occured while preprocessing exec\n", n );
    DeleteTempFiles();
    exit( 1 );
}
static void err_nametoolong( const char *name )
{
    print_fatal_prefix( "filename or path too long \"%s\"\n", name );
    DeleteTempFiles();
    exit( 1 );
}
#if 0
static void err_environment( void )
{
    print_fatal_prefix( "DOS/32A environment variable is not set up properly\n" );
    printf( "You need to reinstall DOS/32 Advanced DOS Extender on this computer\n" );
    exit( 1 );
}
#endif

/****************************************************************************/
static void Print( char *format, ... )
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
        "SC/32A -- Compression Utility version " VERSION "\n"
        OWBANNER "\n"
        "Copyright (C) 1996-2006 by Narech K.\n"
    );
}

static void print_usage( void )
{
    if( !quiet ) {
        print_fatal_prefix( "%s",
            "syntax is SC [commands] [options] <execname.xxx>\n"
            "\n"
            "Commands:\n"
            "---------\n"
            "/B                 Bind DOS/32A to produced LC Executable\n"
            "/BS                Bind STUB/32A to produced LC Executable\n"
            "/BC                Bind STUB/32C to produced LC Executable\n"
            "/U                 Produce Unbound Linear Compressed Executable\n"
            "\n"
            "Options:\n"
            "--------\n"
            "/D                 Turn off all optimization features\n"
            "/DA                Disable Advanced preprocessing of Executable\n"
            "/DE                Disable Encoding of LC Executable (no compression)\n"
            "/DR                Disable Removing of post-zero areas from Executable\n"
            "/DS                Disable Smart Encoding when compressing Executable\n"
            "/V[0|1|2]          Verbose mode (displays additional information)\n"
            "/Q                 Quiet mode (partially disables console output)\n"
            "/S                 Silent mode (totally disables console output)\n"
            "/H or /?           This help\n"
        );
    }
}

/****************************************************************************/
static void ArgInit( int argc, char *argv[] )
{
    int n;
    const char *p;

    execargn = 1;
    if( argc >= 2 ) {
        for( n = 1; n < argc; n++ ) {
            p = argv[n];
            if( *p == '-'
              || *p == '/' ) {
                p++;
                if( opt_equals( p, "bs" ) ) {
                    bindtype = EXTENDER_STUB32A;
                } else if( opt_equals( p, "bc" ) ) {
                    bindtype = EXTENDER_STUB32C;
                } else if( opt_equals( p, "b" ) ) {
                    bindtype = EXTENDER_DOS32A;
                } else if( opt_equals( p, "u" ) ) {
                    bind = false;
                } else if( opt_equals( p, "q" ) ) {
                    quiet = true;
                    silent = false;
                } else if( opt_equals( p, "s" ) ) {
                    quiet = true;
                    silent = true;
                } else if( opt_equals( p, "da" ) ) {
                    advanced = false;
                } else if( opt_equals( p, "de" ) ) {
                    encode = false;
                } else if( opt_equals( p, "dr" ) ) {
                    strip = false;
                } else if( opt_equals( p, "ds" ) ) {
                    smart = false;
                } else if( opt_equals( p, "d" ) ) {
                    smart = false;
                    strip = false;
                    encode = false;
                    advanced = false;
                } else if( opt_equals( p, "vx" )
                  || opt_equals( p, "v2" ) ) {
                    verbose = true;
                    verbxtra = true;
                } else if( opt_equals( p, "v1" ) ) {
                    verbose = true;
                    verbxtra = true;
                    nocount = true;
                } else if( opt_equals( p, "v0" ) ) {
                    verbose = true;
                    nocount = true;
                } else if( opt_equals( p, "v" ) ) {
                    verbose = true;
                } else if( opt_equals( p, "h" )
                  || opt_equals( p, "?" ) ) {
                    print_banner();
                    print_usage();
                    exit( 0 );
                } else {
                    print_banner();
                    err_arg( argv[n] );
                }
                execargn++;
            }
        }
    }
    print_banner();

    if( argc < 2
      || execargn >= argc ) {
        print_usage();
        exit( 0 );
    }
    filename = argv[execargn];
}



/****************************************************************************/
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
        print_fatal_prefix( "cannot create destination file \"%s\"; check backup \"%s\"\n", destination, backup );
        exit( 1 );
    case COMMIT_ERR_REMOVE:
        print_fatal_prefix( "cannot remove backup file \"%s\"\n", backup );
        exit( 1 );
    }

    if( remove( source ) != 0 ) {
        print_fatal_prefix( "cannot remove temporary file \"%s\"\n", source );
        exit( 1 );
    }
}

/****************************************************************************/
static void OpenExec( void )
{
    if( open_exec( TEMPNAME1 ) == -1 ) {
        CopyFile( oldname, TEMPNAME1 );
        if( open_exec( TEMPNAME1 ) == -1 ) {
            err_open( TEMPNAME1 );
        }
    }
}

static void CloseExec( void )
{
    close_exec();
}

static void CreateTemp( void )
{
    if( create_temp( TEMPNAME2 ) == -1 ) {
        err_temp( TEMPNAME2 );
    }
}

static file_format get_sc_exec_type( void )
{
    size_t count;
    file_format filefmt;
    char buffer[FORMAT_DATA_SIZE];

    if( seek_exec( 0 ) )
        return( -1 );

    memset( buffer, 0, FORMAT_DATA_SIZE );
    count = read_exec( buffer, FORMAT_DATA_SIZE );
    if( count == 0 )
        return( -1 );
    if( count < FORMAT_DATA_SIZE )
        return( -2 );

    filefmt = identify_format( buffer );
    switch( filefmt ) {
    case FORMAT_LE:
    case FORMAT_LX:
    case FORMAT_LC:
    case FORMAT_PE:
    case FORMAT_PMW1:
        return( filefmt );
    case FORMAT_MZ:
    case FORMAT_BW:
    default:
        return( -2 );
    }
}

static file_format FindExecType( void )
{
    file_format     filefmt;

    filefmt = get_sc_exec_type();
    if( filefmt == -1 ) {
        err_read( TEMPNAME1 );
    }
    if( filefmt == -2 ) {
        err_support( oldname );
    }
    if( filefmt == FORMAT_LC ) {
        err_formlc( oldname );
    }
    if( filefmt == FORMAT_PE ) {
        err_formpe( oldname );
    }
    if( filefmt == FORMAT_PMW1 ) {
        err_formpmw1( oldname );
    }
    return( filefmt );
}


/****************************************************************************/
static void CreateLCHeader( void )
{
    int n;

    Print( "+ Creating LC Header :   " );
    n = create_lc_header();
    if( n != 0 ) {
        Print( "Error!     \n" );
        if( n == -1 ) {
            err_seek( TEMPNAME1 );
        }
        if( n == -2 ) {
            err_read( TEMPNAME1 );
        }
        if( n == -3 ) {
            err_write( TEMPNAME2 );
        }
        if( n == -4 ) {
            err_linker( TEMPNAME1 );
        }
        if( n == -5 ) {
            err_objects( TEMPNAME1 );
        }
    } else {
#if 0
        /* Retained for possible restoration of the former success statistic. */
        if( !verbose ) {
            Print( "Ok.\n" );
        } else {
            Print( "Ok.  (%d Objects)\n", app_num_objects );
        }
#else
        Print( "Ok.\n" );
#endif
    }
}


/****************************************************************************/
static void CreateLCObjects( void )
{
    int         n;
    int         failed_object;

    n = create_lc_objects( &failed_object );
    if( n != 0 ) {
        Print( "+ Encoding Object #%-2d:   Error!\n", failed_object );
        if( n == -1 ) {
            err_seek( TEMPNAME1 );
        }
        if( n == -2 ) {
            err_read( TEMPNAME1 );
        }
        if( n == -3 ) {
            err_mem();
        }
        if( n == -4 ) {
            err_write( TEMPNAME2 );
        }
        if( n == -5 ) {
            err_lcobjhdr( TEMPNAME1 );
        }
    }

    /*
     * The former per-object success report depended on scomp work-state and
     * app_obj_seekattr[]. It can be restored later through a dedicated
     * diagnostics interface if needed.
     */
}

static void CreateLCFixups( void )
{
    int n;

    Print( "+ Encoding LC Fixups :   " );
    n = create_lc_fixups();
    if( n != 0 ) {
        Print( "Error!\n" );
        if( n == -1 ) {
            err_seek( TEMPNAME1 );
        }
        if( n == -2 ) {
            err_read( TEMPNAME1 );
        }
        if( n == -3 ) {
            err_mem();
        }
        if( n == -4 ) {
            err_write( TEMPNAME2 );
        }
    }

#if 0
    /* Retained for possible restoration through a dedicated diagnostics API. */
    if( !quiet ) {
        printf( "[√]  " );
        if( !verbose ) {
            printf( "(%d%%)\n", PERCENT( obj_new_size, obj_old_size ) );
        } else {
            printf( "Old=%7lu,   New=%7lu,   (%d%%)  (%s)\n", obj_old_size, obj_new_size, PERCENT( obj_new_size, obj_old_size ), encodetype[app_enc_status] );
        }
    }
#else
    Print( "Ok.\n" );
#endif
}

static void AppendTitleFile( void )
{
    FILE *fp;
    int k;
    char *p;
    char *dirptr;
    char tempbuf[512];
    long size;
    unsigned oem_size;

    PathCopy( infname, oldname );
    dirptr = infname;
    for( p = infname; *p != '\0'; ++p ) {
        if( *p == '/' || *p == '\\' ) {
            dirptr = p + 1;
        }
    }
    *dirptr = '\0';
    if( !PathAppend( infname, TITLENAME ) ) {
        err_nametoolong( oldname );
    }

    size = GetFileSize( infname );
    if( size <= 0
      || size > 512 ) {
        return;
    }
    oem_size = size;
    if( (fp = fopen( infname, "rb" )) != NULL ) {
        k = 0;
        Print( "+ Appending OEM Info :   " );
        memset( tempbuf, 0, sizeof( tempbuf ) );
        if( fread( &tempbuf, 1, oem_size, fp ) != oem_size ) {
            k++;
        }
        if( write_oem_temp( tempbuf, oem_size ) == -1 ) {
            k++;
        }
        if( k == 0 ) {
            Print( "Ok." );
            if( verbose ) {
                Print( "  (%u bytes)", oem_size );
            }
            Print( "\n" );
        } else {
            Print( "Error!\n" );
        }
        fclose( fp );
    }
}


static void CompressExec( void )
{
    //        int n;

    CreateTemp();
    CreateLCHeader();
    CreateLCObjects();
    CreateLCFixups();
    AppendTitleFile();
    if( close_temp() != 0 ) {
        err_write( TEMPNAME2 );
    }
}


/****************************************************************************/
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

static void UnbindExec( void )
{
    int             n;
    long            exec_start;
    long            app_off_datapages;
    file_format     filefmt;
    FILE            *output;

    if( open_exec( oldname ) == -1 ) {
        err_open( oldname );
    }

    filefmt = get_exec_type();
    if( filefmt == -1 ) {
        err_seek( oldname );
    } else if( filefmt == -2 ) {
        err_read( oldname );
    } else if( filefmt == -3 ) {
        err_support( oldname );
    }

    if( filefmt != FORMAT_MZ ) {
        close_exec();
        return;
    }

    filefmt = get_exec_ext_type( &exec_start, &app_off_datapages );
    if( filefmt == -1 ) {
        err_read( oldname );
    } else if( filefmt == -2 ) {
        err_support( oldname );
    }

    output = fopen( TEMPNAME1, "wb" );
    if( output == NULL ) {
        err_temp( TEMPNAME1 );
    }

    n = unbind_exec( output, oldfilesize, filefmt,
                     exec_start, app_off_datapages );
    if( fclose( output ) != 0
      && n == 0 ) {
        n = -4;
    }
    close_exec();

    if( n == -1 ) {
        err_mem();
    } else if( n == -2 ) {
        err_read( oldname );
    } else if( n == -4 ) {
        err_write( TEMPNAME1 );
    }
}

/****************************************************************************/
static void BindExec( void )
{
    int             n;
    long            stubsize;
    long            execsize;
    FILE            *stubhandle;
    FILE            *exechandle;
    FILE            *output;
    const char      *stubname;
    char            stubpath[_MAX_PATH];

    stubname = stubnames[bindtype];
    stubhandle = fopen( stubname, "rb" );
    if( stubhandle == NULL ) {
        if( !GetDOS32APathBin( stubpath ) ) {
            err_nametoolong( stubname );
        }
        if( !PathAppend( stubpath, stubname ) ) {
            err_nametoolong( stubname );
        }
        stubhandle = fopen( stubpath, "rb" );
        if( stubhandle == NULL ) {
            err_nostub( stubpath );
        }
        stubname = stubpath;
    }

    stubsize = GetFpSize( stubhandle );
    if( stubsize == -1L ) {
        fclose( stubhandle );
        err_rdstub( stubname );
    }

    exechandle = fopen( TEMPNAME2, "rb" );
    if( exechandle == NULL ) {
        fclose( stubhandle );
        err_open( TEMPNAME2 );
    }
    execsize = GetFpSize( exechandle );
    if( execsize == -1L ) {
        fclose( exechandle );
        fclose( stubhandle );
        err_read( TEMPNAME2 );
    }

    output = fopen( TEMPNAME1, "wb" );
    if( output == NULL ) {
        fclose( exechandle );
        fclose( stubhandle );
        err_temp( TEMPNAME1 );
    }

    n = bind_exec( stubhandle, exechandle, output,
                   stubsize, execsize, FORMAT_LC );
    if( fclose( output ) != 0
      && n == 0 ) {
        n = -5;
    }
    fclose( exechandle );
    fclose( stubhandle );

    switch( n ) {
    case -1:
        err_mem();
        break;
    case -2:
        err_rdstub( stubname );
        break;
    case -3:
        err_read( TEMPNAME2 );
        break;
    case -5:
        err_write( TEMPNAME1 );
        break;
    case -6:
        err_invstub( stubname );
        break;
    }
}

/****************************************************************************/
static void CreateD32AEnvVar( void )
{
    int n;
    char *envname;
    char *dos32aenv;

    envname = getenv( "DOS32A" );
    if( envname != NULL ) {
        dos32aenv = malloc( strlen( envname ) + sizeof( " /NOC" ) );
        if( dos32aenv == NULL )
            err_mem();
        strcpy( dos32aenv, envname );
        strcat( dos32aenv, " /NOC" );
        n = setenv( "DOS32A", dos32aenv, 1 );
        free( dos32aenv );
    } else {
        n = setenv( "DOS32A", " /NOC", 1 );
    }
    //      if(n!=0)
    //              Print("WARNING: could not adjust DOS32A environment variable\n");
}

void ShowCount( int count )
{
    if( !quiet ) {
        if( !nocount ) {
            printf( "%02d%%\b\b\b", count );
        }
    }
}

static bool CheckIfExists( char *name )
{
    FILE *n;

    n = fopen( name, "rb" );
    if( n != NULL ) {
        fclose( n );
        return( true );
    }
    return( false );
}

static void CheckInputFile( void )
{
    if( !PathCopy( oldname, filename ) )
        err_nametoolong( filename );
    if( CheckIfExists( oldname ) )
        return;
    if( FindExtension( oldname ) != NULL )
        return;
    if( !PathSetExtension( oldname, filename, ".exe" ) )
        err_nametoolong( filename );
    if( CheckIfExists( oldname ) )
        return;
    if( !PathSetExtension( oldname, filename, ".le" ) )
        err_nametoolong( filename );
    if( CheckIfExists( oldname ) )
        return;
    if( !PathSetExtension( oldname, filename, ".lx" ) )
        err_nametoolong( filename );
    if( CheckIfExists( oldname ) )
        return;
    if( !PathCopy( oldname, filename ) ) {
        err_nametoolong( filename );
    }
}

static void CheckOutputFile( void )
{
    const char          *extension;

    if( bind ) {
        extension = ".exe";
    } else {
        extension = ".lc";
    }
    if( !PathSetExtension( newname, oldname, extension ) ) {
        err_nametoolong( oldname );
    }
}

#if 0
static void CheckEnvironment()
{
    if( getenv( "DOS32A" ) == NULL ) {
        err_environment();
    }
}
#endif

/****************************************************************************/
int main( int argc, char *argv[] )
{
    int n;

    //      Debug_Init();

    setbuf( stdout, NULL );
    //      CheckEnvironment();
    ArgInit( argc, argv );
    DeleteTempFiles();
    CreateD32AEnvVar();
    CheckInputFile();
    CheckOutputFile();
    oldfilesize = GetFileSize( oldname );
    UnbindExec();

    OpenExec();
    Exec_Type = FindExecType();
    Print( "\n" );
    if( !verbose ) {
        Print( "+ Unbinding Exec     :   Ok.\n" );
    } else {
        Print( "+ Unbinding Exec     :   Ok.  (%s-style)\n", execstyle[Exec_Type] );
    }
    CloseExec();

    if( advanced ) {
        if( !quiet ) {
            printf( "+ Preprocessing Exec :   " );
        }
        n = relocate_exec( TEMPNAME1 );
        if( n != 0 ) {
            Print( "Error!     \n" );
            err_relocator( n );
        }
#if 0
        /* Retained for possible restoration through a dedicated diagnostics API. */
        if( !verbose ) {
            Print( "Ok.\n" );
        } else {
            Print( "Ok.  (%d fixups)\n", relocated_fixups );
        }
#else
        Print( "Ok.\n" );
#endif
    }

    OpenExec();
    CompressExec();
    CloseExec();

    if( bind ) {
        if( remove( TEMPNAME1 ) != 0 ) {
            err_remove( TEMPNAME1 );
        }
        BindExec();
        CommitOutput( TEMPNAME1, newname );
        if( !silent )
            WarnDos83Name( newname );
        if( !verbose ) {
            Print( "+ Binding Exec       :   Ok.\n" );
        } else {
            Print( "+ Binding Exec       :   Ok.  (Stub file used: \"%s\")\n", stubnames[bindtype] );
        }
    } else {
        CommitOutput( TEMPNAME2, newname );
        if( !silent ) {
            WarnDos83Name( newname );
        }
    }
    newfilesize = GetFileSize( newname );
    DeleteTempFiles();

    if( !quiet ) {
        printf( "\n  Original Exec Stats:   \"%s\", %s-style, %ld bytes\n", oldname, execstyle[Exec_Type], oldfilesize );
        printf( "Compressed Exec Stats:   \"%s\", %s-style, %ld bytes   (%d%%)\n", newname, execstyle[FORMAT_LC], newfilesize, PERCENT( newfilesize, oldfilesize ) );
    } else {
        if( !silent ) {
            print_prefix( "File \"%s\" has been successfully compressed\n", oldname );
        }
    }
    return( 0 );
}
