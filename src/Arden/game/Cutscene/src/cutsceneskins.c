// cutsceneskins.c -- the characters of a cutscene

#include "common.h"
#include "Arden/game/BCWorld/inc/bcworld.h"
#include "Core/game/rdr2/inc/ps2_rdr_primbuffers.h"
#include "Core/game/maths/inc/ps2_vecmat.h"

/*
================
Cutscene_InitSkinMesh

Sets up a cutscene character with its skin, animation set and lighting at its starting position, and returns the length of its animation in frames
================
*/
f32 Cutscene_InitSkinMesh(sCutsceneSkinMeshControl *pCSMC, sBCWorld *pWorld, sCutsceneMeshVisHeader *pSkinMeshHeader)
{
    f32 ret;

    pSkinMeshHeader->curKey = 0;
    Ptl_InitRuntimeLightInfo(&pCSMC->animLightInfo);

    pCSMC->animSet = BCWorld_GetAnimSet(pWorld, pSkinMeshHeader->meshID);
    pCSMC->animSkin = BCWorld_GetSkin(pWorld, pSkinMeshHeader->meshID);

    Anim_Init(&pCSMC->animCtrl, &pCSMC->animSet->animSkel);
    Anim_Install(&pCSMC->animCtrl, pCSMC->animSet->ppAnims[0]);
    Anim_SetRate(&pCSMC->animCtrl, 30.0f);

    ret = pCSMC->animCtrl.pAnim->numFrames;
    memcpy(&pCSMC->animCtrl.vCurPos, &pSkinMeshHeader->originPos, sizeof(sVec3));

    return ret;
}

/*
================
Cutscene_DeInitSkinMesh
================
*/
s32 Cutscene_DeInitSkinMesh(sCutsceneSkinMeshControl *pCSMC, sCutsceneMeshVisHeader *pSkinMeshHeader)
{
    return TRUE;
}

/*
================
RenderCutSkel

Draws the bones of a cutscene skeleton as lines in the world, with a short stick pointing out from each leaf joint
================
*/
void RenderCutSkel(sAnimSkel *pSkel, sAnimOutput *pAnimOut, sRdrRGBA *pCol)
{
    sRdrPrimBufEntry temp_sp;
    sRdrPBVFLine temp_lv[2];
    s32 nNode;
    s32 nParent;

    Rdr_PrimInitLinePersp(&temp_sp);
    Rdr_PrimSetLineColour(temp_lv, pCol->r, pCol->g, pCol->b, pCol->a);

    for (nNode = 0; nNode < pSkel->numNodes; nNode++) {
        nParent = pSkel->aNode[nNode].parent;
        if (nParent != -1) {
            Vec3_Copy((sVec3 *) &temp_lv[0].x, &pAnimOut->aPos[nNode]);
            Vec3_Copy((sVec3 *) &temp_lv[1].x, &pAnimOut->aPos[nParent]);
            Rdr_PrimAddLine(RDR_PRIMBUF_LINE, &temp_sp, temp_lv);
        }

        if (pSkel->aNode[nNode].child == -1) {
            Vec3_Copy((sVec3 *) &temp_lv[0].x, &pAnimOut->aPos[nNode]);
            Vec3_ScaleCopy((sVec3 *) &temp_lv[1].x, (sVec3 *) &pAnimOut->aMat[nNode].Zx, 10.0f);
            Vec3_AddEq((sVec3 *) &temp_lv[1].x, &pAnimOut->aPos[nNode]);
            Rdr_PrimAddLine(RDR_PRIMBUF_LINE, &temp_sp, temp_lv);
        }
    }
}

/*
================
Cutscene_ProcessSkinMesh

Advances a cutscene character to the given frame and draws it while visible, or its skeleton when wireframe mode is on
================
*/
s32 Cutscene_ProcessSkinMesh(f32 frame, sCutsceneSkinMeshControl *pCSMC, sCutsceneMeshVisHeader *pSkinMeshHeader)
{
    sRdrRGBA turq = { 255, 0, 255, 255 };
    sCutsceneKeyFrameData *pKeyData;
    s32 lookahead;

    if (pSkinMeshHeader->curKey < pSkinMeshHeader->numKeys) {
        lookahead = pSkinMeshHeader->curKey;
        while (lookahead < pSkinMeshHeader->numKeys) {
            pKeyData = (sCutsceneKeyFrameData *) (pSkinMeshHeader + 1) + lookahead;
            if (pKeyData->frame <= frame) {
                lookahead++;
            } else {
                lookahead--;
                break;
            }
        }
        pSkinMeshHeader->curKey = lookahead;

        if (pSkinMeshHeader->curKey >= pSkinMeshHeader->numKeys) {
            pKeyData = (sCutsceneKeyFrameData *) (pSkinMeshHeader + 1) + (pSkinMeshHeader->numKeys - 1);
        } else {
            pKeyData = (sCutsceneKeyFrameData *) (pSkinMeshHeader + 1) + pSkinMeshHeader->curKey;
        }
    } else {
        pKeyData = (sCutsceneKeyFrameData *) (pSkinMeshHeader + 1) + (pSkinMeshHeader->numKeys - 1);
    }

    if (pKeyData->visOnOff) {
        Anim_OutputFrame(&pCSMC->animOutput, &pCSMC->animCtrl, (s32) (frame * 33.4f), &gNullVec3, &pSkinMeshHeader->originQtn);

        Ptl_UpdateRuntimeLightInfo(&pCSMC->animOutput.aPos[0], (sCell *) ((char *) gpWorld->pCellData + gpWorld->pCellData[1]), 3,
                &pCSMC->animLightInfo);
        Ptl_SetRuntimeLighting(&pCSMC->animOutput.aPos[0], &pCSMC->animOutput.aMat[0], &pCSMC->animLightInfo);

        if (gpDbgDataSkinViewer->wireMode) {
            RenderCutSkel(&pCSMC->animSet->animSkel, &pCSMC->animOutput, &turq);
        } else {
            Rdr_SkinRender(pCSMC->animSkin, &pCSMC->animOutput, &pCSMC->animSet->animSkel);
        }
    }

    return FALSE;
}
