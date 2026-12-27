// Ptl_RTLighting.c -- which of the level's lights shine on a moving object: the best two, and fading when they change

#include "common.h"
#include "Core/game/maths/inc/ps2_vecmat.h"
#include "Core/game/maths/inc/maths.h"
#include "Core/game/timer/inc/timer.h"
#include "Core/game/rdr2/inc/ps2_rdr_light.h"

u32 LIGHT_INTENSITY_FAC = 1;
u32 LIGHT_DIRECTION_FAC = 5;
static sVec3 *gpGCWLPos;
static u32 gGCWLFlags;
static sVec3 gGCWLObjCamNormVec;

/*
================
_GetLightHeuristic

How much a light matters for the object that _GetClosestWorldLights was called for: the nearer the better, and lights on the camera's side
of the object count more than those behind it
================
*/
static f32 _GetLightHeuristic(sObjOldLight *pLight)
{
    sVec3 objLightNormVec;
    f32 intensity;
    f32 dir;

    Vec3_Sub(&objLightNormVec, &pLight->pos, gpGCWLPos);
    intensity = 1.0f - Vec3_Norm(&objLightNormVec) / pLight->range;
    dir = Vec3_Dot(&gGCWLObjCamNormVec, &objLightNormVec);

    return LIGHT_INTENSITY_FAC * intensity + LIGHT_DIRECTION_FAC * dir;
}

/*
================
__GetClosestWorldLights

Puts the lights of a cell into gpALList, the best first, then those of the cells behind its active portals, up to two portals away. The
list never has more nodes than Ptl_Init made
================
*/
static void __GetClosestWorldLights(sCell *pCell, u32 level)
{
    u32 i;
    f32 h;

    pCell->checked = TRUE;

    for (i = 0; i < pCell->numLights; i++) {
        sObjOldLight *pLightObj = pCell->pLightsList[i];
        sActiveLight *pActiveLight;
        sActiveLight *pNewActiveLight;

        // flag 1 asks for lights that burn steadily, 2 for those that flicker
        if (!pLightObj->flickerRate) {
            if (!(gGCWLFlags & 1)) {
                continue;
            }
        } else if (!(gGCWLFlags & 2)) {
            continue;
        }

        h = _GetLightHeuristic(pLightObj);

        for (pActiveLight = gpALList; pActiveLight->next; pActiveLight = pActiveLight->next) {
            if (pActiveLight->next->h < h) {
                break;
            }
        }

        if (gpALPool->next) {
            pNewActiveLight = gpALPool->next;
            LLUnlinkNode(pNewActiveLight);
            LLLinkNode(pActiveLight, pNewActiveLight);

            pNewActiveLight->pLightObj = pLightObj;
            pNewActiveLight->h = h;
        } else if (pActiveLight->next) {
            // no node is free, so the last light of the list has to go
            pNewActiveLight = gpALList;
            while (pNewActiveLight->next) {
                pNewActiveLight = pNewActiveLight->next;
            }
            LLUnlinkNode(pNewActiveLight);
            LLLinkNode(pActiveLight, pNewActiveLight);

            pNewActiveLight->pLightObj = pLightObj;
            pNewActiveLight->h = h;
        }
    }

    if (level < 2) {
        for (i = 0; i < gpWorld->pCellData[gpWorld->pCellData[0] + 1]; i++) {
            sPortal *pPortal = (sPortal *) ((u32) gpWorld->pCellData + gpWorld->pCellData[i + gpWorld->pCellData[0] + 2]);
            sCell *pNextCell = NULL;

            if (!pPortal->bActive) {
                continue;
            }

            if (pPortal->aCells[0] == pCell) {
                pNextCell = pPortal->aCells[1];
            } else if (pPortal->aCells[1] == pCell) {
                pNextCell = pPortal->aCells[0];
            }

            if (pNextCell && !pNextCell->checked) {
                __GetClosestWorldLights(pNextCell, level + 1);
            }
        }
    }
}

/*
================
_GetClosestWorldLights

Fills gpALList with the best lights for something at pPos in pCell
================
*/
static void _GetClosestWorldLights(sVec3 *pPos, sCell *pCell, u32 flags)
{
    u32 i;
    sActiveLight *pActiveLight;
    sActiveLight *pTemp;

    if (!gpALList) {
        return;
    }

    gpGCWLPos = pPos;
    gGCWLFlags = flags;
    Vec3_Sub(&gGCWLObjCamNormVec, &gpCamera->pos, pPos);
    Vec3_Normalise(&gGCWLObjCamNormVec);

    for (i = 0; i < gpWorld->pCellData[0]; i++) {
        ((sCell *) ((u32) gpWorld->pCellData + gpWorld->pCellData[i + 1]))->checked = FALSE;
    }

    pActiveLight = gpALList->next;
    while (pActiveLight) {
        pTemp = pActiveLight->next;
        LLUnlinkNode(pActiveLight);
        LLLinkNode(gpALPool, pActiveLight);
        pActiveLight = pTemp;
    }

    __GetClosestWorldLights(pCell, 0);
}

/*
================
GetClosestWorldLights

The best lights for something at pPos in pCell, the best first, NULL if there are none. The list is good until the next call
================
*/
static sActiveLight *GetClosestWorldLights(sVec3 *pPos, sCell *pCell, u32 flags)
{
    _GetClosestWorldLights(pPos, pCell, flags);

    return gpALList->next;
}

/*
================
Ptl_InitRuntimeLightInfo

An object starts without any light
================
*/
void Ptl_InitRuntimeLightInfo(sRuntimeLightInfo *pRtli)
{
    memset(pRtli, 0, sizeof(sRuntimeLightInfo));
}

/*
================
Ptl_UpdateRuntimeLightInfo

Keeps the lights of an object up to date; called once a frame. While a light fades in or out, which takes half a second, only that goes on.
Otherwise it looks for the best lights and starts to fade out one that isn't among them any more, and to fade in one that is new.
searchFlags: 1 for lights that burn steadily, 2 for those that flicker
================
*/
void Ptl_UpdateRuntimeLightInfo(sVec3 *pPos, sCell *pCell, u32 searchFlags, sRuntimeLightInfo *pLI)
{
    s32 i;
    s32 j;

    if (pLI->bFadeActive) {
        f32 fadeIntensity = (f32) (Timer_GetTime() - pLI->fadeStartTime);

        fadeIntensity /= 500.0f;

        if (fadeIntensity >= 1.0f) {
            if (pLI->pLightIn) {
                for (i = 0; i < 2; i++) {
                    if (!pLI->aActiveLights[i]) {
                        pLI->aActiveLights[i] = pLI->pLightIn;
                        pLI->aActiveLightsH[i] = pLI->lightInH;
                        break;
                    }
                }

                // close gaps: the last light moves to the first free place.
                // BUG: both loops look at a place before they test whether it is still in the table
                i = 0;
                j = 1;
                while (TRUE) {
                    while (pLI->aActiveLights[i] && i < 2) {
                        i++;
                    }
                    while (!pLI->aActiveLights[j] && j >= 0) {
                        j--;
                    }

                    if (i >= j) {
                        break;
                    }

                    pLI->aActiveLights[i] = pLI->aActiveLights[j];
                    pLI->aActiveLightsH[i] = pLI->aActiveLightsH[j];
                    pLI->aActiveLights[j] = NULL;
                }

                // guess: about 25 lines stood here that were switched off. The original has nothing left of them but that they were in a loop.
                // Nothing in the game does anything with aActiveLightsH but fill it and keep it in step with aActiveLights
                while (0) {
                }
            }

            pLI->bFadeActive = FALSE;
            pLI->pLightIn = NULL;
            pLI->pLightOut = NULL;
        } else {
            if (pLI->pLightIn) {
                pLI->clrLightIn.r = (u8) (pLI->pLightIn->r * fadeIntensity);
                pLI->clrLightIn.g = (u8) (pLI->pLightIn->g * fadeIntensity);
                pLI->clrLightIn.b = (u8) (pLI->pLightIn->b * fadeIntensity);
                pLI->clrLightIn.a = (u8) (pLI->pLightIn->a * fadeIntensity);
            }

            if (pLI->pLightOut) {
                f32 fadeIntensityInv = 1.0f - fadeIntensity;

                pLI->clrLightOut.r = (u8) (pLI->pLightOut->r * fadeIntensityInv);
                pLI->clrLightOut.g = (u8) (pLI->pLightOut->g * fadeIntensityInv);
                pLI->clrLightOut.b = (u8) (pLI->pLightOut->b * fadeIntensityInv);
                pLI->clrLightOut.a = (u8) (pLI->pLightOut->a * fadeIntensityInv);
            }
        }
    } else {
        s32 i;
        sActiveLight *pActiveLight;
        sActiveLight *pRover;

        pActiveLight = GetClosestWorldLights(pPos, pCell, searchFlags);

        for (i = 1; i >= 0; i--) {
            if (pLI->aActiveLights[i]) {
                for (pRover = pActiveLight; pRover; pRover = pRover->next) {
                    if (pLI->aActiveLights[i] == pRover->pLightObj) {
                        break;
                    }
                }

                if (!pRover) {
                    pLI->pLightOut = pLI->aActiveLights[i];
                    pLI->aActiveLights[i] = NULL;
                    pLI->bFadeActive = TRUE;
                    pLI->fadeStartTime = Timer_GetTime();

                    pLI->clrLightOut.r = pLI->pLightOut->r;
                    pLI->clrLightOut.g = pLI->pLightOut->g;
                    pLI->clrLightOut.b = pLI->pLightOut->b;
                    pLI->clrLightOut.a = pLI->pLightOut->a;

                    break;
                }
            }
        }

        for (pRover = pActiveLight; pRover; pRover = pRover->next) {
            for (i = 0; i < 2; i++) {
                if (pLI->aActiveLights[i]) {
                    if (pLI->aActiveLights[i] == pRover->pLightObj) {
                        break;
                    }
                }
            }

            if (i >= 2) {
                pLI->pLightIn = pRover->pLightObj;
                pLI->lightInH = pRover->h;
                pLI->bFadeActive = TRUE;
                pLI->fadeStartTime = Timer_GetTime();

                pLI->clrLightIn.r = 0;
                pLI->clrLightIn.g = 0;
                pLI->clrLightIn.b = 0;
                pLI->clrLightIn.a = 0;

                break;
            }
        }
    }
}

/*
================
Ptl_SetRuntimeLighting

Sets the lights that Ptl_UpdateRuntimeLightInfo has chosen for the drawing of an object at pPos
================
*/
void Ptl_SetRuntimeLighting(sVec3 *pPos, sMat33 *pMat, sRuntimeLightInfo *pLI)
{
    u32 i;
    u32 numLights = 0;

    for (i = 0; i < 2; i++) {
        sRdrRGBA lightClr;

        if (!pLI->aActiveLights[i]) {
            continue;
        }

        lightClr.a = pLI->aActiveLights[i]->a;
        lightClr.r = pLI->aActiveLights[i]->r;
        lightClr.g = pLI->aActiveLights[i]->g;
        lightClr.b = pLI->aActiveLights[i]->b;

        Rdr_LightSetColour(pLI->aActiveLights[i]->pRdrLight, &lightClr);
        Rdr_LightCalcDirection(pLI->aActiveLights[i]->pRdrLight, pPos);
        Rdr_LightSet(pLI->aActiveLights[i]->pRdrLight, numLights);
        numLights++;
    }

    if (pLI->pLightIn) {
        Rdr_LightSetColour(pLI->pLightIn->pRdrLight, &pLI->clrLightIn);
        Rdr_LightCalcDirection(pLI->pLightIn->pRdrLight, pPos);
        Rdr_LightSet(pLI->pLightIn->pRdrLight, numLights);
        numLights++;
    }

    if (pLI->pLightOut) {
        Rdr_LightSetColour(pLI->pLightOut->pRdrLight, &pLI->clrLightOut);
        Rdr_LightCalcDirection(pLI->pLightOut->pRdrLight, pPos);
        Rdr_LightSet(pLI->pLightOut->pRdrLight, numLights);
        numLights++;
    }

    Rdr_SetNumActiveLights(numLights);
}
