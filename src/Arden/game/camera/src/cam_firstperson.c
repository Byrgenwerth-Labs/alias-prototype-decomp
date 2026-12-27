// cam_firstperson.c -- the camera in the head of the character

#include "common.h"
#include "Core/game/maths/inc/ps2_vecmat.h"
#include "Core/game/maths/inc/mathtrig.h"
#include "Core/game/maths/inc/ps2_qtn.h"
#include "Core/game/maths/inc/maths.h"

static sQtn gCamFirstPersonRotQtn = { 0.0f, 0.0f, 0.0f, 1.0f };
static f32 gCamFirstPersonSlerpAmount = 0.2f;

/*
================
CamFirstPerson_Update

Moves the camera smoothly to the target character's head, hides the character when close enough, and turns the view with the
right stick
================
*/
void CamFirstPerson_Update(void)
{
    sObjGame *pObj = gCamTransInfo.pObjTarget;
    sObjCharacter *pCharacter = ((sObjInteractive *) pObj->pInfo)->pInfo;
    sVec3 desiredPos;
    static sVec3 camScaleVecFP = { 0.2f, 0.2f, 0.2f };
    static f32 camMinDistSqrFP = 25.0f;
    static f32 rotScale = 96.0f;
    f32 axisX;
    f32 axisY;
    sMat33 rotMat;
    u32 controller = gController[0];
    sQtn desiredRotQtn;

    Vec3_Copy(&desiredPos, pCharacter->apvJointPos[CHARACTER_LIMB_HEAD]);
    Vec3_SubEq(&desiredPos, &gpCamera->pos);
    Vec3_MulEq(&desiredPos, &camScaleVecFP);

    if (Vec3_LenSquared(&desiredPos) < camMinDistSqrFP) {
        pCharacter->isVisible = FALSE;
    } else {
        pCharacter->isVisible = TRUE;
    }

    Vec3_AddEq(&gpCamera->pos, &desiredPos);

    axisX = (f32) Inp_AxisPos(controller, INP_AXIS_RIGHT_X);
    axisY = (f32) Inp_AxisPos(controller, INP_AXIS_RIGHT_Y);

    Mat33_SetRotXYZ(&rotMat, (tAngle) (rotScale * axisY), (tAngle) (rotScale * axisX), 0);
    Qtn_FromMat(&desiredRotQtn, &rotMat);
    Qtn_Slerp(&gCamFirstPersonRotQtn, &gCamFirstPersonRotQtn, &desiredRotQtn, gCamFirstPersonSlerpAmount);
    Qtn_ToMat(&rotMat, &gCamFirstPersonRotQtn);
    Mat33_Mul(&gpCamera->mat, &rotMat, &pObj->mat);

    Cam_SetFOV(gFreeCamFOV);
    Mat33_Copy(&gPreRotCameraMat, &gpCamera->mat);
}
