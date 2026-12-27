// vmUtil.c -- script functions for the portals between the rooms

#include "common.h"
#include "Core/game/maths/inc/ps2_vecmat.h"
#include "Arden/game/scriptvm/inc/builtin.h"
#include "Arden/game/scriptvm/inc/stackobj.h"
#include "Arden/game/PORTALS/inc/portals.h"

/*
================
Script_GetClosestPortal

Script function with an object as its argument: not finished, it always answers -1
================
*/
s32 Script_GetClosestPortal(sVirtualMachine *pMachine)
{
    sVec3 diff;     // not used: it is in the debug info
    sVec3 vDist;    // not used either: debug info

    Script_GetGameObjectArg(pMachine, 1);    // nothing reads the result, but the original has its code
    Script_ReturnInteger(pMachine, -1);

    return 1;
}

/*
================
Script_SetPortalActive

Script function with the number of a portal and whether one can see through it
================
*/
s32 Script_SetPortalActive(sVirtualMachine *pMachine)
{
    s32 iPortal = Script_GetIntegerArg(pMachine, 1); // our name
    s32 bActive = Script_GetIntegerArg(pMachine, 2); // our name

    if (iPortal != -1) {
        // the offsets of the portals follow those of the cells and the number of portals
        Ptl_SetActive((sPortal *) ((u8 *) gpWorld->pCellData + gpWorld->pCellData[iPortal + gpWorld->pCellData[0] + 2]), bActive);
    }

    return 0;
}

/*
================
Script_UpdateCellFromPortal

Script function with an object and the number of the portal in which it stands. The object belongs to the player's room if the portal leads there,
otherwise to one that can be seen
================
*/
s32 Script_UpdateCellFromPortal(sVirtualMachine *pMachine)
{
    sObjGame *pCaller = Script_GetGameObjectArg(pMachine, 1);
    s32 iPortal = Script_GetIntegerArg(pMachine, 2); // our name
    sPortal *pPortal;

    if (iPortal >= 0) {
        // the offsets of the portals follow those of the cells and the number of portals
        pPortal = (sPortal *) ((u8 *) gpWorld->pCellData + gpWorld->pCellData[iPortal + gpWorld->pCellData[0] + 2]);
        if (pPortal->aCells[0] == gpPlayerCharacter->pCell) {
            pCaller->pCell = pPortal->aCells[0];
        } else if (pPortal->aCells[1] == gpPlayerCharacter->pCell) {
            pCaller->pCell = pPortal->aCells[1];
        } else {
            if (Ptl_IsCellVisible(pPortal->aCells[0])) {
                pCaller->pCell = pPortal->aCells[0];
            } else {
                pCaller->pCell = pPortal->aCells[1];
            }
        }
    }

    return 0;
}
