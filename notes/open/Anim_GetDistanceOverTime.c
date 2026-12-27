// Anim_GetDistanceOverTime (Core/game/anim/src/anim.c, 288 bytes): 8 of 72 instructions differ, only by the division
//
// OPEN: the original has the div.s of Math_FToLTrunc's argument, then the call, and a nop in the slot behind the call; ours has the call first and
// the div.s in its slot, at both places. The source is taken for right.
/*
================
Anim_GetDistanceOverTime

The same between two times
================
*/
void Anim_GetDistanceOverTime(sAnimCtrl *pAnimCtrl, u32 nStartTime, u32 nEndTime, sVec3 *pvDistance)
{
    sVec3 vPos1, vPos2;

    Anim_GetFrame(pAnimCtrl->pAnim, Math_FToLTrunc((nStartTime - pAnimCtrl->startTime) / pAnimCtrl->frameLen), FALSE, NULL, &vPos1);
    Anim_GetFrame(pAnimCtrl->pAnim, Math_FToLTrunc((nEndTime - pAnimCtrl->startTime) / pAnimCtrl->frameLen), FALSE, NULL, &vPos2);
    Vec3_Sub(pvDistance, &vPos2, &vPos1);
}
