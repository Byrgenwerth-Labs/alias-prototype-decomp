// BCWorld.c -- brings a loaded level into use. In its file an address is an offset, and an object is known by its number

#include "common.h"
#include "Core/game/maths/inc/ps2_vecmat.h"

/*
================
SetUpWorld

Loads a level and turns the offsets in it into addresses. A cell's lists of what it holds have numbers in the file, -1 for something that is missing;
these become addresses as well. Each object is then told in which cell it is
================
*/
void SetUpWorld(char *pFileName, sBCWorld **ppWorld)
{
    u32 i;
    u32 j;
    u32 k;
    u32 num;
    sTexFixList *pFixList = NULL;
    sRdrShape **ppShape;
    sBCShape **ppBCShape;
    sRdrSkin **ppSkin;
    sBCWorld *pWorld;

    pWorld = Res_Load(pFileName, NULL, "World");
    *ppWorld = pWorld;

    if (pWorld->pHelperData) {
        pWorld->pHelperData = (u32 *) ((u32) pWorld->pHelperData + (u32) pWorld);
        ObjOld_HelperConstruct(pWorld->pHelperData);
    }
    if (pWorld->pCameraData) {
        pWorld->pCameraData = (u32 *) ((u32) pWorld->pCameraData + (u32) pWorld);
        ObjOld_CameraConstruct(pWorld->pCameraData);
    }
    if (pWorld->pWayPointData) {
        pWorld->pWayPointData = (u32 *) ((u32) pWorld->pWayPointData + (u32) pWorld);
        SearchSpace_Construct((u8 *) pWorld->pWayPointData);
    }
    if (pWorld->pPatrolData) {
        pWorld->pPatrolData = (u32 *) ((u32) pWorld->pPatrolData + (u32) pWorld);
        ConstructPatrolNodes((u8 *) pWorld->pPatrolData);
    }
    if (pWorld->pCollisionData) {
        pWorld->pCollisionData = (u32 *) ((u32) pWorld->pCollisionData + (u32) pWorld);
        Col_Construct(pWorld->pCollisionData);
    }

    if (pWorld->pTexData) {
        pWorld->pTexData = (u32 *) ((u32) pWorld->pTexData + (u32) pWorld);
        num = pWorld->pTexData[0];

        pFixList = (sTexFixList *) &pWorld->pTexData[2];
        for (i = 0; i < num; i++) {
            pFixList[i].pTexture = (sRdrTexture *) ((u32) pFixList[i].pTexture + (u32) pWorld->pTexData);
            Rdr_TextureConstruct(pFixList[i].pTexture);
        }
    }

    if (pWorld->pRdrShapeData) {
        pWorld->pRdrShapeData = (u32 *) ((u32) pWorld->pRdrShapeData + (u32) pWorld);
        num = pWorld->pRdrShapeData[0];
        ppShape = (sRdrShape **) &pWorld->pRdrShapeData[2];
        for (i = 0; i < num; i++) {
            ppShape[i] = (sRdrShape *) ((u32) ppShape[i] + (u32) pWorld->pRdrShapeData);
            Rdr_ShapeConstruct(ppShape[i], pFixList);
        }
    }

    if (pWorld->pLightData) {
        pWorld->pLightData = (u32 *) ((u32) pWorld->pLightData + (u32) pWorld);
        ObjOld_LightConstruct(pWorld->pLightData);
        {
            sObjOldLight *pLight;
            u32 numLights;
            sRdrRGBA lightClr;
            sRdrRGBA ambClr = { 0, 0, 0, 255 };
            sRdrRGBA matClr = { 255, 255, 255, 255 };

            Rdr_SetGlobalAmbClr(&ambClr);
            Rdr_SetGlobalMatClr(&matClr);

            numLights = pWorld->pLightData[0];
            for (i = 0; i < numLights; i++) {
                pLight = ObjOld_GetLight(pWorld->pLightData, i);

                lightClr.r = pLight->r;
                lightClr.g = pLight->g;
                lightClr.b = pLight->b;
                lightClr.a = 255;

                Rdr_LightCreate(&pLight->pos, pLight->range, &lightClr, &pLight->pRdrLight);
            }
        }
    }

    if (pWorld->pBCShapeData) {
        pWorld->pBCShapeData = (u32 *) ((u32) pWorld->pBCShapeData + (u32) pWorld);
        num = pWorld->pBCShapeData[0];

        ppShape = (sRdrShape **) &pWorld->pRdrShapeData[2];
        ppBCShape = (sBCShape **) &pWorld->pBCShapeData[2];
        for (i = 0; i < num; i++) {
            ppBCShape[i] = (sBCShape *) ((u32) ppBCShape[i] + (u32) pWorld->pBCShapeData);

            for (j = 0; j < 2; j++) {
                if ((s32) ppBCShape[i]->apDynLights[j] != -1) {
                    ppBCShape[i]->apDynLights[j] = ObjOld_GetLight(pWorld->pLightData, (u32) ppBCShape[i]->apDynLights[j]);
                } else {
                    ppBCShape[i]->apDynLights[j] = NULL;
                }
            }
            ppBCShape[i]->pRdrShape = ppShape[(u32) ppBCShape[i]->pRdrShape];

            if ((s32) ppBCShape[i]->pLMTex != -1) {
                ppBCShape[i]->pLMTex = pFixList[(u32) ppBCShape[i]->pLMTex].pTexture;
            } else {
                ppBCShape[i]->pLMTex = NULL;
            }
        }
    }

    if (pWorld->pSkinData) {
        pWorld->pSkinData = (u32 *) ((u32) pWorld->pSkinData + (u32) pWorld);
        num = pWorld->pSkinData[0];
        ppSkin = (sRdrSkin **) &pWorld->pSkinData[2];
        for (i = 0; i < num; i++) {
            ppSkin[i] = (sRdrSkin *) ((u32) ppSkin[i] + (u32) pWorld->pSkinData);
            Rdr_SkinConstruct(ppSkin[i], pFixList);
            ppSkin[i]->flags |= 0x200;    // nothing that is known reads this bit
        }
    }

    if (pWorld->pShadowVolData) {
        u32 **ppShadowVolBlock;

        pWorld->pShadowVolData = (u32 *) ((u32) pWorld->pShadowVolData + (u32) pWorld);
        ppShadowVolBlock = (u32 **) &pWorld->pShadowVolData[2];
        for (i = 0; i < pWorld->pShadowVolData[0]; i++) {
            u32 numShadowVolumes;
            sRdrDSV **ppRdrDSV;

            ppShadowVolBlock[i] = (u32 *) ((u32) ppShadowVolBlock[i] + (u32) pWorld->pShadowVolData);
            numShadowVolumes = ppShadowVolBlock[i][0];
            ppRdrDSV = (sRdrDSV **) &ppShadowVolBlock[i][1];
            for (j = 0; j < numShadowVolumes; j++) {
                ppRdrDSV[j] = (sRdrDSV *) ((u32) ppShadowVolBlock[i] + (u32) ppRdrDSV[j]);
                Rdr_DSVConstruct(ppRdrDSV[j]);
            }
        }
    }

    if (pWorld->pShadowSkinData) {
        sRdrDSV **ppRdrDSV;

        pWorld->pShadowSkinData = (u32 *) ((u32) pWorld->pShadowSkinData + (u32) pWorld);
        ppRdrDSV = (sRdrDSV **) &pWorld->pShadowSkinData[2];
        for (i = 0; i < pWorld->pShadowSkinData[0]; i++) {
            ppRdrDSV[i] = (sRdrDSV *) ((u32) pWorld->pShadowSkinData + (u32) ppRdrDSV[i]);
            Rdr_DSVConstruct(ppRdrDSV[i]);
        }
    }

    if (pWorld->pAnimSetData) {
        sAnimSet **ppAnimSet;

        pWorld->pAnimSetData = (u32 *) ((u32) pWorld->pAnimSetData + (u32) pWorld);
        num = pWorld->pAnimSetData[0];
        ppAnimSet = (sAnimSet **) &pWorld->pAnimSetData[2];
        for (i = 0; i < num; i++) {
            u32 numAnims;
            u32 numTrans;
            u32 j;

            ppAnimSet[i] = (sAnimSet *) ((u32) ppAnimSet[i] + (u32) pWorld->pAnimSetData);
            numAnims = ppAnimSet[i]->nNumAnims;
            numTrans = ppAnimSet[i]->nNumTransitions;
            ppAnimSet[i]->ppAnims = (sAnim **) ((u32) ppAnimSet[i]->ppAnims + (u32) ppAnimSet[i]);
            ppAnimSet[i]->pTransitions = (sTransitionSet *) ((u32) ppAnimSet[i]->pTransitions + (u32) ppAnimSet[i]);

            for (j = 0; j < numAnims; j++) {
                ppAnimSet[i]->ppAnims[j] = (sAnim *) ((u32) ppAnimSet[i]->ppAnims[j] + (u32) ppAnimSet[i]);
                if (ppAnimSet[i]->ppAnims[j]->nTriggers) {
                    ppAnimSet[i]->ppAnims[j]->pTriggers = (sAnimTrigger *) ((u32) ppAnimSet[i]->ppAnims[j]->pTriggers + (u32) ppAnimSet[i]);
                }
            }
            for (j = 0; j < numTrans; j++) {
                if (ppAnimSet[i]->pTransitions[j].pTrans) {
                    ppAnimSet[i]->pTransitions[j].pTrans = (sTransition *) ((u32) ppAnimSet[i]->pTransitions[j].pTrans + (u32) ppAnimSet[i]);
                }
            }

            ppAnimSet[i]->pMoveSets = (sAnimMoveSet *) ((u32) ppAnimSet[i]->pMoveSets + (u32) ppAnimSet[i]);
            for (j = 0; j < ppAnimSet[i]->nNumMoveSets; j++) {
                ppAnimSet[i]->pMoveSets[j].pAnimSet = ppAnimSet[i];

                for (k = 0; k < 5; k++) {
                    if (ppAnimSet[i]->pMoveSets[j].aMoveDir[k].nMoves) {
                        ppAnimSet[i]->pMoveSets[j].aMoveDir[k].pMoves =
                                (sAnimMove *) ((u32) ppAnimSet[i]->pMoveSets[j].aMoveDir[k].pMoves + (u32) ppAnimSet[i]);
                    }
                }
            }
            ppAnimSet[i]->pnActions = (s32 *) ((u32) ppAnimSet[i]->pnActions + (u32) ppAnimSet[i]);
        }
    }

    if (pWorld->pDynobData) {
        u32 **ppDynob;

        pWorld->pDynobData = (u32 *) ((u32) pWorld->pDynobData + (u32) pWorld);
        num = pWorld->pDynobData[0];
        ppDynob = (u32 **) &pWorld->pDynobData[2];
        for (j = 0; j < num; j++) {
            u32 numShape;

            ppDynob[j] = (u32 *) ((u32) ppDynob[j] + (u32) pWorld->pDynobData);
            numShape = ppDynob[j][0];
            ppShape = (sRdrShape **) &ppDynob[j][2];
            for (i = 0; i < numShape; i++) {
                ppShape[i] = (sRdrShape *) ((u32) ppShape[i] + (u32) ppDynob[j]);
                Rdr_ShapeConstruct(ppShape[i], pFixList);
            }
        }
    }

    if (pWorld->pDynobAnimData) {
        u32 **ppDynobAnim;

        pWorld->pDynobAnimData = (u32 *) ((u32) pWorld->pDynobAnimData + (u32) pWorld);
        num = pWorld->pDynobAnimData[0];
        ppDynobAnim = (u32 **) &pWorld->pDynobAnimData[2];
        for (j = 0; j < num; j++) {
            ppDynobAnim[j] = (u32 *) ((u32) ppDynobAnim[j] + (u32) pWorld->pDynobAnimData);
        }
    }

    if (pWorld->pDynobColData) {
        pWorld->pDynobColData = (u32 *) ((u32) pWorld->pDynobColData + (u32) pWorld);
        Col_DynobConstruct(pWorld->pDynobColData);
    }
    if (pWorld->pGameObjData) {
        pWorld->pGameObjData = (u32 *) ((u32) pWorld->pGameObjData + (u32) pWorld);
        Obj_Construct(pWorld->pGameObjData);
    }

    if (pWorld->pCellData) {
        pWorld->pCellData = (u32 *) ((u32) pWorld + (u32) pWorld->pCellData);

        for (i = 0; i < pWorld->pCellData[0]; i++) {
            sCell *pCell = (sCell *) ((u32) pWorld->pCellData + pWorld->pCellData[i + 1]);

            pCell->r = rand() % 255 + 10;
            pCell->g = rand() % 255 + 10;
            pCell->b = rand() % 255 + 10;
            pCell->a = rand() % 255 + 10;

            pCell->pColCellHdr = Col_GetCellHdr(pWorld->pCollisionData, i);

            // the cell's lists lie behind it, one after the other
            pCell->pBCShapeList = (sBCShape **) ((u32) pCell + sizeof(sCell));

            ppBCShape = (sBCShape **) &pWorld->pBCShapeData[2];
            for (j = 0; j < pCell->numObj; j++) {
                u32 offset = (u32) pCell->pBCShapeList[j];

                if (offset == -1) {
                    printf("*** WARNING: Shape %u is invalid in cell '%s' ***\n", j, pCell->nameStr);
                    pCell->pBCShapeList[j] = NULL;
                    continue;
                }
                pCell->pBCShapeList[j] = ppBCShape[offset];
            }

            pCell->pLightsList = (sObjOldLight **) ((u32) pCell + sizeof(sCell) + pCell->numObj * sizeof(u32));
            for (j = 0; j < pCell->numLights; j++) {
                u32 offset = (u32) pCell->pLightsList[j];

                if (offset == -1) {
                    printf("*** WARNING: Light %u is invalid in cell '%s' ***\n", j, pCell->nameStr);
                    pCell->pLightsList[j] = NULL;
                    continue;
                }
                pCell->pLightsList[j] = ObjOld_GetLight(pWorld->pLightData, offset);
            }

            pCell->pCoronaList = (sSfxCorona **) ((u32) pCell + sizeof(sCell) + pCell->numObj * sizeof(u32) + pCell->numLights * sizeof(u32));
            for (j = 0; j < pCell->numCoronas; j++) {
                u32 offset = (u32) pCell->pCoronaList[j];

                if (offset == -1) {
                    printf("*** WARNING: Corona %u is invalid in cell '%s' ***\n", j, pCell->nameStr);
                    pCell->pCoronaList[j] = NULL;
                    continue;
                } else {
                    sObjOldHelper *pHelper = ObjOld_GetHelper(pWorld->pHelperData, offset);

                    if (pHelper) {
                        pCell->pCoronaList[j] = Sfx_CoronaCreate(pHelper->params.point.coronaType, &pHelper->pos, 0);
                    }
                }
            }

            pCell->pPtlsList = (sPortal **) ((u32) pCell + sizeof(sCell) + pCell->numObj * sizeof(u32) + pCell->numLights * sizeof(u32) +
                    pCell->numCoronas * sizeof(u32));
            for (j = 0; j < pCell->numPtls; j++) {
                u32 offset = (u32) pCell->pPtlsList[j];

                if (offset == -1) {
                    printf("*** WARNING: Portal %u is invalid in cell '%s' ***\n", j, pCell->nameStr);
                    pCell->pPtlsList[j] = NULL;
                    continue;
                }
                pCell->pPtlsList[j] = (sPortal *) ((u32) pWorld->pCellData + pWorld->pCellData[offset + pWorld->pCellData[0] + 2]);
            }

            pCell->pObjGameList = (sObjGame **) ((u32) pCell + sizeof(sCell) + pCell->numObj * sizeof(u32) + pCell->numLights * sizeof(u32) +
                    pCell->numCoronas * sizeof(u32) + pCell->numPtls * sizeof(u32));
            for (j = 0; j < pCell->numObjGames; j++) {
                u32 offset = (u32) pCell->pObjGameList[j];

                if (offset == -1) {
                    printf("*** WARNING: Game Object %u is invalid in cell '%s' ***\n", j, pCell->nameStr);
                    pCell->pObjGameList[j] = NULL;
                    continue;
                }
                pCell->pObjGameList[j] = Obj_GetByIndex(offset);
            }
        }

        // the portals follow the cells: their number, then their offsets
        for (i = 0; i < pWorld->pCellData[pWorld->pCellData[0] + 1]; i++) {
            sPortal *pPortal = (sPortal *) ((u32) pWorld->pCellData + pWorld->pCellData[i + pWorld->pCellData[0] + 2]);

            if ((u32) pPortal->aCells[0] == -1) {
                pPortal->aCells[0] = NULL;
            } else {
                pPortal->aCells[0] = (sCell *) ((u32) pWorld->pCellData + pWorld->pCellData[(u32) pPortal->aCells[0] + 1]);
            }
            if ((u32) pPortal->aCells[1] == -1) {
                pPortal->aCells[1] = NULL;
            } else {
                pPortal->aCells[1] = (sCell *) ((u32) pWorld->pCellData + pWorld->pCellData[(u32) pPortal->aCells[1] + 1]);
            }
        }

        for (i = 0; i < pWorld->pCellData[0]; i++) {
            sCell *pCell = (sCell *) ((u32) pWorld->pCellData + pWorld->pCellData[i + 1]);

            for (j = 0; j < pCell->numObj; j++) {
                if (pCell->pBCShapeList[j]) {
                    pCell->pBCShapeList[j]->pCell = pCell;
                }
            }
            for (j = 0; j < pCell->numLights; j++) {
                if (pCell->pLightsList[j]) {
                    pCell->pLightsList[j]->pCell = pCell;
                }
            }
            for (j = 0; j < pCell->numObjGames; j++) {
                if (pCell->pObjGameList[j]) {
                    pCell->pObjGameList[j]->pCell = pCell;
                }
            }
            if (pCell->pColCellHdr) {
                pCell->pColCellHdr->pCell = pCell;
            }
        }
    }

    if (pWorld->pCutSceneData) {
        pWorld->pCutSceneData = (u32 *) ((u32) pWorld->pCutSceneData + (u32) pWorld);
    }
}
