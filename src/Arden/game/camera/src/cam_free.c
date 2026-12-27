// cam_free.c -- the camera that is moved with the controller

#include "common.h"
#include "Core/game/maths/inc/mathtrig.h"
#include "Core/game/maths/inc/ps2_vecmat.h"
#include "Core/game/maths/inc/maths.h"

sVec3 gFreeCamPos = { 190.0f, 450.0f, 1810.0f };
sAngle3 gFreeCamRot = { 2048, 32768, 0, 0 };
f32 gFreeCamFOV = 45.0f;

/*
================
CamFree_SetTrans

The camera that is moved with the controller goes on where it was last. It looks at a point as far away as the target is now
================
*/
BOOL CamFree_SetTrans(sCamTransInfo *pCamTransInfo)
{
    sMat33 mat;
    sVec3 v;
    f32 dist; // our name

    Mat33_SetRotXYZ(&mat, gFreeCamRot.x, gFreeCamRot.y, gFreeCamRot.z);
    gCamNextPos = gFreeCamPos;

    Vec3_Sub(&v, &gCamTarget, &gpCamera->pos);
    dist = Vec3_LenAcc(&v);

    gCamNextTarget.x = gCamNextPos.x + dist * mat.Zx;
    gCamNextTarget.y = gCamNextPos.y + dist * mat.Zy;
    gCamNextTarget.z = gCamNextPos.z + dist * mat.Zz;

    gCamNextFOV = gFreeCamFOV;

    return TRUE;
}

/*
================
CamFree_Update

Moves and turns the free camera from the controller's sticks and shoulder buttons. Up and down on the d-pad raise and lower it while the debug
menu is closed
================
*/
void CamFree_Update(void)
{
    f32 d;
    sVec3 v;
    sVec3 movX;
    sVec3 movY;
    sVec3 movZ;
    f32 moveSpeed;
    f32 rotSpeed;
    u32 controller;
    f32 speedIncrease;

    controller = gController[gCamTransInfo.controller];

    speedIncrease = (f32) Inp_AxisPos(controller, INP_AXIS_L1_L2);

    moveSpeed = (speedIncrease * 2.0f + 191.0f) / 63.0f * 0.1f;
    rotSpeed = (speedIncrease * 0.5f + 127.0f) / 63.0f;

    gFreeCamRot.x += (s32) (rotSpeed * Inp_AxisPos(controller, INP_AXIS_RIGHT_Y));
    gFreeCamRot.y += (s32) (rotSpeed * Inp_AxisPos(controller, INP_AXIS_RIGHT_X));

    Mat33_SetRotXYZ(&gpCamera->mat, gFreeCamRot.x, gFreeCamRot.y, gFreeCamRot.z);

    d = moveSpeed * Inp_AxisPos(controller, INP_AXIS_LEFT_X);
    Vec3_Set(&v, d, 0.0f, 0.0f);
    Vec3_MulMat(&movX, &v, &gpCamera->mat);

    if (!Dbg_MenuIsDisplayed()) {
        d = moveSpeed * 64.0f * ((f32) Inp_Pressed(controller, INP_BUTTON_UP) - (f32) Inp_Pressed(controller, INP_BUTTON_DOWN));
        Vec3_Set(&v, 0.0f, d, 0.0f);
        Vec3_MulMat(&movY, &v, &gpCamera->mat);
    } else {
        Vec3_Set(&movY, 0.0f, 0.0f, 0.0f);
    }

    d = moveSpeed * Inp_AxisPos(controller, INP_AXIS_LEFT_Y);
    Vec3_Set(&v, 0.0f, 0.0f, d);
    Vec3_MulMat(&movZ, &v, &gpCamera->mat);

    Vec3_AddEq(&gFreeCamPos, &movX);
    Vec3_AddEq(&gFreeCamPos, &movY);
    Vec3_AddEq(&gFreeCamPos, &movZ);

    Vec3_Copy(&gpCamera->pos, &gFreeCamPos);

    gFreeCamFOV = gpDbgDataCam->fieldOfView;
    Cam_SetFOV(gFreeCamFOV);

    Mat33_Copy(&gPreRotCameraMat, &gpCamera->mat);
}
