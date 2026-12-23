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
* Description:  Dead code elimination routines.
*
****************************************************************************/


#include <string.h>
#include "walloca.h"
#include "linkstd.h"
#include "objstrip.h"


/* data structure used to keep track of all the edges in the call graph */

typedef struct edgelist {
    struct edgelist *next;
    union {
        segdata     *sdata;
        symbol      *sym;
    } u;
    boolbit         issym       : 1;    // true if contains a symbol
    boolbit         reverse_dir : 1;    // true if edge points in the opposite direction
} edgelist;

static edgelist * FreedEdges;

/* some handy routines for dealing with edges. */

void ResetObjStrip( void )
/************************/
{
    FreedEdges = NULL;
}

static edgelist * AllocEdge( void )
/*********************************/
{
    edgelist *  edge;

    if( FreedEdges != NULL ) {
        edge = FreedEdges;
        FreedEdges = edge->next;
    } else {
        edge = Pass1Alloc( sizeof( edgelist ) );
    }
    memset( edge, 0, sizeof( *edge ) );
    return( edge );
}

static void FreeEdge( edgelist * edge )
/*************************************/
/* keep track of free edges on our own free list */
{
    edge->next = FreedEdges;
    FreedEdges = edge;
}

static void FreeEdgeList( edgelist * edge )
/*****************************************/
/* free a list of edges. */
{
    edgelist *  listend;

    if( edge == NULL )
        return;
    for( listend = edge; listend->next != NULL; ) {
        listend = listend->next;
    }
    listend->next = FreedEdges;
    FreedEdges = edge;
}

static void PruneNonSymEdges( symbol * sym )
/******************************************/
/* remove any edges from the list which don't point to symbols */
{
    edgelist *  list;
    edgelist *  next;

    list = sym->p.edges;
    sym->p.edges = NULL;
    for( ; list != NULL; list = next ) {
        next = list->next;
        if( list->issym ) {
            list->next = sym->p.edges;
            sym->p.edges = list;
        } else {
            FreeEdge( list );
        }
    }
}

void RefSeg( segdata *sdata )
/*********************************/
/* mark a segment as being referenced, and chase through the segments that it
 * points to make sure they are also marked */
{
    edgelist *  edge;
    edgelist *  next;

    if( sdata->isrefd
      || sdata->visited )
        return;
//    if( !sdata->iscode )
//        return;
    sdata->isrefd = true;
    sdata->visited = true;
    for( edge = sdata->u1.refs; edge != NULL; edge = next ) {
        DbgAssert( !edge->issym );
        next = edge->next;
        RefSeg( edge->u.sdata );
        FreeEdge( edge );
    }
    sdata->u1.refs = NULL;
    sdata->visited = false;
}

void DataRef( symbol * sym )
/*********************************/
/* symbol referenced from data, so make sure it is included */
{
    if( (LinkState & LS_HAVE_PPC_CODE)
      && (FmtData.type & MK_PE) ) {
        size_t      len = strlen( sym->name.u.ptr ) + 3;
        char        *s = alloca( len );

        s[0] = s[1] = '.';
        strcpy( s + 2, sym->name.u.ptr );
        sym = SymOp( ST_FIND, s, len - 1 );
    }
    if( (sym->info & SYM_DEFINED)
      && !IS_SYM_IMPORTED( sym ) ) {
        RefSeg( sym->p.sdata );
    }
    sym->info |= SYM_1_DCE_REF;
}

void AddEdge( segdata *sdata, symbol * sym )
/************************************************/
/* reference from a segment to a symbol */
{
    edgelist *  edge;

    if( sym->info & SYM_DEFINED ) {
        if( !IS_SYM_IMPORTED( sym )
          && sdata != sym->p.sdata
          && sym->p.sdata != NULL ) {
            if( sdata->isrefd
              || !sdata->iscode ) {
                RefSeg( sym->p.sdata );
            } else if( !sym->p.sdata->isrefd ) {
                edge = AllocEdge();
                edge->u.sdata = sym->p.sdata;
                edge->issym = false;
                edge->next = sdata->u1.refs;
                sdata->u1.refs = edge;
            }
        }
    } else {    /* symbol is undefined */
        if( sdata->isrefd
          || !sdata->iscode ) {
            sym->info |= SYM_1_DCE_REF;
            PruneNonSymEdges( sym );
        } else {
            edge = AllocEdge();
            edge->u.sdata = sdata;
            edge->next = sym->p.edges;
            edge->issym = false;
            edge->reverse_dir = true;
            sym->p.edges = edge;
        }
    }
}

void AddSymEdge( symbol * srcsym, symbol * targsym )
/*********************************************************/
/* make a reference from one symbol to another */
{
    edgelist *  edge;

    if( srcsym->info & SYM_DEFINED ) {
        AddEdge( srcsym->p.sdata, targsym );
    } else {
        edge = AllocEdge();
        edge->u.sym = targsym;
        edge->issym = true;
        edge->next = srcsym->p.edges;
        srcsym->p.edges = edge;
    }
}

void AddSymSegEdge( symbol *srcsym, segdata *targ_sdata )
/********************************************************
 * make a reference from symbol to segment
 */
{
    edgelist *  edge;

    if( IS_SYM_IMPORTED( srcsym ) ) {
        RefSeg( targ_sdata );
        return;
    }
    edge = AllocEdge();
    edge->u.sdata = targ_sdata;
    edge->issym = false;
    if( srcsym->info & SYM_DEFINED ) {
        edge->next = targ_sdata->u1.refs;
        targ_sdata->u1.refs = edge;
    } else {
        edge->next = srcsym->p.edges;
        srcsym->p.edges = edge;
    }
}

void DefStripSym( symbol * sym, segdata *sdata )
/****************************************************/
/* Handle the effects of this symbol on the function call graph */
/* remember - the symbol contains a list of references to it's defining segment
 * so, if it's segment is ref'd, none of the references matter. if it is not,
 * and the referencing seg. is not, we have to put the edge on the ref'ing seg.
*/
{
    edgelist *  list;
    edgelist *  next;

    if( sym->info & SYM_1_DCE_REF ) {
        RefSeg( sdata );
    }
    for( list = sym->p.edges; list != NULL; list = next ) {
        next = list->next;
        if( list->issym ) {
            DbgAssert(!list->reverse_dir); // for now this cannot happen
            AddEdge( sdata, list->u.sym );
            FreeEdge( list );
        } else {
            segdata *src, *trg;
            if( list->reverse_dir ) {
                src = list->u.sdata;
                trg = sdata;
            } else {
                src = sdata;
                trg = list->u.sdata;
            }
            if( trg->isrefd ) { /* seg is already refd, so don't need the edge*/
                FreeEdge( list );
            } else {
                if( src->isrefd ) {
                    RefSeg( trg );
                    FreeEdge( list );   /* no edge needed to ref'd seg. */
                } else {
                    list->reverse_dir = false;
                    list->u.sdata = trg;  // make it point to this target.
                    list->next = src->u1.refs;   // & add it to the ref list
                    src->u1.refs = list;
                }
            }
        }
    }
    sym->p.sdata = sdata;
}

void DefStripImpSym( symbol * sym )
/****************************************/
/* Imported symbols can now reference just like normal symbols, except that
 (at the time of this writing) they don't have a segment like normal
 symbols. This is really the only reason why I did not want to use
 DefStripSym instead. If later on they gain segments, you might want
 to use DefStripSym instead. Note also that at the time of this writing,
 imported symbols are always included (which should probably be changed
 in the future).
*/
{
    edgelist *  list;
    edgelist *  next;

    for( list = sym->p.edges; list != NULL; list = next ) {
        next = list->next;
        if( !list->reverse_dir ) {
            if( list->issym ) {
                list->u.sym->info |= SYM_1_DCE_REF;
            } else {
                RefSeg( list->u.sdata );
            }
        }
        FreeEdge( list );
    }
    sym->p.edges = NULL;
}

void CleanStripInfo( symbol * sym )
/****************************************/
/* remove any stripping information from a symbol which does not need it */
{
    FreeEdgeList( sym->p.edges );
    sym->p.edges = NULL;
}
