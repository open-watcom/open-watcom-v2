/****************************************************************************
*
*                            Open Watcom Project
*
* Copyright (c) 2026      The Open Watcom Contributors. All Rights Reserved.
*
*  ========================================================================
*
* Description:  DOS/32A configuration header shared by SS modules.
*
****************************************************************************/

/*
 * Copyright (C) 1996-2006 by Narech K. All rights reserved.
 *
 * Redistribution  and  use  in source and  binary  forms, with or without
 * modification,  are permitted provided that the following conditions are
 * met:
 *
 * 1.  Redistributions  of  source code  must  retain  the above copyright
 * notice, this list of conditions and the following disclaimer.
 *
 * 2.  Redistributions  in binary form  must reproduce the above copyright
 * notice,  this  list of conditions and  the  following disclaimer in the
 * documentation and/or other materials provided with the distribution.
 *
 * 3. The end-user documentation included with the redistribution, if any,
 * must include the following acknowledgment:
 *
 * "This product uses DOS/32 Advanced DOS Extender technology."
 *
 * Alternately,  this acknowledgment may appear in the software itself, if
 * and wherever such third-party acknowledgments normally appear.
 *
 * 4.  Products derived from this software  may not be called "DOS/32A" or
 * "DOS/32 Advanced".
 *
 * THIS  SOFTWARE AND DOCUMENTATION IS PROVIDED  "AS IS" AND ANY EXPRESSED
 * OR  IMPLIED  WARRANTIES,  INCLUDING, BUT  NOT  LIMITED  TO, THE IMPLIED
 * WARRANTIES  OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE
 * DISCLAIMED.  IN  NO  EVENT SHALL THE  AUTHORS  OR  COPYRIGHT HOLDERS BE
 * LIABLE  FOR  ANY DIRECT, INDIRECT,  INCIDENTAL,  SPECIAL, EXEMPLARY, OR
 * CONSEQUENTIAL  DAMAGES  (INCLUDING, BUT NOT  LIMITED TO, PROCUREMENT OF
 * SUBSTITUTE  GOODS  OR  SERVICES;  LOSS OF  USE,  DATA,  OR  PROFITS; OR
 * BUSINESS  INTERRUPTION) HOWEVER CAUSED AND  ON ANY THEORY OF LIABILITY,
 * WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR
 * OTHERWISE)  ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF
 * ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 *
 */

#ifndef SS_H_INCLUDED
#define SS_H_INCLUDED

#include <stddef.h>
#include <stdint.h>

#define SS_HEADER_SIZE      128
#define SS_CONFIG_SIZE       24

struct header {
    uint32_t    id;
    uint8_t     kernel_misc;
    uint8_t     kernel_pagetables;
    uint8_t     kernel_phystables;
    uint8_t     kernel_callbacks;
    uint16_t    kernel_selectors;
    uint8_t     kernel_rmstacks;
    uint8_t     kernel_pmstacks;
    uint16_t    kernel_rmstacklen;
    uint16_t    kernel_pmstacklen;
    uint32_t    kernel_maxextmem;
    uint8_t     dos32a_misc;
    uint8_t     dos32a_misc2;
    uint16_t    dos32a_lowbufsize;
    uint16_t    dos32a_version;
    uint16_t    dos32a_reserved;

    char        dos32a_buildname[0x09];
    char        dos32a_buildvers[0x10];
    char        dos32a_copyright1[0x24];
    char        dos32a_copyright2[0x15];
    char        dos32a_builddate[0x09];
    char        dos32a_buildtime[0x09];
};

typedef char ss_header_size_must_be_128[
    sizeof( struct header ) == SS_HEADER_SIZE ? 1 : -1
];
typedef char ss_config_size_must_be_24[
    offsetof( struct header, dos32a_version ) == SS_CONFIG_SIZE ? 1 : -1
];

extern int  ReadHeader( const char *, void * );
extern int  WriteHeader( const void * );
extern void CloseFile( void );

#endif
