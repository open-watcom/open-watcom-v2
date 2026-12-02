/****************************************************************************
*
*                            Open Watcom Project
*
* Copyright (c) 2026      The Open Watcom Contributors. All Rights Reserved.
*
*  ========================================================================
*
* Description:  Open Watcom banner for DOS32A definition
*
****************************************************************************/


#include "banner.h"

#if _CYEAR == 2026
    #define OWBANNER    banner21w_cyear
#else
    #define OWBANNER    banner21w(2026)
#endif
