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

#include "sc.h"
#include "owbanner.h"
#include "common.h"

#define VERSION     "9.1.2"

        char   *bindname = "SB.EXE";
        char   *tempname1 = "$$SC32$$.111";
        char   *tempname2 = "$$SC32$$.222";
        char   *titlename = "OEMTITLE.INF";
        char   *execstyle[] = { "LE", "LX", "LC", "PE", "PMW1" };
        char   *stubnames[] = { "DOS32A.EXE", "STUB32A.EXE", "STUB32C.EXE" };
        char   *encodetype[] = { "Encoded", "Stored" };
        char    dos32aenv[512];
        char    dos32apath[512];

        char   *bufptr;
        char    oldfilename[80];
        char    newfilename[80];
        char    inffilename[80];
        int     Exec_Type = -1;

        int     execargn = 1;
        int     oldfilesize = 0;
        int     newfilesize = 0;

        int     bindtype = 0;
        bool    bind = true;
        bool    smart = true;           // auto-encode depending on size
        bool    strip = true;           // chop off post-zeroes
        bool    encode = true;          // encode Objects
        bool    advanced = true;        // pre-relocate exec
        bool    verbose = false;
        bool    verbxtra = false;       // display extra info
        bool    quiet = false;
        bool    silent = true;
        bool    nocount = false;



/****************************************************************************/
static void DeleteTempFiles()
{
    close_temp();
    close_exec();
    remove( tempname1 );
    remove( tempname2 );
}
static void print_prefix( void )
{
    printf( "SC/32A: " );
}
static void print_fatal_prefix( void )
{
    printf( "SC/32A fatal: " );
}
static void err_open( char *str ) {
    print_fatal_prefix();
    printf( "cannot open file \"%s\"\n", str );
    DeleteTempFiles();
    exit( 1 );
}
static void err_seek( char *str ) {
    print_fatal_prefix();
    printf( "error seeking in file \"%s\"\n", str );
    DeleteTempFiles();
    exit( 1 );
}
static void err_read( char *str ) {
    print_fatal_prefix();
    printf( "error reading from file \"%s\"\n", str );
    DeleteTempFiles();
    exit( 1 );
}
static void err_write( char *str ) {
    print_fatal_prefix();
    printf( "error writing to file \"%s\"\n", str );
    DeleteTempFiles();
    exit( 1 );
}
static void err_temp( char *str ) {
    print_fatal_prefix();
    printf( "error creating temp file \"%s\"\n", str );
    DeleteTempFiles();
    exit( 1 );
}
static void err_mem() {
    print_fatal_prefix();
    printf( "not enough extended memory\n" );
    DeleteTempFiles();
    exit( 1 );
}
static void err_support( char *str ) {
    print_fatal_prefix();
    printf( "unsupported exec format in file \"%s\"\n", str );
    DeleteTempFiles();
    exit( 1 );
}
static void err_arg( char *str ) {
    print_fatal_prefix();
    printf( "invalid or misplaced command or option \"%s\"\n", str );
    DeleteTempFiles();
    exit( 1 );
}
static void err_nosb( void ) {
    print_fatal_prefix();
    printf( "cannot spawn SUNSYS Bind Utility \"%s\"\n", bindname );
    DeleteTempFiles();
    exit( 1 );
}
static void err_formlc( char *str ) {
    print_fatal_prefix();
    printf( "application \"%s\" is already LC-encoded\n", str );
    DeleteTempFiles();
    exit( 1 );
}
static void err_formpe( char *str ) {
    print_fatal_prefix();
    printf( "compression of PE-style application \"%s\" is not supported\n", str );
    DeleteTempFiles();
    exit( 1 );
}
static void err_formpmw1( char *str ) {
    print_fatal_prefix();
    printf( "cannot compress PMW1-compressed application \"%s\"\n", str );
    DeleteTempFiles();
    exit( 1 );
}
static void err_linker( char *str ) {
    print_fatal_prefix();
    printf( "application \"%s\" was incorrectly linked\n", str );
    DeleteTempFiles();
    exit( 1 );
}
static void err_lcobjhdr( char *str ) {
    print_fatal_prefix();
    printf( "overflow in object header when encoding \"%s\"\n", str );
    DeleteTempFiles();
    exit( 1 );
}
static void err_objects( char *str ) {
    print_fatal_prefix();
    printf( "too many Objects in application \"%s\"\n", str );
    DeleteTempFiles();
    exit( 1 );
}
static void err_relocator( int n ) {
    print_fatal_prefix();
    printf( "an error (#%04X) had occured while preprocessing exec\n", n );
    DeleteTempFiles();
    exit( 1 );
}
#if 0
static void err_environment( void ) {
    print_fatal_prefix();
    printf( "DOS/32A environment variable is not set up properly\n" );
    printf( "You need to reinstall DOS/32 Advanced DOS Extender on this computer\n" );
    exit( 1 );
}
#endif

/****************************************************************************/
static void Print( char *format, ... )
{
    va_list arglist;
    char buffer[1024];

    if( !quiet ) {
        va_start( arglist, format );
        vsprintf( buffer, format, arglist );
        printf( buffer );
        va_end( arglist );
    }
}


static void print_banner()
{
    Print(
        "SC/32A -- Compression Utility version " VERSION "\n"
        OWBANNER "\n"
        "Copyright (C) 1996-2006 by Narech K.\n"
    );
}

static void print_usage( void )
{
    print_fatal_prefix();
    Print(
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

/****************************************************************************/
static void ArgInit( int argc, char *argv[] ) {
    int n;
    const char *p;

    execargn = 1;

    if( argc >= 2 ) {
        for( n = 1; n < argc; n++ ) {
            p = argv[n];
            if( *p == '-' || *p == '/' ) {
                p++;
                if( opt_equals( p, "bs" ) ) {
                    execargn++;
                    bindtype = 1;
                } else if( opt_equals( p, "bc" ) ) {
                    execargn++;
                    bindtype = 2;
                } else if( opt_equals( p, "b" ) ) {
                    execargn++;
                    bindtype = 0;
                } else if( opt_equals( p, "u" ) ) {
                    execargn++;
                    bind = false;
                } else if( opt_equals( p, "q" ) ) {
                    execargn++;
                    quiet = true;
                    silent = false;
                } else if( opt_equals( p, "s" ) ) {
                    execargn++;
                    quiet = true;
                    silent = true;
                } else if( opt_equals( p, "da" ) ) {
                    execargn++;
                    advanced = false;
                } else if( opt_equals( p, "de" ) ) {
                    execargn++;
                    encode = false;
                } else if( opt_equals( p, "dr" ) ) {
                    execargn++;
                    strip = false;
                } else if( opt_equals( p, "ds" ) ) {
                    execargn++;
                    smart = false;
                } else if( opt_equals( p, "d" ) ) {
                    execargn++;
                    smart = false;
                    strip = false;
                    encode = false;
                    advanced = false;
                } else if( opt_equals( p, "vx" )
                  || opt_equals( p, "v2" ) ) {
                    execargn++;
                    verbose = true;
                    verbxtra = true;
                } else if( opt_equals( p, "v1" ) ) {
                    execargn++;
                    verbose = true;
                    verbxtra = true;
                    nocount = true;
                } else if( opt_equals( p, "v0" ) ) {
                    execargn++;
                    verbose = true;
                    nocount = true;
                } else if( opt_equals( p, "v" ) ) {
                    execargn++;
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
            }
        }
    }
    print_banner();

    if( argc < 2 || execargn >= argc ) {
        print_usage();
        exit( 0 );
    }
}



/****************************************************************************/
static void CopyFile( char *f1, char *f2 ) {
    int c;
    FILE *src;
    FILE *dest;

    remove( f2 );
    if( ( src = fopen( f1, "rb" ) ) != NULL ) {
        if( ( dest = fopen( f2, "wb" ) ) != NULL ) {
            while( ( c = fgetc( src ) ) != EOF ) {
                fputc( c, dest );
            }
            fclose( dest );
        }
        fclose( src );
    }
}

static void OpenExec()
{
    if( open_exec( tempname1 ) == -1 ) {
        CopyFile( oldfilename, tempname1 );
        if( open_exec( tempname1 ) == -1 ) {
            err_open( tempname1 );
        }
    }
}
static void CloseExec()
{
    close_exec();
}
static void CreateTemp()
{
    if( create_temp() == -1 ) {
        err_temp( tempname2 );
    }
}
static int FindExecType()
{
    int n;

    n = get_exec_type();
    if( n == -1 ) {
        err_read( tempname1 );
    }
    if( n == -2 ) {
        err_support( oldfilename );
    }
    if( n == 3 ) {
        err_formlc( oldfilename );
    }
    if( n == 4 ) {
        err_formpe( oldfilename );
    }
    if( n == 5 ) {
        err_formpmw1( oldfilename );
    }
    return( n );
}


/****************************************************************************/
static void CreateLCHeader()
{
    int n;

    Print( "+ Creating LC Header :   " );
    n = create_lc_header();
    if( n != 0 ) {
        Print( "Error!     \n" );
        if( n == -1 ) {
            err_seek( tempname1 );
        }
        if( n == -2 ) {
            err_read( tempname1 );
        }
        if( n == -3 ) {
            err_write( tempname2 );
        }
        if( n == -4 ) {
            err_linker( tempname1 );
        }
        if( n == -5 ) {
            err_objects( tempname1 );
        }
    } else {
        if( !verbose ) {
            Print( "Ok.\n" );
        } else {
            Print( "Ok.  (%d Objects)\n", app_num_objects );
        }
    }
}


/****************************************************************************/
static void CreateLCObjects()
{
    int n;
    int obj;
    char c;

    for( obj = 1; obj <= app_num_objects; obj++ ) {
        Print( "+ Encoding Object #%-2d:   ", obj );

        n = create_lc_object( obj );
        if( n != 0 ) {
            Print( "Error!     \n" );
            if( n == -1 ) {
                err_seek( tempname1 );
            }
            if( n == -2 ) {
                err_read( tempname1 );
            }
            if( n == -3 ) {
                err_mem();
            }
            if( n == -4 ) {
                err_write( tempname2 );
            }
            if( n == -5 ) {
                err_lcobjhdr( tempname1 );
            }
        }

        c = app_obj_seekattr[obj] ? '*' : ' ';

        if( !quiet ) {
            printf( "[û]  " );
            if( !verbose ) {
                printf( "(%1.1f%%)\n", ( (float)( obj_new_size + 0.01 ) / (float)( obj_old_size + 0.01 ) ) * 100 );
            } else {
                printf( "Old=%7d,   New=%7d,   (%1.1f%%)  (%s)%c\n", obj_old_size, obj_new_size, ( (float)( obj_new_size + 0.01 ) / (float)( obj_old_size + 0.01 ) ) * 100, encodetype[app_enc_status], c );
                if( verbxtra ) {
                    printf( "                               ** %s **,   ** %s **,   %7d - fixups\n", app_obj_iscode ? "CODE" : "DATA", app_obj_is32bit ? "32bit" : "16bit", app_obj_seekattr[obj] );
                }
            }
        }
    }
}

static void CreateLCFixups()
{
    int n;

    Print( "+ Encoding LC Fixups :   " );
    n = create_lc_fixups();
    if( n != 0 ) {
        Print( "Error!\n" );
        if( n == -1 ) {
            err_seek( tempname1 );
        }
        if( n == -2 ) {
            err_read( tempname1 );
        }
        if( n == -3 ) {
            err_mem();
        }
        if( n == -4 ) {
            err_write( tempname2 );
        }
    }

    if( !quiet ) {
        printf( "[û]  " );
        if( !verbose ) {
            printf( "(%1.1f%%)\n", ( (float)( obj_new_size + 0.01 ) / (float)( obj_old_size + 0.01 ) ) * 100 );
        } else {
            printf( "Old=%7d,   New=%7d,   (%1.1f%%)  (%s)\n", obj_old_size, obj_new_size, ( (float)( obj_new_size + 0.01 ) / (float)( obj_old_size + 0.01 ) ) * 100, encodetype[app_enc_status] );
        }
    }
}

static int GetFileSize( char *name )
{
    int n, m;

    if( ( n = open( name, O_RDONLY | O_BINARY ) ) == -1 ) {
        return( 0 );
    }
    m = filelength( n );
    close( n );
    return( m );
}

static void AppendTitleFile()
{
    int n, m, k;
    char *ptr;
    char *dirptr;
    char tempbuf[512];

    dirptr = inffilename - 1;
    strcpy( inffilename, oldfilename );
    for( ptr = inffilename; *ptr != 0; ptr++ ) {
        if( *ptr == '\\' ) {
            dirptr = ptr;
        }
    }

    *( dirptr + 1 ) = 0;
    strcat( inffilename, titlename );

    m = GetFileSize( inffilename );
    if( m == 0 || m > 512 ) {
        return;
    }

    if( ( n = open( inffilename, O_RDONLY | O_BINARY ) ) != -1 ) {
        k = 0;
        Print( "+ Appending OEM Info :   " );
        memset( tempbuf, 0, 512 );
        if( read( n, &tempbuf, m ) == -1 ) {
            k++;
        }
        if( write_oem_to_temp( temp_handle, &tempbuf, m + 1 ) == -1 ) {
            k++;
        }
        if( k == 0 ) {
            Print( "Ok." );
            if( verbose ) {
                Print( "  (%d bytes)", m );
            }
            Print( "\n" );
        } else {
            Print( "Error!\n" );
        }
        close( n );
    }
}


static void CompressExec()
{
    //        int n;

    CreateTemp();
    CreateLCHeader();
    CreateLCObjects();
    CreateLCFixups();
    AppendTitleFile();
    close_temp();
    remove( tempname1 );
}


/****************************************************************************/
static void GetDOS32APath()
{
    char *ptr;
    char *envname;
    char envbuf[512];

    dos32apath[0] = 0;
    envname = getenv( "DOS32A" );
    if( envname != 0 ) {
        ptr = strchr( envname, ' ' );
        if( ptr == NULL ) {
            ptr = strchr( envname, 0 );
        }
        memset( envbuf, 0, 256 );
        strncpy( envbuf, envname, (dword)ptr - (dword)envname );
        strcat( envbuf, "\\BINW\\" );
        strcpy( dos32apath, envbuf );
    } else {
        strcat( dos32apath, ".\\" );
    }
}


static void UnbindExec()
{
    int n;

    char temppath[128];             // passed as *path argument
    char tempname[128];             // passed as *argv[0]
    char tempparm[128];             // name of file to be processed

    const char *path = temppath;
    const char *arg0 = bindname;
    const char *arg1 = "/U";
    const char *arg2 = "/O";
    const char *arg3 = "/S";
    const char *arg4 = tempparm;
    const char *arg5 = oldfilename;

    strcpy( temppath, bindname );
    strcpy( tempname, bindname );
    strcpy( tempparm, "/UN" );
    strcat( tempparm, tempname1 );
    n = spawnle( P_WAIT, path, arg0, arg1, arg2, arg3, arg4, arg5, NULL, NULL );

    if( n == -1 ) {
        GetDOS32APath();
        strcpy( temppath, dos32apath );
        strcat( temppath, bindname );
        strcpy( tempname, dos32apath );
        strcat( tempname, bindname );
        n = spawnle( P_WAIT, path, arg0, arg1, arg2, arg3, arg4, arg5, NULL, NULL );
        if( n == -1 ) {
            strcpy( temppath, bindname );
            strcpy( tempname, bindname );
            n = spawnlpe( P_WAIT, path, arg0, arg1, arg2, arg3, arg4, arg5, NULL, NULL );
            if( n == -1 ) {
                err_nosb();
            }
        }
    }
    if( n != 0 ) {
        if( n == 127 ) {
            err_support( oldfilename );
        } else {
            DeleteTempFiles();
            exit( 1 );
        }
    }
}

/****************************************************************************/
static void BindExec()
{
    int n;

    char temppath[128];             // passed as *path argument
    char tempname[128];             // passed as *argv[0]
    char tempparm[128];             // -UN name of file
    char tempparm2[128];            // -BN name of file
    char temptype[8];               // action type, either "-R" or "-RS"

    const char *path = temppath;
    const char *arg0 = bindname;
    const char *arg1 = temptype;
    const char *arg2 = "/S";
    const char *arg3 = tempparm;
    const char *arg4 = tempparm2;
    const char *arg5 = tempname2;

    if( bindtype == 0 ) {
        strcpy( temptype, "/R" );
    } else if( bindtype == 1 ) {
        strcpy( temptype, "/RS" );
    } else if( bindtype == 2 ) {
        strcpy( temptype, "/RC" );
    }

    strcpy( temppath, bindname );
    strcpy( tempname, bindname );

    strcpy( tempparm, "/UN" );
    strcat( tempparm, tempname2 );
    strcpy( tempparm2, "/BN" );
    strcat( tempparm2, newfilename );
    n = spawnle( P_WAIT, path, arg0, arg1, arg2, arg3, arg4, arg5, NULL, NULL );

    if( n == -1 ) {
        GetDOS32APath();
        strcpy( temppath, dos32apath );
        strcat( temppath, bindname );
        strcpy( tempname, dos32apath );
        strcat( tempname, bindname );
        n = spawnle( P_WAIT, path, arg0, arg1, arg2, arg3, arg4, arg5, NULL, NULL );
        if( n == -1 ) {
            strcpy( temppath, bindname );
            strcpy( tempname, bindname );
            n = spawnlpe( P_WAIT, path, arg0, arg1, arg2, arg3, arg4, arg5, NULL, NULL );
            if( n == -1 ) {
                err_nosb();
            }
        }
    }
    if( n != 0 ) {
        if( n == 127 ) {
            err_support( tempname2 );
        } else {
            DeleteTempFiles();
            exit( 1 );
        }
    }
}


/****************************************************************************/
static void CreateD32AEnvVar()
{
    int n;
    char *envname;

    envname = getenv( "DOS32A" );
    if( envname != 0 ) {
        strcpy( dos32aenv, envname );
        strcat( dos32aenv, " /NOC" );
    } else {
        strcpy( dos32aenv, " /NOC" );
    }
    n = setenv( "DOS32A", dos32aenv, 1 );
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
    int n;

    n = open( name, O_RDWR | O_BINARY );
    if( n != -1 ) {
        close( n );
        return( true );
    }
    return( false );
}
static void CheckExec( char *argv[] )
{
    char *bufptr;

    strcpy( oldfilename, argv[execargn] );
    strcpy( newfilename, argv[execargn] );
    bufptr = (char *)strchr( newfilename, '.' );
    if( bufptr != NULL ) {
        strset( bufptr, 0 );
    }
    if( bind ) {
        strcat( newfilename, ".exe" );
    } else {
        strcat( newfilename, ".lc" );
    }

    if( CheckIfExists( oldfilename ) ) {
        return;
    }
    bufptr = (char *)strchr( oldfilename, '.' );
    if( bufptr != NULL ) {
        return;
    }
    strcat( oldfilename, ".exe" );

    if( CheckIfExists( oldfilename ) ) {
        return;
    }
    bufptr = (char *)strchr( oldfilename, '.' );
    if( bufptr != NULL ) {
        strset( bufptr, 0 );
    }
    strcat( oldfilename, ".le" );

    if( CheckIfExists( oldfilename ) ) {
        return;
    }
    bufptr = (char *)strchr( oldfilename, '.' );
    if( bufptr != NULL ) {
        strset( bufptr, 0 );
    }
    strcat( oldfilename, ".lx" );

    if( CheckIfExists( oldfilename ) ) {
        return;
    }
    strcpy( oldfilename, argv[execargn] );
}

#if 0
static void CheckEnvironment()
{
    if( getenv( "DOS32A" ) == NULL ) {
        err_environment();
    }
}
#endif

static void copy_file( char *f1, char *f2 )
{
    int c;
    FILE *src;
    FILE *dest;

    if( ( f1[1] != ':' ) && ( f2[1] != ':' ) ) {
        rename( f1, f2 );
        return;
    }
    if( ( src = fopen( f1, "rb" ) ) != NULL ) {
        if( ( dest = fopen( f2, "wb" ) ) != NULL ) {
            while( ( c = fgetc( src ) ) != EOF ) {
                fputc( c, dest );
            }
            fclose( dest );
        }
        fclose( src );
    }
}

/****************************************************************************/
void main( int argc, char *argv[] )
{
    int n;

    //      Debug_Init();

    setbuf( stdout, NULL );
    //      CheckEnvironment();
    ArgInit( argc, argv );
    DeleteTempFiles();
    CreateD32AEnvVar();
    CheckExec( argv );
    oldfilesize = GetFileSize( oldfilename );
    UnbindExec();

    OpenExec();
    Exec_Type = FindExecType();
    Print( "\n" );
    if( !verbose ) {
        Print( "+ Unbinding Exec     :   Ok.\n" );
    } else {
        Print( "+ Unbinding Exec     :   Ok.  (%s-style)\n", execstyle[Exec_Type - 1] );
    }
    CloseExec();

    if( advanced ) {
        if( !quiet ) {
            printf( "+ Preprocessing Exec :   " );
        }
        n = relocate_exec( tempname1 );
        if( n != 0 ) {
            Print( "Error!     \n" );
            err_relocator( n );
        }
        if( !verbose ) {
            Print( "Ok.\n" );
        } else {
            Print( "Ok.  (%d fixups)\n", relocated_fixups );
        }
    }

    OpenExec();
    CompressExec();
    CloseExec();

    if( bind ) {
        BindExec();
        if( !verbose ) {
            Print( "+ Binding Exec       :   Ok.\n" );
        } else {
            Print( "+ Binding Exec       :   Ok.  (Stub file used: \"%s\")\n", stubnames[bindtype] );
        }
    } else {
        remove( newfilename );
        copy_file( tempname2, newfilename );
        remove( tempname2 );

    }
    newfilesize = GetFileSize( newfilename );
    DeleteTempFiles();

    if( !quiet ) {
        printf( "\n  Original Exec Stats:   \"%s\", %s-style, %d bytes\n", oldfilename, execstyle[Exec_Type - 1], oldfilesize );
        printf( "Compressed Exec Stats:   \"%s\", %s-style, %d bytes   (%1.1f%%)\n", newfilename, execstyle[2], newfilesize, (float)( newfilesize + 0.01 ) / (float)( oldfilesize + 0.01 ) * 100 );
    } else {
        if( !silent ) {
            print_prefix();
            printf( "File \"%s\" has been successfully compressed\n", oldfilename );
        }
    }
    exit( 0 );
}
