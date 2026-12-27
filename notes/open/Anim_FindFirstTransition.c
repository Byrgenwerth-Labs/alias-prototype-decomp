// Anim_FindFirstTransition (Core/game/anim/src/anim_animset.c, 492 bytes): 5 of 123 instructions differ, only by the division
//
// OPEN: the original has the div.s of Math_FToLTrunc's argument, then the call, and a nop in the slot behind the call; ours has the call first and
// the div.s in its slot. The source is taken for right.
/*
================
Anim_FindFirstTransition

The next change after the query's time. FALSE when there is none
================
*/
BOOL Anim_FindFirstTransition(sTransitionQuery *pQuery)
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

    nFramesIntoAnim = Math_FToLTrunc((pQuery->nTime - pQuery->pCtrl->startTime) / pQuery->pCtrl->frameLen);

    for (nTran = 0; nTran < (s32) pTransSet->nTransitions; nTran++) {
        pTrans = &pTransSet->pTrans[nTran];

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
    if (pQuery->pCtrl->pAnim->nFlags & 0x2) {
        pQuery->trans.nOffset1 = nMinFrame;
    } else {
        // at the latest when the animation ends
        pQuery->trans.nOffset1 = MIN(MAX(nFramesIntoAnim + 1, pQuery->pCtrl->pAnim->numFrames - 1), nMinFrame);
    }
    return TRUE;
}
