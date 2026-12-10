/****************************************************************************
*
*                            Open Watcom Project
*
* Copyright (c) 2026      The Open Watcom Contributors. All Rights Reserved.
*
*  ========================================================================
*
* Description:  C interface for the DOS/32A executable compressor.
*
****************************************************************************/

#ifndef SCOMP_H_INCLUDED
#define SCOMP_H_INCLUDED

#include <stdint.h>
#include <stdio.h>


extern int      create_lc_header( void );
extern int      create_lc_objects( int *failed_object );
extern int      create_lc_fixups( void );

#endif
