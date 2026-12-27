// obj_manager.c -- the lists of active objects: all of them together, and each kind for itself

#include "common.h"
#include "Arden/game/GameObj/inc/obj_object.h"
#include "Arden/game/GameObj/inc/obj_game.h"
#include "Arden/game/scriptvm/inc/builtin.h"
#include "Arden/game/scriptvm/inc/stackobj.h"
#include "Core/game/maths/inc/ps2_vecmat.h"
#include "Core/game/maths/inc/maths.h"

#define MAX_ACTIVE_OBJ 128  // our name: elements in the buffer of a list, and rows and columns of the table

static void ObjActive_RenderActiveList(sObjActive *pObjActive);
static BOOL ObjActive_AddToSceneryActiveList(sObjGame *pObj, sObjScenery *pObjScenery);
static BOOL ObjActive_AddToSceneObjectActiveList(sObjGame *pObj);
static BOOL ObjActive_AddToSceneVolumeActiveList(sObjGame *pObj, sObjSceneVolume *pObjSceneVolume);
static BOOL ObjActive_AddToSceneVolumeFogActiveList(sObjGame *pObj);
static BOOL ObjActive_AddToInteractiveActiveList(sObjGame *pObj, sObjInteractive *pObjInteractive);
static BOOL ObjActive_AddToObjectActiveList(sObjGame *pObj, sObjObject *pObjObject);
static BOOL ObjActive_AddToObjectSimpleActiveList(sObjGame *pObj);
static BOOL ObjActive_AddToObjectScriptedActiveList(sObjGame *pObj);
static BOOL ObjActive_AddToObjectContainerActiveList(sObjGame *pObj);
static BOOL ObjActive_AddToObjectGunActiveList(sObjGame *pObj);
static BOOL ObjActive_AddToObjectProjectileActiveList(sObjGame *pObj);
static BOOL ObjActive_AddToObjectHandWeaponActiveList(sObjGame *pObj);
static BOOL ObjActive_AddToObjectSquadActiveList(sObjGame *pObj);
static BOOL ObjActive_AddToCharacterActiveList(sObjGame *pObj, sObjCharacter *pObjCharacter);
static BOOL ObjActive_AddToCharacterPlayerActiveList(sObjGame *pObj);
static BOOL ObjActive_AddToCharacterNPCActiveList(sObjGame *pObj);
static BOOL ObjActive_AddToCameraActiveList(sObjGame *pObj, sObjCamera *pObjCamera);
static BOOL ObjActive_AddToCameraFollowActiveList(sObjGame *pObj);
static BOOL ObjActive_AddToCameraSplineActiveList(sObjGame *pObj);
static BOOL ObjActive_AddToCameraPointActiveList(sObjGame *pObj);
static BOOL ObjActive_AddToCameraBoxActiveList(sObjGame *pObj);
static BOOL ObjActive_AddToPointActiveList(sObjGame *pObj, sObjPoint *pObjPoint);
static BOOL ObjActive_AddToPointStartPosActiveList(sObjGame *pObj);
static BOOL ObjActive_AddToPointInterestActiveList(sObjGame *pObj);
static BOOL ObjActive_AddToPointEmitterActiveList(sObjGame *pObj);
static BOOL ObjActive_AddToPointActionActiveList(sObjGame *pObj);
static BOOL ObjActive_AddToSplineActiveList(sObjGame *pObj);
static BOOL ObjActive_AddToVolumeActiveList(sObjGame *pObj, sObjVolume *pObjVolume);
static BOOL ObjActive_AddToVolumeTriggerActiveList(sObjGame *pObj);
static BOOL ObjActive_AddToVolumeInterestActiveList(sObjGame *pObj);
static BOOL ObjActive_AddToVolumeCameraActiveList(sObjGame *pObj);
static BOOL ObjActive_AddToVolumeFogActiveList(sObjGame *pObj);
static BOOL ObjActive_AddToLightActiveList(sObjGame *pObj, sObjLight *pObjLight);
static BOOL ObjActive_AddToLightUnknownActiveList(sObjGame *pObj);
static BOOL ObjActive_AddToLightAmbientActiveList(sObjGame *pObj);
static BOOL ObjActive_AddToLightOmniActiveList(sObjGame *pObj);
static BOOL ObjActive_AddToLightSpotActiveList(sObjGame *pObj);
static BOOL ObjActive_AddToLightDirectActiveList(sObjGame *pObj);
static BOOL ObjActive_AddToScriptActiveList(sObjGame *pObj);
static BOOL ObjActive_AddToList(sObjGame *pObj, sObjActiveList *pList);
static BOOL ObjActive_RemoveFromSceneryActiveList(sObjGame *pObj, sObjScenery *pObjScenery);
static BOOL ObjActive_RemoveFromSceneObjectActiveList(sObjGame *pObj);
static BOOL ObjActive_RemoveFromSceneVolumeActiveList(sObjGame *pObj, sObjSceneVolume *pObjSceneVolume);
static BOOL ObjActive_RemoveFromSceneVolumeFogActiveList(sObjGame *pObj);
static BOOL ObjActive_RemoveFromInteractiveActiveList(sObjGame *pObj, sObjInteractive *pObjInteractive);
static BOOL ObjActive_RemoveFromObjectActiveList(sObjGame *pObj, sObjObject *pObjObject);
static BOOL ObjActive_RemoveFromObjectSimpleActiveList(sObjGame *pObj);
static BOOL ObjActive_RemoveFromObjectScriptedActiveList(sObjGame *pObj);
static BOOL ObjActive_RemoveFromObjectContainerActiveList(sObjGame *pObj);
static BOOL ObjActive_RemoveFromObjectGunActiveList(sObjGame *pObj);
static BOOL ObjActive_RemoveFromObjectProjectileActiveList(sObjGame *pObj);
static BOOL ObjActive_RemoveFromObjectHandWeaponActiveList(sObjGame *pObj);
static BOOL ObjActive_RemoveFromCharacterActiveList(sObjGame *pObj, sObjCharacter *pObjCharacter);
static BOOL ObjActive_RemoveFromCharacterPlayerActiveList(sObjGame *pObj);
static BOOL ObjActive_RemoveFromCharacterNPCActiveList(sObjGame *pObj);
static BOOL ObjActive_RemoveFromCameraActiveList(sObjGame *pObj, sObjCamera *pObjCamera);
static BOOL ObjActive_RemoveFromCameraFollowActiveList(sObjGame *pObj);
static BOOL ObjActive_RemoveFromCameraSplineActiveList(sObjGame *pObj);
static BOOL ObjActive_RemoveFromCameraPointActiveList(sObjGame *pObj);
static BOOL ObjActive_RemoveFromCameraBoxActiveList(sObjGame *pObj);
static BOOL ObjActive_RemoveFromPointActiveList(sObjGame *pObj, sObjPoint *pObjPoint);
static BOOL ObjActive_RemoveFromPointStartPosActiveList(sObjGame *pObj);
static BOOL ObjActive_RemoveFromPointInterestActiveList(sObjGame *pObj);
static BOOL ObjActive_RemoveFromPointEmitterActiveList(sObjGame *pObj);
static BOOL ObjActive_RemoveFromPointActionActiveList(sObjGame *pObj);
static BOOL ObjActive_RemoveFromSplineActiveList(sObjGame *pObj);
static BOOL ObjActive_RemoveFromVolumeActiveList(sObjGame *pObj, sObjVolume *pObjVolume);
static BOOL ObjActive_RemoveFromVolumeTriggerActiveList(sObjGame *pObj);
static BOOL ObjActive_RemoveFromVolumeInterestActiveList(sObjGame *pObj);
static BOOL ObjActive_RemoveFromVolumeCameraActiveList(sObjGame *pObj);
static BOOL ObjActive_RemoveFromVolumeFogActiveList(sObjGame *pObj);
static BOOL ObjActive_RemoveFromLightActiveList(sObjGame *pObj, sObjLight *pObjLight);
static BOOL ObjActive_RemoveFromLightUnknownActiveList(sObjGame *pObj);
static BOOL ObjActive_RemoveFromLightAmbientActiveList(sObjGame *pObj);
static BOOL ObjActive_RemoveFromLightOmniActiveList(sObjGame *pObj);
static BOOL ObjActive_RemoveFromLightSpotActiveList(sObjGame *pObj);
static BOOL ObjActive_RemoveFromLightDirectActiveList(sObjGame *pObj);
static BOOL ObjActive_RemoveFromScriptActiveList(sObjGame *pObj);
static BOOL ObjActive_RemoveFromList(sObjGame *pObj, sObjActiveList *pList);
static sObjActive *ObjActive_CreateListElement(sObjActiveList *pList);
static void ObjActive_ObjTableUpdate(void);

static sObjGameActiveList gObjGameActiveList;
u32 giNumberOfSquads = 0;
u32 giNumberOfWeapons = 0;
sObjGame *gpPlayerCharacter = NULL;
static sObjGameActiveList *gpObjGameActiveList = &gObjGameActiveList;
sObjGame *gpWeaponArray[128];
sObjGame *gpSquadArray[128];
static sObjGameActiveList gObjGameActiveList;
static sObjActiveObjTable gActiveObjTable[128][128];

/*
================
ObjActive_Init
================
*/
void ObjActive_Init(void)
{
    ObjActive_Clear();
}

/*
================
ObjActive_Clear

Empties all the lists
================
*/
void ObjActive_Clear(void)
{
    memset(&gObjGameActiveList, 0, sizeof(gObjGameActiveList));
}

/*
================
ObjActive_AddObj

Puts an object into the list of all active objects and into those of its kind: from now on it is updated and drawn. Returns FALSE if a list is full
================
*/
BOOL ObjActive_AddObj(sObjGame *pObj)
{
    sObjActiveList *pList = &gObjGameActiveList.all;
    BOOL addedOK = FALSE;

    switch (pObj->type) {
    case OBJ_TYPE_SCENERY:
        addedOK = ObjActive_AddToSceneryActiveList(pObj, pObj->pInfo);
        break;
    case OBJ_TYPE_INTERACTIVE:
        addedOK = ObjActive_AddToInteractiveActiveList(pObj, pObj->pInfo);
        break;
    case OBJ_TYPE_SCRIPT:
        addedOK = ObjActive_AddToScriptActiveList(pObj);
        break;
    }

    if (addedOK) {
        addedOK = ObjActive_AddToList(pObj, pList);

        if (addedOK) {
            pObj->status |= OBJ_STATUS_ACTIVE;
        }
    }

    return addedOK;
}

/*
================
ObjActive_RemoveObj

Takes an object out of all the lists. Always returns TRUE
================
*/
BOOL ObjActive_RemoveObj(sObjGame *pObj)
{
    sObjActiveList *pList = &gObjGameActiveList.all; // our name

    ObjActive_RemoveFromList(pObj, pList);

    switch (pObj->type) {
    case OBJ_TYPE_SCENERY:
        ObjActive_RemoveFromSceneryActiveList(pObj, pObj->pInfo);
        break;
    case OBJ_TYPE_INTERACTIVE:
        ObjActive_RemoveFromInteractiveActiveList(pObj, pObj->pInfo);
        break;
    case OBJ_TYPE_SCRIPT:
        ObjActive_RemoveFromScriptActiveList(pObj);
        break;
    }

    pObj->status &= ~OBJ_STATUS_ACTIVE;

    return TRUE;
}

/*
================
ObjActive_Update

Updates every active object. One that stands in a cell only if that cell can be seen
================
*/
void ObjActive_Update(void)
{
    sObjActive *pObjActive = gpObjGameActiveList->all.pHead;
    sObjGame *pObj;
    sObjInteractive *pInteractive;
    sObjScript *pObjScript;

    Timer_StartSection(TIMER_OBJ_LIST_UPDATE);

    ObjActive_ObjTableUpdate();

    while (pObjActive) {
        pObj = pObjActive->pObj;

        if (pObj->type == OBJ_TYPE_INTERACTIVE) {
            pInteractive = pObj->pInfo;

            if (pObj->pCell) {
                if (pInteractive->pFnUpdate && Ptl_IsCellVisible(pObj->pCell)) {
                    pInteractive->pFnUpdate(pObj);
                }
            } else if (pInteractive->pFnUpdate) {
                pInteractive->pFnUpdate(pObj);
            }
        } else if (pObj->type == OBJ_TYPE_SCRIPT) {
            pObjScript = pObj->pInfo;

            if (pObjScript->pFnUpdate) {
                pObjScript->pFnUpdate(pObj);
            }
        }

        pObjActive = pObjActive->pNext;
    }

    Timer_StopSection(TIMER_OBJ_LIST_UPDATE);
}

/*
================
ObjActive_Render
================
*/
void ObjActive_Render(void)
{
    sObjActive *pObjActive = gpObjGameActiveList->all.pHead; // our name

    ObjActive_RenderActiveList(pObjActive);
}

/*
================
ObjActive_RenderByType

Draws the active objects of the kinds whose bits are set. Splines and cameras are only there for the developers, who switch them on in their menu
================
*/
void ObjActive_RenderByType(u32 typeBitfield)
{
    if (typeBitfield & 0x1) {
        sObjActive *pObjActive = gpObjGameActiveList->scenery.sceneObject.pHead; // our name

        ObjActive_RenderActiveList(pObjActive);
    }

    if (typeBitfield & 0x2) {
        sObjActive *pObjActive = gpObjGameActiveList->scenery.sceneVolume.all.pHead; // our name

        ObjActive_RenderActiveList(pObjActive);
    }

    if (typeBitfield & 0x4) {
        sObjActive *pObjActive = gpObjGameActiveList->interactive.object.all.pHead; // our name

        ObjActive_RenderActiveList(pObjActive);
    }

    if (typeBitfield & 0x8) {
        sObjActive *pObjActive = gpObjGameActiveList->interactive.character.all.pHead; // our name

        ObjActive_RenderActiveList(pObjActive);
    }

    if (typeBitfield & 0x10) {
        sObjActive *pObjActive = gpObjGameActiveList->interactive.point.all.pHead; // our name

        ObjActive_RenderActiveList(pObjActive);
    }

    if (typeBitfield & 0x20) {
        sObjActive *pObjActive = gpObjGameActiveList->interactive.volume.all.pHead; // our name

        ObjActive_RenderActiveList(pObjActive);
    }

    if ((typeBitfield & 0x80) && gpDbgDataInfo->showSplines) {
        sObjActive *pObjActive = gpObjGameActiveList->interactive.spline.pHead; // our name

        ObjActive_RenderActiveList(pObjActive);
    }

    if ((typeBitfield & 0x40) && gpDbgDataInfo->showCameras) {
        sObjActive *pObjActive = gpObjGameActiveList->interactive.camera.all.pHead; // our name

        ObjActive_RenderActiveList(pObjActive);
    }
}

/*
================
ObjActive_GetList

Returns the first element of the list of all active objects
================
*/
sObjActive *ObjActive_GetList(void)
{
    return gpObjGameActiveList->all.pHead;
}

/*
================
ObjActive_GetObjGameActiveList
================
*/
sObjGameActiveList *ObjActive_GetObjGameActiveList(void)
{
    return gpObjGameActiveList;
}

/*
================
ObjActive_GetNumActiveObj
================
*/
s32 ObjActive_GetNumActiveObj(void)
{
    return gpObjGameActiveList->all.numObjects;
}

/*
================
ObjActive_GetTablePosition

Returns an object's place in the list of all active objects, or -1. ObjActive_GetObjInfo and ObjActive_GetGameObj take it
================
*/
s32 ObjActive_GetTablePosition(sObjGame *pObj)
{
    sObjActive *pObjActive = gpObjGameActiveList->all.pHead;
    s32 iPosition = 0;

    while (pObjActive) {
        if (pObjActive->pObj == pObj) {
            return iPosition;
        }

        pObjActive = pObjActive->pNext;
        iPosition++;
    }

    return -1;
}

/*
================
ObjActive_GetGameObj

Returns the object at a place of the list of all active objects, or NULL
================
*/
sObjGame *ObjActive_GetGameObj(s32 iPosition)
{
    sObjActive *pObjActive = gpObjGameActiveList->all.pHead;
    s32 iCount = 0;

    while (pObjActive) {
        if (iCount == iPosition) {
            return pObjActive->pObj;
        }

        pObjActive = pObjActive->pNext;
        iCount++;
    }

    return NULL;
}

/*
================
ObjActive_GetObjInfo

Returns how far apart two active objects are and in which direction the first one is from the second. The numbers are their places in the list
================
*/
PtrObjActiveObjTable ObjActive_GetObjInfo(s32 iObject, s32 iComparison)
{
    return &gActiveObjTable[iObject][iComparison];
}

/*
================
ObjActive_FindByType

Collects the active objects of a type. *pNumObjGame is how many fit into ppObjGame, and afterwards how many were found
================
*/
BOOL ObjActive_FindByType(eObjType type, sObjGame **ppObjGame, u32 *pNumObjGame)
{
    sObjActive *pObjActive = gpObjGameActiveList->all.pHead;
    u32 currentObj = 0;

    while (pObjActive) {
        if (pObjActive->pObj->type == type) {
            ppObjGame[currentObj] = pObjActive->pObj;
            currentObj++;

            if (currentObj >= *pNumObjGame) {
                break;
            }
        }

        pObjActive = pObjActive->pNext;
    }

    *pNumObjGame = currentObj;

    return TRUE;
}

/*
================
ObjActive_FindBySubType

Like ObjActive_FindByType, for a kind of scenery or of interactive object. The two have the same numbers, so that a search can give both
================
*/
BOOL ObjActive_FindBySubType(u32 subType, sObjGame **ppObjGame, u32 *pNumObjGame)
{
    sObjActive *pObjActive = gpObjGameActiveList->all.pHead;
    u32 currentObj = 0;

    while (pObjActive) {
        switch (pObjActive->pObj->type) {
        case OBJ_TYPE_INTERACTIVE: {
            sObjInteractive *pObjInteractive = pObjActive->pObj->pInfo;

            if (pObjInteractive->subType == subType) {
                *ppObjGame = pObjActive->pObj;
                currentObj++;
                ppObjGame++;

                if (currentObj >= *pNumObjGame) {
                    return TRUE;
                }
            }
            break;
        }
        case OBJ_TYPE_SCENERY: {
            sObjScenery *pObjScenery = pObjActive->pObj->pInfo;

            if (pObjScenery->subType == subType) {
                *ppObjGame = pObjActive->pObj;
                currentObj++;
                ppObjGame++;

                if (currentObj >= *pNumObjGame) {
                    return TRUE;
                }
            }
            break;
        }
        }

        pObjActive = pObjActive->pNext;
    }

    *pNumObjGame = currentObj;

    return TRUE;
}

/*
================
ObjActive_BroadcastRangedMessage

Sends a message to every active object that is at most fRange away from pObj
================
*/
void ObjActive_BroadcastRangedMessage(sObjGame *pObj, f32 fRange, eObjMsg eMsg, s32 nValue)
{
    sObjActive *pObjActive = gpObjGameActiveList->all.pHead;
    u32 nID = ObjActive_GetTablePosition(pObj);
    u32 nObj;
    sObjObject *pObjObject;

    for (nObj = 0; pObjActive; pObjActive = pObjActive->pNext, nObj++) {
        sObjGame *pObjTest = pObjActive->pObj;

        if (nObj == nID) {
            continue;
        }

        if (Obj_IsObject(pObjTest)) {
            pObjObject = ((sObjInteractive *) pObjTest->pInfo)->pInfo;

            // guess: it is switched off. Such an object isn't drawn either
            if (pObjObject->properties & 0x2) {
                continue;
            }
        }

        if (ObjActive_GetObjInfo(nObj, nID)->fDistance > fRange) {
            continue;
        }

        pObjTest->objMsg.msg = eMsg;
        pObjTest->objMsg.param = nValue;
    }
}

/*
================
ObjActive_ScriptBroadcastRangedMessage

Arguments: an object, the message, its parameter, and the range
================
*/
s32 ObjActive_ScriptBroadcastRangedMessage(sVirtualMachine *pMachine)
{
    sObjGame *pObjGame = Script_GetGameObjectArg(pMachine, 1);
    eObjMsg eMsg = Script_GetIntegerArg(pMachine, 2); // our name
    s32 nValue = Script_GetIntegerArg(pMachine, 3); // our name
    f32 fRange = Script_GetRealArg(pMachine, 4); // our name

    ObjActive_BroadcastRangedMessage(pObjGame, fRange, eMsg, nValue);

    return 0;
}

/*
================
ObjActive_RenderActiveList

Draws the objects of a list from this element on. One that stands in no cell isn't drawn
================
*/
static void ObjActive_RenderActiveList(sObjActive *pObjActive)
{
    while (pObjActive) {
        sObjGame *pObj = pObjActive->pObj;

        if (pObj->pFnRender && pObj->pCell && Ptl_IsCellVisible(pObj->pCell)) {
            pObj->pFnRender(pObj);
        }

        pObjActive = pObjActive->pNext;
    }
}

/*
================
ObjActive_AddToSceneryActiveList
================
*/
static BOOL ObjActive_AddToSceneryActiveList(sObjGame *pObj, sObjScenery *pObjScenery)
{
    BOOL addedOK = FALSE;

    switch (pObjScenery->subType) {
    case OBJ_SUBTYPE_SCENEOBJECT:
        addedOK = ObjActive_AddToSceneObjectActiveList(pObj);
        break;
    case OBJ_SUBTYPE_SCENEVOLUME:
        addedOK = ObjActive_AddToSceneVolumeActiveList(pObj, pObjScenery->pInfo);
        break;
    }

    return addedOK;
}

/*
================
ObjActive_AddToSceneObjectActiveList
================
*/
static BOOL ObjActive_AddToSceneObjectActiveList(sObjGame *pObj)
{
    sObjActiveList *pList = &gObjGameActiveList.scenery.sceneObject; // our name
    BOOL addedOK; // our name

    addedOK = ObjActive_AddToList(pObj, pList);

    return addedOK;
}

/*
================
ObjActive_AddToSceneVolumeActiveList
================
*/
static BOOL ObjActive_AddToSceneVolumeActiveList(sObjGame *pObj, sObjSceneVolume *pObjSceneVolume)
{
    sObjActiveList *pList = &gObjGameActiveList.scenery.sceneVolume.all;
    BOOL addedOK = FALSE;

    switch (pObjSceneVolume->variant) {
    case OBJ_SCENEVOLUME_VARIANT_FOG:
        addedOK = ObjActive_AddToSceneVolumeFogActiveList(pObj);
        break;
    }

    if (addedOK) {
        addedOK = ObjActive_AddToList(pObj, pList);
    }

    return addedOK;
}

/*
================
ObjActive_AddToSceneVolumeFogActiveList
================
*/
static BOOL ObjActive_AddToSceneVolumeFogActiveList(sObjGame *pObj)
{
    sObjActiveList *pList = &gObjGameActiveList.scenery.sceneVolume.fog; // our name
    BOOL addedOK; // our name

    addedOK = ObjActive_AddToList(pObj, pList);

    return addedOK;
}

/*
================
ObjActive_AddToInteractiveActiveList
================
*/
static BOOL ObjActive_AddToInteractiveActiveList(sObjGame *pObj, sObjInteractive *pObjInteractive)
{
    BOOL addedOK = FALSE;

    switch (pObjInteractive->subType) {
    case OBJ_SUBTYPE_OBJECT:
        addedOK = ObjActive_AddToObjectActiveList(pObj, pObjInteractive->pInfo);
        break;
    case OBJ_SUBTYPE_CHARACTER:
        addedOK = ObjActive_AddToCharacterActiveList(pObj, pObjInteractive->pInfo);
        break;
    case OBJ_SUBTYPE_CAMERA:
        addedOK = ObjActive_AddToCameraActiveList(pObj, pObjInteractive->pInfo);
        break;
    case OBJ_SUBTYPE_POINT:
        addedOK = ObjActive_AddToPointActiveList(pObj, pObjInteractive->pInfo);
        break;
    case OBJ_SUBTYPE_SPLINE:
        addedOK = ObjActive_AddToSplineActiveList(pObj);
        break;
    case OBJ_SUBTYPE_VOLUME:
        addedOK = ObjActive_AddToVolumeActiveList(pObj, pObjInteractive->pInfo);
        break;
    case OBJ_SUBTYPE_LIGHT:
        addedOK = ObjActive_AddToLightActiveList(pObj, pObjInteractive->pInfo);
        break;
    }

    return addedOK;
}

/*
================
ObjActive_AddToObjectActiveList
================
*/
static BOOL ObjActive_AddToObjectActiveList(sObjGame *pObj, sObjObject *pObjObject)
{
    sObjActiveList *pList = &gObjGameActiveList.interactive.object.all;
    BOOL addedOK = FALSE;

    switch (pObjObject->variant) {
    case OBJ_OBJECT_VARIANT_SIMPLE:
        addedOK = ObjActive_AddToObjectSimpleActiveList(pObj);
        break;
    case OBJ_OBJECT_VARIANT_SCRIPTED:
        addedOK = ObjActive_AddToObjectScriptedActiveList(pObj);
        break;
    case OBJ_OBJECT_VARIANT_CONTAINER:
        addedOK = ObjActive_AddToObjectContainerActiveList(pObj);
        break;
    case OBJ_OBJECT_VARIANT_GUN:
        addedOK = ObjActive_AddToObjectGunActiveList(pObj);
        break;
    case OBJ_OBJECT_VARIANT_PROJECTILE:
        addedOK = ObjActive_AddToObjectProjectileActiveList(pObj);
        break;
    case OBJ_OBJECT_VARIANT_HANDWEAPON:
        addedOK = ObjActive_AddToObjectHandWeaponActiveList(pObj);
        break;
    case OBJ_OBJECT_VARIANT_SQUAD:
        addedOK = ObjActive_AddToObjectSquadActiveList(pObj);
        break;
    }

    if (addedOK) {
        addedOK = ObjActive_AddToList(pObj, pList);
    }

    return addedOK;
}

/*
================
ObjActive_AddToObjectSimpleActiveList
================
*/
static BOOL ObjActive_AddToObjectSimpleActiveList(sObjGame *pObj)
{
    sObjActiveList *pList = &gObjGameActiveList.interactive.object.simple; // our name
    BOOL addedOK; // our name

    addedOK = ObjActive_AddToList(pObj, pList);

    return addedOK;
}

/*
================
ObjActive_AddToObjectScriptedActiveList
================
*/
static BOOL ObjActive_AddToObjectScriptedActiveList(sObjGame *pObj)
{
    sObjActiveList *pList = &gObjGameActiveList.interactive.object.scripted; // our name
    BOOL addedOK; // our name

    addedOK = ObjActive_AddToList(pObj, pList);

    return addedOK;
}

/*
================
ObjActive_AddToObjectContainerActiveList
================
*/
static BOOL ObjActive_AddToObjectContainerActiveList(sObjGame *pObj)
{
    sObjActiveList *pList = &gObjGameActiveList.interactive.object.container; // our name
    BOOL addedOK; // our name

    addedOK = ObjActive_AddToList(pObj, pList);

    return addedOK;
}

/*
================
ObjActive_AddToObjectGunActiveList
================
*/
static BOOL ObjActive_AddToObjectGunActiveList(sObjGame *pObj)
{
    sObjActiveList *pList = &gObjGameActiveList.interactive.object.gun; // our name
    BOOL addedOK; // our name

    addedOK = ObjActive_AddToList(pObj, pList);

    return addedOK;
}

/*
================
ObjActive_AddToObjectProjectileActiveList
================
*/
static BOOL ObjActive_AddToObjectProjectileActiveList(sObjGame *pObj)
{
    sObjActiveList *pList = &gObjGameActiveList.interactive.object.projectile; // our name
    BOOL addedOK; // our name

    addedOK = ObjActive_AddToList(pObj, pList);

    return addedOK;
}

/*
================
ObjActive_AddToObjectHandWeaponActiveList
================
*/
static BOOL ObjActive_AddToObjectHandWeaponActiveList(sObjGame *pObj)
{
    sObjActiveList *pList = &gObjGameActiveList.interactive.object.handWeapon; // our name
    BOOL addedOK; // our name

    addedOK = ObjActive_AddToList(pObj, pList);

    return addedOK;
}

/*
================
ObjActive_AddToObjectSquadActiveList
================
*/
static BOOL ObjActive_AddToObjectSquadActiveList(sObjGame *pObj)
{
    sObjActiveList *pList = &gObjGameActiveList.interactive.object.squad; // our name
    BOOL addedOK; // our name

    addedOK = ObjActive_AddToList(pObj, pList);

    return addedOK;
}

/*
================
ObjActive_AddToCharacterActiveList
================
*/
static BOOL ObjActive_AddToCharacterActiveList(sObjGame *pObj, sObjCharacter *pObjCharacter)
{
    sObjActiveList *pList = &gObjGameActiveList.interactive.character.all;
    BOOL addedOK = FALSE;

    switch (pObjCharacter->variant) {
    case OBJ_CHARACTER_VARIANT_PLAYER:
        addedOK = ObjActive_AddToCharacterPlayerActiveList(pObj);
        break;
    case OBJ_CHARACTER_VARIANT_NPC:
        addedOK = ObjActive_AddToCharacterNPCActiveList(pObj);
        break;
    }

    if (addedOK) {
        addedOK = ObjActive_AddToList(pObj, pList);
    }

    return addedOK;
}

/*
================
ObjActive_AddToCharacterPlayerActiveList
================
*/
static BOOL ObjActive_AddToCharacterPlayerActiveList(sObjGame *pObj)
{
    sObjActiveList *pList = &gObjGameActiveList.interactive.character.player; // our name
    BOOL addedOK; // our name

    addedOK = ObjActive_AddToList(pObj, pList);

    return addedOK;
}

/*
================
ObjActive_AddToCharacterNPCActiveList
================
*/
static BOOL ObjActive_AddToCharacterNPCActiveList(sObjGame *pObj)
{
    sObjActiveList *pList = &gObjGameActiveList.interactive.character.NPC; // our name
    BOOL addedOK; // our name

    addedOK = ObjActive_AddToList(pObj, pList);

    return addedOK;
}

/*
================
ObjActive_AddToCameraActiveList
================
*/
static BOOL ObjActive_AddToCameraActiveList(sObjGame *pObj, sObjCamera *pObjCamera)
{
    sObjActiveList *pList = &gObjGameActiveList.interactive.camera.all;
    BOOL addedOK = FALSE;

    switch (pObjCamera->variant) {
    case OBJ_CAMERA_VARIANT_FOLLOW:
        addedOK = ObjActive_AddToCameraFollowActiveList(pObj);
        break;
    case OBJ_CAMERA_VARIANT_SPLINE:
        addedOK = ObjActive_AddToCameraSplineActiveList(pObj);
        break;
    case OBJ_CAMERA_VARIANT_POINT:
        addedOK = ObjActive_AddToCameraPointActiveList(pObj);
        break;
    case OBJ_CAMERA_VARIANT_BOX:
        addedOK = ObjActive_AddToCameraBoxActiveList(pObj);
        break;
    }

    if (addedOK) {
        addedOK = ObjActive_AddToList(pObj, pList);
    }

    return addedOK;
}

/*
================
ObjActive_AddToCameraFollowActiveList
================
*/
static BOOL ObjActive_AddToCameraFollowActiveList(sObjGame *pObj)
{
    sObjActiveList *pList = &gObjGameActiveList.interactive.camera.follow; // our name
    BOOL addedOK; // our name

    addedOK = ObjActive_AddToList(pObj, pList);

    return addedOK;
}

/*
================
ObjActive_AddToCameraSplineActiveList
================
*/
static BOOL ObjActive_AddToCameraSplineActiveList(sObjGame *pObj)
{
    sObjActiveList *pList = &gObjGameActiveList.interactive.camera.spline; // our name
    BOOL addedOK; // our name

    addedOK = ObjActive_AddToList(pObj, pList);

    return addedOK;
}

/*
================
ObjActive_AddToCameraPointActiveList
================
*/
static BOOL ObjActive_AddToCameraPointActiveList(sObjGame *pObj)
{
    sObjActiveList *pList = &gObjGameActiveList.interactive.camera.point; // our name
    BOOL addedOK; // our name

    addedOK = ObjActive_AddToList(pObj, pList);

    return addedOK;
}

/*
================
ObjActive_AddToCameraBoxActiveList
================
*/
static BOOL ObjActive_AddToCameraBoxActiveList(sObjGame *pObj)
{
    sObjActiveList *pList = &gObjGameActiveList.interactive.camera.box; // our name
    BOOL addedOK; // our name

    addedOK = ObjActive_AddToList(pObj, pList);

    return addedOK;
}

/*
================
ObjActive_AddToPointActiveList
================
*/
static BOOL ObjActive_AddToPointActiveList(sObjGame *pObj, sObjPoint *pObjPoint)
{
    sObjActiveList *pList = &gObjGameActiveList.interactive.point.all;
    BOOL addedOK = FALSE;

    switch (pObjPoint->variant) {
    case OBJ_POINT_VARIANT_STARTPOS:
        addedOK = ObjActive_AddToPointStartPosActiveList(pObj);
        break;
    case OBJ_POINT_VARIANT_INTEREST:
        addedOK = ObjActive_AddToPointInterestActiveList(pObj);
        break;
    case OBJ_POINT_VARIANT_EMITTER:
        addedOK = ObjActive_AddToPointEmitterActiveList(pObj);
        break;
    case OBJ_POINT_VARIANT_ACTION:
        addedOK = ObjActive_AddToPointActionActiveList(pObj);
        break;
    }

    if (addedOK) {
        addedOK = ObjActive_AddToList(pObj, pList);
    }

    return addedOK;
}

/*
================
ObjActive_AddToPointStartPosActiveList
================
*/
static BOOL ObjActive_AddToPointStartPosActiveList(sObjGame *pObj)
{
    sObjActiveList *pList = &gObjGameActiveList.interactive.point.startPos; // our name
    BOOL addedOK; // our name

    addedOK = ObjActive_AddToList(pObj, pList);

    return addedOK;
}

/*
================
ObjActive_AddToPointInterestActiveList
================
*/
static BOOL ObjActive_AddToPointInterestActiveList(sObjGame *pObj)
{
    sObjActiveList *pList = &gObjGameActiveList.interactive.point.interest; // our name
    BOOL addedOK; // our name

    addedOK = ObjActive_AddToList(pObj, pList);

    return addedOK;
}

/*
================
ObjActive_AddToPointEmitterActiveList
================
*/
static BOOL ObjActive_AddToPointEmitterActiveList(sObjGame *pObj)
{
    sObjActiveList *pList = &gObjGameActiveList.interactive.point.emitter; // our name
    BOOL addedOK; // our name

    addedOK = ObjActive_AddToList(pObj, pList);

    return addedOK;
}

/*
================
ObjActive_AddToPointActionActiveList
================
*/
static BOOL ObjActive_AddToPointActionActiveList(sObjGame *pObj)
{
    sObjActiveList *pList = &gObjGameActiveList.interactive.point.action; // our name
    BOOL addedOK; // our name

    addedOK = ObjActive_AddToList(pObj, pList);

    return addedOK;
}

/*
================
ObjActive_AddToSplineActiveList
================
*/
static BOOL ObjActive_AddToSplineActiveList(sObjGame *pObj)
{
    sObjActiveList *pList = &gObjGameActiveList.interactive.spline; // our name
    BOOL addedOK; // our name

    addedOK = ObjActive_AddToList(pObj, pList);

    return addedOK;
}

/*
================
ObjActive_AddToVolumeActiveList
================
*/
static BOOL ObjActive_AddToVolumeActiveList(sObjGame *pObj, sObjVolume *pObjVolume)
{
    sObjActiveList *pList = &gObjGameActiveList.interactive.volume.all;
    BOOL addedOK = FALSE;

    switch (pObjVolume->variant) {
    case OBJ_VOLUME_VARIANT_TRIGGER:
        addedOK = ObjActive_AddToVolumeTriggerActiveList(pObj);
        break;
    case OBJ_VOLUME_VARIANT_INTEREST:
        addedOK = ObjActive_AddToVolumeInterestActiveList(pObj);
        break;
    case OBJ_VOLUME_VARIANT_CAMERA:
        addedOK = ObjActive_AddToVolumeCameraActiveList(pObj);
        break;
    case OBJ_VOLUME_VARIANT_FOG:
        addedOK = ObjActive_AddToVolumeFogActiveList(pObj);
        break;
    }

    if (addedOK) {
        addedOK = ObjActive_AddToList(pObj, pList);
    }

    return addedOK;
}

/*
================
ObjActive_AddToVolumeTriggerActiveList
================
*/
static BOOL ObjActive_AddToVolumeTriggerActiveList(sObjGame *pObj)
{
    sObjActiveList *pList = &gObjGameActiveList.interactive.volume.trigger; // our name
    BOOL addedOK; // our name

    addedOK = ObjActive_AddToList(pObj, pList);

    return addedOK;
}

/*
================
ObjActive_AddToVolumeInterestActiveList
================
*/
static BOOL ObjActive_AddToVolumeInterestActiveList(sObjGame *pObj)
{
    sObjActiveList *pList = &gObjGameActiveList.interactive.volume.interest; // our name
    BOOL addedOK; // our name

    addedOK = ObjActive_AddToList(pObj, pList);

    return addedOK;
}

/*
================
ObjActive_AddToVolumeCameraActiveList
================
*/
static BOOL ObjActive_AddToVolumeCameraActiveList(sObjGame *pObj)
{
    sObjActiveList *pList = &gObjGameActiveList.interactive.volume.camera; // our name
    BOOL addedOK; // our name

    addedOK = ObjActive_AddToList(pObj, pList);

    return addedOK;
}

/*
================
ObjActive_AddToVolumeFogActiveList
================
*/
static BOOL ObjActive_AddToVolumeFogActiveList(sObjGame *pObj)
{
    sObjActiveList *pList = &gObjGameActiveList.interactive.volume.fog; // our name
    BOOL addedOK; // our name

    addedOK = ObjActive_AddToList(pObj, pList);

    return addedOK;
}

/*
================
ObjActive_AddToLightActiveList
================
*/
static BOOL ObjActive_AddToLightActiveList(sObjGame *pObj, sObjLight *pObjLight)
{
    sObjActiveList *pList = &gObjGameActiveList.interactive.light.all;
    BOOL addedOK = FALSE;

    switch (pObjLight->variant) {
    case OBJ_LIGHT_VARIANT_UNKNOWN:
        addedOK = ObjActive_AddToLightUnknownActiveList(pObj);
        break;
    case OBJ_LIGHT_VARIANT_AMBIENT:
        addedOK = ObjActive_AddToLightAmbientActiveList(pObj);
        break;
    case OBJ_LIGHT_VARIANT_OMNI:
        addedOK = ObjActive_AddToLightOmniActiveList(pObj);
        break;
    case OBJ_LIGHT_VARIANT_SPOT:
        addedOK = ObjActive_AddToLightSpotActiveList(pObj);
        break;
    case OBJ_LIGHT_VARIANT_DIRECT:
        addedOK = ObjActive_AddToLightDirectActiveList(pObj);
        break;
    }

    if (addedOK) {
        addedOK = ObjActive_AddToList(pObj, pList);
    }

    return addedOK;
}

/*
================
ObjActive_AddToLightUnknownActiveList
================
*/
static BOOL ObjActive_AddToLightUnknownActiveList(sObjGame *pObj)
{
    sObjActiveList *pList = &gObjGameActiveList.interactive.light.unknown; // our name
    BOOL addedOK; // our name

    addedOK = ObjActive_AddToList(pObj, pList);

    return addedOK;
}

/*
================
ObjActive_AddToLightAmbientActiveList
================
*/
static BOOL ObjActive_AddToLightAmbientActiveList(sObjGame *pObj)
{
    sObjActiveList *pList = &gObjGameActiveList.interactive.light.ambient; // our name
    BOOL addedOK; // our name

    addedOK = ObjActive_AddToList(pObj, pList);

    return addedOK;
}

/*
================
ObjActive_AddToLightOmniActiveList
================
*/
static BOOL ObjActive_AddToLightOmniActiveList(sObjGame *pObj)
{
    sObjActiveList *pList = &gObjGameActiveList.interactive.light.omni; // our name
    BOOL addedOK; // our name

    addedOK = ObjActive_AddToList(pObj, pList);

    return addedOK;
}

/*
================
ObjActive_AddToLightSpotActiveList
================
*/
static BOOL ObjActive_AddToLightSpotActiveList(sObjGame *pObj)
{
    sObjActiveList *pList = &gObjGameActiveList.interactive.light.spot; // our name
    BOOL addedOK; // our name

    addedOK = ObjActive_AddToList(pObj, pList);

    return addedOK;
}

/*
================
ObjActive_AddToLightDirectActiveList
================
*/
static BOOL ObjActive_AddToLightDirectActiveList(sObjGame *pObj)
{
    sObjActiveList *pList = &gObjGameActiveList.interactive.light.direct; // our name
    BOOL addedOK; // our name

    addedOK = ObjActive_AddToList(pObj, pList);

    return addedOK;
}

/*
================
ObjActive_AddToScriptActiveList
================
*/
static BOOL ObjActive_AddToScriptActiveList(sObjGame *pObj)
{
    sObjActiveList *pList = &gObjGameActiveList.script; // our name
    BOOL addedOK; // our name

    addedOK = ObjActive_AddToList(pObj, pList);

    return addedOK;
}

/*
================
ObjActive_AddToList

Appends an object to a list. Returns FALSE if the list is full
================
*/
static BOOL ObjActive_AddToList(sObjGame *pObj, sObjActiveList *pList)
{
    sObjActive *pNewObjActive = ObjActive_CreateListElement(pList);

    if (!pNewObjActive) {
        printf("*** WARNING: No free elements in list, cannot add object '%s' ***\n", pObj->name);
        return FALSE;
    }

    pNewObjActive->pObj = pObj;
    pList->numObjects++;

    if (pList->pHead) {
        pList->pTail->pNext = pNewObjActive;
    } else {
        pList->pHead = pNewObjActive;
    }

    pList->pTail = pNewObjActive;

    return TRUE;
}

/*
================
ObjActive_RemoveFromSceneryActiveList
================
*/
static BOOL ObjActive_RemoveFromSceneryActiveList(sObjGame *pObj, sObjScenery *pObjScenery)
{
    switch (pObjScenery->subType) {
    case OBJ_SUBTYPE_SCENEOBJECT:
        ObjActive_RemoveFromSceneObjectActiveList(pObj);
        break;
    case OBJ_SUBTYPE_SCENEVOLUME:
        ObjActive_RemoveFromSceneVolumeActiveList(pObj, pObjScenery->pInfo);
        break;
    }

    return TRUE;
}

/*
================
ObjActive_RemoveFromSceneObjectActiveList
================
*/
static BOOL ObjActive_RemoveFromSceneObjectActiveList(sObjGame *pObj)
{
    sObjActiveList *pList = &gObjGameActiveList.scenery.sceneObject; // our name

    ObjActive_RemoveFromList(pObj, pList);

    return TRUE;
}

/*
================
ObjActive_RemoveFromSceneVolumeActiveList
================
*/
static BOOL ObjActive_RemoveFromSceneVolumeActiveList(sObjGame *pObj, sObjSceneVolume *pObjSceneVolume)
{
    sObjActiveList *pList = &gObjGameActiveList.scenery.sceneVolume.all; // our name

    ObjActive_RemoveFromList(pObj, pList);

    switch (pObjSceneVolume->variant) {
    case OBJ_SCENEVOLUME_VARIANT_FOG:
        ObjActive_RemoveFromSceneVolumeFogActiveList(pObj);
        break;
    }

    return TRUE;
}

/*
================
ObjActive_RemoveFromSceneVolumeFogActiveList
================
*/
static BOOL ObjActive_RemoveFromSceneVolumeFogActiveList(sObjGame *pObj)
{
    sObjActiveList *pList = &gObjGameActiveList.scenery.sceneVolume.fog; // our name

    ObjActive_RemoveFromList(pObj, pList);

    return TRUE;
}

/*
================
ObjActive_RemoveFromInteractiveActiveList
================
*/
static BOOL ObjActive_RemoveFromInteractiveActiveList(sObjGame *pObj, sObjInteractive *pObjInteractive)
{
    switch (pObjInteractive->subType) {
    case OBJ_SUBTYPE_OBJECT:
        ObjActive_RemoveFromObjectActiveList(pObj, pObjInteractive->pInfo);
        break;
    case OBJ_SUBTYPE_CHARACTER:
        ObjActive_RemoveFromCharacterActiveList(pObj, pObjInteractive->pInfo);
        break;
    case OBJ_SUBTYPE_CAMERA:
        ObjActive_RemoveFromCameraActiveList(pObj, pObjInteractive->pInfo);
        break;
    case OBJ_SUBTYPE_POINT:
        ObjActive_RemoveFromPointActiveList(pObj, pObjInteractive->pInfo);
        break;
    case OBJ_SUBTYPE_SPLINE:
        ObjActive_RemoveFromSplineActiveList(pObj);
        break;
    case OBJ_SUBTYPE_VOLUME:
        ObjActive_RemoveFromVolumeActiveList(pObj, pObjInteractive->pInfo);
        break;
    case OBJ_SUBTYPE_LIGHT:
        ObjActive_RemoveFromLightActiveList(pObj, pObjInteractive->pInfo);
        break;
    }

    return TRUE;
}

/*
================
ObjActive_RemoveFromObjectActiveList
================
*/
static BOOL ObjActive_RemoveFromObjectActiveList(sObjGame *pObj, sObjObject *pObjObject)
{
    sObjActiveList *pList = &gObjGameActiveList.interactive.object.all; // our name

    ObjActive_RemoveFromList(pObj, pList);

    switch (pObjObject->variant) {
    case OBJ_OBJECT_VARIANT_SIMPLE:
        ObjActive_RemoveFromObjectSimpleActiveList(pObj);
        break;
    case OBJ_OBJECT_VARIANT_SCRIPTED:
        ObjActive_RemoveFromObjectScriptedActiveList(pObj);
        break;
    case OBJ_OBJECT_VARIANT_CONTAINER:
        ObjActive_RemoveFromObjectContainerActiveList(pObj);
        break;
    case OBJ_OBJECT_VARIANT_GUN:
        ObjActive_RemoveFromObjectGunActiveList(pObj);
        break;
    case OBJ_OBJECT_VARIANT_PROJECTILE:
        ObjActive_RemoveFromObjectProjectileActiveList(pObj);
        break;
    case OBJ_OBJECT_VARIANT_HANDWEAPON:
        ObjActive_RemoveFromObjectHandWeaponActiveList(pObj);
        break;
    }

    return TRUE;
}

/*
================
ObjActive_RemoveFromObjectSimpleActiveList
================
*/
static BOOL ObjActive_RemoveFromObjectSimpleActiveList(sObjGame *pObj)
{
    sObjActiveList *pList = &gObjGameActiveList.interactive.object.simple; // our name

    ObjActive_RemoveFromList(pObj, pList);

    return TRUE;
}

/*
================
ObjActive_RemoveFromObjectScriptedActiveList
================
*/
static BOOL ObjActive_RemoveFromObjectScriptedActiveList(sObjGame *pObj)
{
    sObjActiveList *pList = &gObjGameActiveList.interactive.object.scripted; // our name

    ObjActive_RemoveFromList(pObj, pList);

    return TRUE;
}

/*
================
ObjActive_RemoveFromObjectContainerActiveList
================
*/
static BOOL ObjActive_RemoveFromObjectContainerActiveList(sObjGame *pObj)
{
    sObjActiveList *pList = &gObjGameActiveList.interactive.object.container; // our name

    ObjActive_RemoveFromList(pObj, pList);

    return TRUE;
}

/*
================
ObjActive_RemoveFromObjectGunActiveList
================
*/
static BOOL ObjActive_RemoveFromObjectGunActiveList(sObjGame *pObj)
{
    sObjActiveList *pList = &gObjGameActiveList.interactive.object.gun; // our name

    ObjActive_RemoveFromList(pObj, pList);

    return TRUE;
}

/*
================
ObjActive_RemoveFromObjectProjectileActiveList
================
*/
static BOOL ObjActive_RemoveFromObjectProjectileActiveList(sObjGame *pObj)
{
    sObjActiveList *pList = &gObjGameActiveList.interactive.object.projectile; // our name

    ObjActive_RemoveFromList(pObj, pList);

    return TRUE;
}

/*
================
ObjActive_RemoveFromObjectHandWeaponActiveList
================
*/
static BOOL ObjActive_RemoveFromObjectHandWeaponActiveList(sObjGame *pObj)
{
    sObjActiveList *pList = &gObjGameActiveList.interactive.object.handWeapon; // our name

    ObjActive_RemoveFromList(pObj, pList);

    return TRUE;
}

/*
================
ObjActive_RemoveFromCharacterActiveList
================
*/
static BOOL ObjActive_RemoveFromCharacterActiveList(sObjGame *pObj, sObjCharacter *pObjCharacter)
{
    sObjActiveList *pList = &gObjGameActiveList.interactive.character.all; // our name

    ObjActive_RemoveFromList(pObj, pList);

    switch (pObjCharacter->variant) {
    case OBJ_CHARACTER_VARIANT_PLAYER:
        ObjActive_RemoveFromCharacterPlayerActiveList(pObj);
        break;
    case OBJ_CHARACTER_VARIANT_NPC:
        ObjActive_RemoveFromCharacterNPCActiveList(pObj);
        break;
    }

    return TRUE;
}

/*
================
ObjActive_RemoveFromCharacterPlayerActiveList
================
*/
static BOOL ObjActive_RemoveFromCharacterPlayerActiveList(sObjGame *pObj)
{
    sObjActiveList *pList = &gObjGameActiveList.interactive.character.player; // our name

    ObjActive_RemoveFromList(pObj, pList);

    return TRUE;
}

/*
================
ObjActive_RemoveFromCharacterNPCActiveList
================
*/
static BOOL ObjActive_RemoveFromCharacterNPCActiveList(sObjGame *pObj)
{
    sObjActiveList *pList = &gObjGameActiveList.interactive.character.NPC; // our name

    ObjActive_RemoveFromList(pObj, pList);

    return TRUE;
}

/*
================
ObjActive_RemoveFromCameraActiveList
================
*/
static BOOL ObjActive_RemoveFromCameraActiveList(sObjGame *pObj, sObjCamera *pObjCamera)
{
    sObjActiveList *pList = &gObjGameActiveList.interactive.camera.all; // our name

    ObjActive_RemoveFromList(pObj, pList);

    switch (pObjCamera->variant) {
    case OBJ_CAMERA_VARIANT_FOLLOW:
        ObjActive_RemoveFromCameraFollowActiveList(pObj);
        break;
    case OBJ_CAMERA_VARIANT_SPLINE:
        ObjActive_RemoveFromCameraSplineActiveList(pObj);
        break;
    case OBJ_CAMERA_VARIANT_POINT:
        ObjActive_RemoveFromCameraPointActiveList(pObj);
        break;
    case OBJ_CAMERA_VARIANT_BOX:
        ObjActive_RemoveFromCameraBoxActiveList(pObj);
        break;
    }

    return TRUE;
}

/*
================
ObjActive_RemoveFromCameraFollowActiveList
================
*/
static BOOL ObjActive_RemoveFromCameraFollowActiveList(sObjGame *pObj)
{
    sObjActiveList *pList = &gObjGameActiveList.interactive.camera.follow; // our name

    ObjActive_RemoveFromList(pObj, pList);

    return TRUE;
}

/*
================
ObjActive_RemoveFromCameraSplineActiveList
================
*/
static BOOL ObjActive_RemoveFromCameraSplineActiveList(sObjGame *pObj)
{
    sObjActiveList *pList = &gObjGameActiveList.interactive.camera.spline; // our name

    ObjActive_RemoveFromList(pObj, pList);

    return TRUE;
}

/*
================
ObjActive_RemoveFromCameraPointActiveList
================
*/
static BOOL ObjActive_RemoveFromCameraPointActiveList(sObjGame *pObj)
{
    sObjActiveList *pList = &gObjGameActiveList.interactive.camera.point; // our name

    ObjActive_RemoveFromList(pObj, pList);

    return TRUE;
}

/*
================
ObjActive_RemoveFromCameraBoxActiveList
================
*/
static BOOL ObjActive_RemoveFromCameraBoxActiveList(sObjGame *pObj)
{
    sObjActiveList *pList = &gObjGameActiveList.interactive.camera.box; // our name

    ObjActive_RemoveFromList(pObj, pList);

    return TRUE;
}

/*
================
ObjActive_RemoveFromPointActiveList
================
*/
static BOOL ObjActive_RemoveFromPointActiveList(sObjGame *pObj, sObjPoint *pObjPoint)
{
    sObjActiveList *pList = &gObjGameActiveList.interactive.point.all; // our name

    ObjActive_RemoveFromList(pObj, pList);

    switch (pObjPoint->variant) {
    case OBJ_POINT_VARIANT_STARTPOS:
        ObjActive_RemoveFromPointStartPosActiveList(pObj);
        break;
    case OBJ_POINT_VARIANT_INTEREST:
        ObjActive_RemoveFromPointInterestActiveList(pObj);
        break;
    case OBJ_POINT_VARIANT_EMITTER:
        ObjActive_RemoveFromPointEmitterActiveList(pObj);
        break;
    case OBJ_POINT_VARIANT_ACTION:
        ObjActive_RemoveFromPointActionActiveList(pObj);
        break;
    }

    return TRUE;
}

/*
================
ObjActive_RemoveFromPointStartPosActiveList
================
*/
static BOOL ObjActive_RemoveFromPointStartPosActiveList(sObjGame *pObj)
{
    sObjActiveList *pList = &gObjGameActiveList.interactive.point.startPos; // our name

    ObjActive_RemoveFromList(pObj, pList);

    return TRUE;
}

/*
================
ObjActive_RemoveFromPointInterestActiveList
================
*/
static BOOL ObjActive_RemoveFromPointInterestActiveList(sObjGame *pObj)
{
    sObjActiveList *pList = &gObjGameActiveList.interactive.point.interest; // our name

    ObjActive_RemoveFromList(pObj, pList);

    return TRUE;
}

/*
================
ObjActive_RemoveFromPointEmitterActiveList
================
*/
static BOOL ObjActive_RemoveFromPointEmitterActiveList(sObjGame *pObj)
{
    sObjActiveList *pList = &gObjGameActiveList.interactive.point.emitter; // our name

    ObjActive_RemoveFromList(pObj, pList);

    return TRUE;
}

/*
================
ObjActive_RemoveFromPointActionActiveList
================
*/
static BOOL ObjActive_RemoveFromPointActionActiveList(sObjGame *pObj)
{
    sObjActiveList *pList = &gObjGameActiveList.interactive.point.action; // our name

    ObjActive_RemoveFromList(pObj, pList);

    return TRUE;
}

/*
================
ObjActive_RemoveFromSplineActiveList
================
*/
static BOOL ObjActive_RemoveFromSplineActiveList(sObjGame *pObj)
{
    sObjActiveList *pList = &gObjGameActiveList.interactive.spline; // our name

    ObjActive_RemoveFromList(pObj, pList);

    return TRUE;
}

/*
================
ObjActive_RemoveFromVolumeActiveList
================
*/
static BOOL ObjActive_RemoveFromVolumeActiveList(sObjGame *pObj, sObjVolume *pObjVolume)
{
    sObjActiveList *pList = &gObjGameActiveList.interactive.volume.all; // our name

    ObjActive_RemoveFromList(pObj, pList);

    switch (pObjVolume->variant) {
    case OBJ_VOLUME_VARIANT_TRIGGER:
        ObjActive_RemoveFromVolumeTriggerActiveList(pObj);
        break;
    case OBJ_VOLUME_VARIANT_INTEREST:
        ObjActive_RemoveFromVolumeInterestActiveList(pObj);
        break;
    case OBJ_VOLUME_VARIANT_CAMERA:
        ObjActive_RemoveFromVolumeCameraActiveList(pObj);
        break;
    case OBJ_VOLUME_VARIANT_FOG:
        ObjActive_RemoveFromVolumeFogActiveList(pObj);
        break;
    }

    return TRUE;
}

/*
================
ObjActive_RemoveFromVolumeTriggerActiveList
================
*/
static BOOL ObjActive_RemoveFromVolumeTriggerActiveList(sObjGame *pObj)
{
    sObjActiveList *pList = &gObjGameActiveList.interactive.volume.trigger; // our name

    ObjActive_RemoveFromList(pObj, pList);

    return TRUE;
}

/*
================
ObjActive_RemoveFromVolumeInterestActiveList
================
*/
static BOOL ObjActive_RemoveFromVolumeInterestActiveList(sObjGame *pObj)
{
    sObjActiveList *pList = &gObjGameActiveList.interactive.volume.interest; // our name

    ObjActive_RemoveFromList(pObj, pList);

    return TRUE;
}

/*
================
ObjActive_RemoveFromVolumeCameraActiveList
================
*/
static BOOL ObjActive_RemoveFromVolumeCameraActiveList(sObjGame *pObj)
{
    sObjActiveList *pList = &gObjGameActiveList.interactive.volume.camera; // our name

    ObjActive_RemoveFromList(pObj, pList);

    return TRUE;
}

/*
================
ObjActive_RemoveFromVolumeFogActiveList
================
*/
static BOOL ObjActive_RemoveFromVolumeFogActiveList(sObjGame *pObj)
{
    sObjActiveList *pList = &gObjGameActiveList.interactive.volume.fog; // our name

    ObjActive_RemoveFromList(pObj, pList);

    return TRUE;
}

/*
================
ObjActive_RemoveFromLightActiveList
================
*/
static BOOL ObjActive_RemoveFromLightActiveList(sObjGame *pObj, sObjLight *pObjLight)
{
    sObjActiveList *pList = &gObjGameActiveList.interactive.light.all; // our name

    ObjActive_RemoveFromList(pObj, pList);

    switch (pObjLight->variant) {
    case OBJ_LIGHT_VARIANT_UNKNOWN:
        ObjActive_RemoveFromLightUnknownActiveList(pObj);
        break;
    case OBJ_LIGHT_VARIANT_AMBIENT:
        ObjActive_RemoveFromLightAmbientActiveList(pObj);
        break;
    case OBJ_LIGHT_VARIANT_OMNI:
        ObjActive_RemoveFromLightOmniActiveList(pObj);
        break;
    case OBJ_LIGHT_VARIANT_SPOT:
        ObjActive_RemoveFromLightSpotActiveList(pObj);
        break;
    case OBJ_LIGHT_VARIANT_DIRECT:
        ObjActive_RemoveFromLightDirectActiveList(pObj);
        break;
    }

    return TRUE;
}

/*
================
ObjActive_RemoveFromLightUnknownActiveList
================
*/
static BOOL ObjActive_RemoveFromLightUnknownActiveList(sObjGame *pObj)
{
    sObjActiveList *pList = &gObjGameActiveList.interactive.light.unknown; // our name

    ObjActive_RemoveFromList(pObj, pList);

    return TRUE;
}

/*
================
ObjActive_RemoveFromLightAmbientActiveList
================
*/
static BOOL ObjActive_RemoveFromLightAmbientActiveList(sObjGame *pObj)
{
    sObjActiveList *pList = &gObjGameActiveList.interactive.light.ambient; // our name

    ObjActive_RemoveFromList(pObj, pList);

    return TRUE;
}

/*
================
ObjActive_RemoveFromLightOmniActiveList
================
*/
static BOOL ObjActive_RemoveFromLightOmniActiveList(sObjGame *pObj)
{
    sObjActiveList *pList = &gObjGameActiveList.interactive.light.omni; // our name

    ObjActive_RemoveFromList(pObj, pList);

    return TRUE;
}

/*
================
ObjActive_RemoveFromLightSpotActiveList
================
*/
static BOOL ObjActive_RemoveFromLightSpotActiveList(sObjGame *pObj)
{
    sObjActiveList *pList = &gObjGameActiveList.interactive.light.spot; // our name

    ObjActive_RemoveFromList(pObj, pList);

    return TRUE;
}

/*
================
ObjActive_RemoveFromLightDirectActiveList
================
*/
static BOOL ObjActive_RemoveFromLightDirectActiveList(sObjGame *pObj)
{
    sObjActiveList *pList = &gObjGameActiveList.interactive.light.direct; // our name

    ObjActive_RemoveFromList(pObj, pList);

    return TRUE;
}

/*
================
ObjActive_RemoveFromScriptActiveList
================
*/
static BOOL ObjActive_RemoveFromScriptActiveList(sObjGame *pObj)
{
    sObjActiveList *pList = &gObjGameActiveList.script; // our name

    ObjActive_RemoveFromList(pObj, pList);

    return TRUE;
}

/*
================
ObjActive_RemoveFromList

Takes an object out of a list, if it is in it. Always returns TRUE
================
*/
static BOOL ObjActive_RemoveFromList(sObjGame *pObj, sObjActiveList *pList)
{
    sObjActive *pObjActive = pList->pHead;
    sObjActive *pLastObjActive = NULL;

    while (pObjActive) {
        if (pObjActive->pObj == pObj) {
            if (pLastObjActive) {
                pLastObjActive->pNext = pObjActive->pNext;
                pObjActive->pNext = NULL;
                pObjActive->pObj = NULL;

                if (!pLastObjActive->pNext) {
                    pList->pTail = pLastObjActive;
                }
            } else {
                pObjActive->pObj = NULL;
                pList->pHead = pObjActive->pNext;
                pObjActive->pNext = NULL;
            }

            pList->numObjects--;
            break;
        }

        pLastObjActive = pObjActive;
        pObjActive = pObjActive->pNext;
    }

    return TRUE;
}

/*
================
ObjActive_CreateListElement

Returns an element of the list's buffer that isn't in use, or NULL
================
*/
static sObjActive *ObjActive_CreateListElement(sObjActiveList *pList)
{
    u32 i;

    for (i = 0; i < MAX_ACTIVE_OBJ; i++) {
        if (!pList->buffer[i].pObj) {
            return &pList->buffer[i];
        }
    }

    return NULL;
}

/*
================
ObjActive_ObjTableUpdate

Works out the distance and the direction between each two active objects
================
*/
static void ObjActive_ObjTableUpdate(void)
{
    sObjActive *pColumn = gpObjGameActiveList->all.pHead;
    sObjActive *pRow;
    sObjGame *pColumnObj;
    sObjGame *pRowObj;
    s32 i = 0;
    s32 j = 1;

    if (gpObjGameActiveList->all.pHead) {
        pRow = pColumn->pNext;
    }

    while (pColumn) {
        while (pRow) {
            pColumnObj = pColumn->pObj;
            pRowObj = pRow->pObj;

            Vec3_Sub(&gActiveObjTable[i][j].dirVector, &pColumnObj->pos, &pRowObj->pos);
            Vec3_Copy(&gActiveObjTable[i][j].dirNormal, &gActiveObjTable[i][j].dirVector);
            gActiveObjTable[i][j].fDistance = Vec3_Norm(&gActiveObjTable[i][j].dirNormal);
            gActiveObjTable[i][j].fDistanceSquared = Math_Sqr(gActiveObjTable[i][j].fDistance);

            Vec3_ScaleCopy(&gActiveObjTable[j][i].dirNormal, &gActiveObjTable[i][j].dirNormal, -1.0f);
            Vec3_ScaleCopy(&gActiveObjTable[j][i].dirVector, &gActiveObjTable[i][j].dirVector, -1.0f);
            gActiveObjTable[j][i].fDistance = gActiveObjTable[i][j].fDistance;
            gActiveObjTable[j][i].fDistanceSquared = gActiveObjTable[i][j].fDistanceSquared;

            pRow = pRow->pNext;
            j++;
        }

        pColumn = pColumn->pNext;
        i++;

        if (pColumn) {
            j = i + 1;
            pRow = pColumn->pNext;
        }
    }
}
