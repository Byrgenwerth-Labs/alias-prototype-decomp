// timer.c -- the game's clock, and how long each part of a frame takes

#include "common.h"
#include "Core/game/timer/inc/ps2_timer.h"
#include "Core/game/timer/inc/timer.h"

sTimer gTimer;

/*
================
Timer_Init
================
*/
void Timer_Init(u32 vidMode)
{
    u32 i;

    gTimer.lastCount = 0;
    gTimer.running = TRUE;
    gTimer.counter = 0;
    gTimer.time = 0;
    gTimer.averagingPeriod = 100;

    gTimer.frame.startCounter = 0;
    gTimer.frame.cpuCounter = 0;
    gTimer.frame.cpuTime = 0;
    gTimer.frame.maxCpuTime = 0;
    gTimer.frame.time = 0;
    gTimer.frame.rate = 0.0f;
    gTimer.frame.maxTime = 0;
    gTimer.frame.minRate = 9999.0f;
    gTimer.frame.number = 0;

    for (i = 0; i < TIMER_NUM_SECTIONS; i++) {
        gTimer.section[i].used = 0;
        gTimer.section[i].time = 0;
        gTimer.section[i].maxTime = 0;
        gTimer.section[i].nameStr[0] = '\0';
        gTimer.section[i].totalTime = 0;
        gTimer.section[i].numSamples = 0;
        gTimer.section[i].averageTime = 0.0f;
        gTimer.section[i].frameTime = 0;
        gTimer.section[i].maxFrameTime = 0;
        gTimer.section[i].totalFrameTime = 0;
        gTimer.section[i].numFrameSamples = 0;
        gTimer.section[i].averageFrameTime = 0.0f;
    }

    PlatformTimer_Init(vidMode);
}

/*
================
Timer_Term
================
*/
void Timer_Term(void)
{
    gTimer.running = FALSE;
}

/*
================
Timer_InitSection

Gives one of the sections a name, so that it can be used
================
*/
void Timer_InitSection(u32 num, char *pNameStr)
{
    if (num >= TIMER_NUM_SECTIONS) {
        printf("ERROR in Timer_InitSection: Section number invalid\n");
        return;
    }

    if (gTimer.section[num].used) {
        printf("ERROR in Timer_InitSection: Section timer %d already used\n", num);
        return;
    }

    gTimer.section[num].used = 1;
    gTimer.section[num].time = 0;
    gTimer.section[num].maxTime = 0;
    gTimer.section[num].totalTime = 0;
    gTimer.section[num].numSamples = 0;
    gTimer.section[num].averageTime = 0.0f;
    gTimer.section[num].frameTime = 0;
    gTimer.section[num].maxFrameTime = 0;
    gTimer.section[num].totalFrameTime = 0;
    gTimer.section[num].numFrameSamples = 0;
    gTimer.section[num].averageFrameTime = 0.0f;
    strncpy(gTimer.section[num].nameStr, pNameStr, 31);
}
