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
* Description:  Address calculation for pass 2 of wlink.
*
****************************************************************************/


#include <string.h>
#include <stdlib.h>
#include <limits.h>
#include "linkstd.h"
#include "pcobj.h"
#include "newmem.h"
#include "specials.h"
#include "loados2.h"
#include "loadpe.h"
#include "loadqnx.h"
#include "loadelf.h"
#include "loadfile.h"
#include "overlays.h"
#include "dbgall.h"
#include "objcalc.h"
#include "ring.h"
#include "mapio.h"
#include "virtmem.h"
#include "load16m.h"
#include "objpass1.h"

#include "clibext.h"


#define _ARRAY_SIZE( a ) ( sizeof(a) / sizeof( (a)[0] ) )

typedef enum {
    ORD_REALMODE,
    ORD_BEGCODE,
    ORD_CODE,
    ORD_OVLMGR,
    ORD_OTHER,
    ORD_BEGDGROUP,
    ORD_DATA,
    ORD_INITDGROUP,
    ORD_UNINITDGROUP,
    ORD_BSS,
    ORD_STACK
} class_orders;

#define ORD_FIRST       0
#define ORD_LAST        ORD_STACK


typedef struct {
    offset      start_offs;
    offset      end_offs;
    group_entry *group;
    group_entry *last_group;       // used only for copy classes
    boolbit     first_time  : 1;
} grpaddrinfo;


static const struct {
    const char      *name;
    fix_fpp_type    win_fpp;
    fix_fpp_type    fpp;
} FloatPatches[] = {
    #define pick_fp(enum,name,alt_name,win,alt_win,others,alt_others) {name, win, others},
    #include "fppatche.h"
    #undef pick_fp
    #define pick_fp(enum,name,alt_name,win,alt_win,others,alt_others) {alt_name, alt_win, alt_others},
    #include "fppatche.h"
    #undef pick_fp
};


static bool CheckLxdataSeen( void *_seg, void *dummy )
/****************************************************/
{
    seg_leader  *seg = _seg;

    /* unused parameters */ (void)dummy;

    if( seg->info & SEGINF_LXDATA_SEEN ) {
        seg->class->flags |= CLASS_LXDATA_SEEN;
        return( true );
    }
    return( false );
}

static void CheckClassUninitialized( class_entry *class )
/*******************************************************/
{
    RingLookup( class->segs, CheckLxdataSeen, NULL );
}

static void InsertPrevRing( seg_leader **list, seg_leader *curr, seg_leader *prev )
/*********************************************************************************/
{
    if( prev == NULL ) {
        RingPush( list, curr );
    } else {
        RingInsert( list, curr, prev );
    }
}

#define CODECL_SIZE ( sizeof( CodeClassName ) - 1 )

bool IsCodeClass( const char *name, size_t namelen )
/**************************************************/
{
    return( ( namelen >= CODECL_SIZE )
        && ( strnicmp( name + namelen - CODECL_SIZE, CodeClassName, CODECL_SIZE ) == 0 ) );
}

#define CONSTCL_SIZE ( sizeof( ConstClassName ) - 1 )

bool IsConstClass( const char *name, size_t namelen )
/***************************************************/
{
    return( ( namelen >= CONSTCL_SIZE )
        && ( strnicmp( name + namelen - CONSTCL_SIZE, ConstClassName, CONSTCL_SIZE ) == 0 ) );
}

#define STACKCL_SIZE ( sizeof( StackClassName ) - 1 )

bool IsStackClass( const char *name, size_t namelen )
/***************************************************/
{
    return( ( namelen >= STACKCL_SIZE )
        && ( stricmp( name, StackClassName ) == 0 ) );
}

/* -----------------------Allocating Segments-------------------------------- */

static void AddUpSegData( void *_sdata )
/**************************************/
{
    segdata     *sdata = _sdata;
    seg_leader  *leader;

    if( sdata->isdead )
        return;
    leader = sdata->u.leader;
    if( leader->info & SEGINF_ABSOLUTE ) {
        leader->vsize = sdata->u1.delta = 0;
        if( leader->size < sdata->length ) {
            leader->vsize = leader->size = sdata->length;
        }
    } else {
        leader->vsize = sdata->u1.delta = CAlign( leader->vsize, sdata->align );
        if( sdata->length > 0 ) {
            leader->vsize = leader->size = sdata->u1.delta + sdata->length;
        }
    }
    if( leader->align < sdata->align ) {
        leader->align = sdata->align;
    }
}

static void CalcSeg( seg_leader *seg )
/************************************/
{
    RingWalk( seg->pieces, AddUpSegData );
}

void CalcSegSizes( void )
/******************************/
{
    WalkLeaders( CalcSeg );
}

static bool SetGroupInitSize( void *_sdata, void *_delta )
/********************************************************/
{
    segdata     *sdata = _sdata;
    offset      *delta = _delta;

    if( !sdata->isuninit
      && ( sdata->length > 0 )
      && !sdata->isdead ) {
        sdata->u.leader->group->size = *delta + sdata->u1.delta + sdata->length;
    }
    return( false );
}

static void CalcInitSize( seg_leader *seg )
/*****************************************/
{
    offset      delta;

    if( seg->group != NULL ) {
        delta = SEG_GROUP_DELTA( seg );
        RingLookup( seg->pieces, SetGroupInitSize, &delta );
    }
}

static bool setGroupSeg( group_entry *group, unsigned seg_num )
/****************************************************************
 * return false if segment number is fixed
 * return true if segment number should be incremented
 */
{
#ifdef _DOS16M
    if( FmtData.type & MK_DOS16M ) {
        group->addr.seg = ToD16MSel( seg_num );
        return( true );
    }
#endif
#ifdef _NOVELL
    if( FmtData.type & MK_ID_SPLIT ) {
        if( group->segflags & SEG_DATA ) {
            group->addr.seg = DATA_SEGMENT;
        } else {
            group->addr.seg = CODE_SEGMENT;
        }
        return( false );
    }
#endif
#ifdef _QNX
    if( FmtData.type & MK_QNX ) {
        group->addr.seg = ToQNXSel( seg_num );
        return( true );
    }
#endif
#if defined( _PHARLAP ) || defined( _RAW )
    if( FmtData.type & MK_FLAT_OFFS ) {
        group->addr.seg = seg_num;    // only segment 1 in flat mem. model
        return( false );
    }
#endif
#ifdef _PHARLAP
    if( FmtData.type & MK_PHAR_MULTISEG ) {
        group->addr.seg = ( seg_num << 3 ) | 4;
        return( true );
    }
#endif
    group->addr.seg = seg_num;
    return( true );
}

static void AllocFileSegs( void )
/*******************************/
{
    group_entry         *group;
    unsigned            seg_num;

    seg_num = 1;
    for( group = Groups; group != NULL; group = group->next ) {
        group->addr.off = 0;
        if( setGroupSeg( group, seg_num ) ) {
            seg_num++;
        }
    }
}

static void SetLeaderSeg( void *_seg )
/*****************************************/
{
    seg_leader      *seg = _seg;

    if( (seg->info & SEGINF_ABSOLUTE) == 0 ) {
        seg->seg_addr.seg = seg->group->addr.seg;
    }
}

static void ReallocFileSegs( void )
/*********************************/
/* In many cases we can't have any size 0 physical segments, so after we have
 * calculated the size of everything we have to go back and reallocate the
 * segment numbers so there aren't any "gaps" where the 0 size physical
 * segments (groups) are. */
{
    group_entry         *group;
    class_entry         *class;
    unsigned            seg_num;

    seg_num = 1;
    for( group = Groups; group != NULL; group = group->next ) {
        /*
         * segment number is also set for zero length group to be
         * segments in map file sorted properly even if they are not emited
         * into load file
         */
        if( setGroupSeg( group, seg_num ) ) {
            // increment segment if possible for target and group is not zero length
            if( group->totalsize != 0 ) {
                seg_num++;
            }
        }
        if( group->totalsize == 0 ) {
            /* to make life easier in loadxxx remove zero length group from groups count */
            NumGroups--;
        }
    }
    for( class = Root->classes; class != NULL; class = class->next ) {
        if( (class->flags & CLASS_DEBUG_INFO) == 0 ) {
            RingWalk( class->segs, SetLeaderSeg );
        }
    }
}

static void FindUninitDataStart( void )
/*************************************/
/* for some formats we have to split the uninitialized data off of the rest of
 * DGROUP. So - this finds the start of the uninitialized portion of DGROUP */
{
    class_entry         *class;
    bool                setnext;

    setnext = true;
    FmtData.dgroupsplitseg = NULL;
    FmtData.bsspad = 0;
    if( (LinkState & LS_DOSSEG_FLAG) == 0 )
        return;
    for( class = Root->classes; class != NULL; class = class->next ) {
        if( (class->flags & CLASS_DEBUG_INFO) == 0 ) {
            if( class->flags & CLASS_LXDATA_SEEN ) {
                setnext = true;
            } else if( setnext ) {
                FmtData.dgroupsplitseg = RingFirst( class->segs );
                setnext = false;
            }
        }
    }
    if( setnext ) {             //last one was had an LXDATA or no segs.
        FmtData.dgroupsplitseg = NULL;
    }
}

static bool FindEndAddr( void *_seg, void *_info )
/**************************************************/
{
    seg_leader  *seg  = _seg;
    grpaddrinfo *info = _info;
    offset      seg_offs;

    if( FmtData.type & MK_REAL_MODE ) {
        seg_offs = MK_REAL_ADDR( seg->seg_addr.seg, seg->seg_addr.off );
    } else {
        seg_offs = seg->seg_addr.off;
    }
    if( info->first_time ) {
        info->group->addr = seg->seg_addr;
        info->start_offs = seg_offs;
        info->end_offs = seg_offs + seg->size;
        info->first_time = false;
    } else {
        if( info->start_offs > seg_offs ) {
            info->group->addr = seg->seg_addr;
            info->start_offs = seg_offs;
        }
        if( info->end_offs < seg_offs + seg->size ) {
            info->end_offs = seg_offs + seg->size;
        }
    }
    return( false );
}

static bool FindInitEndAddr( void *_seg, void *_info )
/******************************************************/
// Only use initialized data segments.  Copy doesn't need uninitialized segments
// This is really only advantageous if uninitialized segments are at the end
{
    seg_leader  *seg  = _seg;
    grpaddrinfo *info = _info;
    offset      seg_offs;

    if( FmtData.type & MK_REAL_MODE ) {
        seg_offs = MK_REAL_ADDR( seg->seg_addr.seg, seg->seg_addr.off );
    } else {
        seg_offs = seg->seg_addr.off;
    }
    if( seg->info & SEGINF_LXDATA_SEEN ) {
        if( info->first_time ) { // First time, use seg_offs values
            info->start_offs = seg_offs;
            info->end_offs = seg_offs + seg->size;
            info->first_time = false;
        } else {  // If more segs found, use lowest start address and highest end address;
            if( info->start_offs > seg_offs ) {
                info->start_offs = seg_offs;
            }
            if( info->end_offs < seg_offs + seg->size ) {
                info->end_offs = seg_offs + seg->size;
            }
        }
    }
    return( false );
}

static bool FindCopyGroups( void *_seg, void *_info )
/************************************************/
{
    // This is called by the outer level iteration looking for classes
    //  that have more than one group in them
    seg_leader  *seg = _seg;
    grpaddrinfo *info = _info;

    if( info->last_group != seg->group ) {   // Only interate new groups
        info->last_group = seg->group;
        // Check each initialized segment in group
        Ring2Lookup( seg->group->leaders, FindInitEndAddr, info );
    }
    return( false );
}


static void AllocSeg( void *_seg )
/********************************/
/* Allocate a segment (process all segments in a given class) */
{
    seg_leader  *seg = _seg;

    if( (seg->info & SEGINF_ABSOLUTE) == 0 ) {
        if( IS_DBG_DWARF( seg ) ) {
            CurrLoc.off = 0;
        }
        CurrentSeg = seg;
        NewSegment( seg );
        DEBUG(( DBG_OLD, "- segment %s allocated", seg->segname.u.ptr ));
    }
}


static void CalcGrpAddr( group_entry *group )
/********************************************
 * Find lowest segment within group (the group's address)
 * not useful for OS/2 16-bit mode.
 */
{
    grpaddrinfo     info;
    seg_leader      *seg;
    class_entry     *class;
    offset          addr;
    addr_type       save_addr;

    for( ; group != NULL; group = group->next ) {
        info.group = group;
        info.first_time = true;
        seg = group->leaders;
        class = seg->class;
        if( class->flags & CLASS_COPY ) {
            group->addr = seg->seg_addr; // Get address of real segment (there's only one)
            // For copy classes must check eash segment to see if it is in a new group
            // this could be the case with FAR_DATA class in large model
            info.last_group = NULL; // so it will use the first group
            RingLookup( class->DupClass->segs, FindCopyGroups, &info );
            group->size = info.end_offs - info.start_offs;
            group->totalsize = group->size;
            // for copy classes put it in class size, also, so map file can find it.
            seg->size = group->totalsize;
            // Now must recompute addresses for all segments in all classes beyond this
            addr = (group->addr.seg << FmtData.SegShift) +
                   group->addr.off + group->totalsize;
            CurrLoc.seg = addr >> FmtData.SegShift;
            CurrLoc.off = addr & FmtData.SegMask;
            while( (class = class->next) != NULL ) {
                if( class->flags & CLASS_FIXED ) {
                    save_addr = class->BaseAddr;     // If class is fixed, can stop
                    ChkLocated( &save_addr, true );  //   after making sure address
                    break;                      //   isn't already past here
                }
                if( (class->flags & CLASS_DEBUG_INFO) == 0 ) { // skip Debug classes, they've already been done
                    RingWalk( class->segs, AllocSeg );
                }
            }
        } else {
            Ring2Lookup( seg, FindEndAddr, &info );
            if( (FmtData.type & MK_REAL_MODE)
              && (seg->info & SEGINF_USE_32) == 0
              && (info.end_offs - info.start_offs > _64K) ) {
                LnkMsg( ERR+MSG_GROUP_TOO_BIG, "sl", group->sym->name,
                        info.end_offs - info.start_offs - _64K );
            }
            group->totalsize = info.end_offs - info.start_offs;
        }
    }
}

void AllocClasses( section *sect )
/********************************/
/* Allocate all classes in the list */
{
    addr_type       save_addr;
    unsigned_32     size;
    class_entry     *class;

    for( class = sect->classes; class != NULL; class = class->next ) {
        DEBUG(( DBG_OLD, "Allocating class %s", class->name.u.ptr ));
        if( class->flags & CLASS_DEBUG_INFO ) {
            /* don't *really* allocate room for these guys */
            save_addr = CurrLoc;
            CurrLoc.off = 0;
            CurrLoc.seg = 0;
            size = CurrSect->size;
            RingWalk( class->segs, AllocSeg );
            DBIDefClass( class, CurrSect->size - size );
            CurrSect->size = size;
            CurrLoc = save_addr;
        } else {
            if( FmtData.type & (MK_PE | MK_QNX_FLAT | MK_OS2_FLAT | MK_WIN_VXD | MK_ELF) ) {
                // flat addresses
                if( class->flags & CLASS_FIXED ) {
                    class->segs->group->addr.off = class->BaseAddr.off;
                    // Group inherits fixed address from class (only useful if it is first thing in group)
                }
            } else {
                // segmented
                save_addr = class->BaseAddr;
                ChkLocated( &save_addr, ( (class->flags & CLASS_FIXED) != 0 ) );    // Process fixed locations if any
            }
            RingWalk( class->segs, AllocSeg );
        }
    }
}


void ConvertToFrame( addr_type *frame_addr, segment frame, bool check_16bit )
/***************************************************************************/
{
    unsigned long   off;

    if( FmtData.type & MK_REAL_MODE ) {
        off = MK_REAL_ADDR( (int)( frame_addr->seg - frame ), frame_addr->off );
        if( check_16bit
          && ( off >= 0x10000 )) {
            LnkMsg( ERR+LOC+MSG_FRAME_INVALID, "Ax", frame_addr, frame );
        }
        frame_addr->off = off;
    }
    frame_addr->seg = frame;
}

/* -------------------------Defining Publics--------------------------------- */


static void FindFloatSyms( void )
/*******************************/
// this finds the floating point patch symbols and marks them.
{
    unsigned    index;
    symbol      *sym;

    for( sym = HeadSym; sym != NULL; sym = sym->next ) {
        SET_SYM_2_FPP( sym, FPP_NONE );
    }
    for( index = 0; index < _ARRAY_SIZE( FloatPatches ); index++ ) {
        if( FloatPatches[index].name != NULL ) {
            sym = FindISymbol( FloatPatches[index].name );
            if( sym != NULL ) {
                if( FmtData.type & MK_WIN_NE ) {
                    SET_SYM_2_FPP( sym, FloatPatches[index].win_fpp );
                } else {
                    SET_SYM_2_FPP( sym, FloatPatches[index].fpp );
                }
            }
        }
    }
}


static void DefinePublics( void )
/*******************************/
/* Define public symbols. */

{
    DEBUG(( DBG_OLD, "DefinePublics()" ));
    if( MapFlags & MAP_FLAG ) {
        LnkMsg( INF+MSG_CREATE_MAP, NULL );
    }
    if( MapFile != NULL ) {
        WriteMapHead( Root );
        WriteMapPubStart();
    }
    ProcPubsSect( Root->mods, Root );
#ifdef _EXE
    if( FmtData.type & MK_OVERLAYS ) {
        OvlProcPubsSect( Root );
    }
#endif
    ProcPubsSect( LibModules, Root );
    if( MapFile != NULL ) {
        WriteMapPubEnd();
    }
#ifdef _EXE
    if( FmtData.type & MK_OVERLAYS ) {
        OvlProcPubs();
    }
#endif
    if( MapFile != NULL ) {
        if( MapFlags & MAP_VERBOSE ) {
            WriteMapModulesSegments();
        }
    }
    FindFloatSyms();
}

void ProcPubsSect( mod_entry *head, section *sect )
/****************************************************/
{
    for( CurrMod = head; CurrMod != NULL; CurrMod = CurrMod->u.next ) {
        DoPubsSect( sect );
    }
}

static bool DefPubSym( void *_pub, void *_info )
/**********************************************/
{
    symbol      *sym = _pub;
    pubdefinfo  *info = _info;
    segdata     *sdata;
    seg_leader  *leader;
    offset      temp;

    if( sym->info & (SYM_DEAD | SYM_IS_ALTDEF) )
        return( false );
    if( IS_SYM_ALIAS( sym ) )
        return( false );
    if( IS_SYM_IMPORTED( sym ) )
        return( false );
    sdata = sym->p.sdata;
    if( sdata != NULL ) {
        leader = sdata->u.leader;
        /* address in symbol table is actually signed_32 offset
           from segdata zero */
        if( sdata->isabs || IS_DBG_INFO( leader ) ) {
            SET_SYM_ADDR( sym, sym->addr.off + sdata->u1.delta + leader->seg_addr.off, leader->seg_addr.seg );
        } else {
            temp = sym->addr.off;
            temp += sdata->u1.delta;
            temp += SEG_GROUP_DELTA( leader );
            SET_SYM_ADDR( sym, temp + leader->group->addr.off, leader->group->addr.seg );
            DBIGenGlobal( sym, info->sect );
        }
    }
    if( MapFile != NULL ) {
        WriteMapPubEntry( info, sym );
    }
    return( false );
}

void DoPubsSect( section *sect )
/*********************************/
/* Process public definitions for an object file. */
{
    pubdefinfo  info;

    if( !MOD_NOT_DEBUGGABLE( CurrMod ) ) {
        DBIAddModule( CurrMod, sect );
    }
    info.num = 0;
    info.first = true;
    info.sect = sect;
    if( MapFile != NULL ) {
        WriteMapPubSortStart( &info );
    }
    Ring2Lookup( CurrMod->publist, DefPubSym, &info );
    if( MapFile != NULL ) {
        WriteMapPubSortEnd( &info );
    }
}

static void SetReadOnly( void *_seg )
/***********************************/
{
    seg_leader      *seg = _seg;

    if( seg->class->flags & CLASS_READ_ONLY ) {
        seg->segflags |= SEG_READ_ONLY;
    }
}

static void setDefBase( void )
/****************************/
{
#ifdef _OS2
    if( FmtData.type & MK_PE ) {
        FmtData.base = PE_DEFAULT_BASE;
        return;
    }
    if( FmtData.type & (MK_OS2_FLAT | MK_WIN_VXD) ) {
        FmtData.base = FLAT_GRANULARITY;
        return;
    }
#endif
#ifdef _QNX
    if( FmtData.type & MK_QNX_FLAT ) {
        FmtData.base = __ROUND_UP_SIZE_4K( StackSize + QNX_DEFAULT_BASE );
        return;
    }
#endif
#ifdef _ELF
    if( FmtData.type & MK_ELF ) {
        switch( LinkState & LS_HAVE_MACHTYPE_MASK ) {
        case LS_HAVE_ALPHA_CODE:
            break;
        case LS_HAVE_MIPS_CODE:
            FmtData.base = 0x00400000;
            break;
        case LS_HAVE_PPC_CODE:
            FmtData.base = 0x10000000;
            break;
        case LS_HAVE_X64_CODE:
            // TODO
            FmtData.base = 0x08048000;
            break;
        case LS_HAVE_X86_CODE:
            FmtData.base = 0x08048000;
            break;
        case LS_HAVE_ARM_CODE:
            FmtData.base = 0x00008000;
            break;
        default:
            break;
        }
        return;
    }
#endif
    FmtData.base = 0;
}

static void setDefObjAlign( void )
/********************************/
{
#ifdef _OS2
    if( FmtData.type & MK_PE ) {
        switch( LinkState & LS_HAVE_MACHTYPE_MASK ) {
        case LS_HAVE_ALPHA_CODE:
        case LS_HAVE_MIPS_CODE: // TODO
        case LS_HAVE_PPC_CODE:
            FmtData.objalign = _64K;
            break;
        case LS_HAVE_X86_CODE:
            FmtData.objalign = _4K;
            break;
        case LS_HAVE_X64_CODE:
            // TODO
            FmtData.objalign = _64K;
            break;
        default:
            FmtData.objalign = _64K;
            break;
        }
        return;
    } else if( FmtData.type & MK_WIN_VXD ) {
        FmtData.objalign = _4K;
        return;
    } else if( FmtData.type & (MK_NE | MK_OS2_FLAT) ) {
#if 0
        if( (LinkState & LS_HAVE_PPC_CODE) ) {
            // Development temporarly on hold:
            FmtData.objalign = _1K;
            return;
        }
#endif
        FmtData.objalign = FLAT_GRANULARITY;
        return;
    }
#endif
#ifdef _QNX
    if( FmtData.type & MK_QNX ) {
        FmtData.objalign = QNX_GROUP_ALIGN;
        return;
    }
#endif
#ifdef _ELF
    if( FmtData.type & MK_ELF ) {
        FmtData.objalign = _4K;
        return;
    }
#endif
    FmtData.objalign = _64K;
}

static offset getFlatOffset( void )
/*********************************/
{
    /****************************************************
     * this must be always first to override target value
     */
#ifdef _RAW
    if( FmtData.output_raw || FmtData.output_hex ) {
        return( 0 );
    }
#endif
    /****************************************************/
#ifdef _OS2
    if( FmtData.type & MK_PE ) {
        return( GetPEHeaderSize() );
    }
#endif
#ifdef _ELF
    if( FmtData.type & MK_ELF ) {
        return( GetElfHeaderSize() );
    }
#endif
    return( FmtData.base );
}

void CalcAddresses( void )
/*******************************/
/* Calculate the starting address in the file of each segment. */
{
    offset          size;
    group_entry     *group;
    offset          flat;

    DEBUG(( DBG_OLD, "CalcAddresses()" ));
    if( FmtData.base == NO_BASE_SPEC ) {
        setDefBase();
    }
    DBIPreAddrCalc();
    CurrSect = Root;
    if( FmtData.type & MK_PROT_MODE ) {
        AllocFileSegs();
        if( FmtData.objalign == NO_ALIGN_SPEC ) {
            setDefObjAlign();
        }
        if( FmtData.type & MK_SPLIT_DATA ) {
            FindUninitDataStart();
        }
    }
    StartMemMap();
    AllocClasses( Root );
    if( FmtData.type & (MK_REAL_MODE | MK_FLAT_OFFS | MK_ID_SPLIT) ) {
#ifdef _EXE
        if( FmtData.type & MK_OVERLAYS ) {
            OvlCalc();
        }
#endif
        CalcGrpAddr( Groups );
        CalcGrpAddr( AbsGroups );
#ifdef _DOS16M
    } else if( FmtData.type & MK_DOS16M ) {
        CalcGrpSegs();
#endif
    } else if( FmtData.type & (MK_PE | MK_OS2_FLAT | MK_WIN_VXD | MK_QNX_FLAT | MK_ELF) ) {
        flat = getFlatOffset();
        for( group = Groups; group != NULL; group = group->next ) {
            size = group->totalsize;
            if( group->addr.off > flat + FmtData.base) {
               // ORDER CLNAME name OFFSET option sets start_offs,
               //   retrieve this information here and wrap into linear address
               flat = group->addr.off - FmtData.base;
               group->addr.off = 0;
            }
            group->linear = flat;
            if(( group == DataGroup )
              && ( FmtData.dgroupsplitseg != NULL )) {
                if( StackSegPtr != NULL ) {
                    size -= StackSize;
                }
            }
            flat = __ROUND_UP_SIZE( flat + size, FmtData.objalign );
        }
        ReallocFileSegs();
    } else if( FmtData.type & (MK_QNX_16 | MK_NE) ) {
        ReallocFileSegs();
    }
    DBIAddrStart();
    WalkLeaders( CalcInitSize );
    DefinePublics();
}

static bool SetClassFlag( void *seg, void *flags )
/************************************************/
{
    ((seg_leader *)seg)->segflags = *(unsigned_16 *)flags;
    return( false );
}

static void FillClassFlags( char *name, unsigned_16 flags )
/*********************************************************/
{
    class_entry     *class;

    for( class = Root->classes; class != NULL; class = class->next ) {
        if( stricmp( class->name.u.ptr, name ) == 0 ) {
            RingLookup( class->segs, SetClassFlag, &flags );
            return;
        }
    }
    // if it has made it our here, no class has been found.
    LnkMsg( WRN + MSG_CLASS_NAME_NOT_FOUND, "s", name );
}

static void FillTypeFlags( unsigned_16 flags, segflag_type type )
/***************************************************************/
{
    class_entry     *class;
    class_status    class_flags;

    class_flags = ( type == SEGFLAG_CODE ) ? CLASS_NONE : CLASS_CODE;
    for( class = Root->classes; class != NULL; class = class->next ) {
        if( class_flags == (class->flags & CLASS_CODE) ) {
            RingLookup( class->segs, SetClassFlag, &flags );
        }
    }
}


void SetSegFlags( seg_flags_struct *start )
/*****************************************/
{
    seg_flags_struct    *next;
    seg_leader          *leader;
    seg_flags_struct    *seg_flags;
    class_entry         *class;

    for( class = Root->classes; class != NULL; class = class->next ) {
        RingWalk( class->segs, SetReadOnly );
    }
    /*
     * process all class type def'ns first.
     */
    for( seg_flags = start; seg_flags != NULL; seg_flags = seg_flags->next ) {
        if( ( seg_flags->type == SEGFLAG_CODE )
          || ( seg_flags->type == SEGFLAG_DATA ) ) {
            FillTypeFlags( seg_flags->flags, seg_flags->type );
        }
    }
    /*
     * process all class def'ns second.
     */
    for( seg_flags = start; seg_flags != NULL; seg_flags = seg_flags->next ) {
        if( seg_flags->type == SEGFLAG_CLASS ) {
            FillClassFlags( seg_flags->name, seg_flags->flags );
        }
    }
    /*
     * now process individual segments
     */
    for( seg_flags = start; seg_flags != NULL; seg_flags = next ) {
        next = seg_flags->next;
        if( seg_flags->type == SEGFLAG_SEGMENT ) {
            leader = FindSegment( Root, seg_flags->name );
            if( leader == NULL ) {
                LnkMsg( WRN + MSG_SEG_NAME_NOT_FOUND, "s", seg_flags->name );
            } else {
                leader->segflags = seg_flags->flags;
            }
        }
        MemFree( seg_flags->name );
        MemFree( seg_flags );
    }
}

static void SplitDGroupClasses( section *sect )
/*********************************************/
// split classes in DGROUP
{
    class_entry         *class;
    class_entry         *newclass;
    seg_leader          *curr;
    seg_leader          *newlist;
    seg_leader          *oldlist;

    for( class = sect->classes; class != NULL; class = class->next ) {
        newlist = NULL;
        oldlist = NULL;
        while( (curr = RingPop( &class->segs )) != NULL ) {
            if( curr->group == DataGroup ) {
                RingAppend( &newlist, curr );
            } else {
                RingAppend( &oldlist, curr );
            }
        }
        if( oldlist != NULL ) {
            class->segs = oldlist;
            if( newlist != NULL ) {
                newclass = DuplicateClass( class );
                newclass->segs = newlist;
                class->next = newclass;
                class = newclass;
                for( curr = NULL; (curr = RingStep( newlist, curr )) != NULL; ) {
                    curr->class = newclass;
                }
            }
        } else if( newlist != NULL ) {
            class->segs = newlist;
        }
    }
}

static void ReOrderClasses( section *sect )
/******************************************
 * rebuild the class list using the Microsoft DOS segment ordering.
 * This builds various classes into separate rings, and then joins them
 * together.
 */
{
    class_entry         *rings[ORD_LAST + 1];
    class_entry         *nextclass;
    class_entry         *class;
    class_entry         **owner;
    seg_leader          *currseg;
    seg_leader          *prevseg;
    const char          *name;
    int                 i;
    int                 ord;

    for( i = ORD_FIRST; i <= ORD_LAST; ++i ) {
        rings[i] = NULL;
    }
    SplitDGroupClasses( sect );
    for( class = sect->classes; class != NULL; class = nextclass ) {
        nextclass = class->next;  // Take class out of original ring
        class->next = NULL;
        CheckClassUninitialized( class );
        if( (FmtData.type & (MK_NOVELL | MK_PHAR_LAP | MK_OS2_LX))
          && ( class->bits == BITS_16 ) ) {
            ord = ORD_REALMODE;
        } else {
            name = class->name.u.ptr;
            if( class->flags & CLASS_CODE ) {
                if( stricmp( name, OvlMgrClass ) == 0 ) {
                    ord = ORD_OVLMGR;
                } else if( stricmp( name, BegCodeClassName ) == 0 ) {
                    ord = ORD_BEGCODE;
                } else {
                    ord = ORD_CODE;
                }
            } else if( ( class->segs == NULL )
                || ( class->segs->group == NULL )
                || ( class->segs->group != DataGroup ) ) {
                ord = ORD_OTHER;
            } else {     // it's the DGROUP segments.
                if( stricmp( name, BSSClassName ) == 0 ) {
                    ord = ORD_BSS;
                } else if( stricmp( name, StackClassName ) == 0 ) {
                    ord = ORD_STACK;
                } else if( stricmp( name, BegDataClassName ) == 0 ) {
                    ord = ORD_BEGDGROUP;
                } else if( stricmp( name, DataClassName ) == 0 ) {
                    ord = ORD_DATA;
                } else if( class->flags & CLASS_LXDATA_SEEN ) {
                    ord = ORD_INITDGROUP;
                } else {
                    ord = ORD_UNINITDGROUP;
                }
            }
        }
        /* add the class to the appropriate ring */
        /* 'rings[ord]' points to the _last_ element of the ring */
        if( rings[ord] == NULL ) {
            class->next = class;
        } else {
            class->next = rings[ord]->next;
            rings[ord]->next = class;
        }
        rings[ord] = class;
    }

    /* move the BEGTEXT segment in CODE class to front of segment list */
    class = rings[ORD_CODE];
    if( class != NULL ) {
        do {
            prevseg = class->segs;
            if( prevseg == NULL )
                break;
            currseg = prevseg->next;
            for( ;; ) {
                if( stricmp( currseg->segname.u.ptr, BegTextSegName ) == 0 ) {
                    RingPromote( &class->segs, currseg, prevseg );
                    break;
                }
                if( currseg == class->segs )
                    break;
                prevseg = currseg;
                currseg = currseg->next;
            }
            class = class->next;
        } while( class != rings[ORD_CODE] );
    }

    /* now construct list out of the collected parts. */
    owner = &sect->classes;
    for( i = ORD_FIRST; i <= ORD_LAST; ++i ) {
        if( rings[i] != NULL ) {
            *owner = rings[i]->next;
            owner = &rings[i]->next;
        }
    }
    *owner = NULL;
}

static void SortClasses( section *sect )
/***************************************
 * rebuild the class list in the order specified by the ORDER directive
 * This builds various classes into separate rings, and then joins them
 * together.  Pass class and segment address and output information
 * to the class and segment structures.  Sort segments in a class if
 * information is provided.
 */
{
    class_entry         *DefaultRing;   // Where to put classes that don't match anything
    class_entry         *nextclass;
    class_entry         *class;
    class_entry         **NewRing;
    class_entry         **owner;
    seg_leader          *currseg;
    seg_leader          *prevseg;
    ORDER_CLASS         *MatchClass;
    ORDER_SEGMENT       *MatchSeg;

    DefaultRing = NULL;

    for( class = sect->classes; class != NULL; class = nextclass ) {
        nextclass = class->next;  // Take class out of original ring
        class->next = NULL;
        CheckClassUninitialized( class );
        NewRing = &DefaultRing;  // In case no special class is found
        for( MatchClass = sect->orderlist; MatchClass != NULL; MatchClass = MatchClass->NextClass ) {
            if( stricmp( class->name.u.ptr, MatchClass->Name ) == 0 ) { // search order list for name match
                NewRing = &(MatchClass->Ring);   // if found save ptr to instance
                if( MatchClass->FixedAddr ) {    // and copy any flags or address from it
                    class->flags |= CLASS_FIXED;
                    class->BaseAddr = MatchClass->Base;
                    FmtData.base = 0;  // Otherwise PE will use default and blow up
                }
                if( MatchClass->NoEmit ) {
                    class->flags |= CLASS_NOEMIT;
                }
                break;
            }
        }
        // add the class to front of ring attached to order class, or to default ring
        if( *NewRing == NULL ) {
            class->next = class;
        } else {
            class->next = (*NewRing)->next;
            (*NewRing)->next = class;
        }
        *NewRing = class;
    }
    // Now re-arrange segments in any order classes for which we have segments specified
    for( MatchClass = sect->orderlist; MatchClass != NULL; MatchClass = MatchClass->NextClass ) {
        for( MatchSeg = MatchClass->SegList; MatchSeg != NULL; MatchSeg = MatchSeg->NextSeg ) {
            class = MatchClass->Ring;
            do {
                prevseg = class->segs;
                if( prevseg == NULL )
                    break;
                currseg = prevseg->next;

                for( ;; ) {
                    if( stricmp( currseg->segname.u.ptr, MatchSeg->Name ) == 0 ) {
                        if( MatchSeg->FixedAddr ) {    // and copy any flags or address from it
                            currseg->info |= SEGINF_FIXED;
                            currseg->seg_addr = MatchSeg->Base;
                        }
                        if( MatchSeg->NoEmit ) {
                            currseg->info |= SEGINF_NOEMIT;
                        }
                        RingPromote( &class->segs, currseg, prevseg );
                        break;
                    }
                    if( currseg == class->segs ) {
                        break;
                    }
                    prevseg = currseg;
                    currseg = currseg->next;
                }
                class = class->next;
            } while( class != MatchClass->Ring );
        }
    }
    /* now construct list out of the collected parts. */
    owner = &sect->classes;
    for( MatchClass = sect->orderlist; MatchClass != NULL; MatchClass = MatchClass->NextClass ) {
        if( MatchClass->Ring != NULL ) {
            *owner = MatchClass->Ring->next;
            owner = &(MatchClass->Ring->next);
        }
    }
    if( DefaultRing != NULL ) { // Finish with unmatched ones
        *owner = DefaultRing->next;
        owner = &(DefaultRing->next);
    }
    *owner = NULL;
    // This has to happen after the class list is rebuilt, so it can be searched
    for( MatchClass = sect->orderlist; MatchClass != NULL; MatchClass = MatchClass->NextClass ) {
         if( MatchClass->Copy
           && MatchClass->Ring != NULL ) {   // If this is a duplicate destination, find the source
             for( class = sect->classes; class != NULL; class = class->next ) {
                if( stricmp( MatchClass->SrcName, class->name.u.ptr ) == 0 ) {
                    MatchClass->Ring->DupClass = class;
                    MatchClass->Ring->flags |= CLASS_COPY;
                    break;
                }
            }
        }
    }

}

static void SortSegments( void )
/******************************/
// reorder segments based on COFF name grouping
{
    class_entry         *class;
    seg_leader          *prev;
    seg_leader          *curr;
    seg_leader          *comp;
    seg_leader          *newlist;
    char                *dollarpos;
    size_t              currlen;
    size_t              complen;
    bool                foundgroup;     // so we don't search for OMF only.
    bool                foundmatch;
    bool                added;


    for( class = Root->classes; class != NULL; class = class->next ) {
        foundgroup = false;
        newlist = NULL;
        for( curr = RingPop( &class->segs ); curr != NULL; curr = RingPop( &class->segs ) ) {
            dollarpos = strchr( curr->segname.u.ptr, '$' );
            if( dollarpos != NULL ) {
                currlen = dollarpos - curr->segname.u.ptr;
                foundgroup = true;
            } else {
                currlen = strlen( curr->segname.u.ptr );
            }
            added = false;
            if( foundgroup ) {
                prev = NULL;
                foundmatch = false;
                for( comp = NULL; (comp = RingStep( newlist, comp )) != NULL; ) {
                    complen = strcspn( comp->segname.u.ptr, "$" );
                    if( ( complen == currlen )
                      && ( memcmp( comp->segname.u.ptr, curr->segname.u.ptr, complen ) == 0 ) ) {
                        foundmatch = true;
                        if( strcmp( comp->segname.u.ptr + complen,
                                    curr->segname.u.ptr + currlen ) > 0 ) {
                            InsertPrevRing( &newlist, curr, prev );
                            added = true;
                            break;
                        }
                    } else if( foundmatch ) {
                        InsertPrevRing( &newlist, curr, prev );
                        added = true;
                        break;
                    }
                    prev = comp;
                }
            }
            if( !added ) {
                RingAppend( &newlist, curr );
            }
        }
        class->segs = newlist;
    }
}

void CheckClassOrder( void )
/*********************************/
/* Reorder the classes if DOSSEG flag set or ORDER directive given */
{
    SortSegments();
    if( LinkState & LS_SPEC_ORDER_FLAG ) {
       WalkAllSects( SortClasses );
    } else if( LinkState & LS_DOSSEG_FLAG ) {
       WalkAllSects( ReOrderClasses );
    }
}
