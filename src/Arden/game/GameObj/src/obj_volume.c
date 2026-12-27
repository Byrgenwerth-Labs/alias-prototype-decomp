// obj_volume.c -- volumes of a level: boxes that scripts ask about, and those that switch the camera

#include "common.h"
#include "Arden/game/scriptvm/inc/builtin.h"
#include "Arden/game/scriptvm/inc/stackobj.h"
#include "Core/game/maths/inc/ps2_vecmat.h"

#define VOLUME_STACK_SIZE 10 // our name

static void ObjVolumeTrigger_Construct(sObjGame *pObj, sObjVolumeTrigger *pObjVolumeTrigger);
static void ObjVolumeInterest_Construct(sObjGame *pObj, sObjVolumeInterest *pObjVolumeInterest);
static void ObjVolumeCamera_Construct(sObjGame *pObj, sObjVolumeCamera *pObjVolumeCamera);
static void ObjVolumeFog_Construct(sObjGame *pObj, sObjVolumeFog *pObjVolumeFog);
static void ObjVolumeTrigger_Render(sObjGame *pObj);
static void ObjVolumeInterest_Render(sObjGame *pObj);
static BOOL ObjVolumeCamera_Update(sObjGame *pObj);
static void ObjVolumeCamera_Render(sObjGame *pObj);
static void ObjVolumeFog_Render(sObjGame *pObj);
static s32 ObjVolume_IsPosInside(sVec3 *pPos, sMat33 *pVolMat, sVec3 *pVolPos, sVec3 *pVolSize);

static sObjVolumeStack gObjCameraVolumeStack = { 0 };

/*
================
ObjVolume_Construct

Prepares a volume after loading: the offset of its own data becomes an address
================
*/
void ObjVolume_Construct(sObjGame *pObj, sObjVolume *pObjVolume, u8 *pGameObjData)
{
    pObjVolume->pInfo = pGameObjData + (u32) pObjVolume->pInfo;

    switch (pObjVolume->variant) {
    case OBJ_VOLUME_VARIANT_TRIGGER:
        ObjVolumeTrigger_Construct(pObj, pObjVolume->pInfo);
        break;
    case OBJ_VOLUME_VARIANT_INTEREST:
        ObjVolumeInterest_Construct(pObj, pObjVolume->pInfo);
        break;
    case OBJ_VOLUME_VARIANT_CAMERA:
        ObjVolumeCamera_Construct(pObj, pObjVolume->pInfo);
        break;
    case OBJ_VOLUME_VARIANT_FOG:
        ObjVolumeFog_Construct(pObj, pObjVolume->pInfo);
        break;
    case OBJ_VOLUME_VARIANT_GENERIC:
        break;
    }
}

/*
================
ObjVolume_ScriptIsInside

Arguments: a volume, and an object. Result: whether the object's position is inside the volume
================
*/
s32 ObjVolume_ScriptIsInside(PtrVirtualMachine pMachine)
{
    sObjGame *pVolObj = Script_GetGameObjectArg(pMachine, 1);
    sObjGame *pObj = Script_GetGameObjectArg(pMachine, 2); // our name
    sObjVolume *pVolume = ((sObjInteractive *) pVolObj->pInfo)->pInfo;

    if (ObjVolume_IsPosInside(&pObj->pos, &pVolObj->mat, &pVolObj->pos, &pVolume->size)) {
        Script_ReturnInteger(pMachine, TRUE);
    } else {
        Script_ReturnInteger(pMachine, FALSE);
    }

    return 1;
}

/*
================
ObjVolume_ScriptDraw

Draws a volume as a box. Arguments: the volume, red, green and blue
================
*/
s32 ObjVolume_ScriptDraw(PtrVirtualMachine pMachine)
{
    sObjGame *pObj = Script_GetGameObjectArg(pMachine, 1);
    u8 colR = Script_GetIntegerArg(pMachine, 2);
    u8 colG = Script_GetIntegerArg(pMachine, 3);
    u8 colB = Script_GetIntegerArg(pMachine, 4); // our name
    sRdrRGBA color;
    sObjVolume *pVolume = ((sObjInteractive *) pObj->pInfo)->pInfo;

    color.r = colR;
    color.g = colG;
    color.b = colB;
    color.a = 255;

    Dbg_DrawBox(&pObj->pos, &pObj->mat, pVolume->size.y, pVolume->size.x, pVolume->size.z, &color);

    return 0;
}

/*
================
ObjVolume_ScriptShowInGameText

Arguments: the numbers of a text and of its title
================
*/
s32 ObjVolume_ScriptShowInGameText(PtrVirtualMachine pMachine)
{
    Menu_DisplayGameText(Script_GetIntegerArg(pMachine, 1), Script_GetIntegerArg(pMachine, 2));

    return 0;
}

/*
================
ObjVolumeTrigger_Construct
================
*/
static void ObjVolumeTrigger_Construct(sObjGame *pObj, sObjVolumeTrigger *pObjVolumeTrigger)
{
    pObj->pFnRender = ObjVolumeTrigger_Render;
}

/*
================
ObjVolumeInterest_Construct
================
*/
static void ObjVolumeInterest_Construct(sObjGame *pObj, sObjVolumeInterest *pObjVolumeInterest)
{
    pObj->pFnRender = ObjVolumeInterest_Render;
}

/*
================
ObjVolumeCamera_Construct
================
*/
static void ObjVolumeCamera_Construct(sObjGame *pObj, sObjVolumeCamera *pObjVolumeCamera)
{
    sObjInteractive *pObjInteractive = pObj->pInfo;

    pObjInteractive->pFnUpdate = ObjVolumeCamera_Update;
    pObj->pFnRender = ObjVolumeCamera_Render;
}

/*
================
ObjVolumeFog_Construct
================
*/
static void ObjVolumeFog_Construct(sObjGame *pObj, sObjVolumeFog *pObjVolumeFog)
{
    pObj->pFnRender = ObjVolumeFog_Render;
}

/*
================
ObjVolumeTrigger_Render

Does nothing
================
*/
static void ObjVolumeTrigger_Render(sObjGame *pObj)
{
}

/*
================
ObjVolumeInterest_Render

Does nothing
================
*/
static void ObjVolumeInterest_Render(sObjGame *pObj)
{
}

/*
================
ObjVolumeCamera_Update

Switches to the volume's camera when the player comes in, and back to the one before when the player leaves. Volumes can overlap: each one that the
player is in keeps what the camera did before it
================
*/
static BOOL ObjVolumeCamera_Update(sObjGame *pObj)
{
    sObjVolume *pVolume = ((sObjInteractive *) pObj->pInfo)->pInfo;
    sObjVolumeCamera *pVolCamera = pVolume->pInfo;
    sVec3 fiddlePos;
    sCamTransInfo camTransInfo;
    sObjCamera *pCamera;
    s32 i;
    s32 found;

    if ((s32) pVolCamera->pCameraObj == -1) {
        Rdr_FntPrintf(32, 125, "Warning: No camera object set");
        return TRUE;
    }

    Vec3_Copy(&fiddlePos, &gpPlayerCharacter->pos);
    fiddlePos.y = (s32) fiddlePos.y + 50.0f;

    if (ObjVolume_IsPosInside(&fiddlePos, &pObj->mat, &pObj->pos, &pVolume->size)) {
        found = -1;

        for (i = 0; i < gObjCameraVolumeStack.index; i++) {
            if (gObjCameraVolumeStack.stack[i].pVolume == pVolume) {
                found = i;
                break;
            }
        }

        if (found == -1 && gObjCameraVolumeStack.index < VOLUME_STACK_SIZE) {
            gObjCameraVolumeStack.stack[gObjCameraVolumeStack.index].pVolume = pVolume;
            memcpy(&gObjCameraVolumeStack.stack[gObjCameraVolumeStack.index].oldCamTransInfo, &gCamTransInfo, sizeof(sCamTransInfo));
            gObjCameraVolumeStack.index++;

            if (pVolCamera->pCameraObj->pInfo) {
                pCamera = ((sObjInteractive *) pVolCamera->pCameraObj->pInfo)->pInfo;

                if (pCamera) {
                    switch (pCamera->variant) {
                    case OBJ_CAMERA_VARIANT_SPLINE: {
                        sObjCameraSpline *pCameraSpline = pCamera->pInfo;

                        camTransInfo.nextMode = CAM_MODE_SPLINE;

                        if (pCameraSpline && (pCameraSpline->properties & CAMERA_IS_FIXED)) {
                            camTransInfo.follow = CAM_FOLLOW_FIXED;
                        } else {
                            camTransInfo.follow = CAM_FOLLOW_LOOK_AT;
                        }
                        break;
                    }
                    case OBJ_CAMERA_VARIANT_POINT: {
                        sObjCameraPoint *pCameraPoint = pCamera->pInfo;

                        camTransInfo.nextMode = CAM_MODE_POINT;

                        if (pCameraPoint && (pCameraPoint->properties & CAMERA_IS_FIXED)) {
                            camTransInfo.follow = CAM_FOLLOW_FIXED;
                        } else {
                            camTransInfo.follow = CAM_FOLLOW_LOOK_AT;
                        }
                        break;
                    }
                    case OBJ_CAMERA_VARIANT_BOX: {
                        sObjCameraBox *pCameraBox = pCamera->pInfo;

                        camTransInfo.nextMode = CAM_MODE_BOX;

                        if (pCameraBox && (pCameraBox->properties & CAMERA_IS_FIXED)) {
                            camTransInfo.follow = CAM_FOLLOW_FIXED;
                        } else {
                            camTransInfo.follow = CAM_FOLLOW_LOOK_AT;
                        }
                        break;
                    }
                    default:
                        camTransInfo.nextMode = CAM_MODE_POINT;
                        camTransInfo.follow = CAM_FOLLOW_LOOK_AT;
                        break;
                    }
                } else {
                    camTransInfo.nextMode = CAM_MODE_POINT;
                    camTransInfo.follow = CAM_FOLLOW_LOOK_AT;
                }
            } else {
                camTransInfo.nextMode = CAM_MODE_POINT;
                camTransInfo.follow = CAM_FOLLOW_LOOK_AT;
            }

            camTransInfo.type = CAM_TRANS_CUT;
            camTransInfo.pObjTarget = gpPlayerCharacter;
            camTransInfo.controller = 1;
            camTransInfo.pObjCamera = pVolCamera->pCameraObj;

            Cam_SetTrans(&camTransInfo);
        }
    } else if (gObjCameraVolumeStack.index > 0) {
        if (gObjCameraVolumeStack.stack[gObjCameraVolumeStack.index - 1].pVolume == pVolume) {
            Cam_SetTrans(&gObjCameraVolumeStack.stack[gObjCameraVolumeStack.index - 1].oldCamTransInfo);
            gObjCameraVolumeStack.index--;
        } else {
            found = -1;

            for (i = 0; i < gObjCameraVolumeStack.index; i++) {
                if (gObjCameraVolumeStack.stack[i].pVolume == pVolume) {
                    found = i;
                    break;
                }
            }

            if (found != -1) {
                // The volume behind it now has to lead back to the camera from before this one
                memcpy(&gObjCameraVolumeStack.stack[found + 1].oldCamTransInfo, &gObjCameraVolumeStack.stack[found].oldCamTransInfo,
                        sizeof(sCamTransInfo));

                for (i = found + 1; i < VOLUME_STACK_SIZE; i++) {
                    memcpy(&gObjCameraVolumeStack.stack[i - 1], &gObjCameraVolumeStack.stack[i], sizeof(gObjCameraVolumeStack.stack[i]));
                }

                gObjCameraVolumeStack.index--;
            }
        }
    }

    return TRUE;
}

/*
================
ObjVolumeCamera_Render

Does nothing
================
*/
static void ObjVolumeCamera_Render(sObjGame *pObj)
{
}

/*
================
ObjVolumeFog_Render

Does nothing
================
*/
static void ObjVolumeFog_Render(sObjGame *pObj)
{
}

/*
================
ObjVolume_IsPosInside

The position of a volume is the middle of its floor
================
*/
static s32 ObjVolume_IsPosInside(sVec3 *pPos, sMat33 *pVolMat, sVec3 *pVolPos, sVec3 *pVolSize)
{
    sColOBB colOBB;
    sVec3 resultVec;
    sVec3 offsetVec;
    sVec3 swapDim;

    Vec3_ScaleCopy(&colOBB.h, pVolSize, 0.5f);

    // Width, height and length in the order of the axes
    swapDim.x = colOBB.h.y;
    swapDim.y = colOBB.h.z;
    swapDim.z = colOBB.h.x;
    Vec3_Copy(&colOBB.h, &swapDim);

    Mat33_Copy(&colOBB.axes, pVolMat);
    Vec3_Copy(&colOBB.pos, pVolPos);

    Vec3_Set(&offsetVec, 0.0f, -(pVolSize->z * 0.5f), 0.0f);
    Vec3_MulMat(&resultVec, &offsetVec, pVolMat);
    Vec3_SubEq(&colOBB.pos, &resultVec);

    return Col_PtInOBB(pPos, &colOBB) != FALSE;
}
