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
* Description:  Routines for creating ELF executable images.
*
****************************************************************************/


/*
-----------
Historical note - the ELF output support in wlink was initially developed
for IBM's OS/2 for PowerPC which used ELF, hence references to OS/2.
-----------

Layout of OS/2 ELF Executable:

----------------------------------------------------------------------------
Elf header
----------------------------------------------------------------------------
Program headers:
----------------------------------------------------------------------------
Groups data
----------------------------------------------------------------------------
Various symbol tables
----------------------------------------------------------------------------
Debug data (for dwarf)
----------------------------------------------------------------------------
Section headers:    - Empty unused section
                    - Section for each group in Groups
                    - Various symbol tables sections
                    - Relocations
----------------------------------------------------------------------------
String table for sections
----------------------------------------------------------------------------
*/

#include <string.h>
#include "walloca.h"
#include "linkstd.h"
#include "exeelf.h"
#include "loadelf.h"
#include "loadelf2.h"
#include "reloc.h"
#include "strtab.h"
#include "impexp.h"
#include "specials.h"
#include "loadfile.h"
#include "virtmem.h"
#include "fileio.h"
#include "dbgcomm.h"
#include "dbgall.h"
#include "dbgdwarf.h"
#include "objcalc.h"


#ifdef _ELF

static stringtable      SymStrTab;
static ElfSymTable      *ElfSymTab;

static int              NumPhdr = 0;    /* just for now untill dynamic objects supported */

/* Put debugging info into section WITHIN the file instead of appending a
 * separate elf file at the end */

#define INJECT_ELF_DEBUG ( SymFileName == NULL && (LinkFlags & LF_DWARF_DBI_FLAG) )

static void InitSections( ElfHdr *hdr )
/*************************************/
{
    unsigned        num;
    group_entry     *group;

    num = 1;
    memset( &hdr->i, 0, sizeof( hdr->i ) );
    hdr->i.secstr = num++;
    hdr->eh.e_shstrndx = hdr->i.secstr;
    hdr->i.grpbase = num;
    hdr->i.grpnum = NumGroups;
    if( FmtData.dgroupsplitseg != NULL ) {
        hdr->i.grpnum++;
        if( StackSegPtr != NULL ) {
            hdr->i.grpnum++;
        }
    }
    num += hdr->i.grpnum;
    hdr->i.relbase = num;
    for( group = Groups; group != NULL; group = group->next ) {
        if( group->u.reloclist != NULL ) {
            hdr->i.relnum++;
        }
    }
    num += hdr->i.relnum;
    hdr->i.symtab = num++;
    hdr->i.symstr = num++;
    hdr->i.symhash = num++;
    if( INJECT_ELF_DEBUG ) {
        hdr->i.dbgnum = DwarfCountDebugSections();
    }
    hdr->i.dbgbegin = num;
    num += hdr->i.dbgnum;
    num += FmtData.u.elf.extrasects;
    hdr->eh.e_shnum = num;
    hdr->sh_size = sizeof( Elf32_Shdr ) * hdr->eh.e_shnum;
    hdr->sh = MemAllocSafe( hdr->sh_size );
    memset( hdr->sh, 0, hdr->sh_size );
    hdr->sh[hdr->i.symtab].sh_name = AddSecName( hdr, ".symtab" );
}

static void SetHeaders( ElfHdr *hdr )
/***********************************/
{
    memcpy( hdr->eh.e_ident, ELF_SIGNATURE, ELF_SIGNATURE_LEN );
    hdr->eh.e_ident[EI_CLASS] = ELFCLASS32;
#ifdef __BIG_ENDIAN__
    hdr->eh.e_ident[EI_DATA] = ELFDATA2MSB;
#else
    hdr->eh.e_ident[EI_DATA] = ELFDATA2LSB;
#endif
    hdr->eh.e_ident[EI_VERSION] = EV_CURRENT;
    hdr->eh.e_ident[EI_OSABI] = FmtData.u.elf.abitype;
    hdr->eh.e_ident[EI_ABIVERSION] = FmtData.u.elf.abiversion;
    memset( &hdr->eh.e_ident[EI_PAD], 0, EI_NIDENT - EI_PAD );
    hdr->eh.e_type = ET_EXEC;
    switch( LinkState & LS_HAVE_MACHTYPE_MASK ) {
    case LS_HAVE_ALPHA_CODE:
        hdr->eh.e_machine = EM_ALPHA;
        break;
    case LS_HAVE_MIPS_CODE:
        hdr->eh.e_machine = EM_MIPS;
        break;
    case LS_HAVE_PPC_CODE:
        hdr->eh.e_machine = EM_PPC;
        break;
    case LS_HAVE_X64_CODE:
        hdr->eh.e_machine = EM_X86_64;
        break;
    case LS_HAVE_X86_CODE:
        hdr->eh.e_machine = EM_386;
        break;
    case LS_HAVE_ARM_CODE:
        hdr->eh.e_machine = EM_ARM;
        break;
    default:
        hdr->eh.e_machine = EM_NONE;
        break;
    }
    hdr->eh.e_version = EV_CURRENT;
    if( StartInfo.type == START_UNDEFED ) {
        hdr->eh.e_entry = 0;
    } else {
        hdr->eh.e_entry = FindLinearAddr2( &StartInfo.addr );
    }
    if( LinkState & LS_HAVE_ARM_CODE ) {
        /* The ARM codegen emits hard-float, so claim that; soft-float
           objects fed in here would be mislabelled, as the input object
           flags are not consulted. */
        hdr->eh.e_flags = EF_ARM_EABI_VER5 | EF_ARM_ABI_FLOAT_HARD;
    } else {
        hdr->eh.e_flags = 0;
    }
    hdr->eh.e_ehsize = sizeof( Elf32_Ehdr );
    hdr->eh.e_phentsize = sizeof( Elf32_Phdr );
    hdr->eh.e_shentsize = sizeof( Elf32_Shdr );
    hdr->eh.e_phnum = NumGroups + NumPhdr;
    hdr->eh.e_phoff = sizeof( Elf32_Ehdr );
    hdr->ph_size = sizeof( Elf32_Phdr ) * hdr->eh.e_phnum;
    hdr->ph = MemAllocSafe( hdr->ph_size );
    if( NumPhdr ) {
        hdr->ph->p_type = PT_PHDR;
        hdr->ph->p_offset = sizeof( Elf32_Ehdr );
        hdr->ph->p_vaddr = sizeof( Elf32_Ehdr ) + FmtData.base;
        hdr->ph->p_paddr = 0;
        hdr->ph->p_filesz = hdr->ph_size;
        hdr->ph->p_memsz = hdr->ph_size;
        hdr->ph->p_flags = PF_R | PF_X;
        hdr->ph->p_align = 0;
    }
    InitStringTable( &hdr->secstrtab, false );
    AddCharStringTable( &hdr->secstrtab, '\0' );
    InitSections( hdr );
    hdr->curr_off = hdr->eh.e_ehsize + hdr->ph_size;
    hdr->curr_off = __ROUND_UP_SIZE_PAGE( hdr->curr_off );
    SeekLoad( hdr->curr_off );
}

unsigned GetElfHeaderSize( void )
/**************************************/
{
    unsigned        size;

    size = sizeof( Elf32_Ehdr ) + sizeof( Elf32_Phdr ) * ( NumGroups + NumPhdr );
    return( __ROUND_UP_SIZE_PAGE( size ) );
}

size_t AddSecName( ElfHdr *hdr, const char *name )
/************************************************/
{
    return( AddStringStringTableOffs( &hdr->secstrtab, name ) );
}


static void WriteSHStrings( ElfHdr *hdr, int str_idx, stringtable *strtab )
/*************************************************************************/
{
    Elf32_Shdr      *sh;

    sh = hdr->sh + str_idx;
    sh->sh_name = AddSecName( hdr, ".shstrtab" );
    sh->sh_offset = hdr->curr_off;
    sh->sh_type = SHT_STRTAB;
    sh->sh_size = GetStringTableSize( strtab );
    hdr->curr_off += sh->sh_size;
    WriteStringTable( strtab, WriteLoad3, NULL );
}

static void SetGroupHeaders( group_entry *group, offset off, Elf32_Phdr *ph,
                             Elf32_Shdr *sh )
/**************************************************************************/
{
    sh->sh_type = SHT_PROGBITS;
    sh->sh_flags = SHF_ALLOC;
    ph->p_flags = PF_R;
    if( group->segflags & SEG_DATA ) {
        sh->sh_flags |= SHF_WRITE;
        ph->p_flags |= PF_W;
    } else { // if code group
        sh->sh_flags |= SHF_EXECINSTR;
        ph->p_flags |= PF_X;
    }
    sh->sh_addr = ph->p_vaddr = group->linear + FmtData.base;
    ph->p_type = PT_LOAD;
    ph->p_filesz = sh->sh_size = group->size;
    ph->p_memsz = group->totalsize;
    if( group == DataGroup && StackSegPtr != NULL ) {
        ph->p_memsz -= StackSize;
    }
    sh->sh_link = SHN_UNDEF;
    sh->sh_info = 0;
    sh->sh_addralign = 4;
    sh->sh_entsize = 0;
    ph->p_offset = sh->sh_offset = off;
    ph->p_paddr = 0;
    ph->p_align = FmtData.objalign;
}

static void InitBSSSect( Elf32_Shdr *sh, offset off, offset size, offset start )
/******************************************************************************/
{
    sh->sh_type = SHT_NOBITS;
    sh->sh_flags = SHF_ALLOC | SHF_WRITE;
    sh->sh_addr = start;
    sh->sh_offset = off;
    sh->sh_size = size;
    sh->sh_link = SHN_UNDEF;
    sh->sh_info = 0;
    sh->sh_addralign = 4;
    sh->sh_entsize = 0;
}

static const char *GroupSecName( group_entry *group )
/***************************************************/
{
    if( group->segflags & SEG_DATA ) {
        return( ".data" );
    } else {
        return( ".text" );
    }
}

static void WriteELFGroups( ElfHdr *hdr )
/***************************************/
{
    group_entry     *group;
    Elf32_Shdr      *sh;
    Elf32_Phdr      *ph;
    offset          off;
    offset          linear;

    sh = hdr->sh + hdr->i.grpbase;
    ph = hdr->ph + NumPhdr;
    off = hdr->curr_off;
    for( group = Groups; group != NULL; group = group->next ) {
        if( group->totalsize == 0 )
            continue;   // DANGER DANGER DANGER <--!!!
        SetGroupHeaders( group, off, ph, sh );
        WriteGroupLoad( group, false );
        off = OffsetAlign( off + group->size, FmtData.objalign );
        sh->sh_name = AddSecName( hdr, GroupSecName( group ) );
        sh++;
        if( group == DataGroup && FmtData.dgroupsplitseg != NULL ) {
            sh->sh_name = AddSecName( hdr, ".bss" );
            linear = ph->p_vaddr + __ROUND_UP_SIZE( ph->p_filesz, FmtData.objalign );
            InitBSSSect( sh, off, CalcSplitSize(), linear );
            linear = __ROUND_UP_SIZE( linear + sh->sh_size, FmtData.objalign);
            sh++;
            if( StackSegPtr != NULL ) {
                sh->sh_name = AddSecName( hdr, ".stack" );
                InitBSSSect( sh, off, StackSize, linear );
                sh++;
            }
        }
        ph++;
    }
    hdr->curr_off = off;
}

#define RELA_NAME_SIZE sizeof( RelASecName )

static size_t AddRelocSectName( ElfHdr *hdr, const char *secname )
/****************************************************************/
{
    size_t          len;
    char            *name;

    len = strlen( secname );
    name = alloca( RELA_NAME_SIZE + len );
    memcpy( name, RelASecName, RELA_NAME_SIZE - 1 );
    memcpy( name + RELA_NAME_SIZE - 1, secname, len + 1 );
    return( AddSecName( hdr, name ) );
}


static void WriteRelocsSections( ElfHdr *hdr )
/********************************************/
{
    group_entry     *group;
    unsigned        currgrp;
    Elf32_Shdr      *sh;
    reloc_info      reloclist;

    currgrp = hdr->i.grpbase;
    sh = hdr->sh + hdr->i.relbase;
    for( group = Groups; group != NULL; group = group->next ) {
        reloclist = group->u.reloclist;
        if( reloclist != NULL ) {
            sh->sh_offset = hdr->curr_off;
            sh->sh_entsize = sizeof( elf_reloc_item );
            sh->sh_type = SHT_RELA;
            sh->sh_flags = SHF_ALLOC;
            sh->sh_addr = 0;
            sh->sh_link = hdr->i.symtab;
            sh->sh_info = currgrp;
            sh->sh_addralign = 4;
            sh->sh_size = RelocSize( reloclist );
            sh->sh_name = AddRelocSectName( hdr, GroupSecName( group ) );
            DumpRelocList( reloclist );
            hdr->curr_off += sh->sh_size;
            sh++;
        }
        currgrp++;
    }
}

void FiniELFLoadFile( void )
/*********************************/
{
    ElfHdr          hdr;

    if( FmtData.dll )
        NumPhdr = 1;

    SetHeaders( &hdr );
#if 0
    if( (LinkState & LS_HAVE_PPC_CODE) && (FmtData.type & (MK_NE | MK_OS2_FLAT)) ) {
        // Development temporarly on hold
        // BuildOS2Imports(); // Build .got section
    }
#endif

    WriteELFGroups( &hdr ); // Write out all groups
    WriteRelocsSections( &hdr );        // Relocations
    if( INJECT_ELF_DEBUG ) {            // Debug info
        hdr.curr_off = DwarfWriteElf( hdr.curr_off, &hdr.secstrtab, hdr.sh + hdr.i.dbgbegin );
    }
    if( ElfSymTab != NULL ) {           // Symbol tables
        WriteElfSymTable( ElfSymTab, &hdr, hdr.i.symhash, hdr.i.symtab, hdr.i.symstr );
        ZapElfSymTable( ElfSymTab );
    }
    if( hdr.i.symstr != 0 ) {           // String sections
        WriteSHStrings( &hdr, hdr.i.symstr, &SymStrTab );
    }
    WriteSHStrings( &hdr, hdr.i.secstr, &hdr.secstrtab );
    hdr.eh.e_shoff = hdr.curr_off;
    WriteLoad( hdr.sh, hdr.sh_size );
    hdr.curr_off += hdr.sh_size;
    if( !INJECT_ELF_DEBUG ) {
        DBIWrite();
    }
    SeekLoad( 0 );
    WriteLoad( &hdr.eh, sizeof( Elf32_Ehdr ) );
    WriteLoad( hdr.ph, hdr.ph_size );
    MemFree( hdr.sh );
    MemFree( hdr.ph );
    FiniStringTable( &hdr.secstrtab );
    FiniStringTable( &SymStrTab );
    SeekLoad( hdr.curr_off );
}

void ChkElfData( void )
/****************************/
{
    group_entry     *group;
    symbol          *sym;

    NumExports = NumImports = 0;
    for( sym = HeadSym; sym != NULL; sym = sym->next ) {
        if( IsSymElfImported( sym ) ) {
            NumImports++;
        } else if( IsSymElfExported( sym ) ) {
            if( (sym->info & SYM_DEFINED) == 0 ) {
                LnkMsg( ERR+MSG_EXP_SYM_NOT_FOUND, "s", sym->name );
            }
            NumExports++;
        }
    }
    InitStringTable( &SymStrTab, false );
    AddCharStringTable( &SymStrTab, '\0' );
    ElfSymTab = CreateElfSymTable( NumImports + NumExports + NumGroups, &SymStrTab );
    for( group = Groups; group != NULL; group = group->next ) {
        if( group->totalsize != 0 ) {
            AddSymElfSymTable( ElfSymTab, group->sym );
        }
    }
    /* process local symbols */
    for( sym = HeadSym; sym != NULL; sym = sym->next ) {
        if( IsSymElfImpExp( sym ) && (sym->info & SYM_STATIC) ) {
            AddSymElfSymTable( ElfSymTab, sym );
        }
    }
    /* process global symbols */
    for( sym = HeadSym; sym != NULL; sym = sym->next ) {
        if( IsSymElfImpExp( sym ) && (sym->info & SYM_STATIC) == 0 ) {
            AddSymElfSymTable( ElfSymTab, sym );
        }
    }

}

int FindElfSymIdx( symbol *sym )
/******************************/
{
    return( FindSymIdxElfSymTable( ElfSymTab, sym ) );
}

#endif
