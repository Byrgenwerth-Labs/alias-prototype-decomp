// cam_global.c -- what all cameras share: the state of the view, and how the camera is turned to its target

#include "common.h"
#include "Core/game/maths/inc/ps2_vecmat.h"
#include "Core/game/maths/inc/maths.h"

sCamTransInfo gCamTransInfo = { CAM_TRANS_CUT, CAM_FOLLOW_LOOK_AT, CAM_MODE_FREE, 1, NULL, NULL, NULL };
u32 gCamFollowType = 0;
tAngle gLastRotX = 0;
tAngle gLastRotY = 0;
sVec3 gCamTargetBlendSpeed = { 0.4f, 0.03f, 0.4f };
f32 gCamFieldOfView = 50.0f;
sMat33 gPreRotCameraMat = { 1.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 1.0f };
static sVec3 gCamVel = { 1.0f, 0.0f, 0.0f };
u32 gCamMode;
sVec3 gCamPrevPos;
sVec3 gCamNextPos;
sVec3 gCamTarget;
sVec3 gCamNextTarget;
f32 gCamNextFOV;
u32 gCamPosTransEndTime;
u32 gCamPosTransHalfTime;

/*
================
Cam_CreateLookAtMat

Turns the active camera so that it looks at gCamTarget with world up straight above it
================
*/
void Cam_CreateLookAtMat(void)
{
    sVec3 y = { 0.0f, 1.0f, 0.0f };

    Vec3_Sub((sVec3 *) &gpCamera->mat.Zx, &gCamTarget, &gpCamera->pos);
    Vec3_Cross((sVec3 *) &gpCamera->mat.Xx, (sVec3 *) &gpCamera->mat.Zx, &y);
    Vec3_Cross((sVec3 *) &gpCamera->mat.Yx, (sVec3 *) &gpCamera->mat.Xx, (sVec3 *) &gpCamera->mat.Zx);

    Vec3_Normalise((sVec3 *) &gpCamera->mat.Xx);
    Vec3_Normalise((sVec3 *) &gpCamera->mat.Yx);
    Vec3_Normalise((sVec3 *) &gpCamera->mat.Zx);
}

/*
================
Cam_CreateLookAtMatFixed

Pitches the active camera towards gCamTarget around its current sideways axis, leaving that axis unchanged.
Returns FALSE and restores the previous orientation if the camera would flip upside down
================
*/
BOOL Cam_CreateLookAtMatFixed(void)
{
    f32 xDist;
    sVec3 relVec;
    sVec3 newTarget;
    sVec3 *pXAxis = (sVec3 *) &gpCamera->mat.Xx;
    sVec3 *pYAxis = (sVec3 *) &gpCamera->mat.Yx;
    sVec3 *pZAxis = (sVec3 *) &gpCamera->mat.Zx;
    sVec3 up = { 0.0f, 1.0f, 0.0f };
    sMat33 oldMat;

    Mat33_Copy(&oldMat, &gpCamera->mat);

    Vec3_Sub(&relVec, &gCamTarget, &gpCamera->pos);
    xDist = -Vec3_Dot(pXAxis, &relVec);

    Vec3_ScaleCopy(&newTarget, pXAxis, xDist);
    Vec3_AddEq(&newTarget, &gCamTarget);

    Vec3_Sub(pZAxis, &newTarget, &gpCamera->pos);
    Vec3_Cross(pYAxis, pXAxis, pZAxis);

    Vec3_NormaliseAcc(pYAxis);
    Vec3_NormaliseAcc(pZAxis);

    if (Vec3_Dot(&up, pYAxis) < 0.0f) {
        Mat33_Copy(&gpCamera->mat, &oldMat);
        return FALSE;
    }

    return TRUE;
}

/*
================
Cam_CreateLookAtMatFixedTest

Pitches the orientation pMat at position pPos towards gCamTarget around its sideways axis
================
*/
void Cam_CreateLookAtMatFixedTest(sMat33 *pMat, sVec3 *pPos)
{
    f32 xDist;
    sVec3 relVec;
    sVec3 newTarget;
    sVec3 *pXAxis = (sVec3 *) &pMat->Xx; // our name: Cam_CreateLookAtMatFixed has it
    sVec3 *pYAxis = (sVec3 *) &pMat->Yx;
    sVec3 *pZAxis = (sVec3 *) &pMat->Zx;
    sVec3 up = { 0.0f, 1.0f, 0.0f };
    sMat33 oldMat;

    Mat33_Copy(&oldMat, pMat);

    Vec3_Sub(&relVec, &gCamTarget, pPos);
    xDist = -Vec3_Dot(pXAxis, &relVec);

    Vec3_ScaleCopy(&newTarget, pXAxis, xDist);
    Vec3_AddEq(&newTarget, &gCamTarget);

    Vec3_Sub(pZAxis, &newTarget, pPos);

    // BUG: the other way round than in Cam_CreateLookAtMatFixed, so the up axis points down
    Vec3_Cross(pYAxis, pZAxis, pXAxis);

    Vec3_NormaliseAcc(pYAxis);
    Vec3_NormaliseAcc(pZAxis);

    if (Vec3_Dot(&up, pYAxis) < 0.0f) {
        // BUG: goes to the camera in use and not to pMat
        Mat33_Copy(&gpCamera->mat, &oldMat);
    }
}

/*
================
Cam_MoveOutOfPath

Shifts a camera position sideways when it lies within 300 units horizontally of pTarget, using pVel (or the last non-zero
velocity) for the direction, and writes the result to pNewPos. Returns TRUE if the position was shifted, FALSE if pPos was kept
================
*/
BOOL Cam_MoveOutOfPath(sVec3 *pNewPos, sVec3 *pTarget, sVec3 *pPos, sVec3 *pVel)
{
    sVec3 vec;
    f32 sqrDist;

    sqrDist = Math_Sqr(pPos->x - pTarget->x) + Math_Sqr(pPos->z - pTarget->z);

    if (sqrDist < 300.0f * 300.0f) {
        if (pVel->x != 0.0f || pVel->y != 0.0f || pVel->z != 0.0f) {
            Vec3_Copy(&gCamVel, pVel);
        }

        // BUG: x isn't negated, so the way out isn't at a right angle to the movement
        vec.x = gCamVel.z;
        vec.y = 0.0f;
        vec.z = gCamVel.x;

        Vec3_NormaliseAcc(&vec);
        Vec3_Scale(&vec, Math_Sqrt(300.0f * 300.0f - sqrDist) * 2.0f);
        Vec3_Add(pNewPos, pPos, &vec);

        return TRUE;
    }

    Vec3_Copy(pNewPos, pPos);

    return FALSE;
}

/*
================
Cam_SetFOV

Sets the vertical field of view of the perspective projection and records it in gCamFieldOfView
================
*/
void Cam_SetFOV(f32 fieldOfView)
{
    Rdr_SetProjectionPersp(fieldOfView, 4.0f / 3.0f, 0.2f, 15000.0f);
    gCamFieldOfView = fieldOfView;
}
