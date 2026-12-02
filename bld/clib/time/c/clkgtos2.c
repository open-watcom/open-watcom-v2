/****************************************************************************
*
* Open Watcom Project
*
* Copyright (c) 2026 The Open Watcom Contributors. All Rights Reserved.
*
* ========================================================================
*
* Description: POSIX clock_gettime implementation for OS/2
*
****************************************************************************/


#include "variety.h"
#include "seterrno.h"
#include <time.h>
#define INCL_DOSDATETIME
#define INCL_DOSPROFILE
#define INCL_DOSERRORS
#define INCL_DOSMISC
#include <os2.h>
#include "bool.h"
#include "rtdata.h"
#include "clocktim.h"


static int os2_clock_realtime( struct timespec *ts )
{
    DATETIME    dt;
    struct tm   tm;
    time_t      t;

    if( DosGetDateTime( &dt ) != NO_ERROR ) {
        return( lib_set_EINVAL() );
    }

    tm.tm_sec   = dt.seconds;
    tm.tm_min   = dt.minutes;
    tm.tm_hour  = dt.hours;
    tm.tm_mday  = dt.day;
    tm.tm_mon   = dt.month - 1;
    tm.tm_year  = dt.year - 1900;
    tm.tm_wday  = 0;
    tm.tm_yday  = 0;
    tm.tm_isdst = -1;

    t = mktime( &tm );
    if( t == (time_t)-1 )
        return( -1 );

    ts->tv_sec  = t;
    ts->tv_nsec = (long)dt.hundredths * HUNDREDTH_NANOSECONDS;

    return( 0 );
}

static int os2_clock_monotonic( struct timespec *tp )
{
    unsigned long long  tick_time;
    unsigned long       value32;
    APIRET              rc;

    if( _timer_clock.low_resolution ) {
        value32 = 0;
        DosQuerySysInfo( QSV_MS_COUNT, QSV_MS_COUNT, &value32, sizeof( value32 ) );
        tick_time = (unsigned long)( value32 - _timer_clock.lores_base ) * MILLISECOND_NANOSECONDS;
        tp->tv_sec = (time_t)( tick_time / SECOND_NANOSECONDS );
        tp->tv_nsec = (long)( tick_time % SECOND_NANOSECONDS );
    } else {
        QWORD   timer;

        timer.ulLo = 0;
        timer.ulHi = 0;
        rc = DosTmrQueryTime( &timer );
        if( rc != NO_ERROR ) {
            lib_set_errno( EIO );
            return( -1 );
        }
        if( _timer_clock.use_period ) {
            tick_time = (((unsigned long long)timer.ulHi << 32) | timer.ulLo) * _timer_clock.scale;
            tp->tv_sec = (time_t)( tick_time / SECOND_NANOSECONDS );
            tp->tv_nsec = (long)( tick_time % SECOND_NANOSECONDS );
        } else {
            tick_time = ((unsigned long long)timer.ulHi << 32) | timer.ulLo;
            tp->tv_sec = (time_t)( tick_time / _timer_clock.scale );
            tp->tv_nsec = (long)( ( tick_time % _timer_clock.scale ) * SECOND_NANOSECONDS / _timer_clock.scale );
        }
    }
    return( 0 );
}


int clock_gettime( clockid_t clock_id, struct timespec *tp )
{
    if( tp == NULL ) {
        return( lib_set_EINVAL() );
    }

    switch( clock_id ) {
    case CLOCK_REALTIME:
        return( os2_clock_realtime( tp ) );

    case CLOCK_MONOTONIC:
        return( os2_clock_monotonic( tp ) );
    }

    return( lib_set_EINVAL() );
}


int clock_getres( clockid_t clock_id, struct timespec *res )
{
    switch( clock_id ) {
    case CLOCK_REALTIME:
        if( res != NULL ) {
            res->tv_sec = 0;
            res->tv_nsec = HUNDREDTH_NANOSECONDS;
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
