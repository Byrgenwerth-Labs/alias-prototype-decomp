// Timer_StartFrame (Core/game/timer/src/timer.c, 464 bytes): 6 of 116 instructions differ, only by the division
//
// OPEN: only the division. The original has `div.s`, then the jump, and a `nop` in the slot behind the jump; ours has the jump first and the
// `div.s` in its slot. The source is taken for right: NOTES.md, "The division". Two places, one of them in Timer_Update.
/*
================
Timer_StartFrame

Closes the frame before and starts the next one
================
*/
void Timer_StartFrame(void)
{
    u32 sectionNum;

    Timer_Update();

    gTimer.frame.counter = gTimer.counter - gTimer.frame.startCounter;
    gTimer.frame.time = gTimer.time - gTimer.frame.startTime;

    gTimer.frame.startCounter = gTimer.counter;
    gTimer.frame.startTime = gTimer.time;

    if (gTimer.frame.time > gTimer.frame.maxTime) {
        gTimer.frame.maxTime = gTimer.frame.time;
    }

    if (gTimer.frame.time != 0) {
        gTimer.frame.rate = 1000.0f / gTimer.frame.time;
    } else {
        gTimer.frame.rate = 9999.0f;
    }
    if (gTimer.frame.rate < gTimer.frame.minRate) {
        gTimer.frame.minRate = gTimer.frame.rate;
    }

    for (sectionNum = 0; sectionNum < TIMER_NUM_SECTIONS; sectionNum++) {
        gTimer.section[sectionNum].frameTime = 0;
    }
}
