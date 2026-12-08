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

#include <stdio.h>
#include <stdlib.h>
#include "bool.h"


#define FORMATS(pickm) \
    pickm( MZ ) \
    pickm( BW ) \
    pickm( LE ) \
    pickm( LX ) \
    pickm( LC ) \
    pickm( PE ) \
    pickm( PMW1 )

#define EXTENDERS(pickm) \
    pickm( DOS32A, DOS/32A, DOS32A.EXE, /R ) \
    pickm( STUB32C, STUB/32C, STUB32C.EXE, /RC ) \
    pickm( STUB32A, STUB/32A, STUB32A.EXE, /RS ) \
    pickm( DOS4G, DOS/4G, , ) \
    pickm( PMODEW, PMODE/W, , )

#define FORMAT_DATA_SIZE    4

#define XSTR(s)         #s

typedef enum {
    FORMAT_NONE     = -1,
    FORMAT_UNKNOWN  = 0,
    #define pick(e) FORMAT_##e,
    FORMATS( pick )
    #undef pick
} file_format;

typedef enum {
    EXTENDER_NONE    = -1,
    EXTENDER_UNKNOWN = 0,
    #define pick(e,s,f,o) EXTENDER_##e,
    EXTENDERS( pick )
    #undef pick
} extender_type;

extern file_format  identify_format( const char *data );
extern bool         opt_equals( const char *arg, const char *name );
extern bool         opt_equals_value( const char **arg, const char *prefix );
extern long         GetFileSize( const char *name );
extern long         GetFpSize( FILE *fp );
extern int          CopyFile( const char *src_name, const char *dst_name );

#define COMMIT_OK           0
#define COMMIT_ERR_BACKUP  -1
#define COMMIT_ERR_RENAME  -2
#define COMMIT_ERR_COPY    -3
#define COMMIT_ERR_REMOVE  -4

extern int      CommitFile( const char *source, const char *destination, const char *backup );
extern char     *FindExtension( const char *filename );
extern void     WarnDos83Name( const char *filename );
extern bool     PathCopy( char *dst, const char *src );
extern bool     PathAppend( char *dst, const char *suffix );
extern bool     PathSetExtension( char *dst, const char *src, const char *extension );
