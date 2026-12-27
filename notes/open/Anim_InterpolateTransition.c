// Anim_InterpolateTransition (Core/game/anim/src/anim_animset.c, 672 bytes): 5 of 168 instructions differ, only by the division
//
// OPEN: the original has the div.s of Math_FToLTrunc's argument, then the call, and a nop in the slot behind the call; ours has the call first and
// the div.s in its slot. The source is taken for right.
/*
================
Anim_InterpolateTransition

A change that is possible within a range of frames: from the next frame when the animation is in such a range, else from the beginning of the
nearest one. The new animation begins as far behind the change's own second frame as the old one is behind the first, in relation to their lengths.
FALSE when there is none
================
*/
BOOL Anim_InterpolateTransition(sTransitionQuery *pQuery)
{
    sTransitionSet *pTransSet;
    s32 nTran;
    sTransition *pTrans;
    sTransition *pTransBest = NULL;
    s32 nFrameDist;
    s32 nBestFrameDist = pQuery->pCtrl->pAnim->numFrames;
    s32 nFramesIntoAnim;
    s32 nOffset2;
    s32 nFrame;    // our name

    nTran = AnimSet_GetTransitionIndex(pQuery->pSet, pQuery->nFrom, pQuery->nTo);

    if (nTran == -1) {
        return FALSE;
    }

    pTransSet = &pQuery->pSet->pTransitions[nTran];
    if (pTransSet->nTransitions == 0) {
        return FALSE;
    }

    nFramesIntoAnim = Math_FToLTrunc((pQuery->nTime - pQuery->pCtrl->startTime) / pQuery->pCtrl->frameLen) + 1;
    nFrame = nFramesIntoAnim % pQuery->pCtrl->pAnim->numFrames;

    for (nTran = 0; nTran < (s32) pTransSet->nTransitions; nTran++) {
        pTrans = &pTransSet->pTrans[nTran];

        if (pTrans->nInterpMin > pTrans->nInterpMax) {
            // the range goes over the end of the animation
            if (nFrame >= pTrans->nInterpMin || nFrame <= pTrans->nInterpMax) {
                break;
            }
        } else {
            if (nFrame >= pTrans->nInterpMin && nFrame <= pTrans->nInterpMax) {
                break;
            }
        }

        if (pTrans->nInterpMin < nFrame) {
            nFrameDist = pTrans->nInterpMin + (pQuery->pCtrl->pAnim->numFrames - nFrame);
        } else {
            nFrameDist = pTrans->nInterpMin - nFrame;
        }

        if (nFrameDist < nBestFrameDist) {
            pTransBest = pTrans;
            nBestFrameDist = nFrameDist;
        }
    }

    if (nTran < (s32) pTransSet->nTransitions) {
        nFrameDist = nFrame - pTrans->nOffset1;

        pQuery->trans.angleBlend = pTrans->angleBlend;
        pQuery->trans.nOffset1 = nFramesIntoAnim;
        pQuery->trans.nJointLock = pTrans->nJointLock;
        pQuery->trans.nBlendWd = pTrans->nBlendWd;

        nOffset2 = pTrans->nOffset2;
        nOffset2 += nFrameDist * pQuery->pSet->ppAnims[pQuery->nTo]->numFrames / pQuery->pCtrl->pAnim->numFrames;
        nOffset2 %= pQuery->pSet->ppAnims[pQuery->nTo]->numFrames;
        if (nOffset2 < 0) {
            nOffset2 += pQuery->pSet->ppAnims[pQuery->nTo]->numFrames;
        }
        pQuery->trans.nOffset2 = nOffset2;

        return TRUE;
    }

    if (!pTransBest) {
        return FALSE;
    }

    nFrameDist = pTransBest->nInterpMin - pTransBest->nOffset1;
    pQuery->trans.angleBlend = pTransBest->angleBlend;
    pQuery->trans.nOffset1 = nFramesIntoAnim + nBestFrameDist;
    pQuery->trans.nJointLock = pTransBest->nJointLock;
    pQuery->trans.nBlendWd = pTransBest->nBlendWd;

    nOffset2 = pTransBest->nOffset2;
    nOffset2 += nFrameDist * pQuery->pSet->ppAnims[pQuery->nTo]->numFrames / pQuery->pCtrl->pAnim->numFrames;
    nOffset2 %= pQuery->pSet->ppAnims[pQuery->nTo]->numFrames;
    if (nOffset2 < 0) {
        nOffset2 += pQuery->pSet->ppAnims[pQuery->nTo]->numFrames;
    }
    pQuery->trans.nOffset2 = nOffset2;

    return TRUE;
}
