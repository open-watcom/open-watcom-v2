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
    FORMAT_NONE     = -1,
    FORMAT_UNKNOWN  = 0,
    FORMAT_MZ,
    FORMAT_BW,
    FORMAT_LE,
    FORMAT_LX,
    FORMAT_LC,
    FORMAT_PE,
    FORMAT_PMW1
} file_format;

typedef enum {
    EXTENDER_NONE    = -1,
    EXTENDER_UNKNOWN = 0,
    EXTENDER_DOS32A,
    EXTENDER_STUB32C,
    EXTENDER_STUB32A,
    EXTENDER_DOS4G,
    EXTENDER_PMODEW,
} extender_type;

extern file_format  identify_format( const unsigned char *data );
extern bool         opt_equals( const char *arg, const char *name );
extern bool         opt_equals_value( const char **arg, const char *prefix );
extern long         GetFileSize( const char *name );
