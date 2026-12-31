/****************************************************************************
*
*                            Open Watcom Project
*
* Copyright (c) 2002-2026 The Open Watcom Contributors. All Rights Reserved.
*
*    This file is subject to the terms and conditions of the Sybase Open
*    Watcom Public License version 1.0 (the 'License'). You may not use this
*    file except in compliance with the License. A copy of the License is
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
* Description:  C11 timespec_get() - get the current calendar time
*
****************************************************************************/


#include "variety.h"
#include <time.h>
#include "rtdata.h"


_WCRTLINK int timespec_get( struct timespec *ts, int base )
{
    if( base != TIME_UTC )
        return( 0 );
    ts->tv_sec = time( NULL );
    ts->tv_nsec = 0;
    return( base );
}
