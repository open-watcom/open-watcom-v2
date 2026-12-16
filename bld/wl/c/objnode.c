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
* Description:  WHEN YOU FIGURE OUT WHAT THIS FILE DOES, PLEASE
*               DESCRIBE IT HERE!
*
****************************************************************************/


/*
 *  OBJNODE:   "node" management routines
 *
 */

#include <string.h>
#include "linkstd.h"
#include "distrib.h"
#include "wcomdef.h"
#include "strtab.h"
#include "carve.h"
#include "permdata.h"
#include "objnode.h"


#define GRP_NODES_INITIAL      256
#define GRP_NODES_INCREMENT    256
#define SEG_NODES_INITIAL      256
#define SEG_NODES_INCREMENT    256
#define EXT_NODES_INITIAL      256
#define EXT_NODES_INCREMENT    256
#define NAME_NODES_INITIAL     256
#define NAME_NODES_INCREMENT   256

typedef bool fn3( void *, void * );

nodearray           ExtNodes;   // obj file import list
nodearray           SegNodes;   // obj file segment list
nodearray           GrpNodes;   // obj file group list
nodearray           NameNodes;  // obj file lname list

static void InitNodeArray( nodearray *nodes, size_t size, node_index initial, node_index increment )
/**************************************************************************************************/
{
    nodes->num = 0;
    nodes->capacity = initial;
    nodes->increment = increment;
    nodes->elsize = size;
    size *= nodes->capacity;
    nodes->array = MemAllocSafe( size );
    memset( nodes->array, 0, size );
}

void InitNodes( void )
/*********************
 * nitialize the node array structures.
 */
{
    InitNodeArray( &GrpNodes,  sizeof( grpnode ), GRP_NODES_INITIAL, GRP_NODES_INCREMENT );
    InitNodeArray( &SegNodes,  sizeof( segnode ), SEG_NODES_INITIAL, SEG_NODES_INCREMENT );
    InitNodeArray( &ExtNodes,  sizeof( extnode ), EXT_NODES_INITIAL, EXT_NODES_INCREMENT );
    InitNodeArray( &NameNodes,  sizeof( list_of_names * ), NAME_NODES_INITIAL, NAME_NODES_INCREMENT );
}

static void BurnNodeArray( nodearray *list )
/******************************************/
{
    MemFree( list->array );
    memset( list, 0, sizeof( *list ) );
}

void BurnNodes( void )
/********************/
{
    BurnNodeArray( &GrpNodes );
    BurnNodeArray( &SegNodes );
    BurnNodeArray( &ExtNodes );
    BurnNodeArray( &NameNodes );
}

static void GrowNodeArray( nodearray *list, node_index needed )
/*************************************************************/
{
    node_index  capacity;
    size_t      old_size;
    size_t      new_size;

    capacity = list->capacity + ( ( needed - list->capacity - 1 ) / list->increment + 1 ) * list->increment;
    old_size = (size_t)list->capacity * list->elsize;
    new_size = (size_t)capacity * list->elsize;
    list->array = MemReallocSafe( list->array, new_size );
    memset( list->array + old_size, 0, new_size - old_size );
    list->capacity = capacity;
}

node_index AllocNode( nodearray *list )
/*************************************/
{
    if( list->num == list->capacity ) {
        GrowNodeArray( list, list->num + 1 );
    }
    list->num++;
    return( list->num );
}

node_index AllocNodeIdx( nodearray *list, node_index index )
/**********************************************************/
{
    if( list->num < index ) {
        if( index > list->capacity ) {
            GrowNodeArray( list, index );
        }
        list->num = index;
    }
    return( index );
}

mod_entry *NewModEntry( void )
/****************************/
/* Allocate a new object file entry structure and initialize it */
{
    mod_entry           *entry;

    entry = CarveZeroAlloc( CarveModEntry );
#ifdef _EXE
    if( LinkFlags & LF_STRIP_CODE ) {
        InitArcList( entry );
    }
#endif
    return( entry );
}

void FreeModEntry( mod_entry *mod )
/*********************************/
{
    CarveFree( CarveModEntry, mod );
}

void FreeNodes( nodearray *nodes )
/********************************/
{
    memset( nodes->array, 0, (size_t)nodes->capacity * nodes->elsize );
    nodes->num = 0;
}

static void ReleaseNamelist( void *node, void *cookie )
/*****************************************************/
{
    /* unused parameters */ (void)cookie;

    MemFree( *((void **)node) );
}

void IterateNodelist( nodearray *list, fn1 *fn, void *cookie )
/************************************************************/
{
    node_index  index;

    for( index = 1; index <= list->num; index++ ) {
        fn( list->array + ( (size_t)( index - 1 ) * list->elsize ), cookie );
    }
}

void IterateNodeIndices( nodearray *list, fn2 *fn, void *cookie )
/***************************************************************/
{
    node_index  index;

    for( index = 1; index <= list->num; index++ ) {
        fn( index, cookie );
    }
}

void ReleaseNames( void )
/************************
 * Free list of names.
 */
{
    IterateNodelist( &NameNodes, ReleaseNamelist, NULL );
    FreeNodes( &NameNodes );
}

static void CollapseLazy( void *node, void *cookie )
/**************************************************/
{
    extnode     *curr;

    /* unused parameters */ (void)cookie;

    curr = node;
    if( IS_SYM_A_REF( curr->entry ) && !curr->isweak ) {
        ClearSymUnion( curr->entry );
        SET_SYM_TYPE( curr->entry, SYM_REGULAR );
        if( LinkState & LS_SEARCHING_LIBRARIES ) {
            curr->entry->info &= ~SYM_CHECKED;
            LinkState |= LS_LIBRARIES_ADDED;    // force another pass thru libs
        }
    }
}

void CollapseLazyExtdefs( void )
/******************************/
{
    IterateNodelist( &ExtNodes, CollapseLazy, NULL );
}

static node_index IterateFindIndex( nodearray *list, void *target, fn3 *fn )
/**************************************************************************/
{
    node_index  index;

    for( index = 1; index <= list->num; index++ ) {
        if( fn( list->array + ( (size_t)( index - 1 ) * list->elsize ), target ) ) {
            return( index );
        }
    }
    return( INVALID_NODE_INDEX );
}

static bool DoesExtHandleMatch( void *curr, void *target )
/********************************************************/
{
    return( ((extnode *)curr)->handle == target );
}

node_index FindExtHandle( orl_symbol_handle sym_handle )
/******************************************************/
{
    return( IterateFindIndex( &ExtNodes, (void *)sym_handle, DoesExtHandleMatch ) );
}

segdata *AllocSegData( void )
/***************************/
{
    segdata *sdata;

    sdata = CarveZeroAlloc( CarveSegData );
    sdata->o.mod = CurrMod;
    return( sdata );
}

void FreeSegData( void *sdata )
/*****************************/
/* put a segdata on the list of free segdatas */
{
    CarveFree( CarveSegData, sdata );
}

list_of_names *MakeListName( char *name, size_t len )
/***************************************************/
{
    list_of_names   *new;

    new = MemAllocSafe( sizeof( list_of_names ) + len );
    new->next = NULL;
    memcpy( new->name, name, len );
    new->name[len] = '\0';
    return( new );
}

unsigned long BadObjFormat( void )
/********************************/
{
    LnkMsg( FTL+MSG_BAD_OBJECT, "s", CurrMod->u1.source->infile->name );
    return( 0 );
}
