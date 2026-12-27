// cutscenedynobs.c -- static and animated objects in a cutscene, shown according to their visibility keys

#include "common.h"
#include "Core/game/maths/inc/ps2_vecmat.h"
#include "Arden/game/BCWorld/inc/bcworld.h"

/*
================
Cutscene_InitStaticMesh

Sets up a static cutscene object with its mesh and lighting, and returns the last frame of its visibility keys, or 0 if the mesh is missing
================
*/
f32 Cutscene_InitStaticMesh(sCutsceneDynMeshControl *pCStMC, sBCWorld *pWorld, sCutsceneMeshVisHeader *pStaticMeshHeader)
{
    sCutsceneKeyFrameData *pKeyData;
    f32 ret = 0.0f;
    s32 nummeshes = 0; // guess: the 0

    pStaticMeshHeader->curKey = 0;
    Ptl_InitRuntimeLightInfo(&pCStMC->animLightInfo);
    DynobAnim_Init(&pCStMC->animCtrl);

    if (!pWorld->pDynobData) {
        return ret;
    }

    nummeshes = BCWorld_GetNumDynobs(pWorld);

    if (pStaticMeshHeader->meshID >= nummeshes) {
        return ret;
    }

    DynobAnim_InstallMesh(&pCStMC->animCtrl, BCWorld_GetDynob(pWorld, pStaticMeshHeader->meshID));
    pKeyData = (sCutsceneKeyFrameData *) (pStaticMeshHeader + 1) + (pStaticMeshHeader->numKeys - 1);
    ret = pKeyData->frame;

    return ret;
}

/*
================
Cutscene_DeInitStaticMesh
================
*/
s32 Cutscene_DeInitStaticMesh(sCutsceneDynMeshControl *pCStMC, sCutsceneMeshVisHeader *pStaticMeshHeader)
{
    return TRUE;
}

/*
================
Cutscene_ProcessStaticMesh

Advances a static cutscene object to the given frame and draws it at its origin while visible
================
*/
s32 Cutscene_ProcessStaticMesh(f32 frame, sCutsceneDynMeshControl *pCStMC, sCutsceneMeshVisHeader *pStaticMeshHeader)
{
    sCutsceneKeyFrameData *pKeyData;
    s32 lookahead;

    if (pStaticMeshHeader->curKey < pStaticMeshHeader->numKeys) {
        lookahead = pStaticMeshHeader->curKey;
        while (lookahead < pStaticMeshHeader->numKeys) {
            pKeyData = (sCutsceneKeyFrameData *) (pStaticMeshHeader + 1) + lookahead;
            if (pKeyData->frame <= frame) {
                lookahead++;
            } else {
                lookahead--;
                break;
            }
        }
        pStaticMeshHeader->curKey = lookahead;

        if (pStaticMeshHeader->curKey >= pStaticMeshHeader->numKeys) {
            pKeyData = (sCutsceneKeyFrameData *) (pStaticMeshHeader + 1) + (pStaticMeshHeader->numKeys - 1);
        } else {
            pKeyData = (sCutsceneKeyFrameData *) (pStaticMeshHeader + 1) + pStaticMeshHeader->curKey;
        }
    } else {
        pKeyData = (sCutsceneKeyFrameData *) (pStaticMeshHeader + 1) + (pStaticMeshHeader->numKeys - 1);
    }

    if (pKeyData->visOnOff) {
        DynobAnim_OutputStandardFrame(&pCStMC->animOutput, &pCStMC->animCtrl, &pStaticMeshHeader->originPos, &pStaticMeshHeader->originQtn, NULL);
        DynobAnim_Render(&pCStMC->animOutput, &pCStMC->animLightInfo, NULL);
    }

    return TRUE;
}

/*
================
Cutscene_InitMovingMesh

Sets up an animated cutscene object with its mesh, animation and lighting, and returns the last frame of its visibility keys, or 0 if either is
missing
================
*/
f32 Cutscene_InitMovingMesh(sCutsceneDynMeshControl *pCMMC, sBCWorld *pWorld, sCutsceneMeshVisHeader *pMovingMeshHeader)
{
    sCutsceneKeyFrameData *pKeyData;
    f32 ret = 0.0f;
    s32 nummeshes;

    pMovingMeshHeader->curKey = 0;
    Ptl_InitRuntimeLightInfo(&pCMMC->animLightInfo);
    DynobAnim_Init(&pCMMC->animCtrl);

    if (!pWorld->pDynobData) {
        return ret;
    }

    nummeshes = BCWorld_GetNumDynobs(pWorld);

    if (pMovingMeshHeader->meshID >= nummeshes) {
        return ret;
    }

    DynobAnim_InstallMesh(&pCMMC->animCtrl, BCWorld_GetDynob(pWorld, pMovingMeshHeader->meshID));

    if (!pWorld->pDynobAnimData) {
        return ret;
    }

    nummeshes = BCWorld_GetNumDynobAnims(pWorld);

    if (pMovingMeshHeader->animID >= nummeshes) {
        return ret;
    }

    DynobAnim_InstallAnim(&pCMMC->animCtrl, BCWorld_GetDynobAnim(pWorld, pMovingMeshHeader->animID));
    pKeyData = (sCutsceneKeyFrameData *) (pMovingMeshHeader + 1) + (pMovingMeshHeader->numKeys - 1);
    ret = pKeyData->frame;

    return ret;
}

/*
================
Cutscene_DeInitMovingMesh
================
*/
s32 Cutscene_DeInitMovingMesh(sCutsceneDynMeshControl *pCMMC, sCutsceneMeshVisHeader *pMovingMeshHeader)
{
    return TRUE;
}

/*
================
Cutscene_ProcessMovingMesh

Advances an animated cutscene object to the given frame and draws it while visible
================
*/
s32 Cutscene_ProcessMovingMesh(f32 frame, sCutsceneDynMeshControl *pCMMC, sCutsceneMeshVisHeader *pMovingMeshHeader)
{
    sCutsceneKeyFrameData *pKeyData;
    s32 lookahead;

    if (pMovingMeshHeader->curKey < pMovingMeshHeader->numKeys) {
        lookahead = pMovingMeshHeader->curKey;
        while (lookahead < pMovingMeshHeader->numKeys) {
            pKeyData = (sCutsceneKeyFrameData *) (pMovingMeshHeader + 1) + lookahead;
            if (pKeyData->frame <= frame) {
                lookahead++;
            } else {
                lookahead--;
                break;
            }
        }
        pMovingMeshHeader->curKey = lookahead;

        if (pMovingMeshHeader->curKey >= pMovingMeshHeader->numKeys) {
            pKeyData = (sCutsceneKeyFrameData *) (pMovingMeshHeader + 1) + (pMovingMeshHeader->numKeys - 1);
        } else {
            pKeyData = (sCutsceneKeyFrameData *) (pMovingMeshHeader + 1) + pMovingMeshHeader->curKey;
        }
    } else {
        pKeyData = (sCutsceneKeyFrameData *) (pMovingMeshHeader + 1) + (pMovingMeshHeader->numKeys - 1);
    }

    if (pKeyData->visOnOff) {
        DynobAnim_OutputCutsceneFrame(&pCMMC->animOutput, &pCMMC->animCtrl, frame);
        DynobAnim_Render(&pCMMC->animOutput, &pCMMC->animLightInfo, NULL);
    }

    return TRUE;
}
