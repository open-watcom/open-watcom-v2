/* Calls without a prototype are checked at the end of the file. Must report
 * the calls that are left after folding and not crash (issue #935).
 */

int one();
int two();
int late();
double pow();
#pragma intrinsic( pow )

double test_math( double d )
{
    return( pow( 2.5, d ) );
}

int test( int k )
{
    int     r;

    r = ( 5 == 5 ? one( k ) : two( k ) );
    r += ( 5 == 6 ? one( k ) : late( k, k ) );
    for( ; r < k; ( 5 == 5 ? one( r ) : two( r ) ) ) {
        r += ( 1, two( k ) );
    }
    return( r );
}

int late( int );
