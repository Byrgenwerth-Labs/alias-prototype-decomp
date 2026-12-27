// ps2_timer.c -- the clock's counter in the processor

#include "common.h"

/*
================
PlatformTimer_Init

Counter 1 of the processor counts the lines of the picture (clock 3). One of them lasts 0.064 ms with PAL and 0.0636 ms with NTSC
================
*/
void PlatformTimer_Init(u32 vidMode)
{
    *T1_MODE = 3;
    *T1_COUNT = 0;
    *T1_MODE = 0x83;

    if (vidMode == SCE_GS_NTSC) {
        gTimer.multiplier = 0.06355562f;
    } else {
        gTimer.multiplier = 0.064f;
    }
}
