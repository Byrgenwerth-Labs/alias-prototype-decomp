// ObjCharacter_InitPosFudge (Arden/game/GameObj/src/obj_character.c, 1,088 bytes): 8 of 272 instructions differ, only by the division
//
// OPEN: the divisions for nStartFrame and nEndFrame. The compiler puts them into the slot of the call behind them. The original has them
// in front of the calls (11A964, 11A98C), and the instruction in front of each in the slot: lw s4 and addu s6. So the trait also shows
// where something else can fill the slot, not only as a nop. Everything else is the same.

/*
================
ObjCharacter_InitPosFudge

Moves the character a bit more or less than its animation does, spread over a part of its frames, so that it ends pvTargetDist away.
nFrameStart -1 is now, nFrameEnd -1 the end of the animation. The caller can still turn the direction of what the function returns
================
*/
sCharPosFudge *ObjCharacter_InitPosFudge(sObjGame *pObj, sAnimCtrl *pCtrl, sVec3 *pvTargetDist, s32 nTime, s32 nFrameStart, s32 nFrameEnd)
{
    sObjCharacter *pChar = ((sObjInteractive *) pObj->pInfo)->pInfo;
    s32 nStartTime = MAX(nTime, pCtrl->startTime);
    s32 nFudge = pChar->nFudge;
    s32 nStartFrame = Math_FToLTrunc((nStartTime - pCtrl->startTime) / pCtrl->frameLen) + pCtrl->startFrame;
    s32 nEndFrame = Math_FToLTrunc((pCtrl->endTime - pCtrl->startTime) / pCtrl->frameLen) + pCtrl->startFrame;
    sVec3 vStartPos;
    sVec3 vEndPos;
    sVec3 vTotalMove;

    while (pChar->aFudgePos[nFudge].nStartTime != -1) {
        nFudge = (nFudge + 1) % 5;
    }

    Anim_GetFrame(pCtrl->pAnim, nStartFrame, FALSE, NULL, &vStartPos);
    Anim_GetFrame(pCtrl->pAnim, nEndFrame, FALSE, NULL, &vEndPos);
    Vec3_Sub(&vTotalMove, &vEndPos, &vStartPos);

    if (pCtrl->pAnim->vTotalDistance.y != 0.0f) {
        vTotalMove.y = pCtrl->pAnim->vTotalDistance.y;
    }

    if (nFrameStart == -1) {
        pChar->aFudgePos[nFudge].nStartTime = nStartTime;
        pChar->aFudgePos[nFudge].nEndTime = pCtrl->endTime;
    } else if (nFrameEnd == -1) {
        pChar->aFudgePos[nFudge].nStartTime =
                MAX((s32) (Math_FToLTrunc((nFrameStart - pCtrl->startFrame) * pCtrl->frameLen) + pCtrl->startTime), nStartTime);
        pChar->aFudgePos[nFudge].nEndTime = pCtrl->endTime;
    } else {
        pChar->aFudgePos[nFudge].nStartTime =
                MAX((s32) (Math_FToLTrunc((nFrameStart - pCtrl->startFrame) * pCtrl->frameLen) + pCtrl->startTime), nStartTime);
        pChar->aFudgePos[nFudge].nEndTime = Math_FToLTrunc((nFrameEnd - pCtrl->startFrame) * pCtrl->frameLen) + pCtrl->startTime;
    }

    printf("Pos FUDGE FROM: (%f, %f, %f)\n", vTotalMove.x, vTotalMove.y, vTotalMove.z);
    printf("Pos FUDGE   TO: (%f, %f, %f)\n", pvTargetDist->x, pvTargetDist->y, pvTargetDist->z);
    printf("Pos FUDGE FRMS: (%d, %d)\n", pChar->aFudgePos[nFudge].nStartTime, pChar->aFudgePos[nFudge].nEndTime);

    Vec3_Sub(&pChar->aFudgePos[nFudge].vSpeed, pvTargetDist, &vTotalMove);
    Vec3_Scale(&pChar->aFudgePos[nFudge].vSpeed, 1.0f / (pChar->aFudgePos[nFudge].nEndTime - pChar->aFudgePos[nFudge].nStartTime));

    return &pChar->aFudgePos[nFudge];
}
