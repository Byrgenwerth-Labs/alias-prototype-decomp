// cam_cutscene.c -- the camera of cutscenes

#include "common.h"
#include "Core/game/maths/inc/ps2_vecmat.h"

/*
================
CamCutScene_SetTrans

Where the change to this camera ends: at the origin, with a normal field of view. The cutscene itself moves the camera from there on
================
*/
BOOL CamCutScene_SetTrans(sCamTransInfo *pCamTransInfo)
{
    memset(&gCamNextPos, 0, sizeof(gCamNextPos));
    gCamNextFOV = 50.0f;

    return TRUE;
}
