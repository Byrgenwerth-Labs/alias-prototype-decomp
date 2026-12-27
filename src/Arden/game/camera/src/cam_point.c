// cam_point.c -- the camera that stays at a fixed point

#include "common.h"
#include "Core/game/maths/inc/ps2_vecmat.h"
#include "Core/game/maths/inc/maths.h"

static f32 gCamPointFOV = 40.0f;
static sVec3 gCamPoint;

/*
================
CamPoint_SetTrans

Sets where a transition to a fixed-point camera ends, using the camera object's position and field of view. Returns FALSE when the camera or
target object is missing
================
*/
BOOL CamPoint_SetTrans(sCamTransInfo *pCamTransInfo)
{
    sObjCamera *pCamera;

    if (!pCamTransInfo->pObjCamera) {
        return FALSE;
    }

    if (!pCamTransInfo->pObjTarget) {
        return FALSE;
    }

    pCamera = ((sObjInteractive *) pCamTransInfo->pObjCamera->pInfo)->pInfo;

    Vec3_Copy(&gCamPoint, &pCamTransInfo->pObjCamera->pos);
    Vec3_Copy(&gCamNextPos, &pCamTransInfo->pObjCamera->pos);
    Vec3_Copy(&gCamNextTarget, pCamTransInfo->pTargetPos);

    if (gCamMode == CAM_MODE_FREE) {
        sVec3 v;
        f32 dist; // our name

        Vec3_Sub(&v, &gCamNextTarget, &gCamNextPos);
        dist = Vec3_LenAcc(&v);

        gCamTarget.x = gpCamera->pos.x + dist * gpCamera->mat.Zx;
        gCamTarget.y = gpCamera->pos.y + dist * gpCamera->mat.Zy;
        gCamTarget.z = gpCamera->pos.z + dist * gpCamera->mat.Zz;
    } else if (pCamTransInfo->follow == CAM_FOLLOW_FIXED) {
        sVec3 v;
        f32 dist; // our name

        Vec3_Sub(&v, &pCamTransInfo->pObjCamera->pos, &gpCamera->pos);
        dist = Vec3_LenAcc(&v);

        gCamTarget.x = gpCamera->pos.x + dist * gpCamera->mat.Zx;
        gCamTarget.y = gpCamera->pos.y + dist * gpCamera->mat.Zy;
        gCamTarget.z = gpCamera->pos.z + dist * gpCamera->mat.Zz;

        gCamNextTarget.x = pCamTransInfo->pObjCamera->pos.x + dist * pCamTransInfo->pObjCamera->mat.Zx;
        gCamNextTarget.y = pCamTransInfo->pObjCamera->pos.y + dist * pCamTransInfo->pObjCamera->mat.Zy;
        gCamNextTarget.z = pCamTransInfo->pObjCamera->pos.z + dist * pCamTransInfo->pObjCamera->mat.Zz;
    }

    gCamNextFOV = pCamera->fieldOfView;

    return TRUE;
}

/*
================
CamPoint_Update

Updates the fixed-point camera's aim and field of view for the frame. When not fixed, it blends its look-at target towards the target object
================
*/
void CamPoint_Update(void)
{
    sVec3 target;
    sVec3 v;
    sObjCamera *pObjCamera;
    f32 d; // our name

    pObjCamera = ((sObjInteractive *) gCamTransInfo.pObjCamera->pInfo)->pInfo;

    if (gCamFollowType == CAM_FOLLOW_FIXED) {
        if (gCamTransInfo.pObjCamera) {
            Mat33_Copy(&gpCamera->mat, &gCamTransInfo.pObjCamera->mat);
        } else {
            Mat33_SetIdentity(&gpCamera->mat);
        }
    } else {
        Vec3_Copy(&target, gCamTransInfo.pTargetPos);

        Vec3_Sub(&v, &target, &gCamTarget);
        d = Vec3_Norm(&v);

        if (d != 0.0f) {
            sVec3 vec;

            Vec3_ScaleCopy(&vec, &gCamTargetBlendSpeed, d);
            Vec3_MulEq(&v, &vec);
            Vec3_AddEq(&gCamTarget, &v);
        }

        switch (gCamFollowType) {
        case CAM_FOLLOW_LOOK_AT:
            Cam_CreateLookAtMat();
            break;
        case CAM_FOLLOW_LOOK_AT_MIN_DIST:
            Cam_CreateLookAtMat();
            break;
        case CAM_FOLLOW_LOOK_AT_BEHIND:
            Cam_CreateLookAtMat();
            break;
        default:
            Cam_CreateLookAtMat();
            break;
        }
    }

    gCamPointFOV = pObjCamera->fieldOfView;
    Cam_SetFOV(gCamPointFOV);

    Mat33_Copy(&gPreRotCameraMat, &gpCamera->mat);
}
