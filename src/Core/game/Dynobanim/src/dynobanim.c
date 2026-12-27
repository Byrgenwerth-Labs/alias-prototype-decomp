// dynobanim.c -- animated objects without a skeleton, such as doors, and drawing them

#include "common.h"
#include "Core/game/maths/inc/ps2_vecmat.h"
#include "Core/game/maths/inc/ps2_qtn.h"
#include "Arden/game/BCWorld/inc/bcworld.h"

/*
================
DynobAnim_Init
================
*/
void DynobAnim_Init(sDynobAnimCtrl *pCtrl)
{
    memset(pCtrl, 0, sizeof(sDynobAnimCtrl));
}

/*
================
DynobAnim_InstallMesh
================
*/
void DynobAnim_InstallMesh(sDynobAnimCtrl *pCtrl, sDynobAnimMesh *pDynobMesh)
{
    pCtrl->pShapeData = pDynobMesh;
}

/*
================
DynobAnim_InstallAnim
================
*/
void DynobAnim_InstallAnim(sDynobAnimCtrl *pCtrl, sDynobAnim *pAnim)
{
    pCtrl->pAnim = pAnim;
}

/*
================
DynobAnim_OutputGameFrame

Where an object stands at a time of its animation. The time is in the unit of the animation's own frame numbers and may lie between two of them. If
they aren't NULL, pQtnAdjust or else pMatAdjust turns the whole animation, and pPos moves it
================
*/
void DynobAnim_OutputGameFrame(sDynobAnimOutput *pOutput, sDynobAnimCtrl *pCtrl, f32 time, sVec3 *pPos, sQtn *pQtnAdjust, sMat33 *pMatAdjust)
{
    sDynobAnimData *pAnimDataA, *pAnimDataB;
    f32 framedelta, framedif;
    s32 lookahead;
    sQtn interQtn, interQtn2;
    sMat33 interMat;
    sVec3 dynobWorkingPos;

    if (!pOutput) {
        return;
    }
    if (!pCtrl) {
        return;
    }

    if (time < 0.0f) {
        time = 0.0f;
    }

    if (pCtrl->oldTime <= time) {
        // nothing under this test in the release: the search goes on from the frame of the last call
    } else {
        pCtrl->curFrame = 0;
    }

    if (pCtrl->curFrame < pCtrl->pAnim->numFrames - 1) {
        lookahead = pCtrl->curFrame;
        while (lookahead < pCtrl->pAnim->numFrames - 1) {
            pAnimDataA = (sDynobAnimData *) ((char *) (pCtrl->pAnim + 1) + lookahead * sizeof(sDynobAnimData));
            if (pAnimDataA->frame <= time) {
                lookahead++;
            } else {
                lookahead--;
                break;
            }
        }
        pCtrl->curFrame = lookahead;

        if (pCtrl->curFrame >= pCtrl->pAnim->numFrames - 1) {
            pAnimDataA = (sDynobAnimData *) ((char *) (pCtrl->pAnim + 1) + (pCtrl->pAnim->numFrames - 1) * sizeof(sDynobAnimData));

            pOutput->pos.x = pAnimDataA->pos.x;
            pOutput->pos.y = pAnimDataA->pos.y;
            pOutput->pos.z = pAnimDataA->pos.z;
            Mat33_SetIdentity(&pOutput->mat);

            if (pQtnAdjust) {
                Qtn_ToMat(&interMat, pQtnAdjust);
                Vec3_MulMat(&dynobWorkingPos, &pOutput->pos, &interMat);
                pOutput->pos = dynobWorkingPos;
                Qtn_Mult(&interQtn2, &pAnimDataA->qtn, pQtnAdjust);
                Qtn_ToMat(&pOutput->mat, &interQtn2);
            } else if (pMatAdjust) {
                Vec3_MulMat(&dynobWorkingPos, &pOutput->pos, pMatAdjust);
                pOutput->pos = dynobWorkingPos;
                Qtn_ToMat(&interMat, &pAnimDataA->qtn);
                Mat33_Mul(&pOutput->mat, &interMat, pMatAdjust);
            } else {
                Qtn_ToMat(&pOutput->mat, &pAnimDataA->qtn);
            }

            if (pPos) {
                pOutput->pos.x += pPos->x;
                pOutput->pos.y += pPos->y;
                pOutput->pos.z += pPos->z;
            }
        } else {
            pAnimDataA = (sDynobAnimData *) ((char *) (pCtrl->pAnim + 1) + pCtrl->curFrame * sizeof(sDynobAnimData));
            pAnimDataB = (sDynobAnimData *) ((char *) (pCtrl->pAnim + 1) + (pCtrl->curFrame + 1) * sizeof(sDynobAnimData));

            framedif = pAnimDataB->frame - pAnimDataA->frame;
            if (framedif == 0.0f) {
                framedif = 1.0f;
            }
            framedelta = (time - pAnimDataA->frame) / framedif;

            pOutput->pos.x = pAnimDataA->pos.x + (pAnimDataB->pos.x - pAnimDataA->pos.x) * framedelta;
            pOutput->pos.y = pAnimDataA->pos.y + (pAnimDataB->pos.y - pAnimDataA->pos.y) * framedelta;
            pOutput->pos.z = pAnimDataA->pos.z + (pAnimDataB->pos.z - pAnimDataA->pos.z) * framedelta;
            Mat33_SetIdentity(&pOutput->mat);

            Qtn_Slerp(&interQtn, &pAnimDataA->qtn, &pAnimDataB->qtn, framedelta);

            if (pQtnAdjust) {
                Qtn_ToMat(&interMat, pQtnAdjust);
                Vec3_MulMat(&dynobWorkingPos, &pOutput->pos, &interMat);
                pOutput->pos = dynobWorkingPos;
                Qtn_Mult(&interQtn2, &interQtn, pQtnAdjust);
                Qtn_ToMat(&pOutput->mat, &interQtn2);
            } else if (pMatAdjust) {
                Vec3_MulMat(&dynobWorkingPos, &pOutput->pos, pMatAdjust);
                pOutput->pos = dynobWorkingPos;
                Qtn_ToMat(&interMat, &pAnimDataA->qtn);    // BUG: not interQtn, so the turn jumps from frame to frame
                Mat33_Mul(&pOutput->mat, &interMat, pMatAdjust);
            } else {
                Qtn_ToMat(&pOutput->mat, &pAnimDataA->qtn);    // BUG: the same
            }

            if (pPos) {
                pOutput->pos.x += pPos->x;
                pOutput->pos.y += pPos->y;
                pOutput->pos.z += pPos->z;
            }
        }
    } else {
        // it has ended
        pAnimDataA = (sDynobAnimData *) ((char *) (pCtrl->pAnim + 1) + (pCtrl->pAnim->numFrames - 1) * sizeof(sDynobAnimData));

        pOutput->pos.x = pAnimDataA->pos.x;
        pOutput->pos.y = pAnimDataA->pos.y;
        pOutput->pos.z = pAnimDataA->pos.z;
        Mat33_SetIdentity(&pOutput->mat);

        if (pQtnAdjust) {
            Qtn_ToMat(&interMat, pQtnAdjust);
            Vec3_MulMat(&dynobWorkingPos, &pOutput->pos, &interMat);
            pOutput->pos = dynobWorkingPos;
            Qtn_Mult(&interQtn2, &pAnimDataA->qtn, pQtnAdjust);
            Qtn_ToMat(&pOutput->mat, &interQtn2);
        } else if (pMatAdjust) {
            Vec3_MulMat(&dynobWorkingPos, &pOutput->pos, pMatAdjust);
            pOutput->pos = dynobWorkingPos;
            Qtn_ToMat(&interMat, &pAnimDataA->qtn);
            Mat33_Mul(&pOutput->mat, &interMat, pMatAdjust);
        } else {
            Qtn_ToMat(&pOutput->mat, &pAnimDataA->qtn);
        }

        if (pPos) {
            pOutput->pos.x += pPos->x;
            pOutput->pos.y += pPos->y;
            pOutput->pos.z += pPos->z;
        }
    }

    pCtrl->oldTime = time;
    pOutput->pShapeData = pCtrl->pShapeData;
}

/*
================
DynobAnim_OutputCutsceneFrame

The same for a cutscene, whose animations are made for their place in the world. An object without an animation stands at the origin
================
*/
void DynobAnim_OutputCutsceneFrame(sDynobAnimOutput *pOutput, sDynobAnimCtrl *pCtrl, f32 time)
{
    sDynobAnimData *pAnimDataA, *pAnimDataB;
    f32 framedelta, framedif;
    s32 lookahead;
    sQtn interQtn;
    sQtn interQtn2;    // unused in the original as well
    sMat33 interMat;    // unused in the original as well

    if (!pOutput) {
        return;
    }
    if (!pCtrl) {
        return;
    }

    if (time < 0.0f) {
        time = 0.0f;
    }

    if (pCtrl->pAnim) {
        if (pCtrl->oldTime <= time) {
            // nothing under this test in the release: the search goes on from the frame of the last call
        } else {
            pCtrl->curFrame = 0;
        }

        if (pCtrl->curFrame < pCtrl->pAnim->numFrames - 1) {
            lookahead = pCtrl->curFrame;
            while (lookahead < pCtrl->pAnim->numFrames - 1) {
                pAnimDataA = (sDynobAnimData *) ((char *) (pCtrl->pAnim + 1) + lookahead * sizeof(sDynobAnimData));
                if (pAnimDataA->frame <= time) {
                    lookahead++;
                } else {
                    lookahead--;
                    break;
                }
            }
            pCtrl->curFrame = lookahead;

            if (pCtrl->curFrame >= pCtrl->pAnim->numFrames - 1) {
                pAnimDataA = (sDynobAnimData *) ((char *) (pCtrl->pAnim + 1) + (pCtrl->pAnim->numFrames - 1) * sizeof(sDynobAnimData));
                Mat33_SetIdentity(&pOutput->mat);

                pOutput->pos.x = pAnimDataA->pos.x;
                pOutput->pos.y = pAnimDataA->pos.y;
                pOutput->pos.z = pAnimDataA->pos.z;
                Qtn_ToMat(&pOutput->mat, &pAnimDataA->qtn);
            } else {
                pAnimDataA = (sDynobAnimData *) ((char *) (pCtrl->pAnim + 1) + pCtrl->curFrame * sizeof(sDynobAnimData));
                pAnimDataB = (sDynobAnimData *) ((char *) (pCtrl->pAnim + 1) + (pCtrl->curFrame + 1) * sizeof(sDynobAnimData));

                framedif = pAnimDataB->frame - pAnimDataA->frame;
                if (framedif == 0.0f) {
                    framedif = 1.0f;
                }
                framedelta = (time - pAnimDataA->frame) / framedif;

                pOutput->pos.x = pAnimDataA->pos.x + (pAnimDataB->pos.x - pAnimDataA->pos.x) * framedelta;
                pOutput->pos.y = pAnimDataA->pos.y + (pAnimDataB->pos.y - pAnimDataA->pos.y) * framedelta;
                pOutput->pos.z = pAnimDataA->pos.z + (pAnimDataB->pos.z - pAnimDataA->pos.z) * framedelta;
                Mat33_SetIdentity(&pOutput->mat);

                Qtn_Slerp(&interQtn, &pAnimDataA->qtn, &pAnimDataB->qtn, framedelta);
                Qtn_ToMat(&pOutput->mat, &interQtn);
            }
        } else {
            pAnimDataA = (sDynobAnimData *) ((char *) (pCtrl->pAnim + 1) + (pCtrl->pAnim->numFrames - 1) * sizeof(sDynobAnimData));

            pOutput->pos.x = pAnimDataA->pos.x;
            pOutput->pos.y = pAnimDataA->pos.y;
            pOutput->pos.z = pAnimDataA->pos.z;
            Mat33_SetIdentity(&pOutput->mat);
            Qtn_ToMat(&pOutput->mat, &pAnimDataA->qtn);
        }
        pCtrl->oldTime = time;
    } else {
        pOutput->pos.x = 0.0f;
        pOutput->pos.y = 0.0f;
        pOutput->pos.z = 0.0f;
        Mat33_SetIdentity(&pOutput->mat);
    }

    pOutput->pShapeData = pCtrl->pShapeData;
}

/*
================
DynobAnim_OutputStandardFrame

The same for an object that has no animation: where pPos says, or at the origin, and turned by pQtnAdjust or else pMatAdjust. Each of the three may
be NULL
================
*/
void DynobAnim_OutputStandardFrame(sDynobAnimOutput *pOutput, sDynobAnimCtrl *pCtrl, sVec3 *pPos, sQtn *pQtnAdjust, sMat33 *pMatAdjust)
{
    if (!pOutput) {
        return;
    }
    if (!pCtrl) {
        return;
    }

    pOutput->pos.x = 0.0f;
    pOutput->pos.y = 0.0f;
    pOutput->pos.z = 0.0f;

    if (pPos) {
        pOutput->pos = *pPos;
    }
    Mat33_SetIdentity(&pOutput->mat);

    if (pQtnAdjust) {
        Qtn_ToMat(&pOutput->mat, pQtnAdjust);
    } else if (pMatAdjust) {
        pOutput->mat = *pMatAdjust;
    }
    pOutput->pShapeData = pCtrl->pShapeData;
}

/*
================
DynobAnim_Render

Draws an object where one of the three functions above has put it. pLightInfo gets the light of the room that the object is in; in a cutscene, where
there is no object, that of the first room. Without pLightInfo the light stays as it is
================
*/
void DynobAnim_Render(sDynobAnimOutput *pOutput, sRuntimeLightInfo *pLightInfo, sObjGame *pObj)
{
    u32 i;

    if (!pOutput) {
        return;
    }

    if (pLightInfo) {
        if (pObj && pObj->pCell) {
            Ptl_UpdateRuntimeLightInfo(&pOutput->pos, pObj->pCell, 3, pLightInfo);
            Ptl_SetRuntimeLighting(&pOutput->pos, &pOutput->mat, pLightInfo);
        } else {
            if (gCutscene.flags) {
                Ptl_UpdateRuntimeLightInfo(&pOutput->pos, (sCell *) ((char *) gpWorld->pCellData + gpWorld->pCellData[1]), 3, pLightInfo);
                Ptl_SetRuntimeLighting(&pOutput->pos, &pOutput->mat, pLightInfo);
            }
        }
    }

    for (i = 0; i < BCWorld_GetNumDynobShapes(pOutput->pShapeData); i++) {
        Rdr_ShapeRender(BCWorld_GetDynobShape(pOutput->pShapeData, i), &pOutput->mat, &pOutput->pos);
    }
}
