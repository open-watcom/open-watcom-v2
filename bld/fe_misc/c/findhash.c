/****************************************************************************
*
*                            Open Watcom Project
*
* Copyright (c) 2002-2026 The Open Watcom Contributors. All Rights Reserved.
*    Portions Copyright (c) 1983-2002 Sybase, Inc. All Rights Reserved.
*
*  ========================================================================
*
*    This file contains Original Code and/or Modifications of Original
*    Code as defined in and that are subject to the Sybase Open Watcom
*    Public License version 1.0 (the 'License'). You may not use this file
*    except in compliance with the License. BY USING THIS FILE YOU AGREE TO
*    ALL TERMS AND CONDITIONS OF THE LICENSE. A copy of the License is
*    provided with the Original Code and Modifications, and is also
*    available at www.sybase.com/developer/opensource.
*
*    The Original Code and all software distributed under the License are
*    distributed on an 'AS IS' basis, WITHOUT WARRANTY OF ANY KIND, EITHER
*    EXPRESS OR IMPLIED, AND SYBASE AND ALL CONTRIBUTORS HEREBY DISCLAIM
*    ALL SUCH WARRANTIES, INCLUDING WITHOUT LIMITATION, ANY WARRANTIES OF
*    MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE, QUIET ENJOYMENT OR
*    NON-INFRINGEMENT. Please see the License for the specific language
*    governing rights and limitations under the License.
*
*  ========================================================================
*
* Description:  Look for a perfect hash function for language keywords.
*
****************************************************************************/


/*
 * Perfect hash generator using the "hash and displace" method.
 *
 * Keywords are split into buckets by the first hash. Starting with the largest
 * bucket, a displacement is searched for each one which moves all its keywords
 * into free slots. Only the displacements are stored.
 *
 * The hash uses only 16-bit additions, shifts and table lookups, so it is cheap
 * on the 8086 too.
 *
 * NB: This code must correspond to kwhash.h!
 */

#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <stdarg.h>
#include "bool.h"


#define MAX_KEYWORDS    2000
#define MAX_HASHSIZE    (2*MAX_KEYWORDS)
#define MAX_BUCKETS     4096
#define MAX_LINE        256
#define MAX_TRIES       20000

#define SEPARATORS      " \t\r\n"

typedef unsigned keyword_type;

typedef struct {
    char        *name;          /* column 1 */
    char        *rest;          /* columns 2 and up, as written in the file */
    unsigned    len;            /* length of name */
} token_type;

typedef enum {
    POS_FRONT,          /* name[index] */
    POS_BACK,           /* name[len - 1 - index] */
    POS_HALF,           /* name[(len >> 1) - index] */
    POS_QUARTER         /* name[len >> 2] */
} pos_type;

static token_type       tokens[MAX_KEYWORDS + 1];
static unsigned         num_args;                   /* additional ones, of the first line */
static const char       *wrong_args;                /* first word which differs */

static struct {
    pos_type    type;
    unsigned    index;
}                       chars[64];
static unsigned         num_chars;
static unsigned         bkt[MAX_KEYWORDS + 1];
static unsigned         base[MAX_KEYWORDS + 1];
static unsigned char    weights[UCHAR_MAX + 1];
static keyword_type     ordered[MAX_HASHSIZE];     /* slot -> keyword, 0 = empty */
static unsigned         disp[MAX_BUCKETS];

static struct {
    keyword_type    head;       /* first keyword of the bucket */
    unsigned        count;
    unsigned        index;
}                       bucket[MAX_BUCKETS];
static keyword_type     chain[MAX_KEYWORDS + 1];

static unsigned         num_keywords;
static unsigned         hashsize;
static unsigned         num_buckets;
static unsigned         bucket_bits;
static unsigned         size_mask;
static unsigned         min_len;
static unsigned         max_len;
static unsigned         extra;
static unsigned long    len_mask;

static struct {
    boolbit     quiet       : 1;    /* no console output req'd */
    boolbit     imperfect   : 1;    /* non-minimal perfect hash function allowed */
    boolbit     mask_hash   : 1;    /* use 2^n table size */
    boolbit     align       : 1;    /* output strings length mod 4 */
    boolbit     tiny        : 1;    /* simple hash for a short list */
} flags;

static FILE     *outfile;
static char     *pick_extension = NULL;
static char     *filename_suffix = NULL;
static char     filename_buffer[12];

void error( char *msg )
/*********************/
{
    fputs( msg, stderr );
    fputc( '\n', stderr );
}

void fatal( char *msg )
/*********************/
{
    error( msg );
    exit( EXIT_FAILURE );
}

void output( char *msg, ... )
/***************************/
{
    va_list args;

    if( flags.quiet ) {
        return;
    }
    va_start( args, msg );
    vprintf( msg, args );
    va_end( args );
}

static int cmptok( const void *_v1, const void *_v2 )
{
    const token_type    *v1 = _v1;
    const token_type    *v2 = _v2;

    return( strcmp( v1->name, v2->name ) );
}

static void sort_tokens( void )
/******************************
 * sort keywords by name, so the output doesn't depend on the input order
 */
{
    keyword_type    i;

    qsort( &tokens[1], num_keywords, sizeof( tokens[0] ), cmptok );
    for( i = 2; i <= num_keywords; ++i ) {
        if( strcmp( tokens[i - 1].name, tokens[i].name ) == 0 ) {
            fprintf( stderr, "duplicate keyword '%s'\n", tokens[i].name );
            exit( EXIT_FAILURE );
        }
    }
}

static const char *arg_end( const char *p )
/******************************************
 * find the comma which ends an argument of a macro, commas inside of
 * parentheses or literals don't count
 */
{
    int         depth;
    char        quote;

    depth = 0;
    quote = '\0';
    for( ; *p != '\0'; ++p ) {
        if( quote != '\0' ) {
            if( *p == '\\' && p[1] != '\0' ) {
                ++p;
            } else if( *p == quote ) {
                quote = '\0';
            }
        } else if( *p == '"' || *p == '\'' ) {
            quote = *p;
        } else if( *p == '(' || *p == '[' || *p == '{' ) {
            ++depth;
        } else if( *p == ')' || *p == ']' || *p == '}' ) {
            --depth;
        } else if( *p == ',' && depth == 0 ) {
            break;
        }
    }
    return( p );
}

static unsigned count_args( const char *p )
{
    unsigned    count;

    if( *p == '\0' )
        return( 0 );
    for( count = 1; *(p = arg_end( p )) != '\0'; ++p ) {
        ++count;
    }
    return( count );
}

static void init_tokens( char **input_file )
{
    char            *check;
    keyword_type    size;
    unsigned        key_len;
    FILE            *fp;
    char            *keyword;
    char            *p;
    unsigned        columns;
    char            line[MAX_LINE];
    char            *rest;
    char            *end;

    min_len = 80;
    max_len = 0;
    size = 1;
    for( ; *input_file != NULL; ++input_file ) {
        check = *input_file;
        if( (check[0] == '/' || check[0] == '-')
          && check[1] != '\0'
          && check[2] == '\0' ) {
            switch( tolower( (unsigned char)check[1] ) ) {
            case 'q':
                flags.quiet = true;
                continue;
            case 'i':
                flags.imperfect = true;
                continue;
            case 'm':
                flags.mask_hash = true;
                continue;
            case 't':
                flags.tiny = true;
                continue;
            case 'a':
                flags.align = true;
                continue;
            case 'e':
            case 's':
                if( input_file[1] == NULL )
                    fatal( "missing option argument" );
                if( tolower( (unsigned char)check[1] ) == 'e' ) {
                    pick_extension = *++input_file;
                } else {
                    filename_suffix = *++input_file;
                }
                continue;
            }
        }
        fp = fopen( *input_file, "r" );
        if( fp == NULL ) {
            fatal( "cannot open keyword file" );
        }
        while( fgets( line, sizeof( line ), fp ) != NULL ) {
            if( strchr( line, '\n' ) == NULL
              && !feof( fp ) ) {
                fatal( "line is too long" );
            }
            if( line[0] == '#' )
                continue;
            keyword = line + strspn( line, SEPARATORS );
            if( *keyword == '\0' )
                continue;
            p = keyword + strcspn( keyword, SEPARATORS );
            if( *p != '\0' )
                *p++ = '\0';
            key_len = (unsigned)strlen( keyword );
            /*
             * the rest of the line is kept as it is, without a comment
             * and trailing white space
             */
            rest = p + strspn( p, SEPARATORS );
            columns = 1;
            end = rest;
            for( p = rest; *p != '\0' && *p != '#'; p += strspn( p, SEPARATORS ) ) {
                p += strcspn( p, SEPARATORS );
                end = p;
                ++columns;
            }
            *end = '\0';
            if( size > MAX_KEYWORDS ) {
                fatal( "too many keywords" );
            }
            if( min_len > key_len ) {
                min_len = key_len;
            }
            if( max_len < key_len ) {
                max_len = key_len;
            }
            if( key_len >= 32 ) {
                fatal( "keyword is too long" );
            }
            len_mask |= ( 1UL << key_len );
            tokens[size].name = strdup( keyword );
            tokens[size].rest = strdup( rest );
            tokens[size].len = key_len;
            if( size == 1 ) {
                num_args = count_args( rest );
            } else if( wrong_args == NULL
              && count_args( rest ) != num_args ) {
                wrong_args = tokens[size].name;
            }
            ++size;
        }
        if( ferror( fp ) ) {
            fatal( "cannot read keyword file" );
        }
        fclose( fp );
    }
    num_keywords = size - 1;
    if( num_keywords == 0 ) {
        fatal( "no keywords" );
    }
    sort_tokens();
    output( "%u keywords min_len=%u max_len=%u\n", num_keywords, min_len, max_len );
}

static unsigned char get_char( keyword_type i, unsigned c )
/**********************************************************
 * must correspond to KW_xxx macros in kwhash.h
 */
{
    unsigned    idx = chars[c].index;

    switch( chars[c].type ) {
    case POS_HALF:
        idx = ( tokens[i].len >> 1 ) - idx;
        break;
    case POS_QUARTER:
        idx = tokens[i].len >> 2;
        break;
    default:
        if( idx >= tokens[i].len )
            idx = tokens[i].len - 1;
        if( chars[c].type == POS_BACK )
            idx = tokens[i].len - 1 - idx;
        break;
    }
    return( (unsigned char)tokens[i].name[idx] );
}

static unsigned count_distinct( void )
{
    keyword_type    i;
    keyword_type    j;
    unsigned        c;
    unsigned        count;

    count = 0;
    for( i = 1; i <= num_keywords; ++i ) {
        for( j = 1; j < i; ++j ) {
            if( tokens[i].len != tokens[j].len )
                continue;
            for( c = 0; c < num_chars; ++c ) {
                if( get_char( i, c ) != get_char( j, c ) ) {
                    break;
                }
            }
            if( c == num_chars ) {
                break;
            }
        }
        if( j == i ) {
            ++count;
        }
    }
    return( count );
}

static bool set_candidate( unsigned c, unsigned k, bool clamped )
/****************************************************************
 * first the positions which are inside of every keyword and so need no test
 * of the length in the parser, then the other ones
 */
{
    static const struct { pos_type type; unsigned index; } safe[] = {
        { POS_FRONT, 0 }, { POS_BACK, 0 }, { POS_HALF, 0 }, { POS_QUARTER, 0 },
        { POS_FRONT, 1 }, { POS_BACK, 1 }, { POS_HALF, 1 }
    };

    if( k < sizeof( safe ) / sizeof( safe[0] ) ) {
        chars[c].type = safe[k].type;
        chars[c].index = safe[k].index;
        /* the last three need two characters at least */
        return( safe[k].index == 0 || min_len >= 2 );
    }
    if( !clamped )
        return( false );
    k -= sizeof( safe ) / sizeof( safe[0] );
    chars[c].type = ( k & 1 ) ? POS_BACK : POS_FRONT;
    chars[c].index = k / 2;
    return( true );
}

static bool select_positions( bool clamped )
/*******************************************
 * greedy selection of character positions, until the length and these
 * characters identify every keyword
 */
{
    unsigned    best_count;
    unsigned    best;
    unsigned    count;
    unsigned    old_count;
    unsigned    k;

    num_chars = 0;
    for( old_count = count_distinct(); old_count < num_keywords; old_count = best_count ) {
        best = 0;
        best_count = old_count;
        ++num_chars;
        for( k = 0; k < 7 + 2 * max_len; ++k ) {
            if( !set_candidate( num_chars - 1, k, clamped ) )
                continue;
            count = count_distinct();
            if( best_count < count ) {
                best_count = count;
                best = k;
            }
        }
        if( best_count == old_count )
            return( false );
        set_candidate( num_chars - 1, best, clamped );
    }
    return( true );
}

static int cmpbucket( const void *_v1, const void *_v2 )
/*******************************************************
 * largest first, index makes the order independent of the qsort() in use
 */
{
    const unsigned  *v1 = _v1;
    const unsigned  *v2 = _v2;

    if( bucket[*v1].count != bucket[*v2].count )
        return( ( bucket[*v1].count < bucket[*v2].count ) ? 1 : -1 );
    return( ( *v1 > *v2 ) ? 1 : -1 );
}

static unsigned reduce( unsigned x )
{
    return( ( x >= hashsize ) ? x - hashsize : x );
}

static bool place_bucket( unsigned b )
{
    unsigned long   d;
    keyword_type    i;
    keyword_type    j;
    unsigned        slot;

    for( d = 0; d <= size_mask; ++d ) {
        for( i = bucket[b].head; i != 0; i = chain[i] ) {
            slot = reduce( ( base[i] + d ) & size_mask );
            if( ordered[slot] != 0 )
                break;
            ordered[slot] = i;
        }
        if( i == 0 ) {
            disp[b] = (unsigned)d;
            return( true );
        }
        /* release the slots taken by this attempt */
        for( j = bucket[b].head; j != i; j = chain[j] ) {
            ordered[reduce( ( base[j] + d ) & size_mask )] = 0;
        }
    }
    return( false );
}

static unsigned next_random( void )
/**********************************
 * own generator, the output must be the same on every host
 */
{
    static unsigned long    state = 1;

    state = ( state * 1103515245UL + 12345UL ) & 0xFFFFFFFFUL;
    return( (unsigned)( state >> 16 ) & 0xFF );
}

static bool try_hash( void )
{
    static unsigned order[MAX_BUCKETS];
    keyword_type    i;
    keyword_type    j;
    unsigned        b;
    unsigned        k;
    unsigned        h;

    for( k = 0; k <= UCHAR_MAX; ++k ) {
        weights[k] = (unsigned char)next_random();
    }
    memset( ordered, 0, sizeof( ordered ) );
    memset( bucket, 0, sizeof( bucket ) );
    memset( disp, 0, sizeof( disp ) );
    for( i = 1; i <= num_keywords; ++i ) {
        /* 16-bit arithmetic of the target */
        b = ( tokens[i].len + 2 * weights[get_char( i, 0 )] ) & ( num_buckets - 1 );
        h = 0;
        for( k = 1; k < num_chars; ++k ) {
            h = ( 2 * h + weights[get_char( i, k )] ) & 0xFFFFU;
        }
        h &= size_mask;
        bkt[i] = b;
        base[i] = h;
        /* two words with equal bucket and base can never be separated */
        for( j = bucket[b].head; j != 0; j = chain[j] ) {
            if( base[j] == h ) {
                return( false );
            }
        }
        chain[i] = bucket[b].head;
        bucket[b].head = i;
        bucket[b].count++;
    }
    for( b = 0; b < num_buckets; ++b ) {
        order[b] = b;
    }
    qsort( order, num_buckets, sizeof( order[0] ), cmpbucket );
    for( b = 0; b < num_buckets; ++b ) {
        if( !place_bucket( order[b] ) ) {
            return( false );
        }
    }
    return( true );
}

static bool hash_search( void )
/******************************
 * the smallest table is tried first, then the smallest displacement table
 */
{
    unsigned    max_size;
    unsigned    first_bits;
    unsigned    i;
    unsigned    tries;

    for( first_bits = 1; (1U << first_bits) < num_keywords / 3; ++first_bits ) {
        /* about three keywords for each bucket */
    }
    hashsize = num_keywords;
    if( flags.mask_hash ) {
        for( hashsize = 1; hashsize < num_keywords; hashsize <<= 1 ) {
            /* 2^n greater than or equal to number of keywords */
        }
    }
    max_size = flags.imperfect ? 2 * num_keywords : hashsize;
    for( ; hashsize <= max_size; ++hashsize ) {
        for( size_mask = 1; size_mask < hashsize; size_mask <<= 1 ) {
            /* 2^n greater than or equal to table size */
        }
        --size_mask;
        for( i = 0; i < 4; ++i ) {
            bucket_bits = first_bits + i;
            num_buckets = 1U << bucket_bits;
            if( num_buckets > MAX_BUCKETS )
                break;
            for( tries = 0; tries < MAX_TRIES; ++tries ) {
                if( try_hash() ) {
                    output( "hash function found: table %u, buckets %u, try %u\n",
                            hashsize, num_buckets, tries );
                    return( true );
                }
            }
        }
        if( flags.mask_hash ) {
            break;
        }
    }
    return( false );
}

static char *get_gh_filename( const char *name )
{
    size_t      len1 = strlen( name );

    if( len1 > 8 ) {
        len1 = 8;
    }
    memcpy( filename_buffer, name, len1 );
    filename_buffer[len1] = '\0';
    if( filename_suffix != NULL ) {
        size_t  len2 = strlen( filename_suffix );

        if( len2 > 7 ) {
            len2 = 7;
        }
        if( 8 - len2 < len1 ) {
            len1 = 8 - len2;
        }
        memcpy( filename_buffer + len1, filename_suffix, len2 );
        filename_buffer[len1 + len2] = '\0';
    }
    strcat( filename_buffer, ".gh" );
    return( filename_buffer );
}

static void open_output( const char *name )
{
    outfile = fopen( get_gh_filename( name ), "w" );
    if( outfile == NULL ) {
        fatal( "cannot create output file" );
    }
}

static void dump_position( unsigned c )
{
    static const char   *const names[] = {
        "FRONT",
        "BACK",
        "HALF",
        "QUARTER"
    };

    fprintf( outfile, "KW_%s( %u )", names[chars[c].type], chars[c].index );
}

static void dump_hash_defs( void )
{
    unsigned    i;
    int         c;

    open_output( "weights" );
    fprintf( outfile, "#define KEYWORD_HASH  %u\n", hashsize );
    fprintf( outfile, "#define LEN_MAX       %u\n", max_len );
    fprintf( outfile, "#define LEN_MIN       %u\n", min_len );
    fprintf( outfile, "#define LEN_MASK      0x%lx\n", len_mask );
    fprintf( outfile, "#define KEYWORD_HASH_BMASK    %u\n", num_buckets - 1 );
    fprintf( outfile, "#define KEYWORD_HASH_SMASK    %u\n", size_mask );
    fprintf( outfile, "#define KEYWORD_HASH_DTYPE    unsigned %s\n", ( size_mask <= 255 ) ? "char" : "short" );
    fprintf( outfile, "#define KEYWORD_HASH_B        " );
    dump_position( 0 );
    fprintf( outfile, "\n#define KEYWORD_HASH_CHARS" );
    for( i = 1; i < num_chars; ++i ) {
        fprintf( outfile, " KW_ADD( " );
        dump_position( i );
        fprintf( outfile, " )" );
    }
    fprintf( outfile, "\n" );
    fprintf( outfile, "#define KEYWORD_HASH_DISP { \\\n" );
    for( i = 0; i < num_buckets; ++i ) {
        fprintf( outfile, " %5u,%s", disp[i], ( i % 10 == 9 ) ? " \\\n" : "" );
    }
    fprintf( outfile, " }\n\n" );
    for( c = '0'; c <= 'z'; ++c ) {
        if( isalnum( c ) ) {
            fprintf( outfile, "#define W_%c     %u\n", c, weights[c] );
        }
    }
    fprintf( outfile, "#define W_00h     %u\n", weights[0] );
    fprintf( outfile, "#define W_DOLLAR     %u\n", weights['$'] );
    fprintf( outfile, "#define W_BACK_QUOTE     %u\n", weights['`'] );
    fprintf( outfile, "#define W__     %u\n", weights['_'] );
    fprintf( outfile, "#define W_UNKNOWN     0\n" );
    fclose( outfile );
}

static unsigned dump_token_name( keyword_type k )
/***********************************************/
{
    char        *tok;
    unsigned    j;
    unsigned    len;
    char        buff[32];

    if( k == 0 ) {
        len = sprintf( buff, "__EXTRA%03u", extra );
        tok = buff;
    } else {
        len = tokens[k].len;
        tok = tokens[k].name;
    }
    fputs( "T_", outfile );
    for( j = 0; j < len; ++j ) {
        fputc( toupper( (unsigned char)tok[j] ), outfile );
    }
    return( j + 2 );        /* number of characters written */
}

static void dump_n_blanks( int len )
/*************************/
{
    if( len <= 0 ) {
        fputc( ' ', outfile );
        return;
    }
    for( ; len != 0; --len ) {
        fputc( ' ', outfile );
    }
}

static unsigned dump_string( char *s )
/*****************************/
{
    unsigned    b;
    unsigned    len;

    fputc( '"', outfile );
    len = 1;
    b = 1;
    while( *s ) {
        fputc( *s, outfile );
        ++b;
        ++len;
        ++s;
    }
    if( flags.align ) {
        while( b % 4 ) {
            fputc( '\\', outfile );
            fputc( '0', outfile );
            len += 2;
            ++b;
        }
    }
    fputc( '"', outfile );
    ++len;
    return( len );
}

static bool is_template( const char *text )
{
    const char  *p;

    if( text == NULL )
        return( false );
    for( p = strchr( text, '{' ); p != NULL; p = strchr( p + 1, '{' ) ) {
        if( (p[1] >= '1' && p[1] <= '9' && p[2] == '}')
          || strncmp( p, "{token}", 7 ) == 0
          || strncmp( p, "{name}", 6 ) == 0
          || strncmp( p, "{index}", 7 ) == 0 ) {
            return( true );
        }
    }
    return( false );
}

static void dump_column( unsigned ord, unsigned column )
/*******************************************************
 * column 1 is the word itself, the other ones are the whole arguments of
 * rest, an empty position has 0 in them
 */
{
    const char  *p;
    const char  *end;
    unsigned    i;

    if( column > num_args + 1 )
        fatal( "-e: no such column in the keyword file" );
    if( column == 1 ) {
        if( ord == 0 ) {
            fprintf( outfile, "???%02u", extra );
        } else {
            fputs( tokens[ord].name, outfile );
        }
    } else if( ord == 0 ) {
        fputc( '0', outfile );
    } else {
        p = tokens[ord].rest;
        for( i = 2; i < column; ++i ) {
            p = arg_end( p ) + 1;
        }
        p += strspn( p, SEPARATORS );
        for( end = arg_end( p ); end > p && isspace( (unsigned char)end[-1] ); --end ) {
            /* trailing white space isn't a part of the argument */
        }
        fprintf( outfile, "%.*s", (int)( end - p ), p );
    }
}

static void dump_template( unsigned slot )
/*****************************************
 * -e text is the whole line, unknown {...} are copied as they are
 */
{
    const char  *p;
    unsigned    ord;
    char        empty[16];

    ord = ordered[slot];
    extra = slot;
    sprintf( empty, "???%02u", slot );
    for( p = pick_extension; *p != '\0'; ) {
        if( p[0] == '{' && p[1] >= '1' && p[1] <= '9' && p[2] == '}' ) {
            dump_column( ord, p[1] - '0' );
            p += 3;
        } else if( strncmp( p, "{token}", 7 ) == 0 ) {
            dump_token_name( ord );
            p += 7;
        } else if( strncmp( p, "{name}", 6 ) == 0 ) {
            dump_string( ( ord == 0 ) ? empty : tokens[ord].name );
            p += 6;
        } else if( strncmp( p, "{index}", 7 ) == 0 ) {
            fprintf( outfile, "%u", slot );
            p += 7;
        } else {
            fputc( *p++, outfile );
        }
    }
    fputc( '\n', outfile );
}

static void dump_hash( void )
/***************************/
{
    keyword_type    i;
    unsigned        j;
    unsigned        ord;
    unsigned        k;

    if( wrong_args != NULL ) {
        fprintf( stderr, "'%s' has a different number of arguments\n", wrong_args );
        exit( EXIT_FAILURE );
    }
    open_output( "keywords" );
    extra = 0;
    for( i = 0; i < hashsize; ++i ) {
        if( is_template( pick_extension ) ) {
            dump_template( i );
            continue;
        }
        ord = ordered[i];
        fputs( "pick( ", outfile );
        if( ord == 0 ) {
            dump_token_name( 0 );
            fprintf( outfile, ",\"???%02u\"", extra );
            ++extra;
            /* the same number of arguments as for a word */
            for( j = 0; j < num_args; ++j ) {
                fputs( ",0", outfile );
            }
        } else {
            j = dump_token_name( ord );
            ++extra;
            fputc( ',', outfile );
            dump_n_blanks( 17 - j );
            k = dump_string( tokens[ord].name ) - 2;
            if( num_args > 0 ) {
                fputc( ',', outfile );
                dump_n_blanks( 15 - k );
                fputs( tokens[ord].rest, outfile );
            }
        }
        if( pick_extension != NULL ) {
            fprintf( outfile, " %s", pick_extension );
        }
        fprintf( outfile, " )\n" );
    }
    fclose( outfile );
}

/*
 * -t: simple hash for a short list of words
 *
 *      len + weight[name[i]] * scale1 + weight[name[len - 1 - j]] * scale2
 *
 * The positions are inside of every word. The weights are found by
 * backtracking, the letters used most often come first.
 */
#define TINY_MAX_WORDS  64
#define TINY_MAX_NODES  200000UL    /* search steps, not bytes */

static unsigned         tiny_first;
static unsigned         tiny_last;
static unsigned         tiny_scale1;
static unsigned         tiny_scale2;
static unsigned         tiny_mask;
static unsigned         tiny_weight[UCHAR_MAX + 1];
static unsigned char    tiny_letter[2 * TINY_MAX_WORDS];    /* in search order */
static unsigned         tiny_count;                         /* number of letters */
static unsigned         tiny_level[UCHAR_MAX + 1];          /* position in that order */
static unsigned long    tiny_nodes;

static unsigned char tiny_c1( keyword_type i )
{
    return( (unsigned char)tokens[i].name[tiny_first] );
}

static unsigned char tiny_c2( keyword_type i )
{
    return( (unsigned char)tokens[i].name[tokens[i].len - 1 - tiny_last] );
}

static bool tiny_search( unsigned level )
/****************************************
 * assign a weight to one more letter, then place the words which are
 * complete now
 */
{
    unsigned        w;
    unsigned        slot;
    keyword_type    i;
    bool            ok;
    unsigned        c;

    if( level == tiny_count )
        return( true );
    c = tiny_letter[level];
    for( w = 0; w <= tiny_mask; ++w ) {
        if( ++tiny_nodes > TINY_MAX_NODES )
            break;
        tiny_weight[c] = w;
        ok = true;
        for( i = 1; i <= num_keywords; ++i ) {
            unsigned        l1 = tiny_level[tiny_c1( i )];
            unsigned        l2 = tiny_level[tiny_c2( i )];

            if( ( ( l1 > l2 ) ? l1 : l2 ) != level )
                continue;
            slot = reduce( ( tokens[i].len + tiny_scale1 * tiny_weight[tiny_c1( i )]
                                    + tiny_scale2 * tiny_weight[tiny_c2( i )] ) & tiny_mask );
            if( ordered[slot] != 0 ) {
                ok = false;
                break;
            }
            ordered[slot] = i;
        }
        if( ok
          && tiny_search( level + 1 ) )
            return( true );
        /* release the positions taken by this letter */
        for( slot = 0; slot < hashsize; ++slot ) {
            i = ordered[slot];
            if( i != 0
              && ( tiny_level[tiny_c1( i )] == level || tiny_level[tiny_c2( i )] == level )
              && tiny_level[tiny_c1( i )] <= level && tiny_level[tiny_c2( i )] <= level ) {
                ordered[slot] = 0;
            }
        }
    }
    tiny_weight[c] = 0;
    return( false );
}

static bool tiny_try( void )
{
    static unsigned freq[UCHAR_MAX + 1];
    keyword_type    i;
    keyword_type    j;
    unsigned        c;
    unsigned        best;

    /* two words with the same length and letters can't be separated */
    for( i = 1; i <= num_keywords; ++i ) {
        for( j = 1; j < i; ++j ) {
            if( tokens[i].len == tokens[j].len
              && ( ( tiny_c1( i ) == tiny_c1( j ) && tiny_c2( i ) == tiny_c2( j ) )
              || ( tiny_scale1 == tiny_scale2
                && tiny_c1( i ) == tiny_c2( j ) && tiny_c2( i ) == tiny_c1( j ) ) ) ) {
                return( false );
            }
        }
    }
    memset( freq, 0, sizeof( freq ) );
    for( i = 1; i <= num_keywords; ++i ) {
        freq[tiny_c1( i )]++;
        freq[tiny_c2( i )]++;
    }
    for( tiny_count = 0; ; ++tiny_count ) {
        best = 0;
        for( c = 1; c <= UCHAR_MAX; ++c ) {
            if( freq[c] > freq[best] ) {
                best = c;
            }
        }
        if( freq[best] == 0 )
            break;
        tiny_letter[tiny_count] = (unsigned char)best;
        tiny_level[best] = tiny_count;
        freq[best] = 0;
    }
    memset( ordered, 0, sizeof( ordered ) );
    memset( tiny_weight, 0, sizeof( tiny_weight ) );
    tiny_nodes = 0;
    return( tiny_search( 0 ) );
}

static bool tiny_hash_search( void )
{
    static const unsigned   scales[][2] = { { 1, 1 }, { 2, 1 }, { 1, 2 } };
    unsigned                max_size;
    unsigned                k;

    if( num_keywords > TINY_MAX_WORDS ) {
        fatal( "-t: the list is too long" );
    }
    hashsize = num_keywords;
    for( tiny_mask = 1; tiny_mask < hashsize; tiny_mask <<= 1 ) {
        /* 2^n greater than or equal to table size */
    }
    if( flags.mask_hash )
        hashsize = tiny_mask;
    max_size = flags.imperfect ? 2 * num_keywords : hashsize;
    for( ; hashsize <= max_size; ++hashsize ) {
        for( tiny_mask = 1; tiny_mask < hashsize; tiny_mask <<= 1 ) {
            /* 2^n greater than or equal to table size */
        }
        --tiny_mask;
        for( k = 0; k < 3; ++k ) {
            tiny_scale1 = scales[k][0];
            tiny_scale2 = scales[k][1];
            for( tiny_first = 0; tiny_first < min_len; ++tiny_first ) {
                for( tiny_last = 0; tiny_last < min_len; ++tiny_last ) {
                    if( tiny_try() ) {
                        output( "hash function found: table %u\n", hashsize );
                        return( true );
                    }
                }
            }
        }
        if( flags.mask_hash ) {
            break;
        }
    }
    return( false );
}

static void dump_tiny( void )
/****************************
 * a short weight table and a specialized function
 */
{
    const char  *suffix;
    unsigned    min_char;
    unsigned    max_char;
    unsigned    c;
    unsigned    k;

    min_char = UCHAR_MAX;
    max_char = 0;
    for( k = 0; k < tiny_count; ++k ) {
        c = tiny_letter[k];
        if( tiny_weight[c] != 0 ) {
            if( min_char > c )
                min_char = c;
            if( max_char < c ) {
                max_char = c;
            }
        }
    }
    if( min_char > max_char )
        min_char = max_char = tiny_letter[0];
    suffix = ( filename_suffix != NULL ) ? filename_suffix : "";
    open_output( "tiny" );
    fprintf( outfile, "/*\n * generated by findhash, don't edit\n *\n" );
    fprintf( outfile, " * the result is less than %u, compare the name with the word there\n */\n", hashsize );
    fprintf( outfile, "static unsigned keyword_hash%s( const char *name, size_t len )\n{\n", suffix );
    fprintf( outfile, "    static const unsigned char weights[] = {     /* '%c' to '%c' */\n       ", min_char, max_char );
    for( c = min_char; c <= max_char; ++c ) {
        fprintf( outfile, " %3u,%s", tiny_weight[c], ( ( c - min_char ) % 10 == 9 && c != max_char ) ? "\n       " : "" );
    }
    fprintf( outfile, "\n    };\n    unsigned    hash;\n    unsigned    c;\n\n" );
    fprintf( outfile, "    if( len < %u\n      || len > %u )\n        return( 0 );\n", min_len, max_len );
    fprintf( outfile, "    hash = (unsigned)len;\n" );
    for( k = 0; k < 2; ++k ) {
        if( k == 0 ) {
            fprintf( outfile, "    c = (unsigned char)name[%u] - '%c';\n", tiny_first, min_char );
        } else {
            fprintf( outfile, "    c = (unsigned char)name[len - %u] - '%c';\n", tiny_last + 1, min_char );
        }
        fprintf( outfile, "    if( c <= %u )\n", max_char - min_char );
        if( ( k == 0 ? tiny_scale1 : tiny_scale2 ) == 1 ) {
            fprintf( outfile, "        hash += weights[c];\n" );
        } else {
            fprintf( outfile, "        hash += weights[c] << 1;\n" );
        }
    }
    fprintf( outfile, "    hash &= %u;\n", tiny_mask );
    if( tiny_mask + 1 != hashsize ) {
        fprintf( outfile, "    if( hash >= %u )\n        hash -= %u;\n", hashsize, hashsize );
    }
    fprintf( outfile, "    return( hash );\n}\n" );
    fclose( outfile );
}

int main( int argc, char **argv )
{
    if( argc == 1 ) {
        error( "usage: findhash [-a] [-q] [-i] [-m] [-t] [-e \"text\"] [-s \"name suffix\"] <keyword_file> ..." );
        error( "-a: output aligned strings" );
        error( "-e \"text\": pick macro extension text, or the whole line if it" );
        error( "           contains {1} to {9} (input columns), {token}, {name} or {index}" );
        error( "-i: allow imperfect hash functions" );
        error( "-m: force 2^n table size" );
        error( "-q: quiet mode" );
        error( "-s \"suffix\": file name suffix" );
        error( "-t: short list, generate weight table and hash function (tiny.gh)" );
        fatal( "" );
    }
    init_tokens( &argv[1] );
    if( flags.tiny ) {
        if( !tiny_hash_search() ) {
            fatal( "cannot find a hash function" );
        }
        dump_tiny();
        dump_hash();
        return( EXIT_SUCCESS );
    }
    if( !select_positions( false ) ) {
        select_positions( true );
    }
    if( num_chars == 0 ) {
        set_candidate( 0, 0, false );
        num_chars = 1;
    }
    if( !hash_search() ) {
        fatal( "cannot find a hash function" );
    }
    dump_hash_defs();
    dump_hash();
    return( EXIT_SUCCESS );
}
