// Dbg_menu_cam.c -- the developers' page for the camera: what it follows and how, and its lens

#include "common.h"
#include "Core/game/maths/inc/ps2_vecmat.h"

enum _eMenuCam {
    PAGE_CAM_CONTROL = 0,
    PAGE_CAM_TRANS_TYPE = 1,
    PAGE_CAM_FOLLOW_TYPE = 2,
    PAGE_CAM_CAMERA_ID = 3,
    PAGE_CAM_SPLINE_ID = 4,
    PAGE_CAM_INTEREST_ID = 5,
    PAGE_CAM_SPLINE_DIST = 6,
    PAGE_CAM_FOV = 7,
    PAGE_CAM_FOLLOW = 8,
    PAGE_CAM_MAX = 9
};
typedef enum _eMenuCam eMenuCam;

static void SetupNewCamera(void);

static sDbgMenuPage gPageCam = { PAGE_CAM_MAX, PAGE_CAM_CONTROL, PageCamUpdate, PageCamDisplay, NULL };
sDbgMenuPage *gpPageCam = &gPageCam;
static sDbgDataCam gDbgDataCam = {
    CAM_MODE_FOLLOW, CAM_TRANS_CUT, CAM_FOLLOW_LOOK_AT, 0, 0, 0, 0.0f, 50.0f, 50.0f, 450.0f, { 0.0f, 0.0f, 0.0f }
};
sDbgDataCam *gpDbgDataCam = &gDbgDataCam;
static f32 gStandardLensFOV[10] = { 100.0f, 84.0f, 74.0f, 65.0f, 54.0f, 50.0f, 40.0f, 24.0f, 15.0f, 10.0f };
static char gStandardLensStr[10][32] = {
    "  15mm  Wide angle",
    "  20mm  Wide angle",
    "  24mm  Wide angle",
    "  28mm  Wide angle",
    "  35mm  Wide angle",
    "  Game",
    "  50mm  Standard",
    "  85mm  Telephoto",
    "  135mm Telephoto",
    "  200mm Telephoto"
};
static u32 gCurrentLens = 0;

/*
================
PageCamUpdate

Cross steps the marked camera setting in a circle, picks the next standard lens or opens the follow-camera page. Left and
right step values down and up without wrapping; holding the left shoulder buttons takes larger steps for the spline position
and field of view
================
*/
void PageCamUpdate(void)
{
    f32 delta;
    u32 numInterestPoints = gNumHelpers + CAM_TARGET_MAX;

    if (Inp_KeyDown(gController[1], INP_BUTTON_CROSS)) {
        switch (gpMenuPage->currentOption) {
        case PAGE_CAM_CONTROL:
            gpDbgDataCam->mode = (gpDbgDataCam->mode + 1) % CAM_MODE_MAX;
            SetupNewCamera();
            break;
        case PAGE_CAM_TRANS_TYPE:
            gpDbgDataCam->transitionType = (gpDbgDataCam->transitionType + 1) % CAM_TRANS_MAX;
            break;
        case PAGE_CAM_FOLLOW_TYPE:
            gpDbgDataCam->followType = (gpDbgDataCam->followType + 1) % CAM_FOLLOW_MAX;
            SetupNewCamera();
            break;
        case PAGE_CAM_CAMERA_ID:
            if (gDbgNumCameraObjs > 0) {
                gpDbgDataCam->cameraID = (gpDbgDataCam->cameraID + 1) % gDbgNumCameraObjs;
            }
            SetupNewCamera();
            break;
        case PAGE_CAM_SPLINE_ID:
            gpDbgDataCam->splineID = (gpDbgDataCam->splineID + 1) % gNumSplines;
            SetupNewCamera();
            break;
        case PAGE_CAM_INTEREST_ID:
            gpDbgDataCam->interestID = (gpDbgDataCam->interestID + 1) % numInterestPoints;
            SetupNewCamera();
            break;
        case PAGE_CAM_SPLINE_DIST:
            break;
        case PAGE_CAM_FOV:
            gCurrentLens = (gCurrentLens + 1) % CAM_STD_LENS_MAX;
            gpDbgDataCam->fieldOfView = gStandardLensFOV[gCurrentLens];
            break;
        case PAGE_CAM_FOLLOW:
            MenuChangePage(gpPageCamFollow);
            break;
        }
    }

    if (Inp_Pressed(gController[1], INP_BUTTON_LEFT)) {
        if (Inp_IsButtonHeld(gController[1], INP_BUTTON_LEFT)) {
            switch (gpMenuPage->currentOption) {
            case PAGE_CAM_CONTROL:
                if (gpDbgDataCam->mode > CAM_MODE_FREE) {
                    gpDbgDataCam->mode--;
                }
                SetupNewCamera();
                break;
            case PAGE_CAM_TRANS_TYPE:
                if (gpDbgDataCam->transitionType > CAM_TRANS_CUT) {
                    gpDbgDataCam->transitionType--;
                }
                break;
            case PAGE_CAM_FOLLOW_TYPE:
                if (gpDbgDataCam->followType > CAM_FOLLOW_LOOK_AT) {
                    gpDbgDataCam->followType--;
                }
                SetupNewCamera();
                break;
            case PAGE_CAM_CAMERA_ID:
                if (gpDbgDataCam->cameraID > 0) {
                    gpDbgDataCam->cameraID--;
                }
                SetupNewCamera();
                break;
            case PAGE_CAM_SPLINE_ID:
                if (gpDbgDataCam->splineID > 0) {
                    gpDbgDataCam->splineID--;
                }
                SetupNewCamera();
                break;
            case PAGE_CAM_INTEREST_ID:
                if (gpDbgDataCam->interestID > 0) {
                    gpDbgDataCam->interestID--;
                }
                SetupNewCamera();
                break;
            case PAGE_CAM_SPLINE_DIST:
                if (Inp_AxisPos(gController[1], INP_AXIS_L1_L2) >= 128) {
                    delta = 0.01f;
                } else {
                    delta = 0.001f;
                }
                if (gpDbgDataCam->splineDist >= delta) {
                    gpDbgDataCam->splineDist -= delta;
                } else {
                    gpDbgDataCam->splineDist = 0.0f;
                }
                break;
            case PAGE_CAM_FOV:
                if (Inp_AxisPos(gController[1], INP_AXIS_L1_L2) >= 128) {
                    delta = 1.0f;
                } else {
                    delta = 0.1f;
                }
                if (gpDbgDataCam->fieldOfView > delta + 0.1f) {
                    gpDbgDataCam->fieldOfView -= delta;
                } else {
                    gpDbgDataCam->fieldOfView = 0.1f;
                }
                break;
            }
        }
    } else if (Inp_Pressed(gController[1], INP_BUTTON_RIGHT)) {
        if (Inp_IsButtonHeld(gController[1], INP_BUTTON_RIGHT)) {
            switch (gpMenuPage->currentOption) {
            case PAGE_CAM_CONTROL:
                if (gpDbgDataCam->mode < CAM_MODE_MAX - 1) {
                    gpDbgDataCam->mode++;
                }
                SetupNewCamera();
                break;
            case PAGE_CAM_TRANS_TYPE:
                if (gpDbgDataCam->transitionType < CAM_TRANS_MAX - 1) {
                    gpDbgDataCam->transitionType++;
                }
                break;
            case PAGE_CAM_FOLLOW_TYPE:
                if (gpDbgDataCam->followType < CAM_FOLLOW_MAX - 1) {
                    gpDbgDataCam->followType++;
                }
                SetupNewCamera();
                break;
            case PAGE_CAM_CAMERA_ID:
                if ((s32) gpDbgDataCam->cameraID < (s32) gDbgNumCameraObjs - 1) {
                    gpDbgDataCam->cameraID++;
                }
                SetupNewCamera();
                break;
            case PAGE_CAM_SPLINE_ID:
                if (gpDbgDataCam->splineID < gNumSplines - 1) {
                    gpDbgDataCam->splineID++;
                }
                SetupNewCamera();
                break;
            case PAGE_CAM_INTEREST_ID:
                if (gpDbgDataCam->interestID < numInterestPoints - 1) {
                    gpDbgDataCam->interestID++;
                }
                SetupNewCamera();
                break;
            case PAGE_CAM_SPLINE_DIST:
                if (Inp_AxisPos(gController[1], INP_AXIS_L1_L2) >= 128) {
                    delta = 0.01f;
                } else {
                    delta = 0.001f;
                }
                if (gpDbgDataCam->splineDist <= 1.0f - delta) {
                    gpDbgDataCam->splineDist += delta;
                } else {
                    gpDbgDataCam->splineDist = 1.0f;
                }
                break;
            case PAGE_CAM_FOV:
                if (Inp_AxisPos(gController[1], INP_AXIS_L1_L2) >= 128) {
                    delta = 1.0f;
                } else {
                    delta = 0.1f;
                }
                if (gpDbgDataCam->fieldOfView < 180.0f - delta) {
                    gpDbgDataCam->fieldOfView += delta;
                } else {
                    gpDbgDataCam->fieldOfView = 180.0f;
                }
                break;
            }
        }
    }
}

/*
================
PageCamDisplay

Writes the page from the height yPos on, with the matching lens name next to the field of view. Returns the height of the line
behind it
================
*/
u32 PageCamDisplay(u32 yPos)
{
    u32 i;
    char tempStr[1024];
    char controlStr[5][16] = {
        "Free",
        "Point",
        "Spline",
        "Box",
        "Follow"
    };
    char targetStr[5][16] = {
        "Player",
        "Enemy 1",
        "Enemy 2",
        "Enemy 3",
        "Interest point"
    };
    char transStr[3][32] = {
        "Cut",
        "Blend",
        "Blend Move"
    };
    char followStr[5][32] = {
        "Look at",
        "Look at min dist",
        "Look at behind",
        "Fixed",
        "Param"
    };

    sprintf(tempStr, "CAMERA:");
    Rdr_FntPrintf(180, yPos, tempStr);
    yPos += 26;

    sprintf(tempStr, "Mode: %s", controlStr[gpDbgDataCam->mode]);
    Rdr_FntPrintf(200, yPos, tempStr);
    yPos += 26;

    sprintf(tempStr, "Transition type: %s", transStr[gpDbgDataCam->transitionType]);
    Rdr_FntPrintf(200, yPos, tempStr);
    yPos += 26;

    sprintf(tempStr, "Follow type: %s", followStr[gpDbgDataCam->followType]);
    Rdr_FntPrintf(200, yPos, tempStr);
    yPos += 26;

    sprintf(tempStr, "Camera ID: %d", gpDbgDataCam->cameraID);
    Rdr_FntPrintf(200, yPos, tempStr);
    yPos += 26;

    sprintf(tempStr, "Spline/box ID: %d", gpDbgDataCam->splineID);
    Rdr_FntPrintf(200, yPos, tempStr);
    yPos += 26;

    if (gpDbgDataCam->interestID < CAM_TARGET_MAX) {
        sprintf(tempStr, "Interest ID: %s", targetStr[gpDbgDataCam->interestID]);
    } else {
        sprintf(tempStr, "Interest ID: %s %d", targetStr[CAM_TARGET_MAX], gpDbgDataCam->interestID - CAM_TARGET_MAX);
    }
    Rdr_FntPrintf(200, yPos, tempStr);
    yPos += 26;

    sprintf(tempStr, "Spline param: %.3f", gpDbgDataCam->splineDist);
    Rdr_FntPrintf(200, yPos, tempStr);
    yPos += 26;

    sprintf(tempStr, "Field of view: %.1f", gpDbgDataCam->fieldOfView);
    for (i = 0; i < CAM_STD_LENS_MAX; i++) {
        if (gpDbgDataCam->fieldOfView > gStandardLensFOV[i] - 0.1f
                && gpDbgDataCam->fieldOfView < gStandardLensFOV[i] + 0.1f) {
            strcat(tempStr, gStandardLensStr[i]);
        }
    }
    Rdr_FntPrintf(200, yPos, tempStr);
    yPos += 26;

    sprintf(tempStr, "Follow Camera Menu . . .");
    Rdr_FntPrintf(200, yPos, tempStr);
    yPos += 26;

    return yPos;
}

/*
================
SetupNewCamera

Changes to the camera, the mode and the target that are chosen on this page. An enemy as the target gives none: this build has no objects
for them
================
*/
static void SetupNewCamera(void)
{
    sCamTransInfo camTransInfo;

    camTransInfo.type = gpDbgDataCam->transitionType;
    camTransInfo.follow = gpDbgDataCam->followType;
    camTransInfo.nextMode = gpDbgDataCam->mode;
    camTransInfo.pObjCamera = NULL;
    camTransInfo.pObjTarget = gpPlayerCharacter;
    camTransInfo.controller = 1;

    switch (gpDbgDataCam->mode) {
    case CAM_MODE_FREE:
        Cam_SetTrans(&camTransInfo);
        break;
    case CAM_MODE_POINT:
        switch (gpDbgDataCam->interestID) {
        case CAM_TARGET_PLAYER:
            camTransInfo.pObjTarget = gpPlayerCharacter;
            break;
        case CAM_TARGET_ENEMY_1:
            camTransInfo.pObjTarget = NULL;
            break;
        case CAM_TARGET_ENEMY_2:
            camTransInfo.pObjTarget = NULL;
            break;
        case CAM_TARGET_ENEMY_3:
            camTransInfo.pObjTarget = NULL;
            break;
        default:
            camTransInfo.pObjTarget = gpPlayerCharacter;
            break;
        }
        camTransInfo.pObjCamera = gpDbgCameraObj[gpDbgDataCam->cameraID];
        Cam_SetTrans(&camTransInfo);
        break;
    case CAM_MODE_SPLINE:
        switch (gpDbgDataCam->interestID) {
        case CAM_TARGET_PLAYER:
            camTransInfo.pObjTarget = gpPlayerCharacter;
            break;
        case CAM_TARGET_ENEMY_1:
            camTransInfo.pObjTarget = NULL;
            break;
        case CAM_TARGET_ENEMY_2:
            camTransInfo.pObjTarget = NULL;
            break;
        case CAM_TARGET_ENEMY_3:
            camTransInfo.pObjTarget = NULL;
            break;
        default:
            camTransInfo.pObjTarget = gpPlayerCharacter;
            break;
        }
        camTransInfo.pObjCamera = gpDbgCameraObj[gpDbgDataCam->cameraID];
        Cam_SetTrans(&camTransInfo);
        break;
    case CAM_MODE_BOX:
        camTransInfo.pObjCamera = gpDbgCameraObj[gpDbgDataCam->cameraID];
        Cam_SetTrans(&camTransInfo);
        break;
    case CAM_MODE_FOLLOW:
        switch (gpDbgDataCam->interestID) {
        case CAM_TARGET_PLAYER:
            camTransInfo.pObjTarget = gpPlayerCharacter;
            camTransInfo.pObjCamera = gpDbgCameraObj[gpDbgDataCam->cameraID];
            break;
        case CAM_TARGET_ENEMY_1:
            camTransInfo.pObjTarget = NULL;
            break;
        case CAM_TARGET_ENEMY_2:
            camTransInfo.pObjTarget = NULL;
            break;
        case CAM_TARGET_ENEMY_3:
            camTransInfo.pObjTarget = NULL;
            break;
        default:
            camTransInfo.pObjTarget = gpPlayerCharacter;
            break;
        }
        Cam_SetTrans(&camTransInfo);
        break;
    }
}
