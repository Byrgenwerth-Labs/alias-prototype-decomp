// Cameras.c -- which camera is in use, and how the view goes from one to the next

#include "common.h"
#include "Arden/game/GameObj/inc/obj_character.h"
#include "Arden/game/GameObj/inc/obj_game.h"
#include "Core/game/timer/inc/timer.h"
#include "Core/game/maths/inc/ps2_vecmat.h"
#include "Core/game/maths/inc/ps2_qtn.h"
#include "Core/game/maths/inc/maths.h"
#include "Arden/game/camera/inc/cameras.h"

static void Cam_TransBlend(void);
static void Cam_TransBlendMove(void);
static void Cam_TransCut(void);
static void Cam_SetupCamPosTrans(void);
static void Cam_SetupTargetPosTrans(void);
static void Cam_SetupFOVTrans(void);

static sVec3 gDefaultTarget = { 0.0f, 100.0f, 0.0f };
static sVec3 gDefaultDir = { 1.0f, 0.0f, 0.0f };
static BOOL gbCamCutTransActive;
static BOOL gbCamBlendTransActive;
static u32 gCamNextMode;
static u32 gCamTargetTransEndTime;
static u32 gCamFOVTransEndTime;
static u32 gCamTransPrevTime;
static u32 gCamTargetTransHalfTime;
static u32 gCamFOVTransHalfTime;
static f32 gCamPosTransAcc;
static f32 gCamTargetTransAcc;
static f32 gCamFOVTransAcc;
static f32 gCamPosTransVel;
static f32 gCamTargetTransVel;
static f32 gCamFOVTransVel;
static sVec3 gCamPosTransVec;
static sVec3 gCamTargetTransVec;
static f32 gCamFOVDeltaNorm;
static f32 gCamFOVTrans;

/*
================
Cam_Init

Resets the camera to free mode with no active transition and initialises the follow camera
================
*/
void Cam_Init(void)
{
    gCamMode = CAM_MODE_FREE;
    gbCamCutTransActive = FALSE;
    gbCamBlendTransActive = FALSE;
    gCamTransInfo.pTargetPos = &gDefaultTarget;
    CamFollow_Init();
}

/*
================
Cam_Reinit

Reinitialises the follow camera
================
*/
void Cam_Reinit(void)
{
    CamFollow_Init();
}

/*
================
Cam_SetTrans

Starts a cut or blend to a new camera mode unless a blend is already running or the camera is staying in free mode;
cutscenes always override
================
*/
void Cam_SetTrans(sCamTransInfo *pCamTransInfo)
{
    BOOL transSet;

    if (!pCamTransInfo->pObjTarget) {
        pCamTransInfo->pTargetPos = &gDefaultTarget;
    } else if (Obj_IsCharacter(pCamTransInfo->pObjTarget)) {
        sObjCharacter *pChar = ((sObjInteractive *) pCamTransInfo->pObjTarget->pInfo)->pInfo;

        pCamTransInfo->pTargetPos = &pChar->camTargetPos;
    } else {
        pCamTransInfo->pTargetPos = &pCamTransInfo->pObjTarget->pos;
    }

    if ((gCamMode == CAM_MODE_FREE && pCamTransInfo->nextMode == CAM_MODE_FREE) || gbCamBlendTransActive) {
        if (pCamTransInfo->nextMode != CAM_MODE_CUTSCENE) {
            return;
        }
    }

    switch (pCamTransInfo->nextMode) {
    case CAM_MODE_FREE:
        transSet = CamFree_SetTrans(pCamTransInfo);
        break;
    case CAM_MODE_POINT:
        transSet = CamPoint_SetTrans(pCamTransInfo);
        break;
    case CAM_MODE_SPLINE:
        transSet = CamSpline_SetTrans(pCamTransInfo);
        break;
    case CAM_MODE_BOX:
        transSet = CamBox_SetTrans(pCamTransInfo);
        break;
    case CAM_MODE_FOLLOW:
        transSet = CamFollow_SetTrans(pCamTransInfo);
        break;
    case CAM_MODE_CUTSCENE:
        transSet = CamCutScene_SetTrans(pCamTransInfo);
        break;
    default:
        return;
    }

    if (transSet) {
        gCamTransInfo = *pCamTransInfo;

        if (pCamTransInfo->type == CAM_TRANS_CUT) {
            gbCamBlendTransActive = FALSE;
            gbCamCutTransActive = TRUE;
        } else {
            gbCamBlendTransActive = TRUE;
            gbCamCutTransActive = FALSE;
        }

        gCamNextMode = pCamTransInfo->nextMode;
        gCamTransPrevTime = Timer_GetTime();
        gCamFollowType = pCamTransInfo->follow;

        if (pCamTransInfo->type == CAM_TRANS_BLEND) {
            Cam_SetupCamPosTrans();
            Cam_SetupTargetPosTrans();
            Cam_SetupFOVTrans();
        }
    }
}

/*
================
Cam_Update

Advances the active camera mode or transition, updates the camera quaternion and sets the view transform
================
*/
void Cam_Update(void)
{
    Timer_StartSection(TIMER_CAMERA);

    Vec3_Copy(&gCamPrevPos, &gpCamera->pos);

    if (gbCamCutTransActive) {
        Cam_TransCut();
    } else if (gbCamBlendTransActive) {
        switch (gCamTransInfo.type) {
        case CAM_TRANS_BLEND:
            Cam_TransBlend();
            break;
        case CAM_TRANS_BLEND_MOVE:
            Cam_TransBlendMove();
            break;
        default:
            Cam_TransCut();
            gbCamBlendTransActive = FALSE;
            break;
        }
    } else {
        switch (gCamMode) {
        case CAM_MODE_FREE:
            CamFree_Update();
            break;
        case CAM_MODE_POINT:
            CamPoint_Update();
            break;
        case CAM_MODE_SPLINE:
            CamSpline_Update();
            break;
        case CAM_MODE_BOX:
            CamBox_Update();
            break;
        case CAM_MODE_FOLLOW:
            CamFollow_Update();
            break;
        case CAM_MODE_CUTSCENE:
            break;
        default:
            break;
        }
    }

    Qtn_FromMat(&gpCamera->qtn, &gpCamera->mat);

    Rdr_TransformsSetView();

    Timer_StopSection(TIMER_CAMERA);
}

/*
================
Cam_Term

Shuts down the camera system; currently does nothing
================
*/
void Cam_Term(void)
{
}

/*
================
Cam_DisplayDebugInfo

Displays the current camera mode, transition status and field-of-view transition parameters on screen
================
*/
void Cam_DisplayDebugInfo(void)
{
    char tempStr[128];
    char camModeStr[6][16] = {
        "FREE",
        "POINT",
        "SPLINE",
        "BOX",
        "FOLLOW",
        "CUTSCENE"
    };
    char camTransStr[2][16] = {
        "Active",
        "Transition"
    };

    sprintf(tempStr, "Camera mode: %s %s", camModeStr[Cam_GetMode()], camTransStr[Cam_IsTransActive()]);
    Rdr_FntPrintf(20, 390, tempStr);

    sprintf(tempStr, "FOV: %.2f  (vel %.2f, acc %.2f)", gCamFieldOfView, gCamFOVTransVel, gCamFOVTransAcc);
    Rdr_FntPrintf(20, 410, tempStr);
}

/*
================
Cam_SetCutsceneFrame

Places the camera directly from a cutscene's field of view, orientation and position
================
*/
void Cam_SetCutsceneFrame(f32 fov, sMat33 *pMat, sVec3 *pPos)
{
    Cam_SetFOV(fov);
    Mat33_Copy(&gpCamera->mat, pMat);
    Vec3_Copy(&gpCamera->pos, pPos);
}

/*
================
Cam_TransBlend

Advances an ease-in, ease-out blend of camera position, look-at target and field of view, switching to the next mode
once all three finish
================
*/
static void Cam_TransBlend(void)
{
    u32 time = Timer_GetTime();
    u32 posTime = time, targetTime = time, fovTime = time;
    f32 ds, dt;
    BOOL posTransFini = FALSE;
    BOOL targetTransFini = FALSE;
    BOOL fovTransFini = FALSE;

    if (time > gCamPosTransEndTime) {
        posTime = gCamPosTransEndTime;
        posTransFini = TRUE;
    }

    if (time > gCamTargetTransEndTime) {
        targetTime = gCamTargetTransEndTime;
        targetTransFini = TRUE;
    }

    if (time > gCamFOVTransEndTime) {
        fovTime = gCamFOVTransEndTime;
        fovTransFini = TRUE;
    }

    if (posTransFini && targetTransFini && fovTransFini) {
        gCamMode = gCamNextMode;
        gbCamBlendTransActive = FALSE;
    }

    if (!posTransFini) {
        if (posTime >= gCamPosTransHalfTime && gCamPosTransAcc > 0.0f) {
            dt = (f32) (gCamPosTransHalfTime - gCamTransPrevTime);
            ds = gCamPosTransVel * dt + 0.5f * gCamPosTransAcc * dt * dt;
            gCamPosTransVel += gCamPosTransAcc * dt;

            dt = (f32) (posTime - gCamPosTransHalfTime);
            gCamPosTransAcc = -gCamPosTransAcc;
            ds += gCamPosTransVel * dt + 0.5f * gCamPosTransAcc * dt * dt;
            gCamPosTransVel += gCamPosTransAcc * dt;
        } else {
            dt = (f32) (posTime - gCamTransPrevTime);
            ds = gCamPosTransVel * dt + 0.5f * gCamPosTransAcc * dt * dt;
            gCamPosTransVel += gCamPosTransAcc * dt;
        }

        gpCamera->pos.x += gCamPosTransVec.x * ds;
        gpCamera->pos.y += gCamPosTransVec.y * ds;
        gpCamera->pos.z += gCamPosTransVec.z * ds;
    }

    if (!targetTransFini) {
        if (targetTime >= gCamTargetTransHalfTime && gCamTargetTransAcc > 0.0f) {
            dt = (f32) (gCamTargetTransHalfTime - gCamTransPrevTime);
            ds = gCamTargetTransVel * dt + 0.5f * gCamTargetTransAcc * dt * dt;
            gCamTargetTransVel += gCamTargetTransAcc * dt;

            dt = (f32) (targetTime - gCamTargetTransHalfTime);
            gCamTargetTransAcc = -gCamTargetTransAcc;
            ds += gCamTargetTransVel * dt + 0.5f * gCamTargetTransAcc * dt * dt;
            gCamTargetTransVel += gCamTargetTransAcc * dt;
        } else {
            dt = (f32) (targetTime - gCamTransPrevTime);
            ds = gCamTargetTransVel * dt + 0.5f * gCamTargetTransAcc * dt * dt;
            gCamTargetTransVel += gCamTargetTransAcc * dt;
        }

        gCamTarget.x += gCamTargetTransVec.x * ds;
        gCamTarget.y += gCamTargetTransVec.y * ds;
        gCamTarget.z += gCamTargetTransVec.z * ds;
    }

    if (!fovTransFini) {
        if (fovTime >= gCamFOVTransHalfTime && gCamFOVTransAcc > 0.0f) {
            dt = (f32) (gCamFOVTransHalfTime - gCamTransPrevTime);
            ds = gCamFOVTransVel * dt + 0.5f * gCamFOVTransAcc * dt * dt;
            gCamFOVTransVel += gCamFOVTransAcc * dt;

            dt = (f32) (fovTime - gCamFOVTransHalfTime);
            gCamFOVTransAcc = -gCamFOVTransAcc;
            ds += gCamFOVTransVel * dt + 0.5f * gCamFOVTransAcc * dt * dt;
            gCamFOVTransVel += gCamFOVTransAcc * dt;
        } else {
            dt = (f32) (fovTime - gCamTransPrevTime);
            ds = gCamFOVTransVel * dt + 0.5f * gCamFOVTransAcc * dt * dt;
            gCamFOVTransVel += gCamFOVTransAcc * dt;
        }

        gCamFOVTrans += ds * gCamFOVDeltaNorm;
        Cam_SetFOV(gCamFOVTrans);
    }

    gCamTransPrevTime = time;
    Cam_CreateLookAtMat();
}

/*
================
Cam_TransBlendMove

Advances a blend to a moving target or spline camera, updating position, look-at target and field of view until all
three finish
================
*/
static void Cam_TransBlendMove(void)
{
    u32 time = Timer_GetTime();
    u32 posTime = time, targetTime = time, fovTime = time;
    f32 ds, dt;
    BOOL posTransFini = FALSE;
    BOOL targetTransFini = FALSE;
    BOOL fovTransFini = FALSE;

    if (time > gCamPosTransEndTime) {
        posTime = gCamPosTransEndTime;
        posTransFini = TRUE;
    }

    if (time > gCamTargetTransEndTime) {
        targetTime = gCamTargetTransEndTime;
        targetTransFini = TRUE;
    }

    if (time > gCamFOVTransEndTime) {
        fovTime = gCamFOVTransEndTime;
        fovTransFini = TRUE;
    }

    if (posTransFini && targetTransFini && fovTransFini) {
        gCamMode = gCamNextMode;
        gbCamBlendTransActive = FALSE;
    }

    if (!posTransFini) {
        if (gCamNextMode == CAM_MODE_SPLINE) {
            CamSpline_BlendPosToNearestPoint(&gpCamera->pos, posTime);
        } else {
            if (posTime >= gCamPosTransHalfTime && gCamPosTransAcc > 0.0f) {
                dt = (f32) (gCamPosTransHalfTime - gCamTransPrevTime);
                ds = gCamPosTransVel * dt + 0.5f * gCamPosTransAcc * dt * dt;
                gCamPosTransVel += gCamPosTransAcc * dt;

                dt = (f32) (posTime - gCamPosTransHalfTime);
                gCamPosTransAcc = -gCamPosTransAcc;
                ds += gCamPosTransVel * dt + 0.5f * gCamPosTransAcc * dt * dt;
                gCamPosTransVel += gCamPosTransAcc * dt;
            } else {
                dt = (f32) (posTime - gCamTransPrevTime);
                ds = gCamPosTransVel * dt + 0.5f * gCamPosTransAcc * dt * dt;
                gCamPosTransVel += gCamPosTransAcc * dt;
            }

            gpCamera->pos.x += gCamPosTransVec.x * ds;
            gpCamera->pos.y += gCamPosTransVec.y * ds;
            gpCamera->pos.z += gCamPosTransVec.z * ds;
        }
    }

    if (!targetTransFini) {
        if (gCamNextMode == CAM_MODE_SPLINE) {
            CamSpline_BlendTargetToNearestPoint(&gCamTarget, posTime);
        } else {
            if (targetTime >= gCamTargetTransHalfTime && gCamTargetTransAcc > 0.0f) {
                dt = (f32) (gCamTargetTransHalfTime - gCamTransPrevTime);
                ds = gCamTargetTransVel * dt + 0.5f * gCamTargetTransAcc * dt * dt;
                gCamTargetTransVel += gCamTargetTransAcc * dt;

                dt = (f32) (targetTime - gCamTargetTransHalfTime);
                gCamTargetTransAcc = -gCamTargetTransAcc;
                ds += gCamTargetTransVel * dt + 0.5f * gCamTargetTransAcc * dt * dt;
                gCamTargetTransVel += gCamTargetTransAcc * dt;
            } else {
                dt = (f32) (targetTime - gCamTransPrevTime);
                ds = gCamTargetTransVel * dt + 0.5f * gCamTargetTransAcc * dt * dt;
                gCamTargetTransVel += gCamTargetTransAcc * dt;
            }

            gCamTarget.x += gCamTargetTransVec.x * ds;
            gCamTarget.y += gCamTargetTransVec.y * ds;
            gCamTarget.z += gCamTargetTransVec.z * ds;
        }
    }

    if (!fovTransFini) {
        if (fovTime >= gCamFOVTransHalfTime && gCamFOVTransAcc > 0.0f) {
            dt = (f32) (gCamFOVTransHalfTime - gCamTransPrevTime);
            ds = gCamFOVTransVel * dt + 0.5f * gCamFOVTransAcc * dt * dt;
            gCamFOVTransVel += gCamFOVTransAcc * dt;

            dt = (f32) (fovTime - gCamFOVTransHalfTime);
            gCamFOVTransAcc = -gCamFOVTransAcc;
            ds += gCamFOVTransVel * dt + 0.5f * gCamFOVTransAcc * dt * dt;
            gCamFOVTransVel += gCamFOVTransAcc * dt;
        } else {
            dt = (f32) (fovTime - gCamTransPrevTime);
            ds = gCamFOVTransVel * dt + 0.5f * gCamFOVTransAcc * dt * dt;
            gCamFOVTransVel += gCamFOVTransAcc * dt;
        }

        gCamFOVTrans += ds * gCamFOVDeltaNorm;
        Cam_SetFOV(gCamFOVTrans);
    }

    gCamTransPrevTime = time;
    Cam_CreateLookAtMat();
}

/*
================
Cam_TransCut

Snaps the camera straight to the target mode's position, field of view and orientation
================
*/
static void Cam_TransCut(void)
{
    gCamMode = gCamNextMode;
    gbCamCutTransActive = FALSE;

    if (gCamMode == CAM_MODE_SPLINE) {
        CamSpline_SetToNearestPoint();
    } else if (gCamMode == CAM_MODE_CUTSCENE) {
        gpCamera->pos = gCamNextPos;
    } else {
        gCamTarget = gCamNextTarget;
        gpCamera->pos = gCamNextPos;
    }

    gCamPrevPos = gpCamera->pos;

    gCamFOVTrans = gCamNextFOV;
    Cam_SetFOV(gCamFOVTrans);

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
        if (gCamMode == CAM_MODE_POINT) {
            if (gCamTransInfo.pObjCamera) {
                Mat33_Copy(&gpCamera->mat, &gCamTransInfo.pObjCamera->mat);
            } else {
                Mat33_SetIdentity(&gpCamera->mat);
            }
        }
        break;
    case CAM_FOLLOW_CUTSCENE:
        Mat33_SetIdentity(&gpCamera->mat);
        break;
    default:
        Cam_CreateLookAtMat();
        break;
    }
}

/*
================
Cam_SetupCamPosTrans

Sets up the direction, timing and acceleration for a three-second ease-in, ease-out move to the next camera position
================
*/
static void Cam_SetupCamPosTrans(void)
{
    f32 dist; // our name

    gCamPosTransEndTime = gCamTransPrevTime + 3000;
    gCamPosTransHalfTime = gCamTransPrevTime + 1500;
    gCamPosTransVel = 0.0f;

    Vec3_Sub(&gCamPosTransVec, &gCamNextPos, &gpCamera->pos);
    dist = Vec3_Norm(&gCamPosTransVec);

    if (dist == 0.0f) {
        gCamPosTransVec.x = 0.0f;
        gCamPosTransVec.y = 0.0f;
        gCamPosTransVec.z = 0.0f;
    }

    gCamPosTransAcc = dist / (1500.0f * 1500.0f);
}

/*
================
Cam_SetupTargetPosTrans

Sets up the direction, timing and acceleration for a one-and-a-half-second ease-in, ease-out move to the next look-at
target
================
*/
static void Cam_SetupTargetPosTrans(void)
{
    f32 dist; // our name

    gCamTargetTransEndTime = gCamTransPrevTime + 1500;
    gCamTargetTransHalfTime = gCamTransPrevTime + 750;
    gCamTargetTransVel = 0.0f;

    Vec3_Sub(&gCamTargetTransVec, &gCamNextTarget, &gCamTarget);
    dist = Vec3_Norm(&gCamTargetTransVec);

    if (dist == 0.0f) {
        gCamTargetTransVec.x = 0.0f;
        gCamTargetTransVec.y = 0.0f;
        gCamTargetTransVec.z = 0.0f;
    }

    gCamTargetTransAcc = dist / (750.0f * 750.0f);
}

/*
================
Cam_SetupFOVTrans

Sets up the direction, timing and acceleration for a one-and-a-half-second ease-in, ease-out change to the next field of
view
================
*/
static void Cam_SetupFOVTrans(void)
{
    f32 camFOVDelta;

    gCamFOVTransEndTime = gCamTransPrevTime + 1500;
    gCamFOVTransHalfTime = gCamTransPrevTime + 750;
    gCamFOVTransVel = 0.0f;

    gCamFOVTrans = gCamFieldOfView;
    camFOVDelta = gCamNextFOV - gCamFieldOfView;

    if (camFOVDelta < 0.0f) {
        gCamFOVDeltaNorm = -1.0f;
    } else {
        gCamFOVDeltaNorm = 1.0f;
    }

    gCamFOVTransAcc = (camFOVDelta * gCamFOVDeltaNorm) / (750.0f * 750.0f);
}
