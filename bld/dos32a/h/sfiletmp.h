/****************************************************************************
*
*                            Open Watcom Project
*
* Copyright (c) 2026      The Open Watcom Contributors. All Rights Reserved.
*
*  ========================================================================
*
* Description:  Low-level ISO C I/O functions for temp file
*
****************************************************************************/

extern int          create_temp( const char *name );
extern int          close_temp( void );
extern int          seek_temp( long offset );
extern int          write_temp( const void *data, size_t size );
extern int          write_oem_temp( const void *data, size_t size );
extern size_t       read_temp( void *data, size_t size );

