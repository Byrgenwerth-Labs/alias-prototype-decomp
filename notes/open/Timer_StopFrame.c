// Timer_StopFrame (Core/game/timer/src/timer.c, 528 bytes): 7 of 132 instructions differ, only by the division
//
// OPEN: only the division. The original has `div.s`, then the jump, and a `nop` in the slot behind the jump; ours has the jump first and the
// `div.s` in its slot. The source is taken for right: NOTES.md, "The division". Two places, one of them in Timer_Update.
/*
================
Timer_StopFrame

The processor is done with this frame. What follows until Timer_StartFrame is waiting
================
*/
void Timer_StopFrame(void)
{
    u32 num;

    Timer_Update();

    gTimer.frame.cpuCounter = gTimer.counter - gTimer.frame.startCounter;
    gTimer.frame.cpuTime = gTimer.time - gTimer.frame.startTime;

    if (gTimer.frame.cpuTime > gTimer.frame.maxCpuTime) {
        gTimer.frame.maxCpuTime = gTimer.frame.cpuTime;
    }

    gTimer.frame.number++;

    for (num = 0; num < TIMER_NUM_SECTIONS; num++) {
        gTimer.section[num].totalFrameTime += gTimer.section[num].frameTime;

        if (gTimer.section[num].frameTime > gTimer.section[num].maxFrameTime) {
            gTimer.section[num].maxFrameTime = gTimer.section[num].frameTime;
        }

        if (gTimer.section[num].numFrameSamples < gTimer.averagingPeriod) {
            gTimer.section[num].numFrameSamples++;
        } else {
            gTimer.section[num].averageFrameTime = (f32) gTimer.section[num].totalFrameTime / gTimer.section[num].numFrameSamples;
            gTimer.section[num].totalFrameTime = 0;
            gTimer.section[num].numFrameSamples = 0;
        }
    }
}
