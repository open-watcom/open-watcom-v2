#include "fail.h"

/* C99 designated initializers for fields of unnamed struct and union members */

typedef struct { int p; int q; } pq;
typedef struct { struct { int p; }; int z; } pz;
enum { ONE = 1, TWO, THREE };

struct s1 { short a; union { float c; unsigned b; }; };
struct s2 { short a; struct { int p; int q; }; int z; };
struct s3 { char k; struct { short m; union { int u; char v[4]; }; short w; }; int z; };
struct s4 { int f; struct { unsigned b1 : 3; unsigned b2 : 5; }; int g; };
struct s5 { pq; int z; };
struct s6 { short a; pq n; int z; };
struct s7 { struct { int p; int q; }; char k; union { int m; char v[4]; }; int z; };
union  u1 { int i; struct { short x; short y; }; };

static struct s1 a1[] = {
    { .a = 1, .b = 2 },
    { .b = 3, .a = 2 },
    { 7, .b = 4 },
    { .c = 1.5f }
};
static struct s1 a2[2] = { [1].b = 5, [0].a = 6, [0].b = 7 };

static struct s2 b1 = { .z = 4, .q = 3, .p = 2, .a = 1 };
static struct s2 b2 = { .p = 2, 3, 4 };         /* go on inside the member */
static struct s2 b3 = { ONE, TWO, THREE, 4 };   /* plain names, no designators */

static struct s3 c1 = { .z = 5, .w = 4, .u = 3, .m = 2, .k = 1 };
static struct s3 c2 = { .u = 3, 4, 5 };
static struct s3 c3 = { .v[2] = 9, .z = 5 };

static struct s4 d1 = { .g = 4, .b2 = 3, .b1 = 2, .f = 1 };

static struct s5 e1 = { .p = 1, .q = 2, .z = 3 };
static struct s6 e2 = { .n.p = 1, .n.q = 2, .z = 3 };
static struct s7 e3 = { .m = 2, 3, .q = 1, 4 };
static pz e4[2] = { [0].p = 1, [1].p = 2 };

static union u1 f1 = { .y = 2, .x = 1 };

int main( void )
{
    struct s1   g1 = { .b = 3, .a = 2 };

    if( a1[0].a != 1 || a1[0].b != 2 ) fail( __LINE__ );
    if( a1[1].a != 2 || a1[1].b != 3 ) fail( __LINE__ );
    if( a1[2].a != 7 || a1[2].b != 4 ) fail( __LINE__ );
    if( a1[3].a != 0 || a1[3].c != 1.5f ) fail( __LINE__ );
    if( a2[0].a != 6 || a2[0].b != 7 ) fail( __LINE__ );
    if( a2[1].a != 0 || a2[1].b != 5 ) fail( __LINE__ );

    if( b1.a != 1 || b1.p != 2 || b1.q != 3 || b1.z != 4 ) fail( __LINE__ );
    if( b2.a != 0 || b2.p != 2 || b2.q != 3 || b2.z != 4 ) fail( __LINE__ );
    if( b3.a != 1 || b3.p != 2 || b3.q != 3 || b3.z != 4 ) fail( __LINE__ );

    if( c1.k != 1 || c1.m != 2 || c1.u != 3 || c1.w != 4 || c1.z != 5 ) fail( __LINE__ );
    if( c2.k != 0 || c2.m != 0 || c2.u != 3 || c2.w != 4 || c2.z != 5 ) fail( __LINE__ );
    if( c3.v[0] != 0 || c3.v[2] != 9 || c3.w != 0 || c3.z != 5 ) fail( __LINE__ );

    if( d1.f != 1 || d1.b1 != 2 || d1.b2 != 3 || d1.g != 4 ) fail( __LINE__ );

    if( e1.p != 1 || e1.q != 2 || e1.z != 3 ) fail( __LINE__ );
    if( e2.a != 0 || e2.n.p != 1 || e2.n.q != 2 || e2.z != 3 ) fail( __LINE__ );
    if( e3.p != 0 || e3.q != 1 || e3.k != 4 || e3.m != 2 || e3.z != 3 ) fail( __LINE__ );
    if( e4[0].p != 1 || e4[0].z != 0 || e4[1].p != 2 || e4[1].z != 0 ) fail( __LINE__ );

    if( f1.x != 1 || f1.y != 2 ) fail( __LINE__ );

    if( g1.a != 2 || g1.b != 3 ) fail( __LINE__ );
    _PASS;
}
