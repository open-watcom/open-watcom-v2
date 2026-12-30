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
* Description:  Linker symbol table structures.
*
****************************************************************************/


typedef enum {

// These constants define action to take with the symbol table

    ST_STATIC                = 0x01,         // this is a static symbol
    ST_CREATE                = 0x02,         // create the symbol if not found
    ST_NOALIAS               = 0x04,         // don't expand aliases
    ST_FIND                  = 0x08,         // just looking for the symbol
    ST_REFERENCE             = 0x10,         // mark symbol as referenced
    ST_DEFINE                = 0x20,         // mark symbol as defined
    ST_NONUNIQUE             = 0x40,         // duplicate names allowed
    ST_CREATE_DEFINE_NOALIAS = ST_CREATE | ST_DEFINE | ST_NOALIAS,
    ST_CREATE_REFERENCE      = ST_CREATE | ST_REFERENCE
} sym_flags;

typedef enum {
    /*
     * Each symbol info flag is available in both passes unless listed below.
     * The following flags share bits and therefore are restricted to a single pass.
     *
     *                          Pass 1   Pass 2
     * SYM_OLDHAT                  X
     * SYM_CHECKED                 X
     * SYM_MAP_GLOBAL                        X
     * SYM_KILL                    X
     * SYM_RELOC_REFD              X
     * SYM_1_DISTRIB               X
     * SYM_1_VF_MARKED             X
     * SYM_1_DCE_REF               X
     * SYM_1_VF_REFS_DONE          X
     * SYM_2_FPP_MASK                        X
     *
     * The lowest four bits (0x0000000F) identify the symbol type.
     * The remaining bits contain symbol attributes and processing flags.
     *
     * SYM_CHECKED and SYM_MAP_GLOBAL share a bit between passes.
     * SYM_1_DISTRIB and SYM_1_VF_MARKED share a bit because they apply
     * to mutually exclusive symbol states: SYM_1_DISTRIB requires
     * SYM_DEFINED, while SYM_1_VF_MARKED applies only to undefined symbols.
     * The upper three bits are reused for floating-point patch information
     * during pass 2.
     */

// These constants define the meaning of the bits in the symbol "info" field
// The values 0-15 are used for the type of the symbol
// SYM_OLDHAT is only used in pass 1, and sym_checked is only used in pass 1.
// SYM_MAP_GLOBAL is also used inbetween pass 1 and pass 2 to keep track of
// symbols which are going in the map file (for sort global command)
// SYM_KILL & SYM_RELOC_REFD only used before pass 1

    // Here is what is put in the first four bits of the info field.

    SYM_COMMUNAL_16     = 0U,    // symbol is a 16-bit communal symbol
    SYM_COMMUNAL_32     = 1U,    // symbol is a 32-bit communal symbol
    SYM_COMDAT          = 2U,    // symbol is an initialized communal.
    SYM_REGULAR         = 3U,    // a good, old-fashioned linker symbol
    SYM_ALIAS           = 4U,    // this is an alias for another symbol.
    SYM_IMPORTED        = 5U,    // symbol is imported (OS/2 & Novell).
    SYM_GROUP           = 6U,    // symbol is attached to a group
    SYM_LAZY_REF        = 7U,    // symbol is a "lazy" reference.
    SYM_WEAK_REF        = 8U,    // symbol is a "weak" reference.
    SYM_LINK_WEAK_REF   = 9U,    // symbol is a linker-generated weak reference
    SYM_VF_REF          = 10U,   // symbol is a virtual function table reference
    SYM_PURE_REF        = 11U,   // symbol is a pure virt. func. table reference
    SYM_WEAK_ALIAS      = 12U,   // symbol is a "weak" alias reference.

    // Here is all other values except the first four bits of the info field.

    SYM_DEAD            = 0x00000010U,   // symbol has been eliminated.
    SYM_OLDHAT          = 0x00000020U,   // symbol entry created in one of previous object
    SYM_REFERENCED      = 0x00000040U,   // used to mark unref'd symbols in map
    SYM_CHECKED         = 0x00000080U,   // symbol has been checked by FindUndefined
    SYM_MAP_GLOBAL      = 0x00000080U,   // put sym in global map symbol list
    SYM_STATIC          = 0x00000100U,   // non-global symbol
    SYM_LOCAL_REF       = 0x00000200U,   // symbol referenced locally.
    SYM_TRACE           = 0x00000400U,   // keep track of references to this symbol
    SYM_IN_CURRENT      = 0x00000800U,   // symbol seen in current module
    SYM_WAS_LAZY        = 0x00000800U,   // used for aliases only
    SYM_DEFINED         = 0x00001000U,   // symbol defined.
    SYM_ABSOLUTE        = 0x00002000U,   // symbol is absolute
    SYM_EXPORTED        = 0x00008000U,   // symbol has been exported
    SYM_CDAT_SEL_NODUP  = 0x00000000U,   // do not allow duplicates
    SYM_CDAT_SEL_ANY    = 0x00010000U,
    SYM_CDAT_SEL_SIZE   = 0x00020000U,
    SYM_CDAT_SEL_EXACT  = 0x00030000U,
    SYM_RELOC_REFD      = 0x00040000U,   // symbol referenced by a stored reloc
    SYM_KILL            = 0x00080000U,   // remove symbol
    SYM_IS_ALTDEF       = 0x00100000U,   // symbol is an altdef symbol.
    SYM_FAR_COMMUNAL    = 0x00200000U,   // is a far communal symbol
    SYM_LINK_GEN        = 0x00400000U,   // is a linker generated symbol
    SYM_HAS_DATA        = 0x00800000U,   // only used for altdefs
    SYM_NAME_XLATED     = 0x01000000U,   // only used during permdata writing
    SYM_IS_FREE         = 0x10000000U,   // only used during permdata writing.

// the top three bits are used for the
// SYM_1_DCE_REF, SYM_1_VF_REFS_DONE and SYM_1_VF_MARKED are only needed during
// pass 1 and before the syms are checked for.
// SYM_1_VF_MARKED can be used at the same time as SYM_1_DISTRIB since
// SYM_1_DISTRIB is only set when SYM_DEFINED is on, and SYM_1_VF_MARKED is only
// needed when the symbol is not defined.
// SYM_2_FPP_MASK floating point patch type during pass 2

    SYM_1_DISTRIB       = 0x20000000U,   // DOS ONLY: symbol is in a distrib. lib.
    SYM_1_VF_MARKED     = 0x20000000U,   // vf reference record seen for this sym.
    SYM_1_DCE_REF       = 0x40000000U,   // referenced for the purposes of dead code
    SYM_1_VF_REFS_DONE  = 0x80000000U,   // ALL: vf refs added to call graph
    SYM_2_FPP_MASK      = 0xE0000000U,   // ALL: floating point mask for pass 2
} sym_info;

// floating point patch value is top 3 bits of sym_info
#define SYM_2_FPP_SHIFT     (32 - 3)

// values used to keep track of the special floating point patch symbols.
typedef enum {
    FPP_NONE = 0,
    // value 1...6 are encoded FPP patch system values, see bld/watcom/h/fppatche.h
    FPP_IGNORE = 7
} fix_fpp_type;

// some handy macros for checking and setting symbol type bits

#define SYM_CDAT_SEL_MASK   (SYM_CDAT_SEL_NODUP | SYM_CDAT_SEL_ANY | SYM_CDAT_SEL_SIZE | SYM_CDAT_SEL_EXACT)
#define SYM_CDAT_SEL_SHIFT  16

#define SYM_CLEAR_ON_P2  /* 0xE00000A0 flags to clear before pass 2 starts. */ \
    (SYM_OLDHAT | SYM_CHECKED | SYM_MAP_GLOBAL | SYM_2_FPP_MASK)
#define SYM_CLEAR_ON_INC /* 0x010404F0 flags to clear when incremental linking. */ \
    (SYM_DEAD | SYM_OLDHAT | SYM_REFERENCED | SYM_CHECKED \
    | SYM_MAP_GLOBAL | SYM_TRACE | SYM_RELOC_REFD | SYM_NAME_XLATED)
#define SYM_CLEAR_ON_ALT /* 0x00980010 */ \
    (SYM_DEAD | SYM_KILL | SYM_IS_ALTDEF | SYM_HAS_DATA)

#define SYM_TYPE_MASK       0xF

#define IS_SYM_COMMUNAL(sym)    (IS_SYM_NICOMDEF( sym ) || IS_SYM_COMDAT( sym ))
#define IS_SYM_NICOMDEF(sym)    ((((sym)->info & SYM_TYPE_MASK) == SYM_COMMUNAL_16) || (((sym)->info & SYM_TYPE_MASK) == SYM_COMMUNAL_32))
#define IS_SYM_COMDAT(sym)      (((sym)->info & SYM_TYPE_MASK) == SYM_COMDAT)
#define IS_SYM_ALIAS(sym)       (((sym)->info & SYM_TYPE_MASK) == SYM_ALIAS)
#define IS_SYM_IMPORTED(sym)    (((sym)->info & SYM_TYPE_MASK) == SYM_IMPORTED)
#define IS_SYM_GROUP(sym)       (((sym)->info & SYM_TYPE_MASK) == SYM_GROUP)
#define IS_SYM_REGULAR(sym)     (((sym)->info & SYM_TYPE_MASK) == SYM_REGULAR)
#define IS_SYM_VF_REF(sym)      ((((sym)->info & SYM_TYPE_MASK) == SYM_VF_REF) || IS_SYM_PURE_REF( sym ))
#define IS_SYM_PURE_REF(sym)    (((sym)->info & SYM_TYPE_MASK) == SYM_PURE_REF)
#define IS_SYM_LAZY_REF(sym)    (((sym)->info & SYM_TYPE_MASK) == SYM_LAZY_REF)
#define IS_SYM_A_REF(sym)       (IS_SYM_LAZY_REF( sym ) || IS_SYM_WEAK_REF( sym ))
#define IS_SYM_WEAK_REF(sym)    ((((sym)->info & SYM_TYPE_MASK) == SYM_WEAK_REF) || IS_SYM_LINK_WEAK( sym ) || IS_SYM_VF_REF( sym ))
#define IS_SYM_LINK_WEAK(sym)   (((sym)->info & SYM_TYPE_MASK) == SYM_LINK_WEAK_REF)
#define IS_SYM_COMM32(sym)      (((sym)->info & SYM_TYPE_MASK) == SYM_COMMUNAL_32)
#define IS_SYM_WEAK_ALIAS(sym)  (((sym)->info & SYM_TYPE_MASK) == SYM_WEAK_ALIAS)

#define SET_SYM_TYPE(sym,type)  ((sym)->info = ((sym)->info & ~SYM_TYPE_MASK)|(type))

#define SET_SYM_ADDR(sym,o,s)   (sym)->addr.seg=s;(sym)->addr.off=o

#define SET_SYM_2_FPP(sym,value) ((sym)->info = ((sym)->info & ~SYM_2_FPP_MASK)|((value) << SYM_2_FPP_SHIFT))
#define GET_SYM_2_FPP(sym)      (((sym)->info & SYM_2_FPP_MASK) >> SYM_2_FPP_SHIFT)

/* note that OVL_VECTOR && OVL_FORCE can be thought of as a two-bit field.
 * OVL_NO_VECTOR == 0 && OVL_FORCE == 0 means undecided.
 * OVL_NO_VECTOR == 1 && OVL_FORCE == 0 means tentatively no vector generated.
 * OVL_NO_VECTOR == 0 && OVL_FORCE == 1 means generate a vector
 * OVL_NO_VECTOR == 1 && OVL_FORCE == 1 means do not generate a vector
*/

typedef enum overlay_info {
    OVL_UNDECIDED       = 0x0,
    OVL_NO_VECTOR       = 0x1,          // symbol has a vector
    OVL_FORCE           = 0x2,          // force symbol to have a vector
    OVL_ALWAYS          = 0x4,          // always use vector
    OVL_REF             = 0x8,          // reference number assigned
    OVL_MAKE_VECTOR     = OVL_FORCE,
    OVL_VEC_MASK        = (OVL_NO_VECTOR | OVL_FORCE)
} overlay_info;

typedef unsigned_16     overlay_ref;

typedef struct {
    union {
        const char  *ptr;
        size_t      offs;
    } u;
} name_strtab;

typedef struct {
    union {
        char        *ptr;
        size_t      offs;
    } u;
    size_t          len;
} alias_strtab;

typedef struct {
    unsigned_16     modnum;         // DOS: idx of module which defines this sym
    overlay_ref     ovlref;         // DOS: overlay vector #
    overlay_info    ovlstate;       // DOS: overlay vector state
} dos_sym_data;

typedef struct symbol {
    struct symbol       *hash;
    struct symbol       *next_by_publist; /* Ring2... */
    struct symbol       *next;
    addr_type           addr;
    unsigned_16         namelen_cmp;
    sym_info            info;       // flags & floating point patch type.
    struct mod_entry    *mod;
    union {
        void            *edges;     // for dead code elim. when sym undefd
        struct segdata  *sdata;     // seg symbol is in.
        struct nov_import   *import_nov; // NOVELL only: imported symbol data.
        struct dll_sym_info *import_dll; // OS/2 only: imported symbol data.
        offset          cdefsize;   // altdef comdefs: size of comdef
    } p;
    union {
        dos_sym_data    d;
        struct symbol   *altdefs;   // for keeping track of comdat & comdef defs
        struct symbol   *datasym;   // altdef comdats: sym which has data def
    } u;
    union {
        struct symbol   *mainsym;   // altdefs: main symbol definition
        struct symbol   *def;       // for lazy externs
        struct symbol   **vfdata;   // for virtual function lazy externs.
        void            *export;    // OS/2 & PE only: exported sym info.
    } e;
    alias_strtab        alias;      // for aliased syms.
    name_strtab         name;
    char                *prefix;    // primarily for netware, though could be
                                    // subverted for other use. gives symbol
                                    // namespace qualification
} symbol;

extern size_t           NameLen;
extern int              (*CmpNRtn)( const char *, const char *, size_t );
extern int              (*CmpRtn)( const char *, const char * );
extern symbol           *LastSym;

/* function prototypes */

extern void             FiniSym( void );
extern void             CleanSym( void );
extern void             InitSym( void );
extern void             WriteHashPointers( void * );
extern void             ReadHashPointers( void * );
extern void             ClearHashPointers( void );
extern void             SetSymCase( void );
extern void             SymModStart( void );
extern void             SymModEnd( void );
extern void             ClearSymUnion( symbol * );
extern void             ClearRefInfo( symbol * );
extern void             TraceSymList( symbol * );
extern void             MakeSymAlias( const char *, size_t, const char *, size_t );
extern void             MakeSymWeakAlias( const char *, size_t, const char *, size_t );
extern void             RefWeakAliasTarget( symbol * );
extern symbol           *MakeWeakExtdef( const char *, symbol * );
extern void             ConvertVFSym( symbol * );
extern void             WeldSyms( symbol *, symbol * );
extern symbol           *UnaliasSym( sym_flags, symbol * );
extern void             ConvertLazyRefs( void );
extern symbol           *RefISymbol( const char * );
extern symbol           *DefISymbol( const char * );
extern symbol           *FindISymbol( const char * );
extern symbol           *SymOpNWPfx( sym_flags, const char *, size_t, const char *, size_t );
extern symbol           *SymOp( sym_flags, const char *, size_t );
extern void             ReportMultiple( symbol *, const char *, size_t );
extern void             ReportUndefined( void );
extern void             WriteCommunals( void );
extern symbol           *AddAltDef( symbol *, sym_info );
extern symbol           *HashReplace( symbol * );
extern void             PurgeSymbols( void );
extern offset           SymbolAbsAddr( symbol * );
extern struct group_entry *SymbolGroup( symbol * );
