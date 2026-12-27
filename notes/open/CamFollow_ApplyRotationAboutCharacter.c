// CamFollow_ApplyRotationAboutCharacter (Arden/game/camera/src/cam_follow.c, 3252 bytes): 4 of 813 instructions differ, only by the division
//
// OPEN: only the division. `speedScale = ... / CAM_FOLLOW_CHAR_MAX_SPEED;` stands in front of the first `if` (15A4B8): the original has `div.s`,
// then `bne` with `mov.s f20,f12` from in front of the division in its slot; ours takes the `div.s` into the slot. The source is taken for
// right: NOTES.md, "The division".
/*
================
CamFollow_ApplyRotationAboutCharacter

Turns the camera round behind the character: evenly in a fight or while the view is held, otherwise the faster the character moves.
pPlayerToCamMat has the wanted direction and gets the new one. Returns TRUE when the character comes towards the camera, which stays then
================
*/
static BOOL CamFollow_ApplyRotationAboutCharacter(sObjGame *pObj, sMat33 *pPlayerToCamMat, f32 cosAngleDelta)
{
    sObjCharacter *pCharacter = ((sObjInteractive *) pObj->pInfo)->pInfo;
    f32 speedScale = pCharacter->colData.fSpeed / CAM_FOLLOW_CHAR_MAX_SPEED;
    sQtn playerToCamQtn;
    sQtn newPlayerToCamQtn;
    BOOL isBackwards = FALSE;

    if (pCharacter->nMoveSet == PLAYER_MOVE_COMBAT
            && pCharacter->pMoveSet->aMoveDir[CHARACTER_MOVEDIR_FORWARD].pMoves[
                    pCharacter->pMoveSet->aMoveDir[CHARACTER_MOVEDIR_FORWARD].nMoves - 1].nAnim != pCharacter->nAnim) {
        if (cosAngleDelta > CAM_FOLLOW_COMBAT_ANGLE_TOLERANCE) {
            Qtn_FromMat(&playerToCamQtn, pPlayerToCamMat);
            Qtn_Slerp(&newPlayerToCamQtn, &gCamFollow.targetToCamQtn, &playerToCamQtn,
                    CAM_FOLLOW_COMBAT_SLERP_SCALE);
            Qtn_Copy(&gCamFollow.targetToCamQtn, &newPlayerToCamQtn);
        } else {
            isBackwards = TRUE;
            Qtn_Copy(&newPlayerToCamQtn, &gCamFollow.targetToCamQtn);
        }
    } else if (Inp_AxisPos(gController[0], INP_AXIS_L1_L2) >= 128
            || pCharacter->nMoveSet == PLAYER_MOVE_HANGING
            || pCharacter->nMoveSet == PLAYER_MOVE_POLE_CLIMB
            || pCharacter->nMoveSet == PLAYER_MOVE_LADDER_CLIMB) {
        Qtn_FromMat(&gCamFollow.zLockTargetToCamQtn, pPlayerToCamMat);
        Qtn_Slerp(&newPlayerToCamQtn, &gCamFollow.targetToCamQtn, &gCamFollow.zLockTargetToCamQtn,
                CAM_FOLLOW_ZLOCK_SLERP_SCALE);
        Qtn_Copy(&gCamFollow.targetToCamQtn, &newPlayerToCamQtn);
        gCamFollow.zLockCount = (u32) (2.0f / CAM_FOLLOW_ZLOCK_SLERP_SCALE);
    } else if (gCamFollow.zLockCount) {
        Qtn_Slerp(&newPlayerToCamQtn, &gCamFollow.targetToCamQtn, &gCamFollow.zLockTargetToCamQtn,
                CAM_FOLLOW_ZLOCK_SLERP_SCALE);
        Qtn_Copy(&gCamFollow.targetToCamQtn, &newPlayerToCamQtn);
        gCamFollow.zLockCount--;
    } else if (cosAngleDelta > CAM_FOLLOW_ANGLE_TOLERANCE) {
        if (cosAngleDelta < CAM_FOLLOW_ANGLE_SCALE_END) {
            speedScale *= (cosAngleDelta - CAM_FOLLOW_ANGLE_TOLERANCE)
                    / (CAM_FOLLOW_ANGLE_SCALE_END - CAM_FOLLOW_ANGLE_TOLERANCE);
        }

        Qtn_FromMat(&playerToCamQtn, pPlayerToCamMat);

        speedScale -= CAM_FOLLOW_SPEED_SCALE_START_OFFSET;
        if (speedScale < 0.0f) {
            speedScale = 0.0f;
        }

        Qtn_Slerp(&newPlayerToCamQtn, &gCamFollow.targetToCamQtn, &playerToCamQtn,
                CAM_FOLLOW_SLERP_SCALE * speedScale);
        Qtn_Copy(&gCamFollow.targetToCamQtn, &newPlayerToCamQtn);
    } else {
        isBackwards = TRUE;
        Qtn_Copy(&newPlayerToCamQtn, &gCamFollow.targetToCamQtn);
    }

    Qtn_ToMat(pPlayerToCamMat, &newPlayerToCamQtn);

    return isBackwards;
}
