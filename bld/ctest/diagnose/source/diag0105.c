/*
 * C11 _Static_assert, _Generic and _Thread_local diagnostics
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

_Thread_local int tl_func( void );
typedef _Thread_local int tl_typedef;
struct T { _Thread_local int x; };
void tl_parm( _Thread_local int x );

_Thread_local int tl_var;
extern int tl_var;

int pln_var;
extern _Thread_local int pln_var;

int main( void )
{
    _Static_assert( 0, "in function" );
    return( 0 );
}
