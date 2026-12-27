// Cutscene_ProcessCamera (Arden/game/Cutscene/src/cutscenecamera.c, 2332 bytes): 4 of 583 instructions differ, only by the division
//
// OPEN: only the division. `framedelta = ... / framedif;` stands in front of `if (!transition)` (16F3E4): the original has `div.s`, then `bnel`
// with the first load of the other arm in its slot; ours has `bnez` with the `div.s` in its slot. The source is taken for right: NOTES.md,
// "The division". The same source without the transition matches (Cutscene_ProcessHelper, Cutscene_ProcessMovingLight).
/*
================
Cutscene_ProcessCamera

Sets the camera for a frame of the cutscene. Position, turn and field of view lie between those of the two entries around the frame.
Returns FALSE while the camera is off
================
*/
s32 Cutscene_ProcessCamera(f32 frame, sCutsceneCameraHeader *pCameraHeader)
{
    sVec3 interPos;
    sQtn interQtn;
    sMat33 interMat;
    sMat33 mat1;
    sMat33 mat2;
    sCutsceneKeyFrameData *pKeyData;
    sCutsceneCameraData *pCameraDataA;
    sCutsceneCameraData *pCameraDataB;
    sCutsceneAnimData *pAnimDataA;
    sCutsceneAnimData *pAnimDataB;
    s32 lookahead;
    s32 transition = 0;
    f32 framedelta;
    f32 framedif;
    f32 fov;

    if (pCameraHeader->curKey < pCameraHeader->numKeys) {
        lookahead = pCameraHeader->curKey;
        while (lookahead < pCameraHeader->numKeys) {
            pKeyData = (sCutsceneKeyFrameData *) ((u8 *) (pCameraHeader + 1) + lookahead * sizeof(sCutsceneKeyFrameData));
            if (pKeyData->frame <= frame) {
                lookahead++;
            } else {
                lookahead--;
                break;
            }
        }
        pCameraHeader->curKey = lookahead;
        if (pCameraHeader->curKey >= pCameraHeader->numKeys) {
            pKeyData = (sCutsceneKeyFrameData *) ((u8 *) (pCameraHeader + 1) + (pCameraHeader->numKeys - 1) * sizeof(sCutsceneKeyFrameData));
        } else {
            pKeyData = (sCutsceneKeyFrameData *) ((u8 *) (pCameraHeader + 1) + lookahead * sizeof(sCutsceneKeyFrameData));
        }
    } else {
        pKeyData = (sCutsceneKeyFrameData *) ((u8 *) (pCameraHeader + 1) + (pCameraHeader->numKeys - 1) * sizeof(sCutsceneKeyFrameData));
    }

    if (!pKeyData->visOnOff) {
        return FALSE;
    }

    if (pCameraHeader->curData < pCameraHeader->numDatas - 1) {
        lookahead = pCameraHeader->curData;
        while (lookahead < pCameraHeader->numDatas - 1) {
            pCameraDataA = (sCutsceneCameraData *) ((u8 *) (pCameraHeader + 1) + pCameraHeader->numKeys * sizeof(sCutsceneKeyFrameData)
                    + lookahead * sizeof(sCutsceneCameraData));
            if (pCameraDataA->frame <= frame) {
                lookahead++;
            } else {
                lookahead--;
                break;
            }
        }
        pCameraHeader->curData = lookahead;
        if (pCameraHeader->curData >= pCameraHeader->numDatas - 1) {
            pCameraDataA = (sCutsceneCameraData *) ((u8 *) (pCameraHeader + 1) + pCameraHeader->numKeys * sizeof(sCutsceneKeyFrameData)
                    + (pCameraHeader->numDatas - 1) * sizeof(sCutsceneCameraData));
            fov = pCameraDataA->fieldOfView;
        } else {
            pCameraDataA = (sCutsceneCameraData *) ((u8 *) (pCameraHeader + 1) + pCameraHeader->numKeys * sizeof(sCutsceneKeyFrameData)
                    + lookahead * sizeof(sCutsceneCameraData));
            pCameraDataB = pCameraDataA + 1;
            // a transition counts only in the last frame before the next entry
            transition = pCameraDataB->transition;
            if (pCameraDataB->frame - frame > 1.0f) {
                transition = 0;
            }
            framedif = pCameraDataB->frame - pCameraDataA->frame;
            if (framedif == 0.0f) {
                framedif = 1.0f;
            }
            framedelta = (frame - pCameraDataA->frame) / framedif;
            fov = pCameraDataA->fieldOfView + (pCameraDataB->fieldOfView - pCameraDataA->fieldOfView) * framedelta;
        }
    } else {
        pCameraDataA = (sCutsceneCameraData *) ((u8 *) (pCameraHeader + 1) + pCameraHeader->numKeys * sizeof(sCutsceneKeyFrameData)
                + (pCameraHeader->numDatas - 1) * sizeof(sCutsceneCameraData));
        fov = pCameraDataA->fieldOfView;
    }

    if (pCameraHeader->curFrame < pCameraHeader->numFrames - 1) {
        lookahead = pCameraHeader->curFrame;
        while (lookahead < pCameraHeader->numFrames - 1) {
            pAnimDataA = (sCutsceneAnimData *) ((u8 *) (pCameraHeader + 1) + pCameraHeader->numKeys * sizeof(sCutsceneKeyFrameData)
                    + pCameraHeader->numDatas * sizeof(sCutsceneCameraData) + lookahead * sizeof(sCutsceneAnimData));
            if (pAnimDataA->frame <= frame) {
                lookahead++;
            } else {
                lookahead--;
                break;
            }
        }
        pCameraHeader->curFrame = lookahead;
        if (pCameraHeader->curFrame >= pCameraHeader->numFrames - 1) {
            pAnimDataA = (sCutsceneAnimData *) ((u8 *) (pCameraHeader + 1) + pCameraHeader->numKeys * sizeof(sCutsceneKeyFrameData)
                    + pCameraHeader->numDatas * sizeof(sCutsceneCameraData) + (pCameraHeader->numFrames - 1) * sizeof(sCutsceneAnimData));
            interPos.x = pAnimDataA->pos.x;
            interPos.y = pAnimDataA->pos.y;
            interPos.z = pAnimDataA->pos.z;
            Mat33_SetIdentity(&interMat);
            Qtn_ToMat(&interMat, &pAnimDataA->qtn);
        } else {
            pAnimDataA = (sCutsceneAnimData *) ((u8 *) (pCameraHeader + 1) + pCameraHeader->numKeys * sizeof(sCutsceneKeyFrameData)
                    + pCameraHeader->numDatas * sizeof(sCutsceneCameraData) + lookahead * sizeof(sCutsceneAnimData));
            pAnimDataB = pAnimDataA + 1;
            framedif = pAnimDataB->frame - pAnimDataA->frame;
            if (framedif == 0.0f) {
                framedif = 1.0f;
            }
            framedelta = (frame - pAnimDataA->frame) / framedif;
            if (!transition) {
                interPos.x = pAnimDataA->pos.x + (pAnimDataB->pos.x - pAnimDataA->pos.x) * framedelta;
                interPos.y = pAnimDataA->pos.y + (pAnimDataB->pos.y - pAnimDataA->pos.y) * framedelta;
                interPos.z = pAnimDataA->pos.z + (pAnimDataB->pos.z - pAnimDataA->pos.z) * framedelta;
                Mat33_SetIdentity(&interMat);
                Qtn_Slerp(&interQtn, &pAnimDataA->qtn, &pAnimDataB->qtn, framedelta);
                Qtn_ToMat(&interMat, &interQtn);
            } else {
                interPos.x = pAnimDataA->pos.x;
                interPos.y = pAnimDataA->pos.y;
                interPos.z = pAnimDataA->pos.z;
                Mat33_SetIdentity(&interMat);
                Qtn_ToMat(&interMat, &pAnimDataA->qtn);
            }
        }
    } else {
        pAnimDataA = (sCutsceneAnimData *) ((u8 *) (pCameraHeader + 1) + pCameraHeader->numKeys * sizeof(sCutsceneKeyFrameData)
                + pCameraHeader->numDatas * sizeof(sCutsceneCameraData) + (pCameraHeader->numFrames - 1) * sizeof(sCutsceneAnimData));
        interPos.x = pAnimDataA->pos.x;
        interPos.y = pAnimDataA->pos.y;
        interPos.z = pAnimDataA->pos.z;
        Mat33_SetIdentity(&interMat);
        Qtn_ToMat(&interMat, &pAnimDataA->qtn);
    }

    // the data's camera looks along the other direction of x and y
    Mat33_Copy(&mat1, &interMat);
    Mat33_Set(&mat2, -1.0f, 0.0f, 0.0f, 0.0f, -1.0f, 0.0f, 0.0f, 0.0f, 1.0f);
    Mat33_Mul(&interMat, &mat2, &mat1);

    if (fov == 0.0f) {
        fov = 50.0f;
    }
    Cam_SetCutsceneFrame(fov, &interMat, &interPos);

    return TRUE;
}
