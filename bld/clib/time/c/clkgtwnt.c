/****************************************************************************
*
* Open Watcom Project
*
* Copyright (c) 2026 The Open Watcom Contributors. All Rights Reserved.
*
* ========================================================================
*
* Description: POSIX clock_gettime implementation for NT
*
****************************************************************************/


#include "variety.h"
#include "seterrno.h"
#include <time.h>
#include <windows.h>
#include "bool.h"
#include "timetwnt.h"
#include "rtdata.h"
#include "clocktim.h"


static void __NT_filetime_to_timespec( const FILETIME *ft, struct timespec *ts )
{
    ULARGE_INTEGER  ulint;

    ulint.u.LowPart   =   ft->dwLowDateTime;
    ulint.u.HighPart  =   ft->dwHighDateTime;
    ts->tv_sec = ( ulint.QuadPart - TICK_TO_UNIX_EPOCH ) / WINDOWS_TICK_PER_SEC;
    ts->tv_nsec = ( ( ulint.QuadPart - TICK_TO_UNIX_EPOCH ) % WINDOWS_TICK_PER_SEC ) * TICK_TO_NANOSECONDS;
}

_WCRTLINK int clock_gettime( clockid_t clock_id, struct timespec *ts )
{
    FILETIME            ft;
    unsigned long long  tick_time;

    if( ts == NULL ) {
        return( lib_set_EINVAL() );
    }
    switch( clock_id ) {
    case CLOCK_REALTIME:
        GetSystemTimeAsFileTime( &ft );
        __NT_filetime_to_timespec( &ft, ts );
        return( 0 );
    case CLOCK_MONOTONIC:
        if( _timer_clock.low_resolution ) {
            tick_time = (unsigned long)( GetTickCount() - _timer_clock.lores_base ) * MILLISECOND_NANOSECONDS;
            ts->tv_sec = (time_t)( tick_time / SECOND_NANOSECONDS );
            ts->tv_nsec = (long)( tick_time % SECOND_NANOSECONDS );
        } else {
            LARGE_INTEGER   counter;

            QueryPerformanceCounter( &counter );
            if( _timer_clock.use_period ) {
                tick_time = counter.QuadPart * _timer_clock.scale;
                ts->tv_sec = (time_t)( tick_time / SECOND_NANOSECONDS );
                ts->tv_nsec = (long)( tick_time % SECOND_NANOSECONDS );
            } else {
                tick_time = counter.QuadPart;
                ts->tv_sec = (time_t)( tick_time / _timer_clock.scale );
                ts->tv_nsec = (long)( ( tick_time % _timer_clock.scale ) * SECOND_NANOSECONDS / _timer_clock.scale );
            }
        }
        return( 0 );
    }
    return( lib_set_EINVAL() );
}

int clock_getres( clockid_t clock_id, struct timespec *res )
{
    switch( clock_id ) {
    case CLOCK_REALTIME:
        if( res != NULL ) {
            res->tv_sec = 0;
            res->tv_nsec = UNIT_NANOSECONDS;
        }
        return( 0 );

    case CLOCK_MONOTONIC:
        if( res != NULL ) {
            *res = _timer_clock.resolution;
        }
        return( 0 );
    }

    return( lib_set_EINVAL() );
}
