/****************************************************************************
*
*                            Open Watcom Project
*
* Copyright (c) 2026      The Open Watcom Contributors. All Rights Reserved.
*
*  ========================================================================
*
* Description:  Low-level ISO C I/O functions for exec file
*
****************************************************************************/

extern int          open_exec( const char *name );
extern int          open_exec_update( const char *fname );
extern int          close_exec( void );
extern int          seek_exec( long offset );
extern int          write_exec( const void *data, size_t size );
extern size_t       read_exec( void *data, size_t size );
extern long         tell_exec( void );

