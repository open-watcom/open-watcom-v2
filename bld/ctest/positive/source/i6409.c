#include "fail.h"

/* The carry or borrow from each low word belongs to its own high word. */
typedef unsigned __int64 u64;

u64 add_twice( u64 v )
{
    return( v + 1 + 1 );
}

u64 sub_twice( u64 v )
{
    return( v - 1 - 1 );
}

int main( void )
{
    u64 (* volatile add)( u64 ) = add_twice;
    u64 (* volatile sub)( u64 ) = sub_twice;

    if( add( 0xffff ) != 0x10001 ) _fail;
    if( add( 0xffffffffUL ) != 0x100000001ui64 ) _fail;
    if( add( (u64)-1 ) != 1 ) _fail;
    if( sub( 0 ) != (u64)-2 ) _fail;
    if( sub( 0x100000000ui64 ) != 0xfffffffeUL ) _fail;
    _PASS;
}
