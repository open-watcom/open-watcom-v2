#include "fail.h"
#include <assert.h>
#include <string.h>

/*
 * C11 language features: _Static_assert, _Generic, _Alignof,
 * and _Thread_local (only on targets where the C library supports
 * thread-local storage).
 */

/* _Static_assert at file scope */
_Static_assert( sizeof( char ) == 1, "char is one byte" );

/* assert.h provides the static_assert macro for C11 */
static_assert( sizeof( int ) >= 2, "int is at least two bytes" );

struct S {
    int     i;
    /* _Static_assert inside a struct declaration list */
    _Static_assert( sizeof( int ) >= 2, "int is at least two bytes" );
    char    c;
    /* _Static_assert as the last member */
    _Static_assert( sizeof( int ) >= 2, "last member" );
};

#define TYPE_NAME( x ) _Generic( (x), \
    int:        "int", \
    long:       "long", \
    double:     "double", \
    char *:     "char *", \
    default:    "other" )

/* types are matched exactly, not just where they can be converted */
_Static_assert( _Generic( (short)1, short: 1, int: 2, default: 3 ) == 1, "short" );
_Static_assert( _Generic( (long)1, long: 1, int: 2, default: 3 ) == 1, "long" );
_Static_assert( _Generic( (float)1, float: 1, double: 2, default: 3 ) == 1, "float" );
_Static_assert( _Generic( (const int *)0, int *: 1, default: 2 ) == 2, "pointer qualifiers" );

/* basic selection */
static int gen_int = _Generic( 1, int: 1, default: 0 );
static int gen_long = _Generic( 1L, int: 10, long: 2, default: 0 );
static int gen_double = _Generic( 1.0, int: 10, double: 3, default: 0 );
static int gen_default = _Generic( 1.0f, int: 10, double: 20, default: 4 );

static int side_effects;

static int bump( void )
{
    ++side_effects;
    return( 0 );
}

static int three( void )
{
    return( 3 );
}

#if defined( __NT__ ) || defined( _WIN32 )
/* thread-local data needs runtime support from the C library */
_Thread_local int tls_counter = 5;
static _Thread_local int tls_static;

static int bump_tls( void )
{
    ++tls_static;
    return( ++tls_counter );
}
#endif

int main( void )
{
    int x;

    /* _Static_assert at block scope, after a statement */
    x = 1;
    ++x;
    _Static_assert( sizeof( x ) == sizeof( int ), "block scope" );

    if( gen_int != 1 ) fail( __LINE__ );
    if( gen_long != 2 ) fail( __LINE__ );
    if( gen_double != 3 ) fail( __LINE__ );
    if( gen_default != 4 ) fail( __LINE__ );

    if( strcmp( TYPE_NAME( 1 ), "int" ) != 0 ) fail( __LINE__ );
    if( strcmp( TYPE_NAME( 1L ), "long" ) != 0 ) fail( __LINE__ );
    if( strcmp( TYPE_NAME( 1.0 ), "double" ) != 0 ) fail( __LINE__ );
    if( strcmp( TYPE_NAME( 1.0f ), "other" ) != 0 ) fail( __LINE__ );

    /* array decays to pointer for the controlling expression */
    if( strcmp( TYPE_NAME( "abc" ), "char *" ) != 0 ) fail( __LINE__ );

    /* the controlling expression is not evaluated */
    side_effects = 0;
    if( _Generic( bump(), int: 10, default: 20 ) != 10 ) fail( __LINE__ );
    if( side_effects != 0 ) fail( __LINE__ );

    /* the unselected associations are not evaluated */
    side_effects = 0;
    if( _Generic( 0, int: 5, default: bump() ) != 5 ) fail( __LINE__ );
    if( side_effects != 0 ) fail( __LINE__ );

    /* _Alignof */
    if( _Alignof( char ) != 1 ) fail( __LINE__ );
    if( _Alignof( int ) != sizeof( int ) ) fail( __LINE__ );
    if( _Alignof( struct S ) != _Alignof( int ) ) fail( __LINE__ );
    if( _Alignof( int[3] ) != _Alignof( int ) ) fail( __LINE__ );

    /* _Static_assert in the init clause of a for statement */
    for( _Static_assert( 1, "for init" ); x < 3; ++x )
        ;

    /* _Generic can be used in a constant expression */
    switch( three() ) {
    case _Generic( 1, int: 3, default: 0 ):
        break;
    default:
        fail( __LINE__ );
        break;
    }

#if defined( __NT__ ) || defined( _WIN32 )
    if( bump_tls() != 6 ) fail( __LINE__ );
    if( bump_tls() != 7 ) fail( __LINE__ );
    if( tls_counter != 7 ) fail( __LINE__ );
    if( tls_static != 2 ) fail( __LINE__ );
#endif

    _PASS;
}
