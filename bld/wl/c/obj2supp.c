/****************************************************************************
*
*                            Open Watcom Project
*
* Copyright (c) 2002-2027 The Open Watcom Contributors. All Rights Reserved.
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
* Description:  Utilities for wlink specific parts of objpass2.
*
****************************************************************************/

#include <string.h>
#include "linkstd.h"
#include "reloc.h"
#include "pcobj.h"
#include "newmem.h"
#include "mapio.h"
#include "exeflat.h"
#include "exeqnx.h"
#include "exeelf.h"
#include "loadfile.h"
#include "loados2.h"
#include "loadnov.h"
#include "loadqnx.h"
#include "loadelf.h"
#include "virtmem.h"
#include "objpass2.h"
#include "objstrip.h"
#include "objcalc.h"
#include "impexp.h"
#include "overlays.h"
#include "strtab.h"
#include "carve.h"
#include "permdata.h"
#include "dbgcomm.h"
#include "dbgall.h"
#include "dbgcv.h"
#include "toc.h"
#include "ring.h"
#include "obj2supp.h"


#define TOC_RESTORE_INSTRUCTION     0x804b0004

#define GET_S16( P )                (*(signed_16 *)(P))

#define FIX_POINTER_MASK            (FIX_BASE | FIX_HIGH | FIX_OFFSET_MASK)

typedef struct {
    byte            *data;
    offset          value;      /* value at location being patched */
    addr_type       loc_addr;
    addr_type       target_addr;
    fix_type        type;
    fix_fpp_type    fpp_type;
    boolbit         additive    : 1;
    boolbit         done        : 1;
    boolbit         imported    : 1;
    boolbit         os2_selfrel : 1;
} fix_relo_data;

typedef struct {
    /*
     * members must be in this order
     * first two members are shared
     */
    void            *target;
    fix_type        flags;
    offset          off;
    void            *frame;
    unsigned_8      data[];
} fixupf_type;

typedef struct {
    /*
     * members must be in this order
     * first two members are shared
     */
    void            *target;
    fix_type        flags;
    offset          off;
    unsigned_8      data[];
} fixup_type;

typedef struct {
    /*
     * members must be in this order
     * first two members are shared
     */
    segdata         *sdata;
    fix_type        flags;
} sdata_type;

typedef struct {
    union {
        fixupf_type fixupf;
        fixup_type  fixup;
        sdata_type  sdatatype;
        unsigned_8  buff[40];   /* must be enought for 4 * 64-bit (32 bytes) */
    } u;
} save_fixup;

typedef struct {
    unsigned        rel_size;       /* actual size of reloc item */
    unsigned        fix_size;       /* size of field being fixed up */
    offset          fix_off;        /* start addr of field being fixed */
    reloc_item      item;
} base_reloc;

static offset           LastOptimized;  /* offset last optimized. */
static fix_type         LastOptType;
static segdata          *LastSegData;
static offset           FixupOverflow;

void ResetObj2Supp( void )
/************************/
{
    FixupOverflow = 0;
    LastOptType   = 0;
    LastOptimized = 0xFFFFFFFF;
}

static void DCERelocRef( symbol *sym, bool isdata )
/*************************************************/
{
    if( isdata ) {
        if( (sym->info & SYM_1_VF_REFS_DONE) == 0 ) {
            DataRef( sym );
        }
    } else {
        if( CurrRec.sdata->ispdata
          || CurrRec.sdata->isreldata ) {
            if( !IsTocSym( sym ) ) {       // make sure that if symbol goes,
                AddSymSegEdge( sym, CurrRec.sdata ); // .pdata and .reldata go too
            }
        } else {
            AddEdge( CurrRec.sdata, sym );
        }
    }
}

static void TraceFixup( fix_type type, target_spec *target )
/**********************************************************/
{
#ifdef _EXE
    bool        isovldata;          // true if data and overlaying.
    bool        overlay;            // true if doing overlays;

    overlay = ( (FmtData.type & MK_OVERLAYS) && !FmtData.u.dos.noindirect );
    if( (LinkFlags & LF_STRIP_CODE)
      || overlay ) {
        isovldata = ( (CurrRec.sdata->u.leader->info & SEGINF_OVERLAYED) == 0 );
        if( ObjFormat & OBJFMT_UNSAFE_FIXUPP ) {
            isovldata = true;
        }
#else
    /* unused parameters */ (void)type;

    if( LinkFlags & LF_STRIP_CODE ) {
#endif
        if( target->type == FIX_TARGET_SEG ) {
            if( LinkFlags & LF_STRIP_CODE ) {
                if( target->u.sdata->iscode
                  && target->u.sdata != CurrRec.sdata ) {
                    RefSeg( target->u.sdata );
                }
            }
        } else if( target->type == FIX_TARGET_EXT ) {
            if( LinkFlags & LF_STRIP_CODE ) {
                DCERelocRef( target->u.sym, !CurrRec.sdata->iscode );
            }
#ifdef _EXE
            if( (type & FIX_REL) == 0
              && overlay ) {
                switch( type & FIX_POINTER_MASK ) {
                case FIX_OFFSET_16:
                    if( FmtData.u.dos.ovl_short ) {
                        OvlIndirectCall( target->u.sym );
                    }
                    break;
                case FIX_BASE:
                    OvlIndirectCall( target->u.sym );
                    break;
                case FIX_BASE_OFFSET_16:
                    if( isovldata ) {
                        OvlIndirectCall( target->u.sym );
                    }
                    break;
                }
            }  /* end if( notrelative && overlay ) */
#endif
        } /* end if( a symbol/segment ) */
    }
}

void RelocStartMod( void )
/*******************************/
{
    LastSegData = NULL;
}

static byte     OffsetSizes[] = { 0, 1, 2, 4, 4, 4, 4 };

static unsigned CalcFixupSize( fix_type fixtype )
/***********************************************/
{
    unsigned value;

    value = OffsetSizes[FIX_GET_OFFSET( fixtype )];
    if( fixtype & FIX_BASE ) {
        value += sizeof( unsigned_16 );
    }
    return( value );
}

static unsigned CalcAddendSize( fix_type fixtype )
/************************************************/
{
    if( fixtype & FIX_ADDEND_ZERO ) {
        return( 0 );
    } else if( (fixtype & (FIX_OFFSET_MASK | FIX_BASE)) == FIX_BASE_OFFSET_32 ) {
        return( 2 * sizeof( unsigned_32 ) );
    }
    return( sizeof( unsigned_32 ) );
}

static unsigned CalcSavedFixSize( fix_type fixtype )
/**************************************************/
{
    unsigned    retval;

    if( fixtype & FIX_CHANGE_SEG ) {
        retval = sizeof( sdata_type );
    } else if( FRAME_HAS_DATA( FIX_GET_FRAME( fixtype ) ) ) {
        retval = sizeof( fixupf_type ) + CalcAddendSize( fixtype );
    } else {
        retval = sizeof( fixup_type ) + CalcAddendSize( fixtype );
    }
    return( __ROUND_UP_SIZE( retval, sizeof( void  * ) ) );
}

static void UpdateFramePtr( frame_spec *frame )
/**********************************************
 * do any necessary work to get frame pointing to the right place
 */
{
    switch( frame->type ) {
    case FIX_FRAME_GRP:
        if( CurrMod->flags_fmt == FILE_FMT_INCREMENTAL ) {
            DbgAssert( frame->u.val != 0 );
            frame->u.group = IncGroups[frame->u.val - 1];
        }
        break;
    case FIX_FRAME_EXT:
        frame->u.sym = UnaliasSym( ST_FIND, frame->u.sym );
        DbgAssert( frame->u.sym != NULL );
        break;
    }
}

static void UpdateTargetPtr( target_spec *target )
/*************************************************
 * do any necessary work to get target pointing to the right place
 */
{
    switch( target->type ) {
    case FIX_TARGET_GRP:
        if( CurrMod->flags_fmt == FILE_FMT_INCREMENTAL ) {
            DbgAssert( target->u.val != 0 );
            target->u.group = IncGroups[target->u.val - 1];
        }
        break;
    case FIX_TARGET_EXT:
        target->u.sym = UnaliasSym( ST_FIND, target->u.sym );
        DbgAssert( target->u.sym != NULL );
        break;
    }
}

static void GetFrameAddr( frame_spec *frame, addr_type *frame_addr,
                          addr_type *target_addr, offset off )
/*****************************************************************/
{
    switch( frame->type ) {
    case FIX_FRAME_SEG:
        if( frame->u.sdata == NULL ) {
            LnkMsg( ERR+LOC+MSG_FIXUP_MISSING_THREAD, "dA", frame->type, target_addr );
            break;
        }
        *frame_addr = frame->u.sdata->u.leader->seg_addr;
        frame_addr->off += frame->u.sdata->u1.delta;
        break;
    case FIX_FRAME_GRP:
        *frame_addr = frame->u.group->addr;
        break;
    case FIX_FRAME_EXT:
        *frame_addr = frame->u.sym->addr;
        break;
    case FIX_FRAME_ABS:
        frame_addr->seg = frame->u.abs;
        break;
    case FIX_FRAME_LOC:
        *frame_addr = CurrRec.addr;
        frame_addr->off += off;
        break;
    case FIX_FRAME_TARG:
    case FIX_FRAME_FLAT:
        *frame_addr = *target_addr;
        break;
    }
}

static void GetTargetAddr( target_spec *target, addr_type *target_addr )
/**********************************************************************/
{
    switch( target->type ) {
    case FIX_TARGET_SEG:
        *target_addr = target->u.sdata->u.leader->seg_addr;
        target_addr->off += target->u.sdata->u1.delta;
        break;
    case FIX_TARGET_GRP:
        *target_addr = target->u.group->addr;
        break;
    case FIX_TARGET_EXT:
        *target_addr = target->u.sym->addr;
        break;
    case FIX_TARGET_ABS:
        target_addr->seg = target->u.abs;
        break;
    }
}

static void MapFramePtr( frame_spec *frame, void **targ )
/*******************************************************/
{
    switch( frame->type ) {
    case FIX_FRAME_SEG:
        *targ = CarveGetIndex( CarveSegData, *targ );
        break;
    case FIX_FRAME_GRP:
        *targ = (void *)(pointer_uint)frame->u.group->num;
        break;
    case FIX_FRAME_EXT:
        *targ = CarveGetIndex( CarveSymbol, *targ );
        break;
    }
}

static void MapTargetPtr( target_spec *target, void **targ )
/**********************************************************/
{
    switch( target->type ) {
    case FIX_TARGET_SEG:
        *targ = CarveGetIndex( CarveSegData, *targ );
        break;
    case FIX_TARGET_GRP:
        *targ = (void *)(pointer_uint)target->u.group->num;
        break;
    case FIX_TARGET_EXT:
        *targ = CarveGetIndex( CarveSymbol, *targ );
        break;
    }
}

static segdata *GetTargetSegData( target_spec *target )
/*****************************************************/
{
    segdata     *sdata;
    seg_leader  *leader;

    sdata = NULL;
    switch( target->type ) {
    case FIX_TARGET_SEG:
        sdata = target->u.sdata;
        break;
    case FIX_TARGET_GRP:
        leader = Ring2First( target->u.group->leaders );
        if( leader != NULL ) {
            sdata = Ring2First( leader->pieces );
        }
        break;
    case FIX_TARGET_EXT:
        sdata = target->u.sym->p.sdata;
        break;
    }
    return( sdata );
}

static bool IsReadOnly( segdata *sdata )
/**************************************/
{
    return( sdata->iscode
        || ( sdata->u.leader->group != NULL )
        && (sdata->u.leader->group->segflags & SEG_READ_ONLY) );
}

static void CheckRWData( target_spec *target, addr_type *loc_addr )
/*****************************************************************/
{
    symbol sym;

    if( (FmtData.type & MK_WIN_NE)
      && FmtData.u.os2fam.chk_seg_relocs
      && IsReadOnly( LastSegData ) ) {
        if( !IS_SYM_IMPORTED( target->u.sym )
          && !IsReadOnly( GetTargetSegData( target ) ) ) {
            if( !IS_DBG_INFO( CurrRec.sdata->u.leader ) ) {
                if( target->type == FIX_TARGET_SEG ) {
                    sym.name.u.ptr = target->u.sdata->u.leader->segname.u.ptr;
                    LnkMsg( WRN+LOC+MSG_RELOC_TO_RWDATA_SEG, "aS", loc_addr, &sym );
                } else if( target->type == FIX_TARGET_EXT ) {
                    LnkMsg( WRN+LOC+MSG_RELOC_TO_RWDATA_SEG, "aS", loc_addr, target->u.sym );
                }
            }
        }
    }
}

static bool IsTargAbsolute( target_spec *target )
/***********************************************/
{
    return( ( target->type == FIX_TARGET_SEG ) && target->u.sdata->isabs
        || ( target->type == FIX_TARGET_EXT ) && (target->u.sym->info & SYM_ABSOLUTE) );
}

static void FixFrameValue( frame_type type, void **targ )
/*******************************************************/
{
    switch( type ) {
    case FIX_FRAME_SEG:
        *targ = CarveMapIndex( CarveSegData, *targ );
        break;
    case FIX_FRAME_EXT:
        *targ = CarveMapIndex( CarveSymbol, *targ );
        break;
    }
}

static void FixTargetValue( target_type type, void **targ )
/*********************************************************/
{
    switch( type ) {
    case FIX_TARGET_SEG:
        *targ = CarveMapIndex( CarveSegData, *targ );
        break;
    case FIX_TARGET_EXT:
        *targ = CarveMapIndex( CarveSymbol, *targ );
        break;
    }
}

size_t RelocMarkSyms( void *_save )
/********************************/
{
    save_fixup  *save = _save;
    frame_type  frame;
    target_type target;
    symbol      *sym;
    fix_type    fixtype = save->u.sdatatype.flags;

    if( fixtype & FIX_CHANGE_SEG ) {
        save->u.sdatatype.sdata = CarveMapIndex( CarveSegData, save->u.sdatatype.sdata );
    } else {
        frame = FIX_GET_FRAME( fixtype );
        if( FRAME_HAS_DATA( frame ) ) {
            FixFrameValue( frame, &save->u.fixupf.frame );
        }
        target = FIX_GET_TARGET( fixtype );
        FixTargetValue( target, &save->u.fixup.target );
        if( target == FIX_TARGET_EXT ) {
            sym = (symbol *)save->u.fixup.target;
            sym->info |= SYM_RELOC_REFD;
            sym = UnaliasSym( ST_FIND, sym );
            sym->info |= SYM_RELOC_REFD;
        }
    }
    return( CalcSavedFixSize( fixtype ) );
}

static bool MemIsZero( unsigned_8 *mem, unsigned size )
/*****************************************************/
{
    while( size-- > 0 ) {
        if( *mem != 0 )
            return( false );
        mem++;
    }
    return( true );
}

static void PatchOffset( fix_relo_data *fix, offset val, bool isdelta )
/*********************************************************************/
/* patch offsets into the loaded object */
{
    byte        *code;
    offset      oldval;

    FixupOverflow = 0;
    if( val == 0 )
        return;
    code = fix->data;
    if( fix->type & FIX_SHIFT ) {
        if( val & 3 ) {
            LnkMsg( WRN+LOC+MSG_REL_NOT_ALIGNED, "a", &fix->loc_addr );
        }
        val >>= 2;
    }
    switch( fix->type & FIX_OFFSET_MASK ) {
    case FIX_OFFSET_8:
        if( fix->type & FIX_HIGH ) {
            val >>= 8;
        }
        MPUT_8( code, MGET_U8( code ) + val );
        break;
    case FIX_OFFSET_16:
        if( fix->type & FIX_HIGH ) {
            val >>= 16;
        }
        /* fall through */
    case FIX_NO_OFFSET:         // used for FIX_BASE
        if( fix->type & FIX_SIGNED ) {
            oldval = val;
            val += GET_S16( code );
            if( isdelta ) {
                if( (soffset)val > 0x7FFF ) {
                    val = val & 0xFFFF;
                    if( val > 0x7FFF ) {
                        FixupOverflow = 1;
                        val -= 0x10000;
                    }
                }
            } else {
                if( ( oldval >> 16 ) < ( val >> 16 ) ) {
                    FixupOverflow = 1;
                } else if( (fix->type & FIX_SIGNED)
                  && ( oldval >> 16 ) == ( val >> 16 )
                  && ( (signed_16)( val & 0xFFFF ) < 0 ) ) {
                    FixupOverflow = 1;
                }
            }
        } else {
            val += MGET_U16_UN( code );
        }
        MPUT_16_UN( code, val );
        break;
    case FIX_OFFSET_21:
        oldval = MGET_U32_UN( code );
        val += oldval;
        oldval &= 0xFFE00000;
        val &= 0x001FFFFF;
        MPUT_32_UN( code, oldval | val );
        break;
    case FIX_OFFSET_26:     // Processing is the same, except FIX_OFFSET_26
    case FIX_OFFSET_24:     // uses FIX_SHIFT (it's really a 28-bit offset)
        /* ARM A32 branches keep cond/opcode in bits 31:24, so use a
           24-bit mask there; the 26-bit mask below is for the other
           targets (e.g. PPC branches, whose field is in bits 25:2). */
        if( LinkState & LS_HAVE_ARM_CODE ) {
            /* Add to the stored field (the addend patched in by the
               Pass-1 StoreFixup call, e.g. -8 bytes for the A32 PC+8
               bias) modulo 2^24, keeping bits 31:24. */
            oldval = MGET_U32_UN( code );
            val += oldval & 0x00FFFFFF;
            oldval &= 0xFF000000;
            val &= 0x00FFFFFF;
            MPUT_32_UN( code, oldval | val );
        } else {
            oldval = MGET_U32_UN( code );
            val += oldval;
            oldval &= 0xFC000000;
            val &= 0x03FFFFFF;
            MPUT_32_UN( code, oldval | val );
        }
        break;
    case FIX_OFFSET_32:
        oldval = MGET_U32_UN( code );
        MPUT_32_UN( code, oldval + val );
        break;
    default:
        LnkMsg( ERR+LOC+MSG_BAD_RELOC_TYPE, NULL );
    }
}

void StoreFixup( offset off, fix_type type, frame_spec *frame, target_spec *target, offset addend )
/*************************************************************************************************/
{
    save_fixup      save;
    fix_relo_data   fix;
    unsigned        size;
    fix_type        fixtype;
    unsigned_8      *data;

    if( LastSegData != CurrRec.sdata ) {
        DbgAssert( CurrRec.sdata != NULL );
        LastSegData = CurrRec.sdata;
        save.u.sdatatype.flags = FIX_CHANGE_SEG;
        save.u.sdatatype.sdata = CurrRec.sdata;
        PermSaveFixup( save.u.buff, __ROUND_UP_SIZE( sizeof( sdata_type ), sizeof( void * ) ) );
    }
    fixtype = type | FIX_SET_TARGET( target->type ) | FIX_SET_FRAME( frame->type );
    save.u.fixup.off = off + CurrRec.obj_offset;
    save.u.fixup.target = target->u.ptr;
    if( ObjFormat & OBJFMT_UNSAFE_FIXUPP ) {
        fixtype |= FIX_UNSAFE;
    }
    if( FRAME_HAS_DATA( frame->type ) ) {
        save.u.fixupf.frame = frame->u.ptr;
        data = save.u.fixupf.data;
    } else {
        data = save.u.fixup.data;
    }
    size = CalcFixupSize( type );
    if( CurrRec.data != NULL ) {
        memcpy( data, CurrRec.data + off, size );
    } else {
        ReadInfo( CurrRec.sdata->vm.ptr + save.u.fixup.off, data, size );
    }
    fix.type = type;
    fix.data = data;
    if( (type & (FIX_OFFSET_MASK | FIX_HIGH)) == FIX_HIGH_OFFSET_16 ) {
        addend += FixupOverflow << 16;
    }
    PatchOffset( &fix, addend, true );
    if( MemIsZero( data, size ) ) {
        fixtype |= FIX_ADDEND_ZERO;
    }
    save.u.fixup.flags = fixtype;
    PermSaveFixup( save.u.buff, CalcSavedFixSize( fixtype ) );
    TraceFixup( fixtype, target );
    if( CurrRec.data != NULL ) {
        memcpy( CurrRec.data + off, data, size );
    }
    /* Pass2 reads the patched bytes back from the VM buffer
       (Relocate), so store the addend there as well as in
       CurrRec.data. Skip segments without an allocated VM
       buffer: dead/uninitialized ones, and comdats whose buffer
       is allocated only later from the updated CurrRec.data
       (ORL: DefNosymComdats; OMF: StoreInfoData). */
    if( ( !CurrRec.sdata->isdead && !CurrRec.sdata->isuninit )
      && ( !CurrRec.sdata->iscdat || CurrRec.sdata->hascdatsym ) ) {
        PutInfo( CurrRec.sdata->vm.ptr + save.u.fixup.off, data, size );
    }
}

size_t IncSaveRelocs( void *_save )
/*********************************/
{
    save_fixup  *save = _save;
    segdata     *sdata;
    target_spec target;
    size_t      fixsize;
    unsigned    datasize;
    unsigned_8  *data;
    fix_type    fixtype = save->u.sdatatype.flags;

    fixsize = CalcSavedFixSize( fixtype );
    if( fixtype & FIX_CHANGE_SEG ) {
        sdata = save->u.sdatatype.sdata;
        if( !sdata->isdead ) {
            LastSegData = sdata;
        } else {
            LastSegData = NULL;
        }
    } else if( LastSegData != NULL ) {
        target.type = FIX_GET_TARGET( fixtype );
        target.u.ptr = save->u.fixup.target;
        datasize = CalcFixupSize( fixtype );
        if( fixtype & FIX_ADDEND_ZERO ) {
            PutInfoNulls( LastSegData->vm.ptr + save->u.fixup.off, datasize );
        } else {
            if( FRAME_HAS_DATA( FIX_GET_FRAME( fixtype ) ) ) {
                data = save->u.fixupf.data;
            } else {
                data = save->u.fixup.data;
            }
            PutInfo( LastSegData->vm.ptr + save->u.fixup.off, data, datasize );
        }
        TraceFixup( fixtype, &target );
    }
    PermSaveFixup( save, fixsize );
    return( fixsize );
}

static void DumpReloc( base_reloc *breloc )
/*****************************************/
{
    WriteReloc( CurrRec.sdata->u.leader->group, breloc->fix_off, &breloc->item, breloc->rel_size );
#ifdef _OS2
    if( FmtData.type & (MK_OS2_FLAT | MK_WIN_VXD) ) {
        if( ( OSF_PAGE_SIZE - (breloc->fix_off & OSF_PAGE_MASK) ) < breloc->fix_size ) {
            /*
             * stupid relocation has been split across two
             * pages, have to duplicate the entry
             */
            breloc->item.os2f.r32_soff -= OSF_PAGE_SIZE;
            WriteReloc( CurrRec.sdata->u.leader->group, breloc->fix_off + OSF_PAGE_SIZE, &breloc->item, breloc->rel_size );
        }
    }
#endif
}

static void InitReloc( base_reloc *breloc )
/*****************************************/
{
    breloc->rel_size = FmtRelocSize;
}

static unsigned FindGroupIdx( segment seg )
/******************************************/
{
    group_entry *group;
    unsigned    index;

    index = 1;
    for( group = Groups; group != NULL; group = group->next ) {
        if( group->addr.seg == seg ) {
            return( index );
        }
        index++;
    }
    return( 0 );
}

#ifdef _QNX
static void MakeQNXFloatReloc( fix_relo_data *fix )
/*************************************************/
{
    qnx_reloc_item  qnx_reloc;

    if( FmtData.u.qnx.gen_seg_relocs ) {
        qnx_reloc.reloc_offset = fix->loc_addr.off | ( (unsigned_32)fix->fpp_type << 28 );
        qnx_reloc.segment = ToQNXIndex( fix->loc_addr.seg );
        WriteQNXFloatReloc( &qnx_reloc );
    }
}
#endif


#ifdef _OS2

static byte OS2OffsetFixTypeMap[] = {
    OSF_SOURCE_UNDEFINED,
    OSF_SOURCE_BYTE,
    OSF_SOURCE_OFF_16,
    OSF_SOURCE_UNDEFINED,
    OSF_SOURCE_OFF_32,
    OSF_SOURCE_UNDEFINED
};

static byte OS2SegmentedFixTypeMap[] = {
    OSF_SOURCE_SEG,
    OSF_SOURCE_UNDEFINED,
    OSF_SOURCE_PTR_32,
    OSF_SOURCE_UNDEFINED,
    OSF_SOURCE_PTR_48,
    OSF_SOURCE_UNDEFINED
};

static unsigned MapOS2FixType( fix_type type )
/********************************************/
{
    unsigned    off;

    off = FIX_GET_OFFSET( type );
    if( type & FIX_BASE ) {
        return( OS2SegmentedFixTypeMap[off] );
    }
    return( OS2OffsetFixTypeMap[off] );
}

static void MakeWindowsFloatReloc( fix_relo_data *fix )
/*****************************************************/
{
    base_reloc      breloc;
    os2_reloc_item  *os2item;

    InitReloc( &breloc );
    breloc.fix_off = 0;
    os2item = &breloc.item.os2;
    os2item->fixtype = MapOS2FixType( fix->type );
    os2item->reloc_offset = fix->loc_addr.off - CurrRec.sdata->u.leader->group->addr.off;
    os2item->reloc_type = OSFIXUP | ADDITIVE;
    os2item->put.fltpt = fix->fpp_type;
    DumpReloc( &breloc );
}
#endif

static offset GetSegOff( segdata *sdata )
/***************************************/
{
    return( sdata->u1.delta + sdata->u.leader->seg_addr.off );
}

static void CheckPartialRange( fix_relo_data *fix, offset off,
                               unsigned_32 mask, unsigned_32 topbit )
/*******************************************************************/
{
    unsigned_32 utemp;
    signed_32   temp;

    utemp = MGET_U32_UN( fix->data ) & mask;
    if( utemp & topbit ) {      // it is negative
        utemp |= ~mask; // do a bogus sign extension
    }
    temp = utemp;
    if( fix->type & FIX_SHIFT ) {
        temp += off / 4;
    } else {
        temp += off;
    }
    if( ( temp < -(signed_32)topbit )
      || ( temp >= (signed_32)topbit ) ) {
        LnkMsg( ERR+LOC+MSG_FIXUP_OFF_RANGE, "a", &fix->loc_addr );
    }
}

static bool CheckSpecials( fix_relo_data *fix, target_spec *target )
/******************************************************************/
{
    offset      off;
    offset      pos;
    unsigned    fixsize;
    group_entry *group;
    segdata     *sdata;
    fix_type    special;

#ifdef _ELF
    if( FmtData.type & MK_ELF ) {
        if( (fix->type & FIX_REL) == 0 ) {
            return( false );
        }
  #if 0
    XXX: this is not the right thing to do for elf-i386
        if( fix->loc_addr.seg != fix->target_addr.seg ) {
            return( false );
        }
  #endif
    }
#endif
#if defined( _QNX ) || defined( _OS2 )
    if( ( fix->fpp_type != FPP_NONE ) ) {
  #ifdef _QNX
        if( FmtData.type & MK_QNX ) {
            if( fix->fpp_type != FPP_IGNORE ) {
                MakeQNXFloatReloc( fix );
            }
            return( true );
        }
  #endif
  #ifdef _OS2
        if( FmtData.type & MK_WIN_NE ) {
            if( fix->fpp_type != FPP_IGNORE ) {
                MakeWindowsFloatReloc( fix );
            }
            return( true );
        }
  #endif
    }
#endif
    special = fix->type & FIX_SPECIAL_MASK;
    if( ( special == FIX_TOC )
      || ( special == FIX_TOCV ) ) {
        pos = 0;
        if( special == FIX_TOCV ) {
            DbgAssert( target->type == FIX_TARGET_EXT );
#ifdef _OS2
            pos = FindSymPosInTocv( target->u.sym );
#endif
        } else {
            if( target->type  == FIX_TARGET_EXT ) {
                pos = FindSymPosInToc( target->u.sym );
            } else {
                sdata = GetTargetSegData( target );
                off = fix->target_addr.off - GetSegOff( sdata );
                pos = FindSdataOffPosInToc( sdata, off );
            }
        }
        DbgVerify( ( pos % 4 ) == 0, "symbol not in toc" );
        if( fix->type & FIX_OFFSET_16 ) {
            MPUT_16_UN( fix->data, pos );
        } else {
            MPUT_32_UN( fix->data, pos );
        }
        return( true );
    } else if( special == FIX_IFGLUE ) {
        if( ( target->type == FIX_TARGET_EXT )
          && IS_SYM_IMPORTED( target->u.sym ) ) {
            MPUT_32_UN( fix->data, TOC_RESTORE_INSTRUCTION );
        }
        return( true );
    }
    if( (fix->type & FIX_REL) == 0 )
        return( false );
#ifdef _OS2
    if( FmtData.type & (MK_OS2_FLAT | MK_WIN_VXD) ) {
        /*
         * OS/2 V2 relative fixups to imported items or other objects
         * require special handling
         */
        if( fix->imported )
            return( false );
        if( fix->loc_addr.seg != fix->target_addr.seg ) {
            return( false );
        }
    }
#endif
    if( (fix->type & FIX_ABS)
      && (FmtData.type & MK_QNX) == 0 ) {
        LnkMsg( ERR+LOC+MSG_BAD_ABS_FIXUP, "a", &fix->loc_addr );
        return( true );
    }
    if( fix->type & FIX_BASE ) {
        LnkMsg( ERR+LOC+MSG_BAD_REL_FIXUP, "a", &fix->loc_addr );
        return( true );
    }
    if( fix->imported ) {
#ifdef _OS2
        if( FmtData.type & MK_NE ) {  // can not get at a DLL relatively
            LnkMsg( ERR+LOC+MSG_DLL_IN_REL_RELOC, "a", &fix->loc_addr );
            return( true );
        }
#endif
#ifdef _ELF
        if( FmtData.type & MK_ELF ) {
            return( false );
        }
#endif
#ifdef _NOVELL
        if( FmtData.type & MK_NOVELL ) {
            if( ( (fix->type & FIX_OFFSET_MASK) != FIX_OFFSET_32 )
              || (fix->type & FIX_BASE) ) {
                LnkMsg( ERR+LOC+MSG_BAD_IMP_REL_RELOC, "a", &fix->loc_addr );
            } else {                           // true == isrelative.
                AddNovImpReloc( target->u.sym, fix->loc_addr.off, true,
                                fix->loc_addr.seg == DATA_SEGMENT );
                /*
                 * I don't know why the novell linker does this, but it does.
                 */
                PatchOffset( fix, (offset)-4, true );
            }
        }
#endif
        return( true );
    }
    /* XXX: MK_ELF must not be included for non-i386 */
    if( FmtData.type & (MK_PROT_MODE & ~(MK_OS2_FLAT | MK_WIN_VXD | MK_PE | MK_ELF)) ) {
        if( ( fix->loc_addr.seg != fix->target_addr.seg )
          && (fix->type & FIX_ABS) == 0 ) {
            //must have same file segment.
            if( FmtData.type & MK_ID_SPLIT ) {
                LnkMsg( ERR+LOC+MSG_NOV_NO_CODE_DATA_RELOC, "a", &fix->loc_addr );
            } else {
                LnkMsg( ERR+LOC+MSG_REL_NOT_SAME_SEG, "a", &fix->loc_addr );
            }
            return( true );
        }
    }
    if( FmtData.type & MK_LINEARIZE ) {
        group = FindGroup( fix->target_addr.seg );
        if( group == NULL ) {           // can happen for IAT symbols.
            off = 0;
        } else {
            off = group->linear;
        }
        group = FindGroup( fix->loc_addr.seg );
        if( group != NULL ) {
            off -= group->linear;
        }
        off += fix->target_addr.off - fix->loc_addr.off;
    } else if( FmtData.type & (MK_32BIT | MK_QNX) ) {
        off = fix->target_addr.off - fix->loc_addr.off;
        if( fix->type & FIX_ABS ) {
            off -= FindGroup( fix->loc_addr.seg )->linear;
        }
#ifdef _DOS16M
    } else if( FmtData.type & MK_DOS16M ) {
        off = SUB_16M_ADDR( fix->target_addr, fix->loc_addr );
#endif
    } else {
        off = SUB_REAL_ADDR( fix->target_addr, fix->loc_addr );
    }
    fixsize = CalcFixupSize( fix->type );
    if( (fix->type & FIX_NOADJ) == 0 ) {
        off -= fixsize;
    }
    if( fix->type == FIX_OFFSET_16 ) {
        if( off + ( fix->loc_addr.off + fixsize ) >= 0x10000 ) {
            LnkMsg( ERR+LOC+MSG_FIXUP_OFF_RANGE, "a", &fix->loc_addr );
        }
    } else if( fix->type == FIX_OFFSET_21 ) {
        CheckPartialRange( fix, off, 0x001FFFFF, 0x00100000 );
    } else if( (fix->type & FIX_OFFSET_MASK) == FIX_OFFSET_24 ) {
        if( LinkState & LS_HAVE_ARM_CODE ) {
            /* A32 branch: the byte delta must fit a signed 24-bit
               word offset, i.e. lie in [-32MB, 32MB). */
            soffset delta = (soffset)off;
            if( delta < -(soffset)0x02000000 || delta >= (soffset)0x02000000 ) {
                LnkMsg( ERR+LOC+MSG_FIXUP_OFF_RANGE, "a", &fix->loc_addr );
            }
        } else { // NYI: repair PPC damage here
            CheckPartialRange( fix, off, 0x03FFFFFF, 0x02000000 );
        }
    }
    PatchOffset( fix, off, true );
    fix->os2_selfrel = (FmtData.type & MK_OS2_LX) && FmtData.u.os2fam.gen_rel_relocs;
    return( !( fix->os2_selfrel || (fix->type & FIX_ABS) ) );
}

static offset FindRealAddr( fix_relo_data *fix )
/**********************************************/
{
    group_entry *group;
    offset      off;
    bool        dbiflat;

    off = fix->target_addr.off;
    dbiflat = DBINoReloc( CurrRec.sdata->u.leader );
    if ( CurrRec.sdata->u.leader->dbgtype == HLL_LINE ) { // FIXME! DBINoReloc() abuse here?
        dbiflat = false;
    }
    if( (fix->type & FIX_ABS)
      || dbiflat
      && (CurrMod->flags_mod & MOD_FLATTEN_DBI) == 0 ) {
        return( off );
    }
    if( (FmtData.type & (MK_OS2_FLAT | MK_WIN_VXD | MK_LINEARIZE | MK_QNX_FLAT))
      && (fix->type & FIX_SEC_REL) == 0 ) {
        if( (FmtData.type & (MK_OS2_LE | MK_WIN_VXD))
          && !dbiflat )
            return( off );
        /*
         * put the correct value in so that internal fixups
         * don't have to be applied if everything loads in the
         * right spot.
         */
        group = FindGroup( fix->target_addr.seg );
        if( group == NULL )                  // can happen with dbi relocs
            return( off );
        off += ( group->linear - group->addr.off );
        if( FmtData.type & MK_LINEARIZE ) {
            if( (fix->type & FIX_NO_BASE) == 0 ) {
                off += FmtData.base;
            }
            /*
             * want dbi addresses relative to 0, but not for ELF
             * (perhaps absolute for others too, later)
             */
            if( dbiflat
              && (FmtData.type & MK_ELF) == 0 ) {
                off -= Groups->linear;
            }
        }
        if( dbiflat
          && (FmtData.type & MK_ELF) == 0 ) {
            off -= FmtData.base;
        }
    }
    return( off );
}

static void PatchData( fix_relo_data *fix )
/*****************************************/
{
    byte        *data;
    segment     segval;
    bool        isdbi;

    data = fix->data;
    fix->additive = false;
    if( fix->imported
      && (FmtData.type & (MK_OS2_FLAT | MK_WIN_VXD)) ) {
        fix->value = fix->target_addr.off;
    } else {
        fix->value = 0;
    }
    switch( fix->type & FIX_OFFSET_MASK ) {
    case FIX_OFFSET_8:
        fix->value += MGET_U8( data );
        break;
    case FIX_OFFSET_16:
        fix->value += MGET_U16_UN( data );
        break;
    case FIX_OFFSET_21:
    case FIX_OFFSET_24:
    case FIX_OFFSET_26:
        if( fix->type & FIX_SHIFT ) {
            unsigned_32 mask;
            unsigned_32 topbit;
            unsigned_32 utemp;

            /* Extract the shifted field, sign-extended, using the
               same widths as PatchOffset: 21 bits for FIX_OFFSET_21,
               the low 24 bits for ARM branches, 26 bits otherwise. */
            if( (fix->type & FIX_OFFSET_MASK) == FIX_OFFSET_21 ) {
                mask = 0x001FFFFF;
                topbit = 0x00100000;
            } else if( LinkState & LS_HAVE_ARM_CODE ) {
                mask = 0x00FFFFFF;
                topbit = 0x00800000;
            } else {
                mask = 0x03FFFFFF;
                topbit = 0x02000000;
            }
            utemp = MGET_U32_UN( data ) & mask;
            if( utemp & topbit ) {      // it is negative
                utemp |= ~mask;         // sign extend
            }
            fix->value += (offset)(utemp << 2);
        } else {
            fix->value += MGET_U32_UN( data );
        }
        break;
    case FIX_OFFSET_32:
        fix->value += MGET_U32_UN( data );
        break;
    }
    /*
     * Catch the ELF FIX_NOADJ cases CheckSpecials didn't handle.
     * NB: Other fixup types besides LX imports likely need the same treatment.
     */
    if( (fix->type & FIX_NOADJ)
      && fix->imported
      && (FmtData.type & (MK_OS2_FLAT | MK_WIN_VXD)) ) {
        fix->value += CalcFixupSize( fix->type );
        fix->type  &= FIX_NOADJ;    /* This flag isn't interesting anymore. */
    }
    if( fix->value != 0 )
        fix->additive = true;
    if( fix->type & FIX_REL )
        return;
    isdbi = DBINoReloc( CurrRec.sdata->u.leader );
    if( fix->imported ) {
        if( isdbi ) {
            fix->target_addr.off = 0;      // crazy person has imports in the dbi
            fix->target_addr.seg = 0;
        } else {
            return;
        }
    }
    if( (fix->type & FIX_ABS)
      && (FmtData.type & (MK_QNX | MK_DOS16M)) == 0
      || isdbi ) {
        fix->done = true;
    }
    if( (fix->type & FIX_BASE) == 0 ) {     // it's offset only
        if( !( (FmtData.type & MK_WIN_NE)
          && (fix->type & FIX_LOADER_RES) ) ) {
            PatchOffset( fix, FindRealAddr( fix ), false );
            if( (FmtData.type & (MK_ELF | MK_QNX | MK_PE | MK_OS2_FLAT | MK_WIN_VXD | MK_NOVELL | MK_PHAR_REX | MK_RAW)) == 0
              || (FmtData.type & MK_OS2_LX)
              && !FmtData.u.os2fam.gen_int_relocs ) {
                fix->done = true;
            }
        }
    } else {
        /*
         * its a seg reloc and maybe an offset as well.
         */
        if( (fix->type & FIX_OFFSET_MASK) != FIX_NO_OFFSET ) {
            if( !fix->done
              && (FmtData.type & (MK_NE | MK_OS2_FLAT | MK_WIN_VXD)) )
                return;
            PatchOffset( fix, FindRealAddr( fix ), false );
            data += OffsetSizes[FIX_GET_OFFSET( fix->type )];
        }
        if( FmtData.type & MK_PROT_MODE ) {
            MPUT_16_UN( data, 0 );
        }
#if defined( _DOS16M ) || defined( _PHARLAP )
        if( FmtData.type & (MK_DOS16M | MK_PHAR_MULTISEG) ) {
            MPUT_16_UN( data, fix->target_addr.seg );
            return;
        }
#endif
#ifdef _RDOS
        if( FmtData.type & MK_RDOS ) {
            segval = fix->target_addr.seg;
            if( segval == FmtData.u.rdos.code_seg ) {
                segval = FmtData.u.rdos.code_sel;
            } else if( segval == FmtData.u.rdos.data_seg ) {
                segval = FmtData.u.rdos.data_sel;
            } else {
                LnkMsg( ERR+LOC+MSG_BAD_RELOC_TYPE, NULL );
            }
            if( segval == 0 ) {
                LnkMsg( ERR+LOC+MSG_BAD_RELOC_TYPE, NULL );
            }
            MPUT_16_UN( data, segval );
            return;
        }
#endif
        if( fix->done
          || (FmtData.type & (MK_QNX | MK_DOS)) ) {
            if( isdbi
              && (LinkFlags & (LF_CV_DBI_FLAG | LF_HLL_DBI_FLAG)) ) {    // FIXME
                segval = FindGroupIdx( fix->target_addr.seg );
            } else if( fix->type & FIX_ABS ) {
                /* MASM 5.1 stuffs abs seg length in displacement; ignore it like LINK. */
                segval = fix->target_addr.seg;
            } else {
                segval = MGET_U16_UN( data ) + fix->target_addr.seg;
            }
            MPUT_16_UN( data, segval );
        }
    }
}

#define FAR_CALL_ID     0x9A
#define FAR_JMP_ID      0xEA
#define NOP_ID          0x90
#define SS_OVERRIDE     0x36
#define CS_OVERRIDE     0x3e
#define PUSHCS_ID       0x0e
#define NEAR_CALL_ID    0xe8
#define NEAR_JMP_ID     0xE9
#define MOV_AXAX_ID     0xC089

static bool FarCallOpt( fix_relo_data *fix )
/******************************************/
{
    byte        *code;
    unsigned_16 temp16 = 0;
    unsigned_32 temp32 = 0;
    byte        instruction;
    bool        is32bit;

    /*
     * the sequence of instructions NOP  PUSH CS (near)CALL offset is much
     * faster than (far)CALL segment:offset. So whenever a far call ends up in
     * the same segment as the thing that it is calling, replace the far call
     * with the near call sequence. Note this can potentially wreck jump tables,
     * so rely on the code generator to say when it is safe to do so.
     * this also positions the call so that it returns on an even address
     * to make things go slightly faster. This uses segment overrides rather than
     * NOP's where possible since they are faster, and if there are two far
     * calls in a row, it detects this and uses segment overrides on both the
     * push and the call to avoid the pair of NOP's
     * this also replaces far JMP's with (near) JMP MOV AX,AX
     */

    /*
     * optimization is valid only for Intel CPU
     */
    if( LinkState & (LS_HAVE_MACHTYPE_MASK & ~LS_HAVE_X86_CODE) )
        return( false );
    if( fix->type & FIX_UNSAFE )
        return( false );
    if( fix->imported )
        return( false );
    if( fix->type & FIX_ABS )
        return( false );
    if( (fix->type & FIX_POINTER_MASK) == FIX_BASE_OFFSET_16 ) {
        is32bit = false;
    } else if( (fix->type & FIX_POINTER_MASK) == FIX_BASE_OFFSET_32 ) {
        is32bit = true;
    } else {
        return( false );
    }
    if( fix->data == CurrRec.data )  // can we assume this?
        return( false );
    if( fix->loc_addr.seg != fix->target_addr.seg )
        return( false );
    if( !(CurrRec.sdata->canfarcall
      || CurrRec.sdata->iscode) )
        return( false );
    code = fix->data - 1;
    instruction = MGET_U8( code );
    if( ( instruction == FAR_CALL_ID )
      || ( instruction == FAR_JMP_ID ) ) {
        fix->done = true;
        if( is32bit ) {
            temp32 = MGET_U32_UN( code + 1 );
        } else {
            temp16 = MGET_U16_UN( code + 1 );
        }
        if( FmtData.type & (MK_NE | MK_OS2_FLAT | MK_WIN_VXD) ) {
            if( is32bit ) {
                temp32 += fix->target_addr.off;     // haven't done this for OS/2
            } else {
                temp16 += fix->target_addr.off;     // haven't done this for OS/2
            }
        }
        if( instruction == FAR_JMP_ID ) {
            MPUT_8( code, NEAR_JMP_ID );
            if( is32bit ) {
                temp32 -= fix->loc_addr.off + 4;   //fix the offset
                MPUT_32_UN( code + 1, temp32 );
                MPUT_16_UN( code + 5, MOV_AXAX_ID );
            } else {
                temp16 -= fix->loc_addr.off + 2;   //fix the offset
                MPUT_16_UN( code + 1, temp16 );
                MPUT_16_UN( code + 3, MOV_AXAX_ID );
            }
        } else {
            MPUT_8( code, PUSHCS_ID );
            if( is32bit ) {
                temp32 -= fix->loc_addr.off + 6; //fix the offset
            } else {
                temp16 -= fix->loc_addr.off + 4; //fix the offset
            }
            if( fix->loc_addr.off & 0x1 ) {  // odd address, so put nop last
                MPUT_8( code + 1, NEAR_CALL_ID );
                if( is32bit ) {
                    MPUT_8( code + 6, NOP_ID );
                    temp32 += 1;            // adjust for different call loc.
                } else {
                    MPUT_8( code + 4, NOP_ID );
                    temp16 += 1;            // adjust for different call loc.
                }
                code -= 1;
                LastOptimized = fix->loc_addr.off;
                LastOptType = fix->type & FIX_POINTER_MASK;
            } else {
                if( ( LastOptType == FIX_BASE_OFFSET_16 )
                  && ( fix->loc_addr.off >= 5 )
                  && ( LastOptimized == fix->loc_addr.off - 5 )
                  || ( LastOptType == FIX_BASE_OFFSET_32 )
                  && ( fix->loc_addr.off >= 7 )
                  && ( LastOptimized == fix->loc_addr.off - 7 ) ) {
                    MPUT_8( code - 1, SS_OVERRIDE );
                }
                MPUT_8( code + 1, CS_OVERRIDE );
                MPUT_8( code + 2, NEAR_CALL_ID );
            }
            if( is32bit ) {
                MPUT_32_UN( code + 3, temp32 );
            } else {
                MPUT_16_UN( code + 3, temp16 );
            }
        }
        return( true );
    }
    return( false );
}

static void MakeBase( fix_relo_data *fix )
/****************************************/
{
    unsigned size;

    if( fix->type & FIX_BASE ) {
        size = OffsetSizes[FIX_GET_OFFSET( fix->type )];
        fix->loc_addr.off += size;
    }
}

#ifdef _OS2
static ordinal_type ChkOS2IntEntry( group_entry *group, segdata *sdata,
                                target_spec *target, fix_relo_data *fix )
/***********************************************************************/
{
    ordinal_type    int_ordinal = 0;    // 0 = no crazy stuff

    /*
     * Fixups to an IOPL (Ring 2) code segment require special
     * handling in LX/LE executables. However, conforming IOPL
     * segments do not need that and references between IOPL
     * segments don't either.
     */
    if( GET_SEG_PMODE_DPL( group->segflags ) != GET_SEG_PMODE_DPL( sdata->u.leader->group->segflags ) ) {
        if( GET_SEG_PMODE_DPL( group->segflags ) == 2
          && !(group->segflags & SEG_CONFORMING) ) {
            /*
             * The target has to be in the entry table, otherwise we can't
             * produce the required call gate fixup.
             */
            if( (target->type & FIX_TARGET_EXT)
              && (target->u.sym->info & SYM_EXPORTED) ) {
                symbol          *sym = target->u.sym;
                entry_export    *exp = sym->e.export;

                int_ordinal = exp->ordinal;
                DbgAssert( int_ordinal );   // Better not be zero!
            } else {
                /*
                 * TODO: This is a placeholder error message. If the target is not
                 * explicitly exported, the linker should automatically force it to
                 * be exported and then this case cannot occur.
                 */
                LnkMsg( WRN+MSG_INTERNAL, "s", "IOPL entry is not exported!" );
                LnkMsg( LOC + ERR + MSG_INVALID_FLAT_RELOC, "a", &fix->loc_addr );
            }
        } else {
            /*
             * This might not produce functioning results but
             * we don't flag this case.
             */
        }
    }

    return( int_ordinal );
}
#endif

static bool formatBaseReloc( fix_relo_data *fix, target_spec *target, segdata *sdata, base_reloc *breloc )
/******************************************************************************************************/
{
    addr_type       target_addr;
    group_entry     *group;
    fix_type        ftype;

    /* unused parameters */ (void)target;

    ftype = fix->type & (FIX_OFFSET_MASK | FIX_BASE);
    target_addr = fix->target_addr;
#ifdef _OS2
    if( FmtData.type & MK_PE ) {
        unsigned_32 pe_reloc_type;
        bool        save;
        offset      reloc_rva;

        save = true;
        reloc_rva = fix->loc_addr.off + sdata->u.leader->group->linear;
        if( fix->type & FIX_HIGH ) {
            pe_reloc_type = PE_FIX_HIGHADJ;   // NYI: can be high when objalign == 0x10000
            breloc->rel_size = sizeof( high_pe_reloc_item );
            breloc->item.hpe.low_off = (unsigned_16)target_addr.off;
        } else if( (LinkState & LS_HAVE_MACHTYPE_MASK) == LS_HAVE_MIPS_CODE
          && ftype == FIX_OFFSET_26 ) {
            pe_reloc_type = PE_FIX_MIPSJMP;
        } else if( ftype == FIX_OFFSET_16 ) {
            if( (FmtData.objalign & 0xFFFF) == 0 ) {
                save = false;
            }
            pe_reloc_type = PE_FIX_LOW;
        } else {
            pe_reloc_type = PE_FIX_HIGHLOW;
        }
        breloc->item.pe = ( reloc_rva & OSF_PAGE_MASK ) | pe_reloc_type;
        return( save );
    } else if( FmtData.type & MK_NE ) {
        os2_reloc_item  *os2item;
        offset          off;
        byte            *fixptr;
        dll_sym_info    *dll;

        off = fix->loc_addr.off;
        fixptr = fix->data;
        os2item = &(breloc->item.os2);
        os2item->fixtype = MapOS2FixType( fix->type );
        os2item->reloc_offset = off - sdata->u.leader->group->addr.off;
        if( fix->imported ) {
            dll = target->u.sym->p.import_dll;
            if( dll->isordinal ) {
                os2item->reloc_type = IMPORTED_ORDINAL;
                os2item->put.ordinal.ord_num = dll->u1.ordinal;
                os2item->put.ordinal.modref_idx = dll->u.modnum->num;
            } else {
                os2item->reloc_type = IMPORTED_NAME;
                os2item->put.name.impnam_off = dll->u1.entry->num;
                os2item->put.name.modref_idx = dll->u.modnum->num;
            }
        } else {
            os2item->reloc_type = INTERNAL_REFERENCE;
            os2item->put.internal.rsrvd = 0;
            for( group = Groups; group != NULL; group = group->next ) {
                if( group->addr.seg == target_addr.seg ) {
                    break;
                }
            }
            if( ( group != NULL )
              && (group->segflags & SEG_MOVABLE) ) {
                os2item->put.internal.grp_num = MOVABLE_ENTRY_PNT;
                os2item->put.internal.off = FindEntryOrdinal( target_addr, group );
            } else {
                os2item->put.internal.grp_num = target_addr.seg;
                os2item->put.internal.off = target_addr.off;
            }
        }
        if( fix->additive ) {
            os2item->reloc_type |= ADDITIVE;
        } else {
            MPUT_16_UN( fixptr, 0xffff );          // end of chain indicator
        }
        return( true );
    } else if( FmtData.type & (MK_OS2_FLAT | MK_WIN_VXD) ) {
        segdata         *sdata_targ;
        byte            flags;
        byte            fixtype;
        byte            *fixptr;
        dll_sym_info    *dll;
        bool            freedll;
        ordinal_type    int_ordinal;

        fixptr = breloc->item.os2f.u.buff;
        freedll = false;
        int_ordinal = 0;
        dll = NULL;
        if( fix->type & FIX_REL ) {
            fixtype = OSF_SOURCE_OFF_32_REL;
            if( fix->os2_selfrel
              && (target->type & FIX_TARGET_EXT) ) {
                freedll = FindOS2ExportSym( target->u.sym, &dll );
                if( dll != NULL ) {
                    fix->imported = true;
                }
            }
        } else {
            fixtype = MapOS2FixType( fix->type );
        }
        if( IS_SYM_IMPORTED( target->u.sym ) ) {
            sdata_targ = NULL;
        } else {
            sdata_targ = GetTargetSegData( target );
        }
        if( ( sdata_targ != NULL )
          && ( sdata_targ->bits == BITS_16 ) ) {
            switch( fixtype ) {
            case OSF_SOURCE_SEG:        // 16-bit selector
            case OSF_SOURCE_PTR_48:     // 16:32 pointer
                if( FIX_GET_FRAME( fix->type ) == FIX_FRAME_FLAT ) {
                    break;
                }
                /* fall through */
            case OSF_SOURCE_PTR_32:     // 16:16 pointer
                fixtype |= OSF_SFLAG_FIXUP_TO_ALIAS;  // YET more fall through
                /* fall through */
            case OSF_SOURCE_OFF_16:     // 16-bit offset
                for( group = Groups; group != NULL; group = group->next ) {
                    if( group->addr.seg == target_addr.seg ) {
                        break;
                    }
                }
                if( group != NULL ) {
                    group->u1.os2flags |= OS2_SEG_16_ALIAS;
                    int_ordinal = ChkOS2IntEntry( group, sdata, target, fix );
                }
                break;
            }
        }
        /*
         * ALWAYS set the alias flag for 16:16 pointers!
         */
        if( fixtype == OSF_SOURCE_PTR_32 )
            fixtype |= OSF_SFLAG_FIXUP_TO_ALIAS;

        flags = 0;
        breloc->item.os2f.nr_stype = fixtype;
        breloc->item.os2f.nr_flags = flags;
        group = sdata->u.leader->group;
        breloc->item.os2f.r32_soff = ( fix->loc_addr.off - group->addr.off ) & OSF_PAGE_MASK;
        if( int_ordinal ) {
            /*
             * Fixups to an IOPL segment must be done through a call gate
             * and not directly. There is a special fixup type just for this.
             */
            flags = OSF_TARGET_INT_VIA_ENTRY;
            if( int_ordinal > 0xFF ) {
                MPUT_16_UN( fixptr, int_ordinal );
                fixptr += 2;
            } else {
                flags |= OSF_TFLAG_ORDINAL_8BIT;
                MPUT_8( fixptr, int_ordinal );
                fixptr += 1;
            }
        } else if( fix->imported ) {
            if( dll == NULL ) {
                dll = target->u.sym->p.import_dll;
            }
            if( dll->isordinal ) {
                flags = OSF_TARGET_EXT_ORD;
            } else {
                flags = OSF_TARGET_EXT_NAME;
            }
            if( dll->u.modnum == NULL ) {
                MPUT_8( fixptr, 0 );
                fixptr += 1;
            } else if( dll->u.modnum->num > 0xFF ) {
                flags |= OSF_TFLAG_OBJ_MOD_16BIT;
                MPUT_16_UN( fixptr, dll->u.modnum->num );
                fixptr += 2;
            } else {
                MPUT_8( fixptr, dll->u.modnum->num );
                fixptr += 1;
            }
            if( dll->isordinal ) {
                if( dll->u1.ordinal > 0xFF ) {
                    MPUT_16_UN( fixptr, dll->u1.ordinal );
                    fixptr += 2;
                } else {
                    flags |= OSF_TFLAG_ORDINAL_8BIT;
                    MPUT_8( fixptr, dll->u1.ordinal );
                    fixptr += 1;
                }
            } else if( dll->u1.entry->num > 0xFFFF ) {
                flags |= OSF_TFLAG_OFF_32BIT;
                MPUT_32_UN( fixptr, dll->u1.entry->num );
                fixptr += 4;
            } else {
                MPUT_16_UN( fixptr, dll->u1.entry->num );
                fixptr += 2;
            }
            if( fix->additive ) {
                flags |= OSF_TFLAG_ADDITIVE_VAL;
                switch( fix->type & FIX_OFFSET_MASK ) {
                case FIX_OFFSET_8:
                    MPUT_8( fix->data, 0 );
                    break;
                case FIX_OFFSET_16:
                    MPUT_16_UN( fix->data, 0 );
                    break;
                case FIX_OFFSET_32:
                    MPUT_32_UN( fix->data, 0 );
                    break;
                }
                if( fix->value > 0x7fff ) {
                    flags |= OSF_TFLAG_ADD_32BIT;
                    MPUT_32_UN( fixptr, fix->value );
                    fixptr += 4;
                } else {
                    MPUT_16_UN( fixptr, fix->value );
                    fixptr += 2;
                }
            }
        } else {
            if( !fix->os2_selfrel ) {
                target_addr.off += fix->value;
            }
            flags = OSF_TARGET_INTERNAL;
            if( target_addr.seg > 0xFF ) {
                flags |= OSF_TFLAG_OBJ_MOD_16BIT;
                MPUT_16_UN( fixptr, target_addr.seg );
                fixptr += 2;
            } else {
                MPUT_8( fixptr, target_addr.seg );
                fixptr += 1;
            }
            group = FindGroup( target_addr.seg );
            target_addr.off -= group->addr.off;
            if( ftype != FIX_BASE ) {
                if( target_addr.off > 0xFFFF ) {
                    flags |= OSF_TFLAG_OFF_32BIT;
                    MPUT_32_UN( fixptr, target_addr.off );
                    fixptr += 4;
                } else {
                    MPUT_16_UN( fixptr, target_addr.off );
                    fixptr += 2;
                }
            }
        }
        if( freedll )
            MemFree( dll );
        breloc->rel_size = fixptr - (byte *)&breloc->item;
        breloc->item.os2f.nr_flags = flags;
        return( true );
    }
#endif
#ifdef _NOVELL
    if( FmtData.type & MK_NOVELL ) {
        bool        save;
        offset      off;

        save = true;
        off = fix->loc_addr.off;
        if( fix->imported ) {
            save = false;
            AddNovImpReloc( target->u.sym, off, (fix->type & FIX_REL) != 0, fix->loc_addr.seg == DATA_SEGMENT );
        } else {
            if( fix->loc_addr.seg != DATA_SEGMENT ) {
                off |= NOV_OFFSET_CODE_RELOC;
            }
            if( target_addr.seg != DATA_SEGMENT ) {
                off |= NOV_TARGET_CODE_RELOC;
            }
            breloc->item.novell.reloc_offset = off;
        }
        return( save );
    }
#endif
#ifdef _QNX
    if( FmtData.type & MK_QNX ) {
        if( ( ftype == FIX_OFFSET_32 )
          || ( ftype == FIX_BASE_OFFSET_32 ) ) {
            if( FmtData.u.qnx.gen_linear_relocs ) {
                qnx_linear_item qnxl_reloc;

                qnxl_reloc.reloc_offset = fix->loc_addr.off;
                sdata = GetTargetSegData( target );
                if( sdata->iscode ) {
                    qnxl_reloc.reloc_offset |= 0x80000000;
                }
                if( (fix->type & FIX_ABS)
                  && (fix->type & FIX_REL) ) {
                    qnxl_reloc.reloc_offset |= 0x40000000;
                }
                WriteQNXLinearReloc( CurrRec.sdata->u.leader->group, &qnxl_reloc );
                if( fix->type != FIX_BASE_OFFSET_32 ) {
                    return( false );
                }
                InitReloc( breloc );
                breloc->fix_size = CalcFixupSize( fix->type );
                breloc->fix_off = fix->loc_addr.off;
            }
        }
        MakeBase( fix );
        breloc->item.qnx.reloc_offset = fix->loc_addr.off;
        breloc->item.qnx.segment = ToQNXIndex( fix->loc_addr.seg );
        return( true );
    }
#endif
#ifdef _ELF
    if( FmtData.type & MK_ELF ) {
        symbol      *sym;
        bool        save;
        offset      off;

        save = true;
        off = fix->loc_addr.off;
        switch( LinkState & LS_HAVE_MACHTYPE_MASK ) {
        case LS_HAVE_ALPHA_CODE:
            break;
        case LS_HAVE_MIPS_CODE:
            if( fix->type & FIX_HIGH ) {
                breloc->item.elf.info = R_MIPS_HI16;
                breloc->item.elf.addend = (unsigned_16)target_addr.off;
            } else if( ftype == FIX_OFFSET_16 ) {
                breloc->item.elf.info = R_MIPS_LO16;
                if( (FmtData.objalign & 0xFFFF) == 0 ) {
                    save = false;
                }
            } else if( ftype == FIX_OFFSET_26 ) {
                breloc->item.elf.info = R_MIPS_26;
            } else if( ftype == FIX_OFFSET_32 ) {
                breloc->item.elf.info = R_MIPS_REL32;
            } else {
                breloc->item.elf.info = R_MIPS_REL32;
                LnkMsg( LOC + ERR + MSG_INVALID_FLAT_RELOC, "a", &fix->loc_addr );
            }
            break;
        case LS_HAVE_PPC_CODE:
            if( fix->type & FIX_HIGH ) {
                breloc->item.elf.info = R_PPC_ADDR16_HI;
                breloc->item.elf.addend = (unsigned_16)target_addr.off;
            } else if( ftype == FIX_OFFSET_16 ) {
                breloc->item.elf.info = R_PPC_ADDR16_LO;
                if( (FmtData.objalign & 0xFFFF) == 0 ) {
                    save = false;
                }
            } else {
                breloc->item.elf.info = R_PPC_REL32;
                LnkMsg( LOC + ERR + MSG_INVALID_FLAT_RELOC, "a", &fix->loc_addr );
            }
            break;
        case LS_HAVE_ARM_CODE:
            /* FmtReloc only calls us when relocs were requested, so
               emit a 32-bit ARM reloc (a norelocs link never gets here). */
            if( fix->type & FIX_REL ) {
                breloc->item.elf.info = R_ARM_REL32;
            } else {
                breloc->item.elf.info = R_ARM_ABS32;
            }
            break;
        case LS_HAVE_X64_CODE:
            // TODO
            break;
        case LS_HAVE_X86_CODE:
            if( fix->type & FIX_REL ) {
                breloc->item.elf.info = R_386_PC32;
            } else {
                breloc->item.elf.info = R_386_32;
            }
            break;
        default:
            break;
        }
        sym = target->u.sym;
        if( IS_SYM_ALIAS( sym )
          && (sym->info & SYM_WAS_LAZY) ) {
            save = false;
        } else if( (target->type & FIX_TARGET_EXT)
          && IsSymElfImpExp( sym ) ) {
            breloc->item.elf.addend = 0;
        } else {
            sdata = GetTargetSegData( target );
            if( sdata == NULL ) {
                save = false;
            } else {
                group = sdata->u.leader->group;
                sym = group->sym;
                breloc->item.elf.addend = target_addr.off - group->addr.off;
            }
        }
        if( save ) {
            breloc->item.elf.info |= FindElfSymIdx( sym ) << 8;
            breloc->item.elf.reloc_offset = off;
        }
        return( save );
    }
#endif
#ifdef _PHARLAP
    if( FmtData.type & MK_PHAR_REX ) {
        offset      off;

        off = fix->loc_addr.off;
        if( ftype == FIX_OFFSET_32 ) {
            off |= 0x80000000;
        }
        breloc->item.rex.reloc_offset = off;
        return( true );
    }
    if( FmtData.type & MK_PHAR_MULTISEG ) {
        MakeBase( fix );
        breloc->item.pms.offset = fix->loc_addr.off;
        group = sdata->u.leader->group;
        breloc->item.pms.segment = group->addr.seg;
        return( true );
    }
#endif
#ifdef _EXE
    if( FmtData.type & MK_COM ) {
        LnkMsg( WRN+LOC+MSG_SEG_RELOC_OUT, "a", &fix->loc_addr );
        return( false );
    }
#endif
    MakeBase( fix );
    breloc->item.dos.addr.off = fix->loc_addr.off;
    group = sdata->u.leader->group;
    breloc->item.dos.addr.seg = group->addr.seg;
    if( group->section != Root ) {
        breloc->item.dos.addr.seg -= group->section->sect_addr.seg;
    }
    return( true );
}

static void FmtReloc( fix_relo_data *fix, target_spec *target )
/*************************************************************/
{
    base_reloc          breloc;
    bool                save;
    fix_type            ftype;

    if( fix->done )
        return;
    if( (fix->type & FIX_ABS)
      && (FmtData.type & (MK_QNX | MK_DOS16M)) == 0
      && !fix->imported )
        return;
    ftype = fix->type & (FIX_OFFSET_MASK | FIX_BASE);
    if( (FmtData.type & (MK_PHAR_SIMPLE | MK_PHAR_FLAT))
      || (FmtData.type & (MK_NOVELL | MK_ELF))
      && (LinkState & LS_HAVE_X86_CODE)
      && (ftype != FIX_OFFSET_32)
      || (FmtData.type & MK_ELF)
      && (LinkState & LS_HAVE_X86_CODE) == 0
      && (ftype & (FIX_BASE | FIX_OFFSET_8))
      || (FmtData.type & MK_PE)
      && (ftype & (FIX_BASE | FIX_OFFSET_8))
      || ((FmtData.type & (MK_PHAR_REX | MK_RAW))
      && (ftype != FIX_OFFSET_16)
      && (ftype != FIX_OFFSET_32)) ) {
        LnkMsg( ERR+LOC+MSG_INVALID_FLAT_RELOC, "a", &fix->loc_addr );
        return;
    }
    if( (LinkState & LS_MAKE_RELOCS) == 0 )
        return;
#ifdef _QNX
    if( FmtData.type & MK_QNX ) {
        if( ftype == FIX_OFFSET_32 ) {
            if( !FmtData.u.qnx.gen_linear_relocs ) {
                return;
            }
        } else if( ( ftype == FIX_BASE )
          || ( ftype == FIX_BASE_OFFSET_16 ) ) {
            if( !FmtData.u.qnx.gen_seg_relocs ) {
                return;
            }
        } else if( ftype != FIX_BASE_OFFSET_32 ) {
            return;
        }
    }
#endif
    if( (fix->type & FIX_HIGH)
      && (FmtData.type & MK_PE) == 0
      && (FmtData.type & MK_ELF) == 0 ) {
        LnkMsg( ERR+LOC+MSG_BAD_RELOC_TYPE, NULL );
        return;
    }
    DEBUG(( DBG_OLD, "relocation record being output" ));
    InitReloc( &breloc );
    breloc.fix_size = CalcFixupSize( fix->type );
    breloc.fix_off = fix->loc_addr.off;
    save = formatBaseReloc( fix, target, CurrRec.sdata, &breloc );
    if( save ) {
        DumpReloc( &breloc );
    }
}

static void Relocate( offset off, fix_relo_data *fix, target_spec *target )
/*************************************************************************/
{
    int         shift;
    unsigned    datasize;
    unsigned_8  addbuf[2 * sizeof( unsigned_32 ) + 2];

    shift = 0;
    datasize = CalcFixupSize( fix->type );

    fix->done = false;
    fix->os2_selfrel = false;
    fix->data = addbuf;

    if( (LinkFlags & LF_FAR_CALLS_FLAG)
      && (LinkState & LS_HAVE_X86_CODE) ) {
        /*
         * it is necessary to copy also two bytes before reloc position to addbuf
         * because these two bytes can be changed during FAR CALL optimization
         */
        addbuf[0] = 0;
        addbuf[1] = 0;
        shift = ( off < 2 ) ? off : 2;
        datasize += shift;
        fix->data += 2;
    }
    ReadInfo( CurrRec.sdata->vm.ptr + off - shift, fix->data - shift, datasize );

    if( !CheckSpecials( fix, target ) ) {
        PatchData( fix );
        if( (LinkFlags & LF_FAR_CALLS_FLAG)
          && (LinkState & LS_HAVE_X86_CODE) )
            FarCallOpt( fix );
        FmtReloc( fix, target );
    }
    PutInfo( CurrRec.sdata->vm.ptr + off - shift, fix->data - shift, datasize );
}

static void BuildReloc( save_fixup *save, target_spec *target, frame_spec *frame )
/********************************************************************************/
{
    fix_relo_data   fix;
    addr_type       frame_addr;
    fix_type        fixtype = save->u.sdatatype.flags;
    offset          off = save->u.fixup.off;

    frame_addr.off = 0;
    frame_addr.seg = 0;
    memset( &fix, 0, sizeof( fix_relo_data ) );        // to get all bitfields 0
    GetTargetAddr( target, &fix.target_addr );
    GetFrameAddr( frame, &frame_addr, &fix.target_addr, off );
    fix.type = fixtype;
    fix.loc_addr = CurrRec.addr;
    fix.loc_addr.off += off;
    fix.fpp_type = FPP_NONE;

    if( target->type == FIX_TARGET_EXT ) {
        if( MapFile != NULL ) {
            if( target->u.sym->info & SYM_TRACE ) {
                WriteMapTracedSymRecord( target->u.sym );
            }
        }
        if( (target->u.sym->info & SYM_DEFINED) == 0 ) {
            RecordUndefinedSym( target->u.sym );
            return;
        }
        fix.fpp_type = GET_SYM_2_FPP( target->u.sym );
        if( IS_SYM_IMPORTED( target->u.sym ) ) {
            if( FRAME_HAS_DATA( frame->type )
              && ( target->u.sym != frame->u.sym ) ) {
                if( FmtData.type & (MK_NOVELL | MK_OS2_FLAT | MK_WIN_VXD | MK_PE) ) {
                    fix.target_addr.seg = frame_addr.seg;
                    fix.target_addr.off = 0;
                } else {
                    LnkMsg( ERR+LOC+MSG_FRAME_EQ_TARGET, "a", &fix.loc_addr );
                }
            }
            fix.imported = true;
        }
    }
    if( fixtype & FIX_BASE ) {
        if( FmtData.type & (MK_PROT_MODE & ~(MK_OS2_FLAT | MK_WIN_VXD | MK_PE)) ) {
            if( frame_addr.seg != fix.target_addr.seg ) {
                if( FmtData.type & MK_ID_SPLIT ) {
                    LnkMsg( ERR+LOC+MSG_NOV_NO_CODE_DATA_RELOC, "a", &fix.loc_addr );
                } else {
                    LnkMsg( ERR+LOC+MSG_FRAME_EQ_TARGET, "a", &fix.loc_addr );
                }
            }
        }
        if( !fix.imported ) {
            CheckRWData( target, &fix.loc_addr );
        }
    }
    if( !fix.imported ) {
        if( fix.fpp_type == FPP_NONE ) {
            ConvertToFrame( &fix.target_addr, frame_addr.seg, ( (fixtype & (FIX_OFFSET_8 | FIX_OFFSET_16)) != 0 ) );
        } else {
            fix.target_addr.seg = frame_addr.seg;
        }
    }
    if( (fixtype & (FIX_OFFSET_MASK | FIX_HIGH)) == FIX_HIGH_OFFSET_16 ) {
        fix.target_addr.off += FixupOverflow << 16;
    }
    if( IsTargAbsolute( target ) ) {
        fix.type |= FIX_ABS;
    }
#ifdef _EXE
    if( FmtData.type & MK_OVERLAYS ) {
        if( ( target->type == FIX_TARGET_EXT )
          && ( (fix.type & FIX_REL) == 0
          || FmtData.u.dos.ovl_short )
          && target->u.sym->u.d.ovlref
          && ( (target->u.sym->u.d.ovlstate & OVL_VEC_MASK) == OVL_MAKE_VECTOR ) ) {
            /* redirect target to appropriate vector entry */
            OvlGetVecAddr( target->u.sym->u.d.ovlref, &fix.target_addr );
        }
    }
#endif
#ifdef _OS2
    if( FmtData.type & MK_PE ) {
        if( fix.imported ) {
            /*
             * Under PE, the imported symbol address is set to the
             * transfer code (JMP [xxxxx]) that is generated by the linker.
             */
            fix.target_addr = target->u.sym->addr;
            fix.imported = false;
        }
    }
#endif
    Relocate( off, &fix, target );
}

size_t IncExecRelocs( void *_save )
/*********************************/
{
    save_fixup  *save = _save;
    segdata     *sdata;
    target_spec target;
    frame_spec  frame;
    fix_type    fixtype = save->u.sdatatype.flags;

    if( fixtype & FIX_CHANGE_SEG ) {
        sdata = save->u.sdatatype.sdata;
        if( LinkFlags & LF_INC_LINK_FLAG ) {
            save->u.sdatatype.sdata = CarveGetIndex( CarveSegData, sdata );
        }
        if( !sdata->isdead ) {
            LoadObj( sdata );
            LastSegData = sdata;
        } else {
            LastSegData = NULL;
        }
    } else {
        target.type = FIX_GET_TARGET( fixtype );
        target.u.ptr = save->u.fixup.target;
        frame.type = FIX_GET_FRAME( fixtype );
        if( FRAME_HAS_DATA( frame.type ) ) {
            frame.u.ptr = save->u.fixupf.frame;
        }
        UpdateTargetPtr( &target );
        UpdateFramePtr( &frame );
        if( LastSegData != NULL ) {
            BuildReloc( save, &target, &frame );
        }
        if( LinkFlags & LF_INC_LINK_FLAG ) {
            MapTargetPtr( &target, &save->u.fixup.target );
            if( FRAME_HAS_DATA( frame.type ) ) {
                MapFramePtr( &frame, &save->u.fixupf.frame );
            }
        }
    }
    return( CalcSavedFixSize( fixtype ) );
}
