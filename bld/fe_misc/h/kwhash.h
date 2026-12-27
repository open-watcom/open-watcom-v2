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
* Description:  Keyword hash function; must correspond to findhash.c.
*
****************************************************************************/


#ifdef IGNORE_CASE
    #define KW_CHAR( c )    (unsigned char)tolower( (unsigned char)(c) )
#else
    #define KW_CHAR( c )    (unsigned char)(c)
#endif
/* positions beyond a short word are clamped to its other end */
#define KW_FRONT( i )   name[( len > (i) ) ? (i) : len - 1]
#define KW_BACK( i )    name[( len > (i) ) ? len - 1 - (i) : 0]
/* these are always inside of the word */
#define KW_HALF( i )    name[(len >> 1) - (i)]
#define KW_QUARTER( i ) name[len >> 2]
#define KW_ADD( c )     slot = (slot << 1) + weights[KW_CHAR( c )];

/*
 * Only 16-bit additions, shifts and table lookups, no multiplication and no
 * division. The result is always less than KEYWORD_HASH, the caller must
 * compare the name with the keyword at that position.
 */
static unsigned keyword_hash( const char *name, const unsigned char *weights, size_t len )
{
    static const KEYWORD_HASH_DTYPE disp[KEYWORD_HASH_BMASK + 1] = KEYWORD_HASH_DISP;
    unsigned                        bucket;
    unsigned                        slot;

    /* cheap rejection, this also guarantees len > 0 */
    if( len < LEN_MIN
      || len > LEN_MAX )
        return( 0 );
    bucket = (unsigned)( len + ( weights[KW_CHAR( KEYWORD_HASH_B )] << 1 ) ) & KEYWORD_HASH_BMASK;
    slot = 0;
    KEYWORD_HASH_CHARS
    slot = ( slot + disp[bucket] ) & KEYWORD_HASH_SMASK;
    if( slot >= KEYWORD_HASH )
        slot -= KEYWORD_HASH;
    return( slot );
}
