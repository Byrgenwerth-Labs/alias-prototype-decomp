// cam_spline.c -- the camera that moves along a spline

#include "common.h"
#include "Core/game/maths/inc/ps2_vecmat.h"
#include "Core/game/maths/inc/maths.h"

static f32 gCamSplinePosSpeed = 0.03f;
static f32 gCamSplineLastDist = 0.0f;
static u32 gCamSplinePrevPoint = 0;
static sObjSpline *gpCamSpline;

/*
================
CamSpline_SetTrans

Sets where a transition to a spline camera ends by finding the starting point on the camera's spline. Returns FALSE when the camera object is
missing or not a spline camera
================
*/
BOOL CamSpline_SetTrans(sCamTransInfo *pCamTransInfo)
{
    sVec3 v;
    sObjCamera *pCamera;
    sObjCameraSpline *pCamSpline;
    f32 dist; // our name

    if (!pCamTransInfo->pObjCamera) {
        return FALSE;
    }

    pCamera = ((sObjInteractive *) pCamTransInfo->pObjCamera->pInfo)->pInfo;

    if (pCamera->variant != OBJ_CAMERA_VARIANT_SPLINE) {
        return FALSE;
    }

    pCamSpline = pCamera->pInfo;
    gpCamSpline = ((sObjInteractive *) pCamSpline->pSpline->pInfo)->pInfo;

    Vec3_Copy(&gCamNextTarget, pCamTransInfo->pTargetPos);

    if (gCamMode == CAM_MODE_FREE) {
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

    switch (gCamFollowType) {
    case CAM_FOLLOW_LOOK_AT:
        gCamSplinePrevPoint = ObjSpline_GetNearestPoint(gpCamSpline, &gCamNextTarget, &gCamNextPos);
        break;
    case CAM_FOLLOW_LOOK_AT_MIN_DIST:
        gCamSplinePrevPoint = ObjSpline_GetNearestPointMinDist(gpCamSpline, &gCamNextTarget, &gCamNextPos, 300.0f, gCamSplinePrevPoint);
        break;
    case CAM_FOLLOW_LOOK_AT_BEHIND:
        gCamSplinePrevPoint = ObjSpline_GetNearestPointBehind(gpCamSpline, &gCamNextTarget, &gCamNextPos, 300.0f, gCamSplinePrevPoint,
                (sVec3 *) &pCamTransInfo->pObjTarget->mat.Zx);
        break;
    case CAM_FOLLOW_FIXED:
        // BUG: passes the address of pTargetPos instead of the vector it points to
        gCamSplinePrevPoint = ObjSpline_GetNearestPoint(gpCamSpline, (sVec3 *) &pCamTransInfo->pTargetPos, &gCamNextPos);
        break;
    default:
        gCamSplinePrevPoint = ObjSpline_GetPosFromDist(gpCamSpline, gpDbgDataCam->splineDist, &gCamNextPos);
        break;
    }

    gCamNextFOV = gFreeCamFOV;

    return TRUE;
}

/*
================
CamSpline_Update

Moves the camera along its spline to follow the target, aims it according to the current follow mode, and updates the field of view
================
*/
void CamSpline_Update(void)
{
    sVec3 pos;
    sVec3 target;
    sVec3 v;
    f32 d;

    Cam_GetFrameCompensateMultiplier(); // nothing reads what it returns

    Vec3_Copy(&target, gCamTransInfo.pTargetPos);

    if (gCamFollowType == CAM_FOLLOW_FIXED) {
        gCamSplinePrevPoint = ObjSpline_GetNearestPoint(gpCamSpline, &target, &pos);

        Vec3_Sub(&v, &pos, &gpCamera->pos);
        d = Vec3_Norm(&v);

        if (d != 0.0f) {
            d *= gCamSplinePosSpeed;
            d = (d + gCamSplineLastDist) * 0.5f;

            Vec3_Scale(&v, d);
            Vec3_AddEq(&gpCamera->pos, &v);
        }

        gCamSplineLastDist = d;

        if (gCamTransInfo.pObjCamera) {
            Mat33_Copy(&gpCamera->mat, &gCamTransInfo.pObjCamera->mat);
        } else {
            Mat33_SetIdentity(&gpCamera->mat);
        }
    } else if (gCamFollowType == CAM_FOLLOW_PARAM) {
        gCamSplinePrevPoint = ObjSpline_GetPosFromDist(gpCamSpline, gpDbgDataCam->splineDist, &pos);

        Vec3_Copy(&gpCamera->pos, &pos);
        Vec3_Copy(&gCamTarget, &target);
    } else {
        if (gCamFollowType == CAM_FOLLOW_LOOK_AT) {
            gCamSplinePrevPoint = ObjSpline_GetNearestPoint(gpCamSpline, &target, &pos);
        } else if (gCamFollowType == CAM_FOLLOW_LOOK_AT_MIN_DIST) {
            gCamSplinePrevPoint = ObjSpline_GetNearestPointMinDist(gpCamSpline, &target, &pos, 300.0f, gCamSplinePrevPoint);
        } else {
            gCamSplinePrevPoint = ObjSpline_GetNearestPointBehind(gpCamSpline, &target, &pos, 300.0f, gCamSplinePrevPoint,
                    (sVec3 *) &gCamTransInfo.pObjTarget->mat.Zx);
        }

        Vec3_Sub(&v, &target, &gCamTarget);
        d = Vec3_Norm(&v);

        if (d != 0.0f) {
            sVec3 vec;

            Vec3_ScaleCopy(&vec, &gCamTargetBlendSpeed, d);
            Vec3_MulEq(&v, &vec);
            Vec3_AddEq(&gCamTarget, &v);
        }

        Vec3_Sub(&v, &pos, &gpCamera->pos);
        d = Vec3_Norm(&v);

        if (d != 0.0f) {
            d *= gCamSplinePosSpeed;
            d = (d + gCamSplineLastDist) * 0.5f;

            Vec3_Scale(&v, d);
            Vec3_AddEq(&gpCamera->pos, &v);
        }

        gCamSplineLastDist = d;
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
    case CAM_FOLLOW_FIXED:
        break;
    default:
        Cam_CreateLookAtMat();
        break;
    }

    gFreeCamFOV = gpDbgDataCam->fieldOfView;
    Cam_SetFOV(gFreeCamFOV);

    Mat33_Copy(&gPreRotCameraMat, &gpCamera->mat);
}

/*
================
CamSpline_BlendPosToNearestPoint

For a blend to a spline camera: moves pPos to the point of the spline behind the target, slowly at first and at the end. posTime is the time now
================
*/
void CamSpline_BlendPosToNearestPoint(sVec3 *pPos, u32 posTime)
{
    f32 time;
    f32 scale;
    sVec3 moveVec;
    sVec3 pos;

    time = (f32) (posTime - (gCamPosTransEndTime - 3000));

    if (posTime < gCamPosTransHalfTime) {
        scale = (2.0f * time * time) / (3000.0f * 3000.0f);
    } else {
        scale = (3000.0f - time) / (3000.0f * 3000.0f);
        scale *= 2.0f * time;
        scale += 0.5f;
    }

    gCamSplinePrevPoint = ObjSpline_GetNearestPointBehind(gpCamSpline, gCamTransInfo.pTargetPos, &pos, 300.0f, gCamSplinePrevPoint,
            (sVec3 *) &gCamTransInfo.pObjTarget->mat.Zx);

    // BUG: this leads away from the spline, not to it
    Vec3_Sub(&moveVec, pPos, &pos);
    Vec3_Scale(&moveVec, scale);
    Vec3_AddEq(pPos, &moveVec);
}

/*
================
CamSpline_BlendTargetToNearestPoint

The same for the point that the camera looks at: moves pPos to where the target is now
================
*/
void CamSpline_BlendTargetToNearestPoint(sVec3 *pPos, u32 posTime)
{
    f32 time;
    f32 scale;
    sVec3 moveVec;

    time = (f32) (posTime - (gCamPosTransEndTime - 3000));

    if (posTime < gCamPosTransHalfTime) {
        scale = (2.0f * time * time) / (3000.0f * 3000.0f);
    } else {
        scale = (3000.0f - time) / (3000.0f * 3000.0f);
        scale *= 2.0f * time;
        scale += 0.5f;
    }

    // BUG: this leads away from the target, not to it
    Vec3_Sub(&moveVec, pPos, gCamTransInfo.pTargetPos);
    Vec3_Scale(&moveVec, scale);
    Vec3_AddEq(pPos, &moveVec);
}

/*
================
CamSpline_SetToNearestPoint

Snaps the camera and its look-at target straight to the nearest point on the spline for the current follow mode
================
*/
void CamSpline_SetToNearestPoint(void)
{
    sVec3 target;
    sVec3 pos;

    Vec3_Copy(&target, gCamTransInfo.pTargetPos);

    switch (gCamFollowType) {
    case CAM_FOLLOW_LOOK_AT:
        gCamSplinePrevPoint = ObjSpline_GetNearestPoint(gpCamSpline, &target, &pos);
        break;
    case CAM_FOLLOW_LOOK_AT_MIN_DIST:
        gCamSplinePrevPoint = ObjSpline_GetNearestPointMinDist(gpCamSpline, &target, &pos, 300.0f, gCamSplinePrevPoint);
        break;
    case CAM_FOLLOW_LOOK_AT_BEHIND:
        gCamSplinePrevPoint = ObjSpline_GetNearestPointBehind(gpCamSpline, &target, &pos, 300.0f, gCamSplinePrevPoint,
                (sVec3 *) &gCamTransInfo.pObjTarget->mat.Zx);
        break;
    case CAM_FOLLOW_FIXED:
        ObjSpline_GetNearestPointFixedLine(gpCamSpline, &target, &gpCamera->mat, &pos);
        break;
    default:
        gCamSplinePrevPoint = ObjSpline_GetPosFromDist(gpCamSpline, gpDbgDataCam->splineDist, &pos);
        break;
    }

    Vec3_Copy(&gCamTarget, &target);
    Vec3_Copy(&gpCamera->pos, &pos);
}
