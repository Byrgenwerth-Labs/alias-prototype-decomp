// ObjCharacter_UpdateMovement (Arden/game/GameObj/src/obj_character.c, 1,480 bytes): 3 of 370 instructions differ, only by the division
//
// OPEN: the compiler puts the division for fPlaySpeed2 into the slot of the jump over the else (11CEE4), the original has it in front of
// the jump and a nop in the slot. Everything else is the same.

/*
================
ObjCharacter_UpdateMovement

Chooses the animation for walking or running where the character is told to go, and how fast to play it so that its feet keep up with the
speed. A new animation has to be asked for twice in a row before it starts
================
*/
static void ObjCharacter_UpdateMovement(sObjGame *pObj, sVec3 *pMoveRelVec, f32 speed)
{
    sObjCharacter *pChar = ((sObjInteractive *) pObj->pInfo)->pInfo;
    f32 fMoveSpeed;
    s32 nAnim;
    ECharacterMoveDir eMoveDir;

    nAnim = Anim_MoveSetFindMoveFromAngle(pChar->pMoveSet, speed, pChar->angleFacingToMove, &fMoveSpeed, &eMoveDir);

    pChar->nLastInput++;

    if (pChar->nLastInput >= 3) {
        pChar->nLastInput = 0;
    }

    Vec3_Copy(&pChar->avInputHistory[pChar->nLastInput], pMoveRelVec);

    if (!(pChar->pMoveSet->nFlags & 0x1)) {
        sVec3 vEndAnimDir;

        // More than 40 degrees off: it stands still until it has turned
        Qtn_RotPoint(&vEndAnimDir, (sVec3 *) &pObj->mat.Zx, &pChar->animCtrl.qatBlndRot);

        if (Vec3_Dot(pMoveRelVec, &vEndAnimDir) < 0.766f) {
            nAnim = pChar->pMoveSet->nStaticAnim;
        }
    }

    if (pChar->eAction != CHAR_ACTION_NONE && !(pChar->nState & 0x1)) {
        pChar->nLastMoveAnim = nAnim;
    } else if (nAnim != pChar->nLastMoveAnim) {
        pChar->nLastMoveAnim = nAnim;
    } else if (nAnim == -1) {
        ObjCharacter_SetAnimation(pObj, -1, FALSE);
    } else if (ObjCharacter_SetAnimation(pObj, nAnim, FALSE)) {
        if (pChar->pMoveSet->nFlags & 0x8) {
            if (pChar->bBlending) {
                pChar->animCtrlBlend.bKillTranslation = TRUE;
            } else {
                pChar->animCtrl.bKillTranslation = TRUE;
            }
        }
    }

    if (pChar->eAction != CHAR_ACTION_NONE || fMoveSpeed == 0.0f || pChar->variant == OBJ_CHARACTER_VARIANT_NPC) {
        pChar->fPlaySpeed = 1.0f;
        pChar->fLastPlaySpeed = 1.0f;
        return;
    }

    if (pChar->bBlending) {
        if (!((pChar->animCtrl.pAnim->nFlags & 0x2) && !(pChar->animCtrl.pAnim->nFlags & 0x8)
                && (pChar->animCtrlBlend.pAnim->nFlags & 0x2) && !(pChar->animCtrlBlend.pAnim->nFlags & 0x8))) {
            pChar->fPlaySpeed = 1.0f;
        } else if (pChar->nTime > pChar->animCtrl.startBlendTime) {
            f32 fPlaySpeed2;
            f32 fAlpha = 0.0f;
            sAnim *pAnim = pChar->animCtrlBlend.pAnim; // our name

            // From one movement to another: the play speed goes over from the one to the other, too
            if (pChar->nTime <= pChar->animCtrl.endBlendTime) {
                fAlpha = (f32) (pChar->nTime - pChar->animCtrl.startBlendTime)
                        / (s32) (pChar->animCtrl.endBlendTime - pChar->animCtrl.startBlendTime);
            }

            if ((pAnim->nFlags & 0x2) && !(pAnim->nFlags & 0x8)) {
                fPlaySpeed2 = fMoveSpeed / (Vec3_LenAcc(&pAnim->vTotalDistance) / pAnim->numFrames);
            } else {
                fPlaySpeed2 = 1.0f;
            }

            pChar->fPlaySpeed = (1.0f - fAlpha) * pChar->fLastPlaySpeed + fAlpha * fPlaySpeed2;
        }
    } else if (nAnim == pChar->nAnim) {
        sAnim *pAnim = pChar->animCtrl.pAnim;

        if ((pAnim->nFlags & 0x2) && !(pAnim->nFlags & 0x8)) {
            pChar->fPlaySpeed = fMoveSpeed / (Vec3_LenAcc(&pAnim->vTotalDistance) / pAnim->numFrames);
        } else {
            pChar->fPlaySpeed = 1.0f;
        }

        pChar->fLastPlaySpeed = pChar->fPlaySpeed;
    }

    if (pChar->pMoveSet->nFlags & 0x8) {
        sVec3 vSpeed;
        f32 fFudgeSpeed;
        sCharPosFudge *pFudge = &pChar->aFudgePos[pChar->nFudge];

        // The animations of this set don't move the character themselves, this does it for the next two frames
        if (pChar->bBlending) {
            pChar->fPlaySpeed = 1.0f;
        }

        pFudge->nStartTime = pChar->nLastFudgeTime;
        pFudge->nEndTime = pFudge->nStartTime + pChar->animCtrl.frameLen * 2.0f;

        if (!pChar->bBlending) {
            Anim_GetDistanceOverFrames(&pChar->animCtrl, pChar->animCtrl.currFrame, pChar->animCtrl.currFrame + 1, &vSpeed);
            vSpeed.y = 0.0f;
            fFudgeSpeed = Vec3_LenAcc(&vSpeed) * 0.0333f;
        } else {
            fFudgeSpeed = fMoveSpeed * 0.0333f / pChar->fPlaySpeed;
        }

        Vec3_ScaleCopy(&pFudge->vSpeed, pMoveRelVec, fFudgeSpeed);
    }
}
