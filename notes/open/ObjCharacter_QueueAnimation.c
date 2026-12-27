// ObjCharacter_QueueAnimation (Arden/game/GameObj/src/obj_character.c, 300 bytes): 3 of 75 instructions differ, only by the division
//
// OPEN: the compiler puts the division for nOffset1 into the slot of the call behind it, the original has it in front of the call and a
// nop in the slot (NOTES.md, "The division"). Everything else is the same.

/*
================
ObjCharacter_QueueAnimation

Lets the present animation go over into another one, at a time (-1 for now) or at the next good moment behind it, which the set of
animations knows. bForceTime takes the time as it is. While the change to the present animation is under way the function returns FALSE
================
*/
BOOL ObjCharacter_QueueAnimation(sObjGame *pObj, s32 nAnim, s32 nTime, BOOL bForceTime)
{
    sObjCharacter *pChar = ((sObjInteractive *) pObj->pInfo)->pInfo;

    if (nTime == -1) {
        nTime = pChar->nTime;
    }

    if (pChar->nAnim == -1) {
        ObjCharacter_InstallAnimation(pObj, NULL, nTime, nAnim);
        return TRUE;
    }

    if (pChar->bBlending) {
        if (pChar->nTime >= pChar->animCtrl.startBlendTime) {
            return FALSE;
        }

        if (pChar->nAnim == nAnim) {
            return TRUE;
        }

        // The one that is waiting has not started yet
        pChar->nAnim = pChar->nLastAnim;
    }

    pChar->transQuery.nTime = nTime;
    pChar->transQuery.nFrom = pChar->nAnim;
    pChar->transQuery.nTo = nAnim;

    if (!Anim_GetTransitionAtTime(&pChar->transQuery)) {
        pChar->transQuery.trans.nBlendWd = 5;
        pChar->transQuery.trans.nOffset2 = 0;
        pChar->transQuery.trans.nJointLock = -1;
        pChar->transQuery.trans.angleBlend = 0;
    }

    if (bForceTime) {
        pChar->transQuery.trans.nOffset1 = Math_FToLTrunc((nTime - pChar->animCtrl.startTime) / pChar->animCtrl.frameLen) + 1;
    }

    ObjCharacter_InstallAnimation(pObj, &pChar->transQuery.trans, 0, nAnim);

    return TRUE;
}
