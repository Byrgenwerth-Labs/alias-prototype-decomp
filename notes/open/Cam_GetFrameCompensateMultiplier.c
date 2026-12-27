// Cam_GetFrameCompensateMultiplier (Arden/game/camera/src/Cameras.c, 28 bytes): 3 of 7 instructions differ, only by the division
//
// OPEN: only the division. The original has `div.s`, then `jr ra`, and a `nop` in the slot behind it (155948); ours has the `div.s` in the
// slot. The source is taken for right: NOTES.md, "The division".
/*
================
Cam_GetFrameCompensateMultiplier

How long the frame takes, measured in frames of a 60th of a second: what moves once in a frame has to be multiplied by it
================
*/
f32 Cam_GetFrameCompensateMultiplier(void)
{
    return 60.0f / gTimer.frame.rate;
}
