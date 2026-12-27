// cam_follow.c -- the camera that follows a character

#include "common.h"
#include "Core/game/maths/inc/ps2_vecmat.h"
#include "Core/game/maths/inc/ps2_qtn.h"
#include "Arden/game/GameObj/inc/obj_character.h"
#include "Arden/game/GameObj/inc/obj_game.h"
#include "Core/game/maths/inc/maths.h"
#include "Core/game/maths/inc/mathtrig.h"

static void CamFollow_GetDesiredOffsetFromCharacter(sObjGame *pObj, sVec3 *pDesiredOffset, sVec3 **ppCamScale,
        sVec3 **ppTargetScale);
static void CamFollow_GetDesiredOffsetFromObject(sObjGame *pObj, sVec3 *pDesiredOffset, sVec3 **ppCamScale,
        sVec3 **ppTargetScale);
static BOOL CamFollow_ApplyRotationAboutCharacter(sObjGame *pObj, sMat33 *pPlayerToCamMat, f32 cosAngleDelta);
static BOOL CamFollow_ApplyRotationAboutObject(sObjGame *pObj, sMat33 *pPlayerToCamMat, f32 cosAngleDelta);
static void CamFollow_AvoidBlockedLOS(sObjGame *pObj, sMat33 *pPlayerToCamMat);
static void CamFollow_FindUnblockedLOS(sObjGame *pObj);
static void CamFollow_SetupPosInfo(u32 actionType, sVec3 **ppCamScale, sVec3 **ppTargetScale);
static void CamFollow_Collide(void);

f32 CAM_FOLLOW_PULL_IN_EXTRA = 30.0f;
f32 CAM_FOLLOW_SLERP_SCALE = 0.02f;
f32 CAM_FOLLOW_ZLOCK_SLERP_SCALE = 0.3f;
f32 CAM_FOLLOW_LOS_BLOCK_SLERP_SCALE = 0.1f;
f32 CAM_FOLLOW_COMBAT_SLERP_SCALE = 0.2f;
f32 CAM_FOLLOW_CHAR_MAX_SPEED = 8.0f;
f32 CAM_FOLLOW_CHAR_RUN_SPEED = 4.0f;
f32 CAM_FOLLOW_SPEED_SCALE_START_OFFSET = 0.1f;
f32 CAM_FOLLOW_ANGLE_TOLERANCE = -0.8f;
f32 CAM_FOLLOW_COMBAT_ANGLE_TOLERANCE = 0.0f;
f32 CAM_FOLLOW_ANGLE_SCALE_END = -0.5f;
f32 CAM_FOLLOW_ROT_SCALE = 96.0f;
tAngle CAM_FOLLOW_MAX_ROT_X = 2794;
f32 CAM_POS_DELTA_Y_SCALE = 10.0f;
f32 CAM_TARGET_DELTA_Y_SCALE = 10.0f;
static sVec3 gCamPosBlendScale[10] = {
    { 0.1f, 0.1f, 0.1f },
    { 0.05f, 0.05f, 0.05f },
    { 0.05f, 0.05f, 0.05f },
    { 0.1f, 0.1f, 0.1f },
    { 0.1f, 0.1f, 0.1f },
    { 0.1f, 0.1f, 0.1f },
    { 0.1f, 0.1f, 0.1f },
    { 0.1f, 0.1f, 0.1f },
    { 0.1f, 0.1f, 0.1f },
    { 0.1f, 0.3f, 0.1f }
};
static sVec3 gTargetPosBlendScale[10] = {
    { 0.9f, 0.2f, 0.9f },
    { 0.5f, 0.08f, 0.5f },
    { 0.1f, 0.08f, 0.1f },
    { 0.9f, 0.2f, 0.9f },
    { 0.9f, 0.2f, 0.9f },
    { 0.9f, 0.2f, 0.9f },
    { 0.9f, 0.2f, 0.9f },
    { 0.9f, 0.2f, 0.9f },
    { 0.9f, 0.2f, 0.9f },
    { 0.9f, 0.2f, 0.9f }
};
static f32 gCamFollowDist[10] = { 410.0f, 200.0f, 100.0f, 325.0f, 250.0f, 250.0f, 285.0f, 300.0f, 300.0f, 200.0f };
static f32 gCamFollowHeight[10] = { 60.0f, 40.0f, 40.0f, 0.0f, 250.0f, 100.0f, 360.0f, 20.0f, 150.0f, -10.0f };
static sVec3 gCamTargetOffset[10] = {
    { 0.0f, -45.0f, 0.0f },
    { 0.0f, -70.0f, 0.0f },
    { 0.0f, -40.0f, 0.0f },
    { 0.0f, -40.0f, 0.0f },
    { 0.0f, -75.0f, 0.0f },
    { 0.0f, -50.0f, 0.0f },
    { 0.0f, -85.0f, 0.0f },
    { 0.0f, -45.0f, 0.0f },
    { 0.0f, -45.0f, 0.0f }
};
static f32 gCamFollowPeerDist = 50.0f;
static tAngle gCamFollowViewRot = 0;
static BOOL gFirstTime = TRUE;
static sVec3 gCamColBoxSize = { 25.0f, 25.0f, 25.0f };
static tAngle gRotXExtra = 0;
static tAngle gRotYExtra = 0;
static u32 gDesiredLOSBlocked = 0;
static u32 gLOSUnblockedCount = 0;
static BOOL gUseUnblockedLOSTest = FALSE;
sCamFollowInfo gCamFollow;
static sColSimpleDynamics gColSimpleDyn;
static u32 gLOSBlocked;
static u32 gLOSLastUnblocked;
static sVec3 gDesiredOffset;

/*
================
CamFollow_Init

Sets the follow camera back to its normal defaults behind the target, ready to snap into place on the first update
================
*/
void CamFollow_Init(void)
{
    Vec3_Set(&gCamFollow.pos, 0.0f, 0.0f, 0.0f);
    gCamFollow.dist = gCamFollowDist[CAM_FOLLOW_ACTION_NORMAL];
    gCamFollow.height = gCamFollowHeight[CAM_FOLLOW_ACTION_NORMAL];
    gCamFollow.pTargetOffset = &gCamTargetOffset[CAM_FOLLOW_ACTION_NORMAL];
    Qtn_Set(&gCamFollow.targetToCamQtn, 1.0f, 0.0f, 0.0f, 0.0f);
    gCamFollow.targetIsCharacter = TRUE;
    Qtn_Set(&gCamFollow.zLockTargetToCamQtn, 1.0f, 0.0f, 0.0f, 0.0f);
    gCamFollow.zLockCount = 0;
    Qtn_Set(&gCamFollow.blockedLOSTargetToCamQtn, 1.0f, 0.0f, 0.0f, 0.0f);
    gCamFollow.blockedLOSCount = 0;
    gCamFollow.setImmediate = TRUE;
}

/*
================
CamFollow_SetTrans

Places the follow camera behind the target given by pCamTransInfo at the current distance and height, and notes whether the
target is a character. Always returns TRUE
================
*/
BOOL CamFollow_SetTrans(sCamTransInfo *pCamTransInfo)
{
    sObjGame *pObj = pCamTransInfo->pObjTarget;
    sVec3 camOffset;
    sVec3 camOffsetBack;
    sVec3 camOffsetUp;

    Vec3_ScaleCopy(&camOffsetBack, (sVec3 *) &pObj->mat.Zx, -gCamFollow.dist);
    Vec3_ScaleCopy(&camOffsetUp, (sVec3 *) &pObj->mat.Yx, gCamFollow.height);
    Vec3_Add(&camOffset, &camOffsetBack, &camOffsetUp);
    Vec3_Add(&gCamNextPos, pCamTransInfo->pTargetPos, &camOffset);

    Vec3_Copy(&gpCamera->pos, &gCamNextPos);
    Vec3_Copy(&gpCamera->prevPos, &gCamNextPos);
    Vec3_Copy(&gCamFollow.pos, &gCamNextPos);
    Vec3_Copy(&gCamTarget, pCamTransInfo->pTargetPos);
    Vec3_Copy(&gCamNextTarget, &gCamTarget);

    if (Obj_IsCharacter(pObj)) {
        gCamFollow.targetIsCharacter = TRUE;
    } else {
        gCamFollow.targetIsCharacter = FALSE;
    }

    gCamNextFOV = gFreeCamFOV;

    return TRUE;
}

/*
================
CamFollow_Update

Moves the follow camera for one frame, turns it to look at the target and updates its field of view from the camera debug menu
================
*/
void CamFollow_Update(void)
{
    sVec3 camOffset; // unused
    sVec3 desiredPos; // unused
    sMat33 playerToCamMat; // unused
    sMat33 rotPlayerToCamMat; // unused
    sQtn playerToCamQtn; // unused
    sQtn newPlayerToCamQtn; // unused
    sVec3 lastPosNorm; // unused
    sVec3 thisPosNorm; // unused
    sMat33 rotMat; // unused
    sVec3 deltaVec; // unused

    Vec3_Copy(&gCamFollow.lastPos, &gCamFollow.pos);

    CamFollow_FindBestFollowCamPoint();

    Vec3_Copy(&gpCamera->pos, &gCamFollow.pos);

    Cam_CreateLookAtMat();

    gFreeCamFOV = gpDbgDataCam->fieldOfView;
    Cam_SetFOV(gFreeCamFOV);
    Mat33_Copy(&gPreRotCameraMat, &gpCamera->mat);
}

/*
================
CamFollow_FindBestFollowCamPoint

Moves the camera for one frame: round behind the target, then as the right stick says, and to the side when something is in the way.
It goes only a part of the way in each frame, unless gCamFollow.setImmediate asks for a jump
================
*/
void CamFollow_FindBestFollowCamPoint(void)
{
    sObjGame *pObj = gCamTransInfo.pObjTarget;
    sVec3 camOffset; // unused
    sVec3 desiredPos;
    sVec3 *pCamScale;
    sVec3 *pTargetScale;
    sMat33 playerToCamMat;
    sMat33 rotPlayerToCamMat;
    sQtn playerToCamQtn; // unused
    sQtn newPlayerToCamQtn; // unused
    sVec3 lastPosNorm;
    sVec3 thisPosNorm;
    f32 cosAngleDelta;
    sMat33 rotMat;
    sVec3 deltaVec;
    BOOL isUserRot;
    f32 desiredDist; // our name
    tAngle rotX; // our name
    tAngle rotY; // our name

    Vec3_Copy(&gCamFollow.lastPos, &gCamFollow.pos);

    isUserRot = FALSE;

    if (gCamFollow.targetIsCharacter) {
        CamFollow_GetDesiredOffsetFromCharacter(pObj, &gDesiredOffset, &pCamScale, &pTargetScale);
    } else {
        CamFollow_GetDesiredOffsetFromObject(pObj, &gDesiredOffset, &pCamScale, &pTargetScale);
    }

    Vec3_Add(&desiredPos, gCamTransInfo.pTargetPos, &gDesiredOffset);

    if (!gCamFollow.setImmediate) {
        Mat33_SetLookAtUp(&playerToCamMat, &gCamTarget, &desiredPos);

        Vec3_Sub(&lastPosNorm, &gCamFollow.pos, &gCamTarget);
        Vec3_NormaliseAcc(&lastPosNorm);
        Vec3_Copy(&thisPosNorm, (sVec3 *) &playerToCamMat.Zx);

        desiredDist = Vec3_LenAcc(&gDesiredOffset);
        cosAngleDelta = Vec3_Dot(&lastPosNorm, &thisPosNorm);

        if (gCamFollow.targetIsCharacter) {
            CamFollow_ApplyRotationAboutCharacter(pObj, &playerToCamMat, cosAngleDelta);
        } else {
            CamFollow_ApplyRotationAboutObject(pObj, &playerToCamMat, cosAngleDelta);
        }

        rotX = (tAngle) (-CAM_FOLLOW_ROT_SCALE * Inp_AxisPos(gController[0], INP_AXIS_RIGHT_Y));
        rotY = (tAngle) (CAM_FOLLOW_ROT_SCALE * Inp_AxisPos(gController[0], INP_AXIS_RIGHT_X));
        Mat33_SetRotXYZ(&rotMat, rotX + gRotXExtra, rotY + gRotYExtra, 0);

        // BUG: an angle has no sign, so abs does nothing, and the smallest turn the other way counts as a large one
        if (abs(rotX) > 16 || abs(rotY) > 16) {
            isUserRot = TRUE;
            pCamScale = &gCamPosBlendScale[CAM_FOLLOW_ACTION_NORMAL];
        }

        Mat33_Mul(&rotPlayerToCamMat, &rotMat, &playerToCamMat);
        Vec3_ScaleCopy(&gCamFollow.pos, (sVec3 *) &rotPlayerToCamMat.Zx, desiredDist);
        Vec3_AddEq(&gCamFollow.pos, &gCamTarget);

        Mat33_SetLookAtUp(&playerToCamMat, &gCamTarget, &desiredPos);
        CamFollow_AvoidBlockedLOS(pObj, &playerToCamMat);

        {
            f32 deltaLen; // our name

            Vec3_Sub(&deltaVec, &gCamFollow.pos, &gCamFollow.lastPos);
            Vec3_MulEq(&deltaVec, pCamScale);
            deltaLen = Vec3_LenAcc(&deltaVec);

            if (deltaLen > CAM_POS_DELTA_Y_SCALE && !isUserRot) {
                deltaVec.y *= CAM_POS_DELTA_Y_SCALE / deltaLen;
            }

            Vec3_Add(&gCamFollow.pos, &gCamFollow.lastPos, &deltaVec);
        }
    } else {
        Mat33_SetLookAtUp(&playerToCamMat, &gCamTarget, &desiredPos);
        Qtn_FromMat(&gCamFollow.targetToCamQtn, &playerToCamMat);
        Vec3_Copy(&gCamFollow.pos, &desiredPos);
        gCamFollow.setImmediate = FALSE;
    }

    CamFollow_Collide();

    if (gUseUnblockedLOSTest) {
        CamFollow_FindUnblockedLOS(pObj);
    }
}

/*
================
CamFollow_GetDist

The camera's follow distance for one of the eCamFollowAction modes
================
*/
f32 CamFollow_GetDist(u32 actionType)
{
    return gCamFollowDist[actionType];
}

/*
================
CamFollow_SetDist

Sets the follow distance for one of the eCamFollowAction modes and snaps the camera to it on the next update
================
*/
void CamFollow_SetDist(u32 actionType, f32 dist)
{
    gCamFollowDist[actionType] = dist;
    gCamFollow.setImmediate = TRUE;
}

/*
================
CamFollow_GetHeight

The camera's height above the target for one of the eCamFollowAction modes
================
*/
f32 CamFollow_GetHeight(u32 actionType)
{
    return gCamFollowHeight[actionType];
}

/*
================
CamFollow_SetHeight

Sets the camera's height above the target for one of the eCamFollowAction modes and snaps the camera to it on the next update
================
*/
void CamFollow_SetHeight(u32 actionType, f32 height)
{
    gCamFollowHeight[actionType] = height;
    gCamFollow.setImmediate = TRUE;
}

/*
================
CamFollow_GetTargetOffset

The point relative to the target that the camera aims at for one of the eCamFollowAction modes
================
*/
sVec3 *CamFollow_GetTargetOffset(u32 actionType)
{
    return &gCamTargetOffset[actionType];
}

/*
================
CamFollow_SetTargetOffset

Sets the point relative to the target that the camera aims at for one of the eCamFollowAction modes and snaps the camera to it
on the next update
================
*/
void CamFollow_SetTargetOffset(u32 actionType, sVec3 *pTargetOffset)
{
    Vec3_Copy(&gCamTargetOffset[actionType], pTargetOffset);
    gCamFollow.setImmediate = TRUE;
}

/*
================
CamFollow_GetPeerDist
================
*/
f32 CamFollow_GetPeerDist(void)
{
    return gCamFollowPeerDist;
}

/*
================
CamFollow_SetPeerDist

How far the camera goes to the side when a character peers round a corner. The camera jumps there on the next update
================
*/
void CamFollow_SetPeerDist(f32 dist)
{
    gCamFollowPeerDist = dist;
    gCamFollow.setImmediate = TRUE;
}

/*
================
CamFollow_GetViewRot
================
*/
tAngle CamFollow_GetViewRot(void)
{
    return gCamFollowViewRot;
}

/*
================
CamFollow_SetViewRot

By how much the camera is turned around the character. It jumps there on the next update
================
*/
void CamFollow_SetViewRot(tAngle angle)
{
    gCamFollowViewRot = angle;
    gCamFollow.setImmediate = TRUE;
}

/*
================
CamFollow_GetDesiredOffsetFromCharacter

Chooses the camera's follow mode and blend scales for the character's current move set, moves the aim point toward the
character, and writes the desired camera offset to pDesiredOffset
================
*/
static void CamFollow_GetDesiredOffsetFromCharacter(sObjGame *pObj, sVec3 *pDesiredOffset, sVec3 **ppCamScale,
        sVec3 **ppTargetScale)
{
    sObjCharacter *pCharacter = ((sObjInteractive *) pObj->pInfo)->pInfo;
    sVec3 deltaVec;
    sVec3 camOffsetBack;
    sVec3 camOffsetUp;
    sVec3 camOffset;
    sMat33 rotDesiredPosMat;

    if (pCharacter->nMoveSet == PLAYER_MOVE_WALL_PRESS) {
        CamFollow_SetupPosInfo(CAM_FOLLOW_ACTION_WALL, ppCamScale, ppTargetScale);
    } else if (pCharacter->nMoveSet == PLAYER_MOVE_WALL_PEER_LEFT
            || pCharacter->nMoveSet == PLAYER_MOVE_WALL_PEER_RIGHT) {
        sVec3 targetOffset;

        CamFollow_SetupPosInfo(CAM_FOLLOW_ACTION_PEER, ppCamScale, ppTargetScale);

        if (pCharacter->nMoveSet == PLAYER_MOVE_WALL_PEER_LEFT) {
            Vec3_ScaleCopy(&targetOffset, (sVec3 *) &pObj->mat.Xx, gCamFollowPeerDist);
        } else {
            Vec3_ScaleCopy(&targetOffset, (sVec3 *) &pObj->mat.Xx, -gCamFollowPeerDist);
        }

        gCamFollow.pTargetOffset->x = targetOffset.x;
        gCamFollow.pTargetOffset->z = targetOffset.z;
    } else if (pCharacter->nMoveSet == PLAYER_MOVE_COMBAT
            && pCharacter->pMoveSet->aMoveDir[CHARACTER_MOVEDIR_FORWARD].pMoves[
                    pCharacter->pMoveSet->aMoveDir[CHARACTER_MOVEDIR_FORWARD].nMoves - 1].nAnim != pCharacter->nAnim) {
        CamFollow_SetupPosInfo(CAM_FOLLOW_ACTION_COMBAT, ppCamScale, ppTargetScale);
    } else if (pCharacter->nMoveSet == PLAYER_MOVE_HANGING) {
        CamFollow_SetupPosInfo(CAM_FOLLOW_ACTION_HANG, ppCamScale, ppTargetScale);
    } else if (pCharacter->nMoveSet == PLAYER_MOVE_POLE_CLIMB) {
        CamFollow_SetupPosInfo(CAM_FOLLOW_ACTION_POLE, ppCamScale, ppTargetScale);
    } else if (pCharacter->nMoveSet == PLAYER_MOVE_LADDER_CLIMB) {
        CamFollow_SetupPosInfo(CAM_FOLLOW_ACTION_LADDER, ppCamScale, ppTargetScale);
    } else if (pCharacter->nMoveSet == PLAYER_MOVE_STAIR_CLIMB_UP) {
        CamFollow_SetupPosInfo(CAM_FOLLOW_ACTION_STAIRS_UP, ppCamScale, ppTargetScale);
    } else if (pCharacter->nMoveSet == PLAYER_MOVE_STAIR_CLIMB_DOWN) {
        CamFollow_SetupPosInfo(CAM_FOLLOW_ACTION_STAIRS_DOWN, ppCamScale, ppTargetScale);
    } else if (pCharacter->nMoveSet == PLAYER_MOVE_CROUCH) {
        CamFollow_SetupPosInfo(CAM_FOLLOW_ACTION_CROUCH, ppCamScale, ppTargetScale);
    } else {
        CamFollow_SetupPosInfo(CAM_FOLLOW_ACTION_NORMAL, ppCamScale, ppTargetScale);
    }

    ObjCharacter_SetCamTargetOffset(gpPlayerCharacter, gCamFollow.pTargetOffset);

    {
        f32 deltaLen; // our name

        Vec3_Sub(&deltaVec, gCamTransInfo.pTargetPos, &gCamTarget);
        Vec3_MulEq(&deltaVec, *ppTargetScale);

        deltaLen = Vec3_LenAcc(&deltaVec);
        if (deltaLen > CAM_TARGET_DELTA_Y_SCALE) {
            deltaVec.y *= CAM_TARGET_DELTA_Y_SCALE / deltaLen;
        }

        Vec3_AddEq(&gCamTarget, &deltaVec);
    }

    Vec3_ScaleCopy(&camOffsetBack, (sVec3 *) &pObj->mat.Zx, -gCamFollow.dist);
    Vec3_ScaleCopy(&camOffsetUp, (sVec3 *) &pObj->mat.Yx, gCamFollow.height);
    Vec3_Add(&camOffset, &camOffsetBack, &camOffsetUp);

    if (pCharacter->nMoveSet == PLAYER_MOVE_COMBAT
            && pCharacter->pMoveSet->aMoveDir[CHARACTER_MOVEDIR_FORWARD].pMoves[
                    pCharacter->pMoveSet->aMoveDir[CHARACTER_MOVEDIR_FORWARD].nMoves - 1].nAnim != pCharacter->nAnim) {
        Mat33_SetRotY(&rotDesiredPosMat, gCamFollowViewRot);
        Vec3_MulMat(pDesiredOffset, &camOffset, &rotDesiredPosMat);
    } else {
        Vec3_Copy(pDesiredOffset, &camOffset);
    }
}

/*
================
CamFollow_GetDesiredOffsetFromObject

guess: never written. The camera only follows characters
================
*/
static void CamFollow_GetDesiredOffsetFromObject(sObjGame *pObj, sVec3 *pDesiredOffset, sVec3 **ppCamScale,
        sVec3 **ppTargetScale)
{
}

/*
================
CamFollow_ApplyRotationAboutObject

guess: never written, like CamFollow_GetDesiredOffsetFromObject
================
*/
static BOOL CamFollow_ApplyRotationAboutObject(sObjGame *pObj, sMat33 *pPlayerToCamMat, f32 cosAngleDelta)
{
    BOOL isBackwards = FALSE; // our name: CamFollow_ApplyRotationAboutCharacter has it

    return isBackwards;
}

/*
================
CamFollow_PullInWhenBlocked

Pulls the camera closer and raises it slightly when geometry stands between the target and the camera, softening the pull-in when
the camera is nearly behind the target
================
*/
static void CamFollow_PullInWhenBlocked(sObjGame *pObj, sMat33 *pMat, f32 cosAngleDelta, f32 relDist)
{
    f32 colDist;

    if (Col_FindFirstObstruction(pObj->pCell, &gCamTarget, &gCamFollow.pos, NULL, NULL, &colDist)) {
        f32 newDist;
        sVec3 upVec = { 0.0f, 0.0f, 0.0f };

        newDist = colDist;

        if (cosAngleDelta > 0.5f) {
            newDist += (cosAngleDelta * 1.5f - 0.5f) * (relDist - newDist);
        } else if (cosAngleDelta > 0.0f) {
            newDist += (cosAngleDelta * 0.5f) * (relDist - newDist);
        }

        newDist -= CAM_FOLLOW_PULL_IN_EXTRA;
        upVec.y = (relDist - newDist) * 0.5f;

        Vec3_ScaleCopy(&gCamFollow.pos, (sVec3 *) &pMat->Zx, newDist);
        Vec3_AddEq(&gCamFollow.pos, &upVec);
        Vec3_AddEq(&gCamFollow.pos, &gCamTarget);
    }
}

/*
================
CamFollow_AvoidBlockedLOS

Checks two side rays between the aim point and camera for obstructions and blends the camera rotation toward pPlayerToCamMat
while line of sight is blocked or settling back
================
*/
static void CamFollow_AvoidBlockedLOS(sObjGame *pObj, sMat33 *pPlayerToCamMat)
{
    sQtn newPlayerToCamQtn;
    u32 pointNum;
    sVec3 testPos[2];
    sVec3 targetPos[2];

    Vec3_ScaleCopy(&testPos[LOS_RAY_RIGHT], (sVec3 *) &gpCamera->mat.Xx, gCamColBoxSize.x);
    Vec3_ScaleCopy(&testPos[LOS_RAY_LEFT], (sVec3 *) &gpCamera->mat.Xx, -gCamColBoxSize.x);

    for (pointNum = 0; pointNum < 2; pointNum++) {
        Vec3_Copy(&targetPos[pointNum], &testPos[pointNum]);
        Vec3_AddEq(&testPos[pointNum], &gpCamera->pos);
        Vec3_AddEq(&targetPos[pointNum], &gCamTarget);
    }

    Col_LineOfSightMultiBlocked(pObj->pCell, targetPos, testPos, 2, &gLOSBlocked);

    if (gLOSBlocked) {
        Qtn_FromMat(&gCamFollow.blockedLOSTargetToCamQtn, pPlayerToCamMat);
        Qtn_Slerp(&newPlayerToCamQtn, &gCamFollow.targetToCamQtn, &gCamFollow.blockedLOSTargetToCamQtn,
                CAM_FOLLOW_LOS_BLOCK_SLERP_SCALE);
        Qtn_Copy(&gCamFollow.targetToCamQtn, &newPlayerToCamQtn);
        gCamFollow.blockedLOSCount = (u32) (1.0f / CAM_FOLLOW_LOS_BLOCK_SLERP_SCALE);
    } else if (gCamFollow.blockedLOSCount) {
        Qtn_Slerp(&newPlayerToCamQtn, &gCamFollow.targetToCamQtn, &gCamFollow.blockedLOSTargetToCamQtn,
                CAM_FOLLOW_LOS_BLOCK_SLERP_SCALE);
        Qtn_Copy(&gCamFollow.targetToCamQtn, &newPlayerToCamQtn);
        gCamFollow.blockedLOSCount--;
    }

    // BUG: has no value when nothing was in the way for some time
    Qtn_ToMat(pPlayerToCamMat, &newPlayerToCamQtn);
}

/*
================
CamFollow_FindUnblockedLOS

guess: never written. gUseUnblockedLOSTest, which would call for it, is FALSE
================
*/
static void CamFollow_FindUnblockedLOS(sObjGame *pObj)
{
}

/*
================
CamFollow_SetupPosInfo

Selects the follow distance, height, aim offset and blend rates for one of the eCamFollowAction modes
================
*/
static void CamFollow_SetupPosInfo(u32 actionType, sVec3 **ppCamScale, sVec3 **ppTargetScale)
{
    gCamFollow.dist = gCamFollowDist[actionType];
    gCamFollow.height = gCamFollowHeight[actionType];
    gCamFollow.pTargetOffset = &gCamTargetOffset[actionType];

    *ppCamScale = &gCamPosBlendScale[actionType];
    *ppTargetScale = &gTargetPosBlendScale[actionType];
}

/*
================
CamFollow_Collide

Slides the follow camera's collision box from its last position to the new one so it does not pass through walls
================
*/
static void CamFollow_Collide(void)
{
    u32 triNum;
    sVec3 colPos;
    sVec3 delta; // unused
    sMat33 mat; // unused
    sRdrRGBA blue = { 63, 63, 255, 255 }; // nothing reads it
    sRdrRGBA red = { 255, 0, 0, 255 }; // nothing reads it
    sVec3 colPoint[12]; // nothing reads it
    sVec3 xOffset;
    sVec3 yOffset;

    Vec3_ScaleCopy(&xOffset, (sVec3 *) &gpCamera->mat.Xx, gCamColBoxSize.x);
    Vec3_ScaleCopy(&yOffset, (sVec3 *) &gpCamera->mat.Yx, gCamColBoxSize.y);

    for (triNum = 0; triNum < 4; triNum++) {
        Vec3_Copy(&colPoint[triNum * 3], gCamTransInfo.pTargetPos);
        Vec3_Copy(&colPoint[triNum * 3 + 1], &gCamFollow.pos);
        Vec3_Copy(&colPoint[triNum * 3 + 2], &gCamFollow.pos);
    }

    Vec3_AddEq(&colPoint[1], &xOffset);
    Vec3_AddEq(&colPoint[1], &yOffset);
    Vec3_Copy(&colPoint[11], &colPoint[1]);

    Vec3_AddEq(&colPoint[2], &xOffset);
    Vec3_SubEq(&colPoint[2], &yOffset);
    Vec3_Copy(&colPoint[4], &colPoint[2]);

    Vec3_SubEq(&colPoint[5], &xOffset);
    Vec3_SubEq(&colPoint[5], &yOffset);
    Vec3_Copy(&colPoint[7], &colPoint[5]);

    Vec3_SubEq(&colPoint[8], &xOffset);
    Vec3_AddEq(&colPoint[8], &yOffset);
    Vec3_Copy(&colPoint[10], &colPoint[8]);

    Vec3_Copy(&colPos, &gCamFollow.pos);

    if (gFirstTime) {
        memset(&gColSimpleDyn, 0, sizeof(sColSimpleDynamics));
        Vec3_Copy(&gColSimpleDyn.vLastPos, &colPos);
        Vec3_Copy(&gColSimpleDyn.vColVol, &gCamColBoxSize);
        Vec3_Set(&gColSimpleDyn.vColOffset, 0.0f, 0.0f, 0.0f);
        gFirstTime = FALSE;
    }

    gColSimpleDyn.fDownSpeed = 0.0f;
    Vec3_Sub(&gColSimpleDyn.vVelocity, &colPos, &gColSimpleDyn.vLastPos);
    gColSimpleDyn.fSpeed = Vec3_LenAcc(&gColSimpleDyn.vVelocity);
    Vec3_Copy(&gColSimpleDyn.vNewPos, &gColSimpleDyn.vLastPos);

    Col_UpdateCollisionAABB(&gColSimpleDyn, FALSE);

    Vec3_Copy(&gColSimpleDyn.vLastPos, &gColSimpleDyn.vNewPos);
    Vec3_Copy(&gCamFollow.pos, &gColSimpleDyn.vNewPos);
}
