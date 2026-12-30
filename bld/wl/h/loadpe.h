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


#ifdef _OS2

#include "exepe.h"

#define DEF_VALUE           0xFFFFFFFFU
#define PE_DEFAULT_BASE     0x400000U
#define DEF_SEG_SHIFT       9           /* Corresponds to 2^9 == 512 bytes */

/*
 * NOTE for initial heap setup:
 * The application and DLL which run on Windows 9x
 * requires for initial heap reserve size at minimum single memory page
 * otherwise executable crash if call LocalAlloc etc.
 * To prevent this problem for 32-bit Windows we set initial heap reserve
 * size to two pages and initial heap commit size to one page.
 * It is minimal memory overhead to safe work.
 * For 64-bit executable is used the same rule even if there is no problem
 * with size 0 for both.
 *
 * NOTE for initial stack setup:
 * stack size is defined by appropriate wlink directive.
 * if stack size is not defined by this directive then default value is used.
 * default stack size for DLL is always 0 for both 32-bit and 64-bit
 * executable.
 */
#define PE_EXE_DEF_STACK_SIZE       _1M
#define PE_EXE_DEF_STACK_COMMIT     _64K
#define PE_DLL_DEF_STACK_SIZE       0
#define PE_DLL_DEF_STACK_COMMIT     0

#define PE_EXE_DEF_HEAP_SIZE        (2 * _4K)
#define PE_EXE_DEF_HEAP_COMMIT      (_4K)
#define PE_DLL_DEF_HEAP_SIZE        (2 * _4K)
#define PE_DLL_DEF_HEAP_COMMIT      (_4K)

extern void             DoAddResource( char * );
extern void             FiniPELoadFile( void );
extern void             ReadPEExportTable( f_handle, pe_dir_entry * );
extern void             AllocPETransferTable( void );
extern void             GenPEToc( void );
extern void             ChkPEData( void );
extern unsigned long    GetPEHeaderSize( void );
extern void             ResetLoadPE( void );
extern void             AddPEImportLocalSym( symbol *, symbol * );
extern bool             ImportPELocalSym( symbol * );
extern void             FreePELocalImports( void );

typedef struct import_name {
    struct import_name  *next;
    dll_sym_info        *dll;
    obj_name_list       *imp;
} import_name;

typedef struct module_import {
    struct module_import    *next;
    obj_name_list           *mod;
    import_name             *imports;
    unsigned                num_entries;
} module_import;

extern unsigned     DefStackSizePE( void );

#endif
