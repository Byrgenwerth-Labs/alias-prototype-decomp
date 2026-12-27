// Timer_StopSection (Core/game/timer/src/timer.c, 616 bytes): 6 of 154 instructions differ, only by the division
//
// OPEN: only the division. The original has `div.s`, then the jump, and a `nop` in the slot behind the jump; ours has the jump first and the
// `div.s` in its slot. The source is taken for right: NOTES.md, "The division". Two places, one of them in Timer_Update.
/*
================
Timer_StopSection
================
*/
void Timer_StopSection(u32 num)
{
    if (num < TIMER_NUM_SECTIONS && gTimer.section[num].used) {
        Timer_Update();
        gTimer.section[num].time = gTimer.time - gTimer.section[num].time;

        if (gTimer.section[num].time > gTimer.section[num].maxTime) {
            gTimer.section[num].maxTime = gTimer.section[num].time;
        }

        if (gTimer.section[num].numSamples < gTimer.averagingPeriod) {
            gTimer.section[num].numSamples++;
        } else {
            gTimer.section[num].averageTime = (f32) gTimer.section[num].totalTime / gTimer.section[num].numSamples;
            gTimer.section[num].totalTime = 0;
            gTimer.section[num].numSamples = 0;
        }

        gTimer.section[num].frameTime += gTimer.section[num].time;
        gTimer.section[num].totalTime += gTimer.section[num].time;
    }
}
