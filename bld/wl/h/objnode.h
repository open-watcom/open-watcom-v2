/****************************************************************************
*
*                            Open Watcom Project
*
* Copyright (c) 2025-2026 The Open Watcom Contributors. All Rights Reserved.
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


#define INVALID_NODE_INDEX      ((node_index)-1)

typedef unsigned                node_index;

typedef struct nodearray {
    node_index  num;            // highest allocated (1-based) index
    node_index  capacity;       // number of elements allocated
    node_index  increment;      // number of elements added when growing
    size_t      elsize;         // size of an individual element
    char        *array;         // contiguous array of elements
} nodearray;

typedef void fn1( void *, void * );
typedef void fn2( node_index index, void *cookie );

typedef unsigned_16             omf_name_index;

extern void             InitNodes( void );
extern node_index       AllocNode( nodearray * );
extern node_index       AllocNodeIdx( nodearray *, node_index );
extern mod_entry        *NewModEntry( void );
extern void             FreeModEntry( mod_entry * );
extern void             FreeNodes( nodearray * );
extern void             IterateNodelist( nodearray *, fn1 *, void *);
extern void             IterateNodeIndices( nodearray *, fn2 *, void *);
extern void             BurnNodes( void );
extern void             ReleaseNames( void );
extern void             CollapseLazyExtdefs( void );
extern segnode          *FindSegdata( seg_leader * );
extern node_index       FindExtHandle( orl_symbol_handle );
extern segdata          *AllocSegData( void );
extern void             FreeSegData( void * );
extern list_of_names    *MakeListName( char *, size_t );
extern unsigned long    BadObjFormat( void );

extern nodearray         ExtNodes;          // obj file import list
extern nodearray         SegNodes;          // obj file segment list
extern nodearray         GrpNodes;          // obj file group list
extern nodearray         NameNodes;         // obj file lname list

#define NAME_NODE( index )      (((list_of_names **)NameNodes.array)[(index) - 1])
#define EXT_NODE( index )       (((extnode *)ExtNodes.array)[(index) - 1])
#define SEG_NODE( index )       (((segnode *)SegNodes.array)[(index) - 1])
#define GRP_NODE( index )       (((grpnode *)GrpNodes.array)[(index) - 1])
