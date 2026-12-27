#include "fail.h"

/* unnamed members and non-constant initializers for automatic variables */

struct s1 { union { unsigned all; struct { char r; char g; char b; char k; }; }; };
struct s2 { short a; union { unsigned b; float c; }; int z; };

int one = 1;
int two = 2;
int three = 3;

int main( void )
{
    struct s1   x = { .r = one, .g = two, .b = three, .k = 4 };
    struct s2   y = { one, two, three };

    if( x.r != 1 || x.g != 2 || x.b != 3 || x.k != 4 ) fail( __LINE__ );
    if( y.a != 1 || y.b != 2 || y.z != 3 ) fail( __LINE__ );
    _PASS;
}
