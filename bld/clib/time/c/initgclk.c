/****************************************************************************
*
* Open Watcom Project
*
* Copyright (c) 2026 The Open Watcom Contributors. All Rights Reserved.
*
* ========================================================================
*
* Description: C runtime-library init/fini for POSIX clock_gettime and
*                   clock_getres
*
****************************************************************************/


#include "variety.h"
#include <time.h>
#if defined( __NT__ )
    #include <windows.h>
#elif defined( __OS2__ )
    #define INCL_DOSERRORS
    #define INCL_DOSPROFILE
    #define INCL_DOSMISC
    #include <os2.h>
#elif defined( __DOS__ )
#endif
#include "bool.h"
#include "rtdata.h"
#include "rtinit.h"
#include "clocktim.h"

/*
 * Use timer period for legacy low-resolution timers when it provides better
 * resolution than frequency.  The crossover point is sqrt( SECOND_NANOSECONDS ).
 * Compare by division to avoid both square root and multiplication overflow.
 */
//if( frequency < SECOND_NANOSECONDS / frequency ) {
//}

/*
 * platform resolution
 *
 *                     Windows             OS/2
 * time value          GetTickCount        QSV_MS_COUNT
 * time value unit     1 ms                1 ms
 *
 * resolution source   lpTimeIncrement     QSV_TIMER_INTERVAL
 * source unit         100 ns              0.1 ms
 */

/*
 * fallback implementation
 *
 * Windows:
 *     GetTickCount                always usable
 *     GetSystemTimeAdjustment     period query may formally fail
 *      fallback value      15.625 ms
 *
 * OS/2:
 *     QSV_MS_COUNT                fundamental fallback counter
 *     QSV_TIMER_INTERVAL          period query via DosQuerySysInfo may formaly fail
 *      fallback value      31.25 ms
 */

#if defined( __NT__ ) || defined( __OS2__ ) || defined( __DOS__ )
clock_timer     _timer_clock = { 0 };

static void __near __init_timer( void )
{
    unsigned long long  period_length = 0;
#if defined( __NT__ )
    LARGE_INTEGER       frequency;
#elif defined( __OS2__ )
    ULONG               value32;
#elif defined( __DOS__ )
#endif

#if defined( __NT__ )
    if( QueryPerformanceFrequency( &frequency ) ) {
        _timer_clock.scale = frequency.QuadPart;
        period_length = SECOND_NANOSECONDS / _timer_clock.scale; /* in ns */
        _timer_clock.use_period = ( _timer_clock.scale < SECOND_NANOSECONDS / _timer_clock.scale );
    } else {
        BOOL        disabled;
        DWORD       value32;
        DWORD       dummy;

        _timer_clock.low_resolution = true;
        disabled = FALSE;
        value32 = 0;
        if( GetSystemTimeAdjustment( &dummy, &value32, &disabled ) == 0
          || value32 == 0 ) {
            /* fallback value 15.625 ms */
            period_length = 15625000UL; /* in ns */
        } else {
            period_length = value32 * UNIT_NANOSECONDS;
        }
        _timer_clock.lores_base = GetTickCount();
    }
    if( _timer_clock.use_period || _timer_clock.low_resolution )
        _timer_clock.scale = period_length;
#elif defined( __OS2__ )
    if( DosTmrQueryFreq( &value32 ) == NO_ERROR ) {
        _timer_clock.scale = (unsigned long long)value32;
        period_length = SECOND_NANOSECONDS / _timer_clock.scale; /* in ns */
        _timer_clock.use_period = ( _timer_clock.scale < SECOND_NANOSECONDS / _timer_clock.scale );
    } else {
        _timer_clock.low_resolution = true;
        value32 = 0;
        if( DosQuerySysInfo( QSV_TIMER_INTERVAL, QSV_TIMER_INTERVAL, &value32, sizeof( value32 ) ) != NO_ERROR
          || value32 == 0 ) {
            /* fallback value 31.25 ms */
            period_length = 31250000ULL; /* in ns */
        } else {
            period_length = value32 * UNIT_NANOSECONDS;
        }
        value32 = 0;
        DosQuerySysInfo( QSV_MS_COUNT, QSV_MS_COUNT, &value32, sizeof( value32 ) );
        _timer_clock.lores_base = value32;
    }
    if( _timer_clock.use_period || _timer_clock.low_resolution )
        _timer_clock.scale = period_length;
#elif defined( __DOS__ )
    _timer_clock.low_resolution = true;
    _timer_clock.lores_base = bios_clock_time();
    period_length = BIOS_TICK_NANOSECONDS;
#endif
    _timer_clock.resolution.tv_sec  = (time_t)( period_length / SECOND_NANOSECONDS );
    _timer_clock.resolution.tv_nsec = (long)( period_length % SECOND_NANOSECONDS );
}

AXIN( __init_timer, INIT_PRIORITY_RUNTIME )
#endif
