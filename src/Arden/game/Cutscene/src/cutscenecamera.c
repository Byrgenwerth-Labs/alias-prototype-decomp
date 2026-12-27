// cutscenecamera.c -- the camera of a cutscene

#include "common.h"
#include "Core/game/maths/inc/ps2_vecmat.h"
#include "Core/game/maths/inc/ps2_qtn.h"

/*
================
Cutscene_InitCamera

Hands the view over to the cutscene and saves the camera that was there before in pCamBackup.
Returns the last frame of the camera's data
================
*/
f32 Cutscene_InitCamera(sCamTransInfo *pCamBackup, sCutsceneCameraHeader *pCameraHeader)
{
    sCutsceneKeyFrameData *pKeyData;
    sCutsceneCameraData *pCameraData;
    sCutsceneAnimData *pAnimData;
    f32 ret;
    f32 ret2;
    sCamTransInfo camTransInfo;

    *pCamBackup = gCamTransInfo;
    pCamBackup->type = CAM_TRANS_CUT;

    camTransInfo.type = CAM_TRANS_CUT;
    camTransInfo.follow = CAM_FOLLOW_CUTSCENE;
    camTransInfo.nextMode = CAM_MODE_CUTSCENE;
    camTransInfo.pObjTarget = NULL;
    Cam_SetTrans(&camTransInfo);

    pCameraHeader->curKey = 0;
    pCameraHeader->curData = 0;
    pCameraHeader->curFrame = 0;

    pKeyData = (sCutsceneKeyFrameData *) ((u8 *) (pCameraHeader + 1) + (pCameraHeader->numKeys - 1) * sizeof(sCutsceneKeyFrameData));
    ret = pKeyData->frame;

    pCameraData = (sCutsceneCameraData *) ((u8 *) (pCameraHeader + 1)
            + pCameraHeader->numKeys * sizeof(sCutsceneKeyFrameData) + (pCameraHeader->numDatas - 1) * sizeof(sCutsceneCameraData));
    ret2 = pCameraData->frame;
    if (ret < ret2) {
        ret = ret2;
    }

    pAnimData = (sCutsceneAnimData *) ((u8 *) (pCameraHeader + 1)
            + pCameraHeader->numKeys * sizeof(sCutsceneKeyFrameData) + pCameraHeader->numDatas * sizeof(sCutsceneCameraData)
            + (pCameraHeader->numFrames - 1) * sizeof(sCutsceneAnimData));
    ret2 = pAnimData->frame;
    if (ret < ret2) {
        ret = ret2;
    }

    return ret;
}

/*
================
Cutscene_DeInitCamera

Gives the view back to the camera from before the cutscene
================
*/
s32 Cutscene_DeInitCamera(sCamTransInfo *pCamBackup, sCutsceneCameraHeader *pCameraHeader)
{
    pCamBackup->type = CAM_TRANS_CUT;
    Cam_SetTrans(pCamBackup);
    return TRUE;
}
