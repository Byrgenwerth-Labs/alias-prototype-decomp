// Timer_StartSection (Core/game/timer/src/timer.c, 316 bytes): 3 of 79 instructions differ, only by the division
//
// OPEN: only the division. The original has `div.s`, then the jump, and a `nop` in the slot behind the jump; ours has the jump first and the
// `div.s` in its slot. The source is taken for right: NOTES.md, "The division". It is in Timer_Update.
/*
================
Timer_StartSection

`time` holds the start until Timer_StopSection puts the length there
================
*/
void Timer_StartSection(u32 num)
{
    if (num < TIMER_NUM_SECTIONS && gTimer.section[num].used) {
        Timer_Update();
        gTimer.section[num].time = gTimer.time;
    }
}
