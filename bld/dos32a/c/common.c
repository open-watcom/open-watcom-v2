#include <ctype.h>
#include <string.h>
#include "common.h"

bool opt_equals( const char *arg, const char *name )
{
    while( *arg != '\0' && *name != '\0' ) {
        if( tolower( (unsigned char)*arg ) != tolower( (unsigned char)*name ) ) {
            return( false );
        }
        ++arg;
        ++name;
    }
    return( *arg == '\0' && *name == '\0' );
}

bool opt_equals_value( const char **arg, const char *prefix )
{
    while( *prefix != '\0' ) {
        if( tolower( (unsigned char)**arg ) != tolower( (unsigned char)*prefix ) ) {
            return( false );
        }
        (*arg)++;
        ++prefix;
    }
    return( true );
}
