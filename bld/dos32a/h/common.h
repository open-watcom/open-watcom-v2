/****************************************************************************
*
*                            Open Watcom Project
*
* Copyright (c) 2026      The Open Watcom Contributors. All Rights Reserved.
*
*  ========================================================================
*
* Description:  WHEN YOU FIGURE OUT WHAT THIS FILE DOES, PLEASE DESCRIBE IT HERE!
*
****************************************************************************/


#include "bool.h"


#define FORMAT_DATA_SIZE    4

typedef enum {
    FORMAT_UNKNOWN = -1,
    FORMAT_MZ      = 0,
    FORMAT_LE      = 1,
    FORMAT_LX      = 2,
    FORMAT_LC      = 3,
    FORMAT_PE      = 4,
    FORMAT_PMW1    = 5,
    FORMAT_BW      = 6
} file_format;

extern file_format identify_format( const unsigned char *data );
extern bool        opt_equals( const char *arg, const char *name );
extern bool        opt_equals_value( const char **arg, const char *prefix );
