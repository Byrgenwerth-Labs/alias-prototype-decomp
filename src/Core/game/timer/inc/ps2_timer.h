// ps2_timer.h -- reads the PlayStation 2's counter

#ifndef PS2_TIMER_H
#define PS2_TIMER_H

/*
================
Timer_Update

Adds the ticks since the last call to the clock. Those that don't make a thousandth of a second yet stay in the counter
================
*/
static inline void Timer_Update(void) // our name
{
    u32 mspassed;
    u16 count; // our name
    u16 ticks; // our name

    if (gTimer.running) {
        count = *T1_COUNT;
        ticks = count - gTimer.lastCount;
        gTimer.counter += ticks;
        gTimer.lastCount = count;

        mspassed = gTimer.counter * gTimer.multiplier;
        gTimer.time += mspassed;
        gTimer.counter -= (u32) (mspassed / gTimer.multiplier);
    }
}

#endif
