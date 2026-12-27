// Dbg_menu_cam_follow.c -- the developers' page for the camera behind the player: its distance, height and turn

#include "common.h"
#include "Core/game/maths/inc/ps2_vecmat.h"
#include "Core/game/maths/inc/mathtrig.h"

enum _eMenuCamFollow {
    PAGE_CAM_FOLLOW_TYPE = 0,
    PAGE_CAM_FOLLOW_DIST = 1,
    PAGE_CAM_FOLLOW_HEIGHT = 2,
    PAGE_CAM_FOLLOW_TARGET_OFFSET_Y = 3,
    PAGE_CAM_FOLLOW_PEER_DIST = 4,
    PAGE_CAM_FOLLOW_VIEW_ROT = 5,
    PAGE_CAM_FOLLOW_MAX = 6
};
typedef enum _eMenuCamFollow eMenuCamFollow;

static sDbgMenuPage gPageCamFollow = { PAGE_CAM_FOLLOW_MAX, PAGE_CAM_FOLLOW_TYPE, PageCamFollowUpdate, PageCamFollowDisplay, NULL };
sDbgMenuPage *gpPageCamFollow = &gPageCamFollow;
static sDbgDataCamFollow gDbgDataCamFollow = { 0 };
static sDbgDataCamFollow *gpDbgDataCamFollow = &gDbgDataCamFollow;

/*
================
PageCamFollowUpdate

Cross cycles the action type or raises the marked setting; left and right step values down and up without wrapping. Holding the
left shoulder buttons takes larger steps. Peer distance is only active for peering and view rotation only for combat
================
*/
void PageCamFollowUpdate(void)
{
    f32 delta;

    if (Inp_KeyDown(gController[1], INP_BUTTON_CROSS)) {
        switch (gpMenuPage->currentOption) {
        case PAGE_CAM_FOLLOW_TYPE:
            gpDbgDataCamFollow->type = (gpDbgDataCamFollow->type + 1) % CAM_FOLLOW_ACTION_MAX;
            break;
        case PAGE_CAM_FOLLOW_DIST:
            {
                f32 dist = CamFollow_GetDist(gpDbgDataCamFollow->type);

                if (Inp_AxisPos(gController[1], INP_AXIS_L1_L2) >= 128) {
                    delta = 20.0f;
                } else {
                    delta = 5.0f;
                }

                if (dist < 10000.0f - delta) {
                    dist += delta;
                } else {
                    dist = 10000.0f;
                }

                CamFollow_SetDist(gpDbgDataCamFollow->type, dist);
            }
            break;
        case PAGE_CAM_FOLLOW_HEIGHT:
            {
                f32 height = CamFollow_GetHeight(gpDbgDataCamFollow->type);

                if (Inp_AxisPos(gController[1], INP_AXIS_L1_L2) >= 128) {
                    delta = 20.0f;
                } else {
                    delta = 5.0f;
                }

                if (height < 1000.0f - delta) {
                    height += delta;
                } else {
                    height = 1000.0f;
                }

                CamFollow_SetHeight(gpDbgDataCamFollow->type, height);
            }
            break;
        case PAGE_CAM_FOLLOW_TARGET_OFFSET_Y:
            {
                sVec3 offset;

                Vec3_Copy(&offset, CamFollow_GetTargetOffset(gpDbgDataCamFollow->type));

                if (Inp_AxisPos(gController[1], INP_AXIS_L1_L2) >= 128) {
                    delta = 20.0f;
                } else {
                    delta = 5.0f;
                }

                if (offset.y < 1000.0f - delta) {
                    offset.y += delta;
                } else {
                    offset.y = 1000.0f;
                }

                CamFollow_SetTargetOffset(gpDbgDataCamFollow->type, &offset);
            }
            break;
        case PAGE_CAM_FOLLOW_PEER_DIST:
            if (gpDbgDataCamFollow->type == CAM_FOLLOW_ACTION_PEER) {
                f32 dist = CamFollow_GetPeerDist();

                if (Inp_AxisPos(gController[1], INP_AXIS_L1_L2) >= 128) {
                    delta = 20.0f;
                } else {
                    delta = 5.0f;
                }

                if (dist < 2000.0f - delta) {
                    dist += delta;
                } else {
                    dist = 2000.0f;
                }

                CamFollow_SetPeerDist(dist);
            }
            break;
        case PAGE_CAM_FOLLOW_VIEW_ROT:
            if (gpDbgDataCamFollow->type == CAM_FOLLOW_ACTION_COMBAT) {
                f32 rot = CamFollow_GetViewRot() * (360.0f / 65536.0f);

                if (Inp_AxisPos(gController[1], INP_AXIS_L1_L2) >= 128) {
                    delta = 15.0f;
                } else {
                    delta = 1.0f;
                }

                if (rot < 360.0f - delta) {
                    rot += delta;
                } else {
                    rot = 360.0f;
                }

                CamFollow_SetViewRot(DEG2ANGLE_65536(rot));
            }
            break;
        }
    }

    if (Inp_Pressed(gController[1], INP_BUTTON_LEFT)) {
        if (Inp_IsButtonHeld(gController[1], INP_BUTTON_LEFT)) {
            switch (gpMenuPage->currentOption) {
            case PAGE_CAM_FOLLOW_TYPE:
                if (gpDbgDataCamFollow->type > CAM_FOLLOW_ACTION_NORMAL) {
                    gpDbgDataCamFollow->type--;
                }
                break;
            case PAGE_CAM_FOLLOW_DIST:
                {
                    f32 dist = CamFollow_GetDist(gpDbgDataCamFollow->type);

                    if (Inp_AxisPos(gController[1], INP_AXIS_L1_L2) >= 128) {
                        delta = 20.0f;
                    } else {
                        delta = 5.0f;
                    }

                    if (dist >= delta + 100.0f) {
                        dist -= delta;
                    } else {
                        dist = 100.0f;
                    }

                    CamFollow_SetDist(gpDbgDataCamFollow->type, dist);
                }
                break;
            case PAGE_CAM_FOLLOW_HEIGHT:
                {
                    f32 height = CamFollow_GetHeight(gpDbgDataCamFollow->type);

                    if (Inp_AxisPos(gController[1], INP_AXIS_L1_L2) >= 128) {
                        delta = 20.0f;
                    } else {
                        delta = 5.0f;
                    }

                    if (height >= -1000.0f + delta) {
                        height -= delta;
                    } else {
                        height = -1000.0f;
                    }

                    CamFollow_SetHeight(gpDbgDataCamFollow->type, height);
                }
                break;
            case PAGE_CAM_FOLLOW_TARGET_OFFSET_Y:
                {
                    sVec3 offset;

                    Vec3_Copy(&offset, CamFollow_GetTargetOffset(gpDbgDataCamFollow->type));

                    if (Inp_AxisPos(gController[1], INP_AXIS_L1_L2) >= 128) {
                        delta = 20.0f;
                    } else {
                        delta = 5.0f;
                    }

                    if (offset.y >= -1000.0f + delta) {
                        offset.y -= delta;
                    } else {
                        offset.y = -1000.0f;
                    }

                    CamFollow_SetTargetOffset(gpDbgDataCamFollow->type, &offset);
                }
                break;
            case PAGE_CAM_FOLLOW_PEER_DIST:
                if (gpDbgDataCamFollow->type == CAM_FOLLOW_ACTION_PEER) {
                    f32 dist = CamFollow_GetPeerDist();

                    if (Inp_AxisPos(gController[1], INP_AXIS_L1_L2) >= 128) {
                        delta = 20.0f;
                    } else {
                        delta = 5.0f;
                    }

                    if (dist >= delta) {
                        dist -= delta;
                    } else {
                        dist = 0.0f;
                    }

                    CamFollow_SetPeerDist(dist);
                }
                break;
            case PAGE_CAM_FOLLOW_VIEW_ROT:
                if (gpDbgDataCamFollow->type == CAM_FOLLOW_ACTION_COMBAT) {
                    f32 rot = CamFollow_GetViewRot() * (360.0f / 65536.0f);

                    if (Inp_AxisPos(gController[1], INP_AXIS_L1_L2) >= 128) {
                        delta = 15.0f;
                    } else {
                        delta = 1.0f;
                    }

                    if (rot >= delta) {
                        rot -= delta;
                    } else {
                        rot = 0.0f;
                    }

                    CamFollow_SetViewRot(DEG2ANGLE_65536(rot));
                }
                break;
            }
        }
    } else if (Inp_Pressed(gController[1], INP_BUTTON_RIGHT)) {
        if (Inp_IsButtonHeld(gController[1], INP_BUTTON_RIGHT)) {
            switch (gpMenuPage->currentOption) {
            case PAGE_CAM_FOLLOW_TYPE:
                if (gpDbgDataCamFollow->type < CAM_FOLLOW_ACTION_MAX - 1) {
                    gpDbgDataCamFollow->type++;
                }
                break;
            case PAGE_CAM_FOLLOW_DIST:
                {
                    f32 dist = CamFollow_GetDist(gpDbgDataCamFollow->type);

                    if (Inp_AxisPos(gController[1], INP_AXIS_L1_L2) >= 128) {
                        delta = 20.0f;
                    } else {
                        delta = 5.0f;
                    }

                    if (dist < 10000.0f - delta) {
                        dist += delta;
                    } else {
                        dist = 10000.0f;
                    }

                    CamFollow_SetDist(gpDbgDataCamFollow->type, dist);
                }
                break;
            case PAGE_CAM_FOLLOW_HEIGHT:
                {
                    f32 height = CamFollow_GetHeight(gpDbgDataCamFollow->type);

                    if (Inp_AxisPos(gController[1], INP_AXIS_L1_L2) >= 128) {
                        delta = 20.0f;
                    } else {
                        delta = 5.0f;
                    }

                    if (height < 1000.0f - delta) {
                        height += delta;
                    } else {
                        height = 1000.0f;
                    }

                    CamFollow_SetHeight(gpDbgDataCamFollow->type, height);
                }
                break;
            case PAGE_CAM_FOLLOW_TARGET_OFFSET_Y:
                {
                    sVec3 offset;

                    Vec3_Copy(&offset, CamFollow_GetTargetOffset(gpDbgDataCamFollow->type));

                    if (Inp_AxisPos(gController[1], INP_AXIS_L1_L2) >= 128) {
                        delta = 20.0f;
                    } else {
                        delta = 5.0f;
                    }

                    if (offset.y < 1000.0f - delta) {
                        offset.y += delta;
                    } else {
                        offset.y = 1000.0f;
                    }

                    CamFollow_SetTargetOffset(gpDbgDataCamFollow->type, &offset);
                }
                break;
            case PAGE_CAM_FOLLOW_PEER_DIST:
                if (gpDbgDataCamFollow->type == CAM_FOLLOW_ACTION_PEER) {
                    f32 dist = CamFollow_GetPeerDist();

                    if (Inp_AxisPos(gController[1], INP_AXIS_L1_L2) >= 128) {
                        delta = 20.0f;
                    } else {
                        delta = 5.0f;
                    }

                    if (dist < 2000.0f - delta) {
                        dist += delta;
                    } else {
                        dist = 2000.0f;
                    }

                    CamFollow_SetPeerDist(dist);
                }
                break;
            case PAGE_CAM_FOLLOW_VIEW_ROT:
                if (gpDbgDataCamFollow->type == CAM_FOLLOW_ACTION_COMBAT) {
                    f32 rot = CamFollow_GetViewRot() * (360.0f / 65536.0f);

                    if (Inp_AxisPos(gController[1], INP_AXIS_L1_L2) >= 128) {
                        delta = 15.0f;
                    } else {
                        delta = 1.0f;
                    }

                    if (rot < 360.0f - delta) {
                        rot += delta;
                    } else {
                        rot = 360.0f;
                    }

                    CamFollow_SetViewRot(DEG2ANGLE_65536(rot));
                }
                break;
            }
        }
    }
}

/*
================
PageCamFollowDisplay

Writes the page from the height yPos on. Returns the height of the line behind it
================
*/
u32 PageCamFollowDisplay(u32 yPos)
{
    char tempStr[1024];
    char actionTypeStr[10][64] = {
        "Normal",
        "Wall",
        "Peer",
        "Ladder",
        "Hang",
        "Combat",
        "Pole",
        "Stairs Up",
        "Stairs Down",
        "Crouch"
    };

    sprintf(tempStr, "FOLLOW CAMERA:");
    Rdr_FntPrintf(180, yPos, tempStr);
    yPos += 26;

    sprintf(tempStr, "Action Type: %s", actionTypeStr[gpDbgDataCamFollow->type]);
    Rdr_FntPrintf(200, yPos, tempStr);
    yPos += 26;

    sprintf(tempStr, "Distance: %.3f", CamFollow_GetDist(gpDbgDataCamFollow->type));
    Rdr_FntPrintf(200, yPos, tempStr);
    yPos += 26;

    sprintf(tempStr, "Height: %.3f", CamFollow_GetHeight(gpDbgDataCamFollow->type));
    Rdr_FntPrintf(200, yPos, tempStr);
    yPos += 26;

    sprintf(tempStr, "Target Offset Y: %.3f", CamFollow_GetTargetOffset(gpDbgDataCamFollow->type)->y);
    Rdr_FntPrintf(200, yPos, tempStr);
    yPos += 26;

    if (gpDbgDataCamFollow->type == CAM_FOLLOW_ACTION_PEER) {
        sprintf(tempStr, "Peer Distance: %.3f", CamFollow_GetPeerDist());
        Rdr_FntPrintf(200, yPos, tempStr);
        yPos += 26;
    } else {
        sprintf(tempStr, "Peer Distance: N/A");
        Rdr_FntPrintf(200, yPos, tempStr);
        yPos += 26;
    }

    if (gpDbgDataCamFollow->type == CAM_FOLLOW_ACTION_COMBAT) {
        sprintf(tempStr, "View Rotation: %.1f", CamFollow_GetViewRot() * (360.0f / 65536.0f));
        Rdr_FntPrintf(200, yPos, tempStr);
        yPos += 26;
    } else {
        sprintf(tempStr, "View Rotation: N/A");
        Rdr_FntPrintf(200, yPos, tempStr);
        yPos += 26;
    }

    return yPos;
}
