/*
 * C11 _Static_assert and _Generic diagnostics
 */

_Static_assert( 0, "static assertion" );

struct S {
    int a;
    _Static_assert( 1 == 0, "inside struct" );
    int b;
};

int g1 = _Generic( 1.0f, int: 1 );
int g2 = _Generic( 1, int: 1, signed int: 2 );
int g3 = _Generic( 1, default: 1, default: 2 );
int g4 = _Generic( 1, void: 1, default: 0 );

int main( void )
{
    _Static_assert( 0, "in function" );
    return( 0 );
}
