/****************************************************************************
*
*                            Open Watcom Project
*
* Copyright (c) 2026      The Open Watcom Contributors. All Rights Reserved.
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


#ifndef _CARVE_H
#define _CARVE_H

/*
  The carver module will allocate larger chunks of memory and handle reuse
  of equally sized chunks.  A module "creates" a handler passes the handle
  to CarveAlloc and CarveFree to malloc and free the elements.  At the end
  of execution, CarveDestroy can be used to free up the memory for the
  chunks.
*/

#define CV_SHIFT                16
#define CV_MASK                 ((1<<CV_SHIFT)-1)

#define MK_INDEX( b, o )        (((b)<<CV_SHIFT)|((o)&CV_MASK))
#define GET_BLOCK( i )          (((i)>>CV_SHIFT))
#define GET_OFFSET( i )         ((i)&CV_MASK)

// block 0 is reserved for special indices

enum {
    CARVE_NULL_INDEX    = MK_INDEX( 0, 0 ),
    CARVE_INVALID_INDEX = MK_INDEX( 0, 1 ),
};

typedef unsigned_32     carve_index;

typedef struct cv_type  *carve_type;

extern carve_type   CarveCreate( unsigned elm_size, unsigned how_many );
extern void         CarveRestart( carve_type carver, unsigned );
extern void         CarvePurge( carve_type carver );
extern void         CarveVerifyAllGone( carve_type carver, const char * );
extern void         CarveDestroy( carve_type carver );

extern void         *CarveAlloc( carve_type carver );
extern void         *CarveZeroAlloc( carve_type carver );
extern void         CarveFree( carve_type carver, void *elm );

extern void         *CarveGetIndex( carve_type, void * );
extern void         CarveWalkBlocks( carve_type, void (*)(carve_type, void *, void *), void * );
extern bool         CarveBlockModified( void * );
extern void         CarveBlockScan( carve_type, void *, void (*)(void *, void *), void *);
extern unsigned     CarveBlockSize( carve_type );
extern unsigned     CarveNumElements( carve_type );
extern void         *CarveBlockData( void * );
extern void         *CarveMapIndex( carve_type, void * );
extern bool         CarveSizeChanged( carve_type );
extern void         CarveInsertFree( carve_type, void * );
extern void         CarveWalkAllFree( carve_type carver, void (*rtn)( void * ) );
extern void         CarveWalkAll( carve_type, void (*)(void *, void *), void * );

#endif
