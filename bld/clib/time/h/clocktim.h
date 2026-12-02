/****************************************************************************
*
* Open Watcom Project
*
* Copyright (c) 2026 The Open Watcom Contributors. All Rights Reserved.
*
* ========================================================================
*
* Description: data and prototypes for POSIX clock_gettime and clock_getres
*
****************************************************************************/


#if defined( __DOS__ )
#include "tinyio.h"
#endif

#define SECOND_NANOSECONDS          1000000000ULL
#define HUNDREDTH_NANOSECONDS       10000000ULL     /* 10 ms */
#define MILLISECOND_NANOSECONDS     1000000ULL      /* 1 ms */
#if defined( __NT__ )
    #define UNIT_NANOSECONDS        100ULL
#elif defined( __OS2__ )
    #define UNIT_NANOSECONDS        100000ULL
#elif defined( __DOS__ )
    #define BIOS_TICK_NANOSECONDS   54925493UL
#endif

typedef struct {
    unsigned long long  scale;
    struct timespec     resolution;
    unsigned long       lores_base;
    bool                low_resolution;
    bool                use_period;
} clock_timer;

#if defined( __NT__ ) || defined( __OS2__ ) || defined( __DOS__ )
extern clock_timer      _timer_clock;
#endif
#if defined( __DOS__ )
extern unsigned long    dos_clock_time( void );
extern unsigned long    bios_clock_time( void );
#endif
