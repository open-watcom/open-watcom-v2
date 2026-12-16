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


#define COMMIT_OK           0
#define COMMIT_ERR_BACKUP  -1
#define COMMIT_ERR_RENAME  -2
#define COMMIT_ERR_COPY    -3
#define COMMIT_ERR_REMOVE  -4

extern int      CopyFile( const char *src_name, const char *dst_name );
extern int      CommitFile( const char *source, const char *destination, const char *backup );
extern void     WarnDos83Name( const char *filename );
