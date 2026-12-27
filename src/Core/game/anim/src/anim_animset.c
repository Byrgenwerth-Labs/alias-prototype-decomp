// anim_animset.c -- where one animation of a set can change into another one, and at which frame the new one begins

#include "common.h"
#include "Core/game/anim/inc/anim_animset.h"
#include "Core/game/maths/inc/ps2_vecmat.h"
#include "Core/game/maths/inc/maths.h"

/*
================
Anim_GetTotalDistance

How far the second animation carries the character while the first one changes into it
================
*/
void Anim_GetTotalDistance(sAnimSet *pAnimSet, s32 nAnim1, s32 nAnim2, sVec3 *pvDistance)
{
    sTransitionSet *pTransSet;
    sVec3 vPos1, vPos2;

    pTransSet = AnimSet_GetTransitionSet(pAnimSet, nAnim1, nAnim2);

    if (pTransSet->nTransitions) {
        // only one with a joint that stays in its place
        if (pTransSet->pTrans->nJointLock != -1) {
            Anim_GetFrame(pAnimSet->ppAnims[nAnim2], pTransSet->pTrans->nOffset2, FALSE, NULL, &vPos1);
            Anim_GetFrame(pAnimSet->ppAnims[nAnim2], pTransSet->pTrans->nOffset2 + pTransSet->pTrans->nBlendWd, FALSE, NULL, &vPos2);
            Vec3_SubEq(&vPos2, &vPos1);    // BUG: the result never goes to pvDistance
        }
    }
}

/*
================
Anim_GetTransitionAtTime

Where one animation of the query's set changes into the other one, for the query's time. The answer is in its trans; FALSE when they have no change
================
*/
BOOL Anim_GetTransitionAtTime(sTransitionQuery *pTransQuery)
{
    sTransitionSet *pTransSet;

    pTransSet = AnimSet_GetTransitionSet(pTransQuery->pSet, pTransQuery->nFrom, pTransQuery->nTo);

    if (!pTransSet || pTransSet->nTransitions == 0) {
        return FALSE;
    }
    if (pTransSet->eTransType == TRANSTYPE_INTERPOLATE) {
        return Anim_InterpolateTransition(pTransQuery);
    }
    return Anim_FindFirstTransition(pTransQuery);
}
