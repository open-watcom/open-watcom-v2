#include "fail.h"

/*
 * C11: u8"", u"", U"" string literals and u'', U'' character constants
 */

static const char           *u8s = u8"xyz";
static const unsigned short *us = u"xyz";
static const unsigned int   *Us = U"xyz";

/* identifiers starting with u or U are not affected */
static int u8 = 8;
static int U8 = 9;
static int u = 1;
static int U = 2;

int main( void )
{
    if( sizeof( u8"abc" ) != 4 ) fail( __LINE__ );
    if( sizeof( u"abc" ) != 4 * sizeof( unsigned short ) ) fail( __LINE__ );
    if( sizeof( U"abc" ) != 4 * sizeof( unsigned int ) ) fail( __LINE__ );

    if( u'a' != 'a' ) fail( __LINE__ );
    if( U'a' != 'a' ) fail( __LINE__ );
    if( U'\x1234' != 0x1234 ) fail( __LINE__ );
    /* universal character names */
    if( u'\u0567' != 0x0567 ) fail( __LINE__ );
    if( U'\U0001F600' != 0x1F600 ) fail( __LINE__ );
    if( u"\u0567"[0] != 0x0567 ) fail( __LINE__ );
    if( U"\u0123"[0] != 0x0123 ) fail( __LINE__ );

    if( u8s[1] != 'y' ) fail( __LINE__ );
    if( us[1] != 'y' ) fail( __LINE__ );
    if( Us[1] != 'y' ) fail( __LINE__ );

    /* adjacent literals are concatenated, a narrow one becomes wide */
    if( sizeof( u"ab" "cd" ) != sizeof( u"abcd" ) ) fail( __LINE__ );
    if( sizeof( U"ab" U"cd" ) != sizeof( U"abcd" ) ) fail( __LINE__ );
    if( ( u"ab" "cd" )[3] != 'd' ) fail( __LINE__ );

    if( u8 + U8 + u + U != 20 ) fail( __LINE__ );

    _PASS;
}
