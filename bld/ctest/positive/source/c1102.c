#include "fail.h"
#include <stddef.h>
#include <stdlib.h>
#include <time.h>
#include <process.h>

/*
 * C11 library features: max_align_t, timespec_get,
 * at_quick_exit/quick_exit
 */

static int  quick_two_ran;
static int  exit_ran;

static void exit_handler( void )
{
    exit_ran = 1;
}

static void quick_one( void )
{
    if( !quick_two_ran )
        _exit( 2 );             /* handlers run in reverse order */
    if( exit_ran )
        _exit( 1 );             /* atexit handlers must not run */
    _exit( 0 );                 /* success, don't let quick_exit( 3 ) run */
}

static void quick_two( void )
{
    quick_two_ran = 1;
}

int main( void )
{
    struct timespec ts;
    max_align_t     ma;

    (void)ma;
    /* max_align_t is at least as aligned as any scalar type */
    if( _Alignof( max_align_t ) < _Alignof( long double ) ) fail( __LINE__ );
    if( _Alignof( max_align_t ) < _Alignof( double ) ) fail( __LINE__ );
    if( _Alignof( max_align_t ) < _Alignof( long long ) ) fail( __LINE__ );

    if( timespec_get( &ts, TIME_UTC ) != TIME_UTC ) fail( __LINE__ );
    if( ts.tv_sec == 0 ) fail( __LINE__ );
    if( timespec_get( &ts, 0 ) != 0 ) fail( __LINE__ );

    atexit( exit_handler );
    at_quick_exit( quick_one );
    at_quick_exit( quick_two );
    quick_exit( 3 );            /* never returns, quick_two exits with 0 */

    _PASS;
}
