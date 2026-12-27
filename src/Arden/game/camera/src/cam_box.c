// cam_box.c -- the camera that follows the target but stays inside a box

#include "common.h"
#include "Core/game/maths/inc/ps2_vecmat.h"
#include "Core/game/maths/inc/maths.h"

static s32 CamBox_GetClampedPoint(sVec3 *pPos, sColOBB *pOBB, sVec3 *pTarget);

sVec3 gBoxCamBlender = { 0.1f, 0.05f, 0.1f };
sVec3 gBoxCamInVolBlender = { 0.1f, 0.05f, 0.1f };
static sObjGame *gpCamBoxVolume = NULL;

/*
================
CamBox_SetTrans

Prepares a transition to a box camera and picks the starting position inside its volume. Returns FALSE if the camera, target or
box volume is missing or of the wrong kind
================
*/
BOOL CamBox_SetTrans(sCamTransInfo *pCamTransInfo)
{
    sObjCamera *pCamera;
    sObjCameraBox *pCameraBox;
    sObjVolume *pVolume;
    sVec3 pos;
    sVec3 resultVec;
    sVec3 offsetVec;
    sVec3 idealPos;
    sColOBB box;

    if (!pCamTransInfo->pObjCamera) {
        return FALSE;
    }

    if (!pCamTransInfo->pObjTarget) {
        return FALSE;
    }

    pCamera = ((sObjInteractive *) pCamTransInfo->pObjCamera->pInfo)->pInfo;
    if (pCamera->variant != OBJ_CAMERA_VARIANT_BOX) {
        return FALSE;
    }

    pCameraBox = pCamera->pInfo;
    gpCamBoxVolume = pCameraBox->pVolume;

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

    CamFollow_FindBestFollowCamPoint();
    Vec3_Copy(&idealPos, &gCamFollow.pos);

    if (!gpCamBoxVolume) {
        return FALSE;
    }

    pVolume = ((sObjInteractive *) gpCamBoxVolume->pInfo)->pInfo;
    if (!pVolume) {
        return FALSE;
    }

    if (pVolume->shape != OBJ_VOLUME_SHAPE_BOX) {
        return FALSE;
    }

    Mat33_Copy(&box.axes, &gpCamBoxVolume->mat);
    box.h.x = pVolume->size.y * 0.5f;
    box.h.y = pVolume->size.z * 0.5f;
    box.h.z = pVolume->size.x * 0.5f;
    Vec3_Copy(&box.pos, &gpCamBoxVolume->pos);

    // the position of a volume is the middle of its floor, that of the box its centre
    Vec3_Set(&offsetVec, 0.0f, -(pVolume->size.z * 0.5f), 0.0f);
    Vec3_MulMat(&resultVec, &offsetVec, &gpCamBoxVolume->mat);
    Vec3_SubEq(&box.pos, &resultVec);

    if (!Col_PtInOBB(&idealPos, &box)) {
        CamBox_GetClampedPoint(&pos, &box, &idealPos);
        Vec3_Copy(&gCamNextPos, &pos);
    } else {
        Vec3_Copy(&gCamNextPos, &idealPos);
    }

    gCamNextFOV = pCamera->fieldOfView;

    return TRUE;
}

/*
================
CamBox_Update

Moves the camera smoothly toward the follow point, clamped inside the box volume, and updates the view direction and field of view
================
*/
void CamBox_Update(void)
{
    sVec3 pos;
    sVec3 target;
    sVec3 v;
    sVec3 idealPos;
    f32 d;
    f32 dp;
    sVec3 resultVec;
    sVec3 offsetVec;
    sColOBB box;
    sObjVolume *pVolume;
    sObjCamera *pObjCamera;

    pObjCamera = ((sObjInteractive *) gCamTransInfo.pObjCamera->pInfo)->pInfo;
    Cam_GetFrameCompensateMultiplier(); // nothing reads what it returns
    Vec3_Copy(&target, gCamTransInfo.pTargetPos);

    if (gCamFollowType == CAM_FOLLOW_FIXED) {
        CamFollow_FindBestFollowCamPoint();
        Vec3_Copy(&idealPos, &gCamFollow.pos);

        if (!gpCamBoxVolume) {
            return;
        }

        pVolume = ((sObjInteractive *) gpCamBoxVolume->pInfo)->pInfo;
        if (!pVolume) {
            return;
        }

        if (pVolume->shape != OBJ_VOLUME_SHAPE_BOX) {
            return;
        }

        Mat33_Copy(&box.axes, &gpCamBoxVolume->mat);
        box.h.x = pVolume->size.y * 0.5f;
        box.h.y = pVolume->size.z * 0.5f;
        box.h.z = pVolume->size.x * 0.5f;
        Vec3_Copy(&box.pos, &gpCamBoxVolume->pos);

        Vec3_Set(&offsetVec, 0.0f, -(pVolume->size.z * 0.5f), 0.0f);
        Vec3_MulMat(&resultVec, &offsetVec, &gpCamBoxVolume->mat);
        Vec3_SubEq(&box.pos, &resultVec);

        if (!Col_PtInOBB(&idealPos, &box)) {
            CamBox_GetClampedPoint(&pos, &box, &idealPos);
            Vec3_Sub(&v, &pos, &gpCamera->pos);
            dp = Vec3_Norm(&v);

            if (dp != 0.0f) {
                sVec3 vec;
                sVec3 blendv;

                // BUG: d has no value yet
                if (d < 0.1f) {
                    Vec3_ScaleCopy(&blendv, &gBoxCamBlender, 3.0f);
                    Vec3_ScaleCopy(&vec, &blendv, dp);
                } else {
                    Vec3_ScaleCopy(&vec, &gBoxCamBlender, dp);
                }

                Vec3_MulEq(&v, &vec);
                Vec3_AddEq(&gpCamera->pos, &v);
            }
        } else {
            Vec3_Copy(&pos, &idealPos);
            Vec3_Sub(&v, &pos, &gpCamera->pos);
            dp = Vec3_Norm(&v);

            if (dp != 0.0f) {
                sVec3 vec;
                sVec3 blendv; // unused

                Vec3_ScaleCopy(&vec, &gBoxCamInVolBlender, dp);
                Vec3_MulEq(&v, &vec);
                Vec3_AddEq(&gpCamera->pos, &v);
            }
        }

        if (gCamTransInfo.pObjCamera) {
            Mat33_Copy(&gpCamera->mat, &gCamTransInfo.pObjCamera->mat);
        } else {
            Mat33_SetIdentity(&gpCamera->mat);
        }
    } else if (gCamFollowType == CAM_FOLLOW_PARAM) {
        Vec3_Copy(&idealPos, &target);
    } else {
        CamFollow_FindBestFollowCamPoint();
        Vec3_Copy(&idealPos, &gCamFollow.pos);

        if (!gpCamBoxVolume) {
            return;
        }

        pVolume = ((sObjInteractive *) gpCamBoxVolume->pInfo)->pInfo;
        if (!pVolume) {
            return;
        }

        if (pVolume->shape != OBJ_VOLUME_SHAPE_BOX) {
            return;
        }

        Mat33_Copy(&box.axes, &gpCamBoxVolume->mat);
        box.h.x = pVolume->size.y * 0.5f;
        box.h.y = pVolume->size.z * 0.5f;
        box.h.z = pVolume->size.x * 0.5f;
        Vec3_Copy(&box.pos, &gpCamBoxVolume->pos);

        Vec3_Set(&offsetVec, 0.0f, -(pVolume->size.z * 0.5f), 0.0f);
        Vec3_MulMat(&resultVec, &offsetVec, &gpCamBoxVolume->mat);
        Vec3_SubEq(&box.pos, &resultVec);

        if (!Col_PtInOBB(&idealPos, &box)) {
            CamBox_GetClampedPoint(&pos, &box, &idealPos);
            Vec3_Sub(&v, &pos, &gpCamera->pos);
            dp = Vec3_Norm(&v);

            if (dp != 0.0f) {
                sVec3 vec;
                sVec3 blendv;

                // BUG: d has no value yet
                if (d < 0.1f) {
                    Vec3_ScaleCopy(&blendv, &gBoxCamBlender, 3.0f);
                    Vec3_ScaleCopy(&vec, &blendv, dp);
                } else {
                    Vec3_ScaleCopy(&vec, &gBoxCamBlender, dp);
                }

                Vec3_MulEq(&v, &vec);
                Vec3_AddEq(&gpCamera->pos, &v);
            }
        } else {
            Vec3_Copy(&pos, &idealPos);
            Vec3_Sub(&v, &pos, &gpCamera->pos);
            dp = Vec3_Norm(&v);

            if (dp != 0.0f) {
                sVec3 vec;
                sVec3 blendv; // unused

                Vec3_ScaleCopy(&vec, &gBoxCamInVolBlender, dp);
                Vec3_MulEq(&v, &vec);
                Vec3_AddEq(&gpCamera->pos, &v);
            }
        }

        Vec3_Sub(&v, &target, &gCamTarget);
        d = Vec3_Norm(&v);

        if (d != 0.0f) {
            sVec3 vec;

            Vec3_ScaleCopy(&vec, &gCamTargetBlendSpeed, d);
            Vec3_MulEq(&v, &vec);
            Vec3_AddEq(&gCamTarget, &v);
        }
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

    Cam_SetFOV(pObjCamera->fieldOfView);
    Mat33_Copy(&gPreRotCameraMat, &gpCamera->mat);
}

/*
================
CamBox_GetIntersectionPoint

Finds where the line segment from pStartPoint to pEndPoint hits the box and writes it to pPos. Returns TRUE on a hit; otherwise
copies pStartPoint to pPos and returns FALSE
================
*/
static s32 CamBox_GetIntersectionPoint(sVec3 *pPos, sColOBB *pOBB, sVec3 *pStartPoint, sVec3 *pEndPoint)
{
    sColRay ray;
    f32 colTime;

    Vec3_Copy(&ray.o, pStartPoint);
    Vec3_Sub(&ray.n, pEndPoint, pStartPoint);

    if (Col_RayOBBIntersect(&ray, pOBB, &colTime)) {
        if (colTime >= 0.0f && colTime <= 1.0f) {
            pPos->x = ray.o.x + ray.n.x * colTime;
            pPos->y = ray.o.y + ray.n.y * colTime;
            pPos->z = ray.o.z + ray.n.z * colTime;
            return TRUE;
        }
    }

    Vec3_Copy(pPos, pStartPoint);

    return FALSE;
}

/*
================
CamBox_GetClampedPoint

The point of the box that is nearest to pTarget; pTarget itself when it lies inside
================
*/
static s32 CamBox_GetClampedPoint(sVec3 *pPos, sColOBB *pOBB, sVec3 *pTarget)
{
    sRdrRGBA red = { 255, 0, 0, 255 }; // nothing reads it
    sVec3 boxSpaceA;
    sVec3 boxSpaceB;
    sMat33 transposedMat;

    Vec3_Sub(&boxSpaceA, pTarget, &pOBB->pos);

    Mat33_Copy(&transposedMat, &pOBB->axes);
    Mat33_Transpose(&transposedMat);
    Vec3_MulMat(&boxSpaceB, &boxSpaceA, &transposedMat);

    if (boxSpaceB.x < -pOBB->h.x) {
        boxSpaceB.x = -pOBB->h.x;
    } else if (boxSpaceB.x > pOBB->h.x) {
        boxSpaceB.x = pOBB->h.x;
    }

    if (boxSpaceB.y < -pOBB->h.y) {
        boxSpaceB.y = -pOBB->h.y;
    } else if (boxSpaceB.y > pOBB->h.y) {
        boxSpaceB.y = pOBB->h.y;
    }

    if (boxSpaceB.z < -pOBB->h.z) {
        boxSpaceB.z = -pOBB->h.z;
    } else if (boxSpaceB.z > pOBB->h.z) {
        boxSpaceB.z = pOBB->h.z;
    }

    Vec3_MulMat(&boxSpaceA, &boxSpaceB, &pOBB->axes);
    Vec3_Add(pPos, &boxSpaceA, &pOBB->pos);

    return FALSE;
}
