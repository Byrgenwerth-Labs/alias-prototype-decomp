// cutscenelighting.c -- the lights of a cutscene, which are only shown as wireframes

#include "common.h"
#include "Core/game/maths/inc/ps2_qtn.h"
#include "Core/game/maths/inc/ps2_vecmat.h"

/*
================
Cutscene_InitStaticLight

A light that doesn't move has no length: returns 1
================
*/
f32 Cutscene_InitStaticLight(sObjOldLight *pStaticLight)
{
    return 1.0f;
}

/*
================
Cutscene_DeInitStaticLight
================
*/
s32 Cutscene_DeInitStaticLight(sObjOldLight *pStaticLight)
{
    return TRUE;
}

/*
================
Cutscene_ProcessStaticLight

Shows the light as a sphere of its colour
================
*/
s32 Cutscene_ProcessStaticLight(f32 frame, sObjOldLight *pStaticLight)
{
    sRdrRGBA yellow = { 230, 230, 0, 255 };

    yellow.r = pStaticLight->r;
    yellow.g = pStaticLight->g;
    yellow.b = pStaticLight->b;
    yellow.a = pStaticLight->a;
    Dbg_DrawSphere(&pStaticLight->pos, &pStaticLight->mat, 30.0f, &yellow, FALSE);

    return TRUE;
}

/*
================
Cutscene_InitMovingLight

Returns the last frame of the light's data
================
*/
f32 Cutscene_InitMovingLight(sCutsceneMovingLightHeader *pMovingLightHeader)
{
    sCutsceneKeyFrameData *pKeyData;
    sCutsceneAnimData *pAnimData;
    sCutsceneMovingLightData *pLightData;
    f32 ret;
    f32 ret2;

    pMovingLightHeader->curKey = 0;
    pMovingLightHeader->curData = 0;
    pMovingLightHeader->curFrame = 0;

    pKeyData = (sCutsceneKeyFrameData *) ((u8 *) (pMovingLightHeader + 1)
            + (pMovingLightHeader->numKeys - 1) * sizeof(sCutsceneKeyFrameData));
    ret = pKeyData->frame;

    pLightData = (sCutsceneMovingLightData *) ((u8 *) (pMovingLightHeader + 1)
            + pMovingLightHeader->numKeys * sizeof(sCutsceneKeyFrameData)
            + (pMovingLightHeader->numDatas - 1) * sizeof(sCutsceneMovingLightData));
    ret2 = pLightData->frame;
    if (ret < ret2) {
        ret = ret2;
    }

    pAnimData = (sCutsceneAnimData *) ((u8 *) (pMovingLightHeader + 1)
            + pMovingLightHeader->numKeys * sizeof(sCutsceneKeyFrameData)
            + pMovingLightHeader->numDatas * sizeof(sCutsceneMovingLightData)
            + (pMovingLightHeader->numFrames - 1) * sizeof(sCutsceneAnimData));
    ret2 = pAnimData->frame;
    if (ret < ret2) {
        ret = ret2;
    }

    return ret;
}

/*
================
Cutscene_DeInitMovingLight
================
*/
s32 Cutscene_DeInitMovingLight(sCutsceneMovingLightHeader *pMovingLightHeader)
{
    return TRUE;
}

/*
================
Cutscene_ProcessMovingLight

Draws a light of the cutscene as a sphere of its colour. Colour, place and turn lie between those of the two entries around the frame.
Returns FALSE while the light is off
================
*/
s32 Cutscene_ProcessMovingLight(f32 frame, sCutsceneMovingLightHeader *pMovingLightHeader)
{
    sRdrRGBA yellow = { 230, 230, 0, 255 };
    sVec3 interPos;
    sQtn interQtn;
    sMat33 interMat;
    sMat33 mat1;
    sMat33 mat2;
    sCutsceneKeyFrameData *pKeyData;
    sCutsceneMovingLightData *pLightDataA;
    sCutsceneMovingLightData *pLightDataB;
    sCutsceneAnimData *pAnimDataA;
    sCutsceneAnimData *pAnimDataB;
    s32 lookahead;
    f32 framedelta;
    f32 framedif;
    f32 interIntens;

    if (pMovingLightHeader->curKey < pMovingLightHeader->numKeys) {
        lookahead = pMovingLightHeader->curKey;
        while (lookahead < pMovingLightHeader->numKeys) {
            pKeyData = (sCutsceneKeyFrameData *) ((u8 *) (pMovingLightHeader + 1) + lookahead * sizeof(sCutsceneKeyFrameData));
            if (pKeyData->frame <= frame) {
                lookahead++;
            } else {
                lookahead--;
                break;
            }
        }
        pMovingLightHeader->curKey = lookahead;
        if (pMovingLightHeader->curKey >= pMovingLightHeader->numKeys) {
            pKeyData = (sCutsceneKeyFrameData *) ((u8 *) (pMovingLightHeader + 1)
                    + (pMovingLightHeader->numKeys - 1) * sizeof(sCutsceneKeyFrameData));
        } else {
            pKeyData = (sCutsceneKeyFrameData *) ((u8 *) (pMovingLightHeader + 1) + lookahead * sizeof(sCutsceneKeyFrameData));
        }
    } else {
        pKeyData = (sCutsceneKeyFrameData *) ((u8 *) (pMovingLightHeader + 1) + (pMovingLightHeader->numKeys - 1) * sizeof(sCutsceneKeyFrameData));
    }

    if (!pKeyData->visOnOff) {
        return FALSE;
    }

    if (pMovingLightHeader->curData < pMovingLightHeader->numDatas - 1) {
        lookahead = pMovingLightHeader->curData;
        while (lookahead < pMovingLightHeader->numDatas - 1) {
            pLightDataA = (sCutsceneMovingLightData *) ((u8 *) (pMovingLightHeader + 1) + pMovingLightHeader->numKeys * sizeof(sCutsceneKeyFrameData)
                    + lookahead * sizeof(sCutsceneMovingLightData));
            if (pLightDataA->frame <= frame) {
                lookahead++;
            } else {
                lookahead--;
                break;
            }
        }
        pMovingLightHeader->curData = lookahead;
        if (pMovingLightHeader->curData >= pMovingLightHeader->numDatas - 1) {
            pLightDataA = (sCutsceneMovingLightData *) ((u8 *) (pMovingLightHeader + 1) + pMovingLightHeader->numKeys * sizeof(sCutsceneKeyFrameData)
                    + (pMovingLightHeader->numDatas - 1) * sizeof(sCutsceneMovingLightData));
            yellow.r = pLightDataA->colour.r * pLightDataA->multiplier * 255.0f;
            yellow.g = pLightDataA->colour.g * pLightDataA->multiplier * 255.0f;
            yellow.b = pLightDataA->colour.b * pLightDataA->multiplier * 255.0f;
            yellow.a = 255;
        } else {
            pLightDataA = (sCutsceneMovingLightData *) ((u8 *) (pMovingLightHeader + 1) + pMovingLightHeader->numKeys * sizeof(sCutsceneKeyFrameData)
                    + lookahead * sizeof(sCutsceneMovingLightData));
            pLightDataB = pLightDataA + 1;
            framedif = pLightDataB->frame - pLightDataA->frame;
            if (framedif == 0.0f) {
                framedif = 1.0f;
            }
            framedelta = (frame - pLightDataA->frame) / framedif;
            interIntens = pLightDataA->multiplier + (pLightDataB->multiplier - pLightDataA->multiplier) * framedelta;
            yellow.r = interIntens * 255.0f * (pLightDataA->colour.r + (pLightDataB->colour.r - pLightDataA->colour.r) * framedelta);
            yellow.g = interIntens * 255.0f * (pLightDataA->colour.g + (pLightDataB->colour.g - pLightDataA->colour.g) * framedelta);
            yellow.b = interIntens * 255.0f * (pLightDataA->colour.b + (pLightDataB->colour.b - pLightDataA->colour.b) * framedelta);
            yellow.a = 255;
        }
    } else {
        pLightDataA = (sCutsceneMovingLightData *) ((u8 *) (pMovingLightHeader + 1) + pMovingLightHeader->numKeys * sizeof(sCutsceneKeyFrameData)
                + (pMovingLightHeader->numDatas - 1) * sizeof(sCutsceneMovingLightData));
        yellow.r = pLightDataA->colour.r * pLightDataA->multiplier * 255.0f;
        yellow.g = pLightDataA->colour.g * pLightDataA->multiplier * 255.0f;
        yellow.b = pLightDataA->colour.b * pLightDataA->multiplier * 255.0f;
        yellow.a = 255;
    }

    if (pMovingLightHeader->curFrame < pMovingLightHeader->numFrames - 1) {
        lookahead = pMovingLightHeader->curFrame;
        while (lookahead < pMovingLightHeader->numFrames - 1) {
            pAnimDataA = (sCutsceneAnimData *) ((u8 *) (pMovingLightHeader + 1) + pMovingLightHeader->numKeys * sizeof(sCutsceneKeyFrameData)
                    + pMovingLightHeader->numDatas * sizeof(sCutsceneMovingLightData) + lookahead * sizeof(sCutsceneAnimData));
            if (pAnimDataA->frame <= frame) {
                lookahead++;
            } else {
                lookahead--;
                break;
            }
        }
        pMovingLightHeader->curFrame = lookahead;
        if (pMovingLightHeader->curFrame >= pMovingLightHeader->numFrames - 1) {
            pAnimDataA = (sCutsceneAnimData *) ((u8 *) (pMovingLightHeader + 1) + pMovingLightHeader->numKeys * sizeof(sCutsceneKeyFrameData)
                    + pMovingLightHeader->numDatas * sizeof(sCutsceneMovingLightData)
                            + (pMovingLightHeader->numFrames - 1) * sizeof(sCutsceneAnimData));
            interPos.x = pAnimDataA->pos.x;
            interPos.y = pAnimDataA->pos.y;
            interPos.z = pAnimDataA->pos.z;
            Mat33_SetIdentity(&interMat);
            Qtn_ToMat(&interMat, &pAnimDataA->qtn);
        } else {
            pAnimDataA = (sCutsceneAnimData *) ((u8 *) (pMovingLightHeader + 1) + pMovingLightHeader->numKeys * sizeof(sCutsceneKeyFrameData)
                    + pMovingLightHeader->numDatas * sizeof(sCutsceneMovingLightData) + lookahead * sizeof(sCutsceneAnimData));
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
        pAnimDataA = (sCutsceneAnimData *) ((u8 *) (pMovingLightHeader + 1) + pMovingLightHeader->numKeys * sizeof(sCutsceneKeyFrameData)
                + pMovingLightHeader->numDatas * sizeof(sCutsceneMovingLightData) + (pMovingLightHeader->numFrames - 1) * sizeof(sCutsceneAnimData));
        interPos.x = pAnimDataA->pos.x;
        interPos.y = pAnimDataA->pos.y;
        interPos.z = pAnimDataA->pos.z;
        Mat33_SetIdentity(&interMat);
        Qtn_ToMat(&interMat, &pAnimDataA->qtn);
    }

    Mat33_Copy(&mat1, &interMat);
    Mat33_Set(&mat2, -1.0f, 0.0f, 0.0f, 0.0f, -1.0f, 0.0f, 0.0f, 0.0f, -1.0f);
    Mat33_Mul(&interMat, &mat1, &mat2);
    Dbg_DrawSphere(&interPos, &interMat, 30.0f, &yellow, FALSE);

    return TRUE;
}
