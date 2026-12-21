#include "fail.h"

/*
 * C11: anonymous structure and union members are standard
 * (test compiled with -za, i.e. extensions disabled)
 */

struct S {
    int     a;
    union {
        int     b;
        float   c;
    };
    struct {
        short   d;
    };
};

int main( void )
{
    struct S    s;

    s.a = 1;
    s.b = 2;
    s.d = 3;
    if( s.a != 1 ) fail( __LINE__ );
    if( s.b != 2 ) fail( __LINE__ );
    if( s.d != 3 ) fail( __LINE__ );
    _PASS;
}
