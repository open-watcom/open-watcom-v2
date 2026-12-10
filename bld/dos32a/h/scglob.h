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


#define VERSION         "9.1.2"

#define APP_MAXOBJECTS  64
#define SC_BUFFER_SIZE  0x1000U

#define BINDNAME        "sb.exe"
#define TEMPNAME1       "$$sc32$$.111"
#define TEMPNAME2       "$$sc32$$.222"
#define BACKUPNAME      "$$sc32$$.bak"
#define TITLENAME       "oemtitle.inf"

#define ENCODETYPES(pickm) \
    pickm( ENCODED, Encoded ) \
    pickm( STORED, Stored )

typedef enum {
    #define pick(e,t) ENCTYPE_##e,
    ENCODETYPES( pick )
    #undef pick
} encode_type;

extern file_format  Exec_Type;
extern encode_type  app_enc_status;
extern bool         bind;
extern bool         smart;          // auto-encode depending on size
extern bool         strip;          // chop off post-zeroes
extern bool         encode;         // encode Objects
extern bool         advanced;       // pre-relocate exec
extern bool         verbose;
extern bool         verbxtra;       // display extra info
extern bool         quiet;
extern bool         silent;
extern bool         nocount;

