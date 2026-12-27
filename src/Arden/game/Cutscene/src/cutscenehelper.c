// cutscenehelper.c -- the helpers of a cutscene, which are only shown as wireframes

#include "common.h"
#include "Core/game/maths/inc/ps2_vecmat.h"
#include "Core/game/maths/inc/ps2_qtn.h"

/*
================
Cutscene_InitHelper

Returns 1: a helper doesn't make the cutscene longer
================
*/
f32 Cutscene_InitHelper(sCutsceneHelperHeader *pHelperHeader)
{
    pHelperHeader->curKey = 0;
    pHelperHeader->curFrame = 0;
    return 1.0f;
}

/*
================
Cutscene_DeInitHelper
================
*/
s32 Cutscene_DeInitHelper(sCutsceneHelperHeader *pHelperHeader)
{
    return TRUE;
}

/*
================
Cutscene_ProcessHelper

Draws a helper of the cutscene as a red camera. Its place and turn lie between those of the two entries around the frame.
Returns FALSE while the helper is off
================
*/
s32 Cutscene_ProcessHelper(f32 frame, sCutsceneHelperHeader *pHelperHeader)
{
    sRdrRGBA red = { 255, 0, 0, 255 };
    sVec3 interPos;
    sQtn interQtn;
    sMat33 interMat;
    sMat33 mat1;
    sMat33 mat2;
    sCutsceneKeyFrameData *pKeyData;
    sCutsceneAnimData *pAnimDataA;
    sCutsceneAnimData *pAnimDataB;
    f32 framedelta;
    f32 framedif;
    s32 lookahead;

    if (pHelperHeader->curKey < pHelperHeader->numKeys) {
        lookahead = pHelperHeader->curKey;
        while (lookahead < pHelperHeader->numKeys) {
            pKeyData = (sCutsceneKeyFrameData *) ((u8 *) (pHelperHeader + 1) + lookahead * sizeof(sCutsceneKeyFrameData));
            if (pKeyData->frame <= frame) {
                lookahead++;
            } else {
                lookahead--;
                break;
            }
        }
        pHelperHeader->curKey = lookahead;
        if (pHelperHeader->curKey >= pHelperHeader->numKeys) {
            pKeyData = (sCutsceneKeyFrameData *) ((u8 *) (pHelperHeader + 1) + (pHelperHeader->numKeys - 1) * sizeof(sCutsceneKeyFrameData));
        } else {
            pKeyData = (sCutsceneKeyFrameData *) ((u8 *) (pHelperHeader + 1) + lookahead * sizeof(sCutsceneKeyFrameData));
        }
    } else {
        pKeyData = (sCutsceneKeyFrameData *) ((u8 *) (pHelperHeader + 1) + (pHelperHeader->numKeys - 1) * sizeof(sCutsceneKeyFrameData));
    }

    if (!pKeyData->visOnOff) {
        return FALSE;
    }

    if (pHelperHeader->curFrame < pHelperHeader->numFrames - 1) {
        lookahead = pHelperHeader->curFrame;
        while (lookahead < pHelperHeader->numFrames - 1) {
            pAnimDataA = (sCutsceneAnimData *) ((u8 *) (pHelperHeader + 1) + pHelperHeader->numKeys * sizeof(sCutsceneKeyFrameData)
                    + lookahead * sizeof(sCutsceneAnimData));
            if (pAnimDataA->frame <= frame) {
                lookahead++;
            } else {
                lookahead--;
                break;
            }
        }
        pHelperHeader->curFrame = lookahead;
        if (pHelperHeader->curFrame >= pHelperHeader->numFrames - 1) {
            pAnimDataA = (sCutsceneAnimData *) ((u8 *) (pHelperHeader + 1) + pHelperHeader->numKeys * sizeof(sCutsceneKeyFrameData)
                    + (pHelperHeader->numFrames - 1) * sizeof(sCutsceneAnimData));
            interPos.x = pAnimDataA->pos.x;
            interPos.y = pAnimDataA->pos.y;
            interPos.z = pAnimDataA->pos.z;
            Mat33_SetIdentity(&interMat);
            Qtn_ToMat(&interMat, &pAnimDataA->qtn);
        } else {
            pAnimDataA = (sCutsceneAnimData *) ((u8 *) (pHelperHeader + 1) + pHelperHeader->numKeys * sizeof(sCutsceneKeyFrameData)
                    + lookahead * sizeof(sCutsceneAnimData));
            pAnimDataB = pAnimDataA + 1;
            framedif = pAnimDataB->frame - pAnimDataA->frame;
            if (framedif == 0.0f) {
                framedif = 1.0f;
            }
            framedelta = (frame - pAnimDataA->frame) / framedif;
            interPos.x = pAnimDataA->pos.x + (pAnimDataB->pos.x - pAnimDataA->pos.x) * framedelta;
            interPos.y = pAnimDataA->pos.y + (pAnimDataB->pos.y - pAnimDataA->pos.y) * framedelta;
            interPos.z = pAnimDataA->pos.z + (pAnimDataB->pos.z - pAnimDataA->pos.z) * framedelta;
            Mat33_SetIdentity(&interMat);
            Qtn_Slerp(&interQtn, &pAnimDataA->qtn, &pAnimDataB->qtn, framedelta);
            Qtn_ToMat(&interMat, &interQtn);
        }
    } else {
        pAnimDataA = (sCutsceneAnimData *) ((u8 *) (pHelperHeader + 1) + pHelperHeader->numKeys * sizeof(sCutsceneKeyFrameData)
                + (pHelperHeader->numFrames - 1) * sizeof(sCutsceneAnimData));
        interPos.x = pAnimDataA->pos.x;
        interPos.y = pAnimDataA->pos.y;
        interPos.z = pAnimDataA->pos.z;
        Mat33_SetIdentity(&interMat);
        Qtn_ToMat(&interMat, &pAnimDataA->qtn);
    }

    Mat33_Copy(&mat1, &interMat);
    Mat33_Set(&mat2, -1.0f, 0.0f, 0.0f, 0.0f, -1.0f, 0.0f, 0.0f, 0.0f, -1.0f);
    Mat33_Mul(&interMat, &mat2, &mat1);
    Dbg_DrawCamera(&interPos, &interMat, &red);

    return TRUE;
}
