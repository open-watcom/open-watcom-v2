/****************************************************************************
*
* Open Watcom Project
*
* Copyright (c) 2026 The Open Watcom Contributors. All Rights Reserved.
*
* ========================================================================
*
* Description: POSIX clock_gettime implementation for DOS
*
****************************************************************************/

#include "variety.h"
#include "seterrno.h"
#include <dos.h>
#include <time.h>
#include "bool.h"
#include "rtdata.h"
#include "rtinit.h"
#include "clocktim.h"
#include "realmod.h"


#define DOS_TIME_UNITS_PER_SECOND   100UL
#define DOS_TIME_UNITS_PER_DAY      8640000UL
#define BIOS_TICK_NANOSECONDS       54925493UL
#define BIOS_TICKS_PER_DAY          0x1800B0UL

#ifdef __I86__

static void _CLI( void );
#pragma aux _CLI = "pushf" "cli" __modify __exact []

static void _STI( void );
#pragma aux _STI = "popf" __modify __exact []

#endif

unsigned long bios_clock_time( void )
{
#ifdef __I86__
    unsigned long value;

    _CLI();
    value = BIOSData( long, BDATA_SYSTEM_CLOCK );
    _STI();
    return( value );
#else
    return( BIOSData( long, BDATA_SYSTEM_CLOCK ) );
#endif
}

static int dos_clock_realtime( struct timespec *ts )
{
    struct dosdate_t date;
    struct dosdate_t date_check;
    struct dostime_t time;
    struct tm tm;
    time_t t;

    /*
     * Read the date again after the time so that a midnight transition
     * cannot combine the previous date with the new day's time.
     */
    do {
        _dos_getdate( &date );
        _dos_gettime( &time );
        _dos_getdate( &date_check );
    } while( date.year != date_check.year
          || date.month != date_check.month
          || date.day != date_check.day );

    tm.tm_sec = time.second;
    tm.tm_min = time.minute;
    tm.tm_hour = time.hour;
    tm.tm_mday = date.day;
    tm.tm_mon = date.month - 1;
    tm.tm_year = date.year - 1900;
    tm.tm_wday = 0;
    tm.tm_yday = 0;
    tm.tm_isdst = -1;

    t = mktime( &tm );
    if( t == (time_t)-1 )
        return( -1 );

    ts->tv_sec = t;
    ts->tv_nsec = (long)time.hsecond * HUNDREDTH_NANOSECONDS;

    return( 0 );
}

static int dos_clock_monotonic( struct timespec *ts )
{
    unsigned long current;
    unsigned long elapsed;
    unsigned long long tick_time;

    current = bios_clock_time();

    /*
     * Calculate elapsed time modulo the 24-hour BIOS timer cycle.
     */
    elapsed = current + BIOS_TICKS_PER_DAY - _timer_clock.lores_base;
    if( elapsed >= BIOS_TICKS_PER_DAY )
        elapsed -= BIOS_TICKS_PER_DAY;

    tick_time = (unsigned long long)elapsed * BIOS_TICK_NANOSECONDS;

    ts->tv_sec = (time_t)( tick_time / SECOND_NANOSECONDS );
    ts->tv_nsec = (long)( tick_time % SECOND_NANOSECONDS );

    return( 0 );
}

_WCRTLINK int clock_gettime( clockid_t clock_id, struct timespec *ts )
{
    if( ts == NULL )
        return( lib_set_EINVAL() );

    switch( clock_id ) {
    case CLOCK_REALTIME:
        return( dos_clock_realtime( ts ) );
    case CLOCK_MONOTONIC:
        return( dos_clock_monotonic( ts ) );
    }

    return( lib_set_EINVAL() );
}


_WCRTLINK int clock_getres( clockid_t clock_id, struct timespec *res )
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
