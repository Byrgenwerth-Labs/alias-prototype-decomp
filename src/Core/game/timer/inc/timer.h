// timer.h -- the game's clock and how long each part of a frame takes

#ifndef TIMER_H
#define TIMER_H

/*
================
Timer_GetTime

The time in thousandths of a second
================
*/
static inline u32 Timer_GetTime(void) // our name
{
    return gTimer.time;
}

/*
================
Timer_GetCounter

The time in ticks of the hardware's counter
================
*/
static inline u32 Timer_GetCounter(void) // our name
{
    return gTimer.counter;
}

/*
================
Timer_GetFrameCpuTime
================
*/
static inline u32 Timer_GetFrameCpuTime(void) // our name
{
    return gTimer.frame.cpuTime;
}

/*
================
Timer_GetFrameMaxCpuTime
================
*/
static inline u32 Timer_GetFrameMaxCpuTime(void) // our name
{
    return gTimer.frame.maxCpuTime;
}

/*
================
Timer_GetFrameTime
================
*/
static inline u32 Timer_GetFrameTime(void) // our name
{
    return gTimer.frame.time;
}

/*
================
Timer_GetFrameRate

Frames a second
================
*/
static inline f32 Timer_GetFrameRate(void) // our name
{
    return gTimer.frame.rate;
}

/*
================
Timer_GetFrameMaxTime
================
*/
static inline u32 Timer_GetFrameMaxTime(void) // our name
{
    return gTimer.frame.maxTime;
}

/*
================
Timer_GetFrameMinRate
================
*/
static inline f32 Timer_GetFrameMinRate(void) // our name
{
    return gTimer.frame.minRate;
}

/*
================
Timer_ResetFrameMax

Forgets the slowest frame so far
================
*/
static inline void Timer_ResetFrameMax(void) // our name
{
    gTimer.frame.maxCpuTime = 0;
    gTimer.frame.maxTime = 0;
    gTimer.frame.minRate = 9999.0f;
}

/*
================
Timer_GetSectionTime
================
*/
static inline u32 Timer_GetSectionTime(u32 num) // our name
{
    if (num < TIMER_NUM_SECTIONS && gTimer.section[num].used) {
        return gTimer.section[num].time;
    }

    return -1;
}

/*
================
Timer_GetSectionMaxTime
================
*/
static inline u32 Timer_GetSectionMaxTime(u32 num) // our name
{
    if (num < TIMER_NUM_SECTIONS && gTimer.section[num].used) {
        return gTimer.section[num].maxTime;
    }

    return -1;
}

/*
================
Timer_GetSectionMaxFrameTime
================
*/
static inline u32 Timer_GetSectionMaxFrameTime(u32 num) // our name
{
    if (num < TIMER_NUM_SECTIONS && gTimer.section[num].used) {
        return gTimer.section[num].maxFrameTime;
    }

    return -1;
}

/*
================
Timer_GetSectionFrameTime
================
*/
static inline u32 Timer_GetSectionFrameTime(u32 num) // our name
{
    if (num < TIMER_NUM_SECTIONS && gTimer.section[num].used) {
        return gTimer.section[num].frameTime;
    }

    return -1;
}

/*
================
Timer_GetSectionAverageTime
================
*/
static inline f32 Timer_GetSectionAverageTime(u32 num) // our name
{
    if (num < TIMER_NUM_SECTIONS && gTimer.section[num].used) {
        return gTimer.section[num].averageTime;
    }

    return -1;
}

/*
================
Timer_GetSectionAverageFrameTime
================
*/
static inline f32 Timer_GetSectionAverageFrameTime(u32 num) // our name
{
    if (num < TIMER_NUM_SECTIONS && gTimer.section[num].used) {
        return gTimer.section[num].averageFrameTime;
    }

    return -1;
}

/*
================
Timer_GetSectionName
================
*/
static inline char *Timer_GetSectionName(u32 num) // our name
{
    if (num < TIMER_NUM_SECTIONS && gTimer.section[num].used) {
        return gTimer.section[num].nameStr;
    }

    return NULL;
}

/*
================
Timer_IsSectionUsed

-1 if there is no section with this number
================
*/
static inline u32 Timer_IsSectionUsed(u32 num) // our name
{
    if (num < TIMER_NUM_SECTIONS) {
        return gTimer.section[num].used;
    }

    return -1;
}

/*
================
Timer_ResetSectionMaxTime
================
*/
static inline void Timer_ResetSectionMaxTime(u32 num) // our name
{
    if (num < TIMER_NUM_SECTIONS && gTimer.section[num].used) {
        gTimer.section[num].maxTime = 0;
    }
}

/*
================
Timer_ResetSectionMaxFrameTime
================
*/
static inline void Timer_ResetSectionMaxFrameTime(u32 num) // our name
{
    if (num < TIMER_NUM_SECTIONS && gTimer.section[num].used) {
        gTimer.section[num].maxFrameTime = 0;
    }
}

#endif
