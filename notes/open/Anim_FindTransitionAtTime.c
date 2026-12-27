// Anim_FindTransitionAtTime (Core/game/anim/src/anim_animset.c, 640 bytes): 6 of 160 instructions differ, only by the division
//
// OPEN: the original has the div.s of Math_FToLTrunc's argument, then the call, and a nop in the slot behind the call; ours has the call first and
// the div.s in its slot. The source is taken for right. One nop in front of a loop's label is a filler that moves with it.
/*
================
Anim_FindTransitionAtTime

The next change after a time. FALSE when there is none, or when the animation begins anew between the query's time and nTime
================
*/
BOOL Anim_FindTransitionAtTime(sTransitionQuery *pQuery, u32 nTime)
{
    sTransitionSet *pTransSet;
    s32 nTran;
    sTransition *pTrans;
    sTransition *pTransBest = NULL;
    s32 nFrame;
    s32 nMinFrame = 9999999;
    s32 nFramesIntoAnim;

    nTran = AnimSet_GetTransitionIndex(pQuery->pSet, pQuery->nFrom, pQuery->nTo);

    if (nTran == -1) {
        return FALSE;
    }

    pTransSet = &pQuery->pSet->pTransitions[nTran];
    if (pTransSet->nTransitions == 0) {
        return FALSE;
    }

    if (pQuery->nTime < nTime) {
        s32 nTimePerCycle = Math_FToLRound(pQuery->pCtrl->pAnim->numFrames * pQuery->pCtrl->frameLen);

        if ((nTime - pQuery->pCtrl->startTime) / nTimePerCycle > (pQuery->nTime - pQuery->pCtrl->startTime) / nTimePerCycle) {
            return FALSE;
        }
        nFramesIntoAnim = Math_FToLTrunc((nTime - pQuery->pCtrl->startTime) / pQuery->pCtrl->frameLen) % pQuery->pCtrl->pAnim->numFrames;
    } else {
        nFramesIntoAnim = Math_FToLTrunc((pQuery->nTime - pQuery->pCtrl->startTime) / pQuery->pCtrl->frameLen) % pQuery->pCtrl->pAnim->numFrames;
    }

    for (nTran = 0; nTran < (s32) pTransSet->nTransitions; nTran++) {
        pTrans = &pTransSet->pTrans[nTran];

        // in this round of the animation, or in the next one
        nFrame = pTrans->nOffset1;
        while (nFramesIntoAnim >= nFrame) {
            nFrame += pQuery->pCtrl->pAnim->numFrames;
        }

        if (nFrame < nMinFrame) {
            pTransBest = pTrans;
            nMinFrame = nFrame;
        }
    }

    if (!pTransBest) {
        return FALSE;
    }

    pQuery->trans = *pTransBest;
    pQuery->trans.nOffset1 = nMinFrame;

    return TRUE;
}
