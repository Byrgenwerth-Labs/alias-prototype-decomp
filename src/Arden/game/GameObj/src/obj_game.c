// obj_game.c -- the objects of a level: loading, script functions, and finding things by name

#include "common.h"
#include "Core/game/maths/inc/ps2_vecmat.h"
#include "Core/game/maths/inc/maths.h"
#include "Core/game/maths/inc/ps2_qtn.h"
#include "Core/game/timer/inc/timer.h"
#include "Arden/game/scriptvm/inc/builtin.h"
#include "Arden/game/scriptvm/inc/stackobj.h"
#include "Core/game/maths/inc/mathtrig.h"
#include "Arden/game/GameObj/inc/obj_game.h"
#include "Arden/game/GameObj/inc/obj_object.h"
#include "Arden/game/BCWorld/inc/bcworld.h"
#include "Arden/game/GameObj/inc/obj_character.h"

#define MAX_NAME_LENGTH 128 // our name
#define NAME_WORDS (MAX_NAME_LENGTH / sizeof(u32)) // our name: from one name to the next in a level file

static void TempFixupNameSpace(u32 *pGameObjData, u32 *pNameOffset);
static sRdrShape *Obj_FindDynamicObjectShape(char *szName);
static sColDynobInfo *Obj_FindDynamicObjectCol(char *szName);
static sDynobAnimMesh *Obj_FindDynamicObject(char *szName);
static sDynobAnim *Obj_FindDynamicObjectAnim(char *szName);
static sAnimSet *Obj_FindAnimSet(char *szName, sBCWorld *pWorld);
static sRdrSkin *Obj_FindSkin(char *szName, sBCWorld *pWorld);
static void ObjScenery_Construct(sObjGame *pObjGame, sObjScenery *pObjScenery, u8 *pGameObjData);
static void ObjInteractive_Construct(sObjGame *pObjGame, sObjInteractive *pObjInteractive, u8 *pGameObjData);
static void ObjScript_Construct(sObjGame *pObjGame, sObjScript *pObjScript, u8 *pGameObjData);

u8 gCurrentPlayer = 0;
u32 gNumGameObjects = 0;
u32 *gpGameObjData;

/*
================
Obj_Construct

Prepares the objects of a level after loading. pGameObjData is a number of objects, that many distances to them, and the distance to the
names; the distances become addresses
================
*/
void Obj_Construct(u32 *pGameObjData)
{
    u32 i;
    u32 *pOffset;

    gpGameObjData = pGameObjData;
    gNumGameObjects = *pGameObjData;
    pOffset = pGameObjData + 1;

    for (i = 0; i < gNumGameObjects; i++) {
        sObjGame *pObjGame; // our name

        *pOffset = (u32) ((u8 *) pGameObjData + *pOffset);
        pObjGame = (sObjGame *) *pOffset;

        pObjGame->pCell = NULL;
        pObjGame->pInfo = (u8 *) pGameObjData + (u32) pObjGame->pInfo;

        switch (pObjGame->type) {
        case OBJ_TYPE_SCENERY:
            ObjScenery_Construct(pObjGame, pObjGame->pInfo, (u8 *) pGameObjData);
            break;
        case OBJ_TYPE_INTERACTIVE:
            ObjInteractive_Construct(pObjGame, pObjGame->pInfo, (u8 *) pGameObjData);
            break;
        case OBJ_TYPE_SCRIPT:
            ObjScript_Construct(pObjGame, pObjGame->pInfo, (u8 *) pGameObjData);
            break;
        }

        pOffset++;
    }

    TempFixupNameSpace(pGameObjData, pOffset);
    Obj_PrepareAll(pGameObjData);
}

/*
================
TempFixupNameSpace

Puts addresses where a level file has numbers of names: shapes, animations, skins, scripts, and the objects that other objects belong to. -1 is no
name. pNameOffset is where the names begin
================
*/
static void TempFixupNameSpace(u32 *pGameObjData, u32 *pNameOffset)
{
    u32 *pNameList = (u32 *) ((u8 *) pGameObjData + *pNameOffset);
    u32 *pOffset = pGameObjData + 1;
    u32 i;
    u32 lp;
    u32 idx;
    sObjGame *pObjGame;
    sObjGame *pObjGame_Search;
    sObjScenery *pObjScenery;
    sObjInteractive *pObjInteractive;
    sObjScript *pObjScript;
    sObjSceneObject *pSceneObject;
    sObjObject *pObjObject;
    sObjCamera *pObjCamera;
    sObjVolume *pObjVolume;
    sObjVolumeCamera *pVolCamera;
    sObjObjectContainer *pObjectContainer;
    sObjObjectGun *pObjectGun;
    sObjSquad *pObjSquad;
    sObjCameraSpline *pCameraSpline;
    sObjCameraBox *pCameraBox;
    char nameStr[128];
    u32 *pFindObj;

    // BUG: a name that is empty or too long goes on with the next number but the same object, so that the last objects are left out. The loops over
    // messages and agents below do the same
    for (i = 0; i < gNumGameObjects; i++) {
        pObjGame = (sObjGame *) *pOffset;

        switch (pObjGame->type) {
        case OBJ_TYPE_SCRIPT:
            pObjScript = pObjGame->pInfo;

            if ((s32) pObjScript->pMachine != -1) {
                strcpy(nameStr, (char *) (pNameList + (u32) pObjScript->pMachine * NAME_WORDS));

                if (strlen(nameStr) == 0 || strlen(nameStr) > MAX_NAME_LENGTH) {
                    continue;
                }

                Scr_Setup(nameStr, pObjGame);
            }
            break;
        case OBJ_TYPE_SCENERY:
            pObjScenery = pObjGame->pInfo;

            if (pObjScenery->subType == OBJ_SUBTYPE_SCENEOBJECT) {
                pSceneObject = pObjScenery->pInfo;

                if ((s32) pSceneObject->pShape != -1) {
                    pSceneObject->pShape = Obj_FindDynamicObjectShape((char *) (pNameList + (u32) pSceneObject->pShape * NAME_WORDS));
                }
            }
            break;
        case OBJ_TYPE_INTERACTIVE:
            pObjInteractive = pObjGame->pInfo;

            if (pObjInteractive->numScriptMsgs > 0) {
                u32 lp_gameObj;
                sObjScriptMsg *pObjScriptMsg = pObjInteractive->pScriptMsg;

                for (lp_gameObj = 0; lp_gameObj < pObjInteractive->numScriptMsgs; lp_gameObj++) {
                    if ((s32) pObjScriptMsg->pObjGame != -1) {
                        strcpy(nameStr, (char *) (pNameList + (u32) pObjScriptMsg->pObjGame * NAME_WORDS));

                        if (strlen(nameStr) == 0 || strlen(nameStr) > MAX_NAME_LENGTH) {
                            continue;
                        }

                        pFindObj = pGameObjData + 1;

                        for (lp = 0; lp < gNumGameObjects; lp++) {
                            pObjGame_Search = (sObjGame *) *pFindObj;

                            if (strcmp(nameStr, pObjGame_Search->name) == 0) {
                                pObjScriptMsg->pObjGame = pObjGame_Search;
                                break;
                            }

                            pFindObj++;
                        }
                    }

                    pObjScriptMsg++;
                }
            }

            if ((s32) pObjInteractive->pMachine != -1) {
                strcpy(nameStr, (char *) (pNameList + (u32) pObjInteractive->pMachine * NAME_WORDS));

                if (strlen(nameStr) == 0 || strlen(nameStr) > MAX_NAME_LENGTH) {
                    continue;
                }

                Scr_Setup(nameStr, pObjGame);
            }

            switch (pObjInteractive->subType) {
            case OBJ_SUBTYPE_OBJECT:
                pObjObject = pObjInteractive->pInfo;

                if ((s32) pObjObject->dynobCtrl.pShapeData != -1) {
                    pObjObject->pColInfo = Obj_FindDynamicObjectCol((char *) (pNameList + (u32) pObjObject->dynobCtrl.pShapeData * NAME_WORDS));

                    if (pObjObject->pColInfo) {
                        Vec3_Copy(&pObjObject->colData.vColOffset, &pObjObject->pColInfo->vColOffset);
                        Vec3_Copy(&pObjObject->colData.vColVol, &pObjObject->pColInfo->vColVol);
                        ObjObject_ConstructColisionVolume(pObjGame);
                    }

                    DynobAnim_InstallMesh(&pObjObject->dynobCtrl,
                            Obj_FindDynamicObject((char *) (pNameList + (u32) pObjObject->dynobCtrl.pShapeData * NAME_WORDS)));
                    memset(&pObjObject->dynobOutput, 0, sizeof(pObjObject->dynobOutput));

                    if ((s32) pObjObject->dynobCtrl.pAnim != -1) {
                        DynobAnim_InstallAnim(&pObjObject->dynobCtrl,
                                Obj_FindDynamicObjectAnim((char *) (pNameList + (u32) pObjObject->dynobCtrl.pAnim * NAME_WORDS)));
                        memset(&pObjObject->dynobOutput, 0, sizeof(pObjObject->dynobOutput));
                        DynobAnim_OutputGameFrame(&pObjObject->dynobOutput, &pObjObject->dynobCtrl, 0.0f, &pObjGame->pos, NULL, &pObjGame->mat);
                    } else {
                        pObjObject->dynobCtrl.pAnim = NULL;
                        DynobAnim_OutputStandardFrame(&pObjObject->dynobOutput, &pObjObject->dynobCtrl, &pObjGame->pos, NULL, &pObjGame->mat);
                    }
                }

                switch (pObjObject->variant) {
                case OBJ_OBJECT_VARIANT_SCRIPTED:
                    break;
                case OBJ_OBJECT_VARIANT_CONTAINER:
                    pObjectContainer = pObjObject->pInfo;

                    if ((s32) pObjectContainer->pContents != -1) {
                        strcpy(nameStr, (char *) (pNameList + (u32) pObjectContainer->pContents * NAME_WORDS));

                        if (strlen(nameStr) == 0 || strlen(nameStr) > MAX_NAME_LENGTH) {
                            continue;
                        }

                        pFindObj = pGameObjData + 1;

                        for (lp = 0; lp < gNumGameObjects; lp++) {
                            pObjGame_Search = (sObjGame *) *pFindObj;

                            if (strcmp(nameStr, pObjGame_Search->name) == 0) {
                                pObjectContainer->pContents = pObjGame_Search;
                                break;
                            }

                            pFindObj++;
                        }
                    }
                    break;
                case OBJ_OBJECT_VARIANT_GUN:
                    pObjectGun = pObjObject->pInfo;

                    if ((s32) pObjectGun->pProjectile != -1) {
                        strcpy(nameStr, (char *) (pNameList + (u32) pObjectGun->pProjectile * NAME_WORDS));

                        if (strlen(nameStr) == 0 || strlen(nameStr) > MAX_NAME_LENGTH) {
                            continue;
                        }

                        pFindObj = pGameObjData + 1;

                        for (lp = 0; lp < gNumGameObjects; lp++) {
                            pObjGame_Search = (sObjGame *) *pFindObj;

                            if (strcmp(nameStr, pObjGame_Search->name) == 0) {
                                pObjectGun->pProjectile = pObjGame_Search;
                                break;
                            }

                            pFindObj++;
                        }
                    }
                    break;
                case OBJ_OBJECT_VARIANT_PROJECTILE:
                    break;
                case OBJ_OBJECT_VARIANT_HANDWEAPON:
                    break;
                case OBJ_OBJECT_VARIANT_SQUAD:
                    pObjSquad = pObjObject->pInfo;

                    for (idx = 0; idx < pObjSquad->iNumSquadAgents; idx++) {
                        if ((s32) pObjSquad->pSquadAgents[idx] != -1) {
                            strcpy(nameStr, (char *) (pNameList + (u32) pObjSquad->pSquadAgents[idx] * NAME_WORDS));

                            if (strlen(nameStr) == 0 || strlen(nameStr) > MAX_NAME_LENGTH) {
                                continue;
                            }

                            pFindObj = pGameObjData + 1;

                            for (lp = 0; lp < gNumGameObjects; lp++) {
                                pObjGame_Search = (sObjGame *) *pFindObj;

                                if (strcmp(nameStr, pObjGame_Search->name) == 0) {
                                    pObjSquad->pSquadAgents[idx] = pObjGame_Search;
                                    break;
                                }

                                pFindObj++;
                            }
                        }
                    }
                    break;
                }
                break;
            case OBJ_SUBTYPE_CAMERA:
                pObjCamera = pObjInteractive->pInfo;

                switch (pObjCamera->variant) {
                case OBJ_CAMERA_VARIANT_SPLINE:
                    pCameraSpline = pObjCamera->pInfo;

                    if ((s32) pCameraSpline->pSpline != -1) {
                        strcpy(nameStr, (char *) (pNameList + (u32) pCameraSpline->pSpline * NAME_WORDS));

                        if (strlen(nameStr) == 0 || strlen(nameStr) > MAX_NAME_LENGTH) {
                            continue;
                        }

                        pFindObj = pGameObjData + 1;

                        for (lp = 0; lp < gNumGameObjects; lp++) {
                            pObjGame_Search = (sObjGame *) *pFindObj;

                            if (strcmp(nameStr, pObjGame_Search->name) == 0) {
                                pCameraSpline->pSpline = pObjGame_Search;
                                break;
                            }

                            pFindObj++;
                        }
                    }
                    break;
                case OBJ_CAMERA_VARIANT_BOX:
                    pCameraBox = pObjCamera->pInfo;

                    if ((s32) pCameraBox->pVolume != -1) {
                        strcpy(nameStr, (char *) (pNameList + (u32) pCameraBox->pVolume * NAME_WORDS));

                        if (strlen(nameStr) == 0 || strlen(nameStr) > MAX_NAME_LENGTH) {
                            continue;
                        }

                        pFindObj = pGameObjData + 1;

                        for (lp = 0; lp < gNumGameObjects; lp++) {
                            pObjGame_Search = (sObjGame *) *pFindObj;

                            if (strcmp(nameStr, pObjGame_Search->name) == 0) {
                                pCameraBox->pVolume = pObjGame_Search;
                                break;
                            }

                            pFindObj++;
                        }
                    }
                    break;
                }
                break;
            case OBJ_SUBTYPE_POINT:
                break;
            case OBJ_SUBTYPE_SPLINE:
                break;
            case OBJ_SUBTYPE_VOLUME:
                pObjVolume = pObjInteractive->pInfo;

                switch (pObjVolume->variant) {
                case OBJ_VOLUME_VARIANT_TRIGGER:
                    break;
                case OBJ_VOLUME_VARIANT_CAMERA:
                    pVolCamera = pObjVolume->pInfo;

                    if ((s32) pVolCamera->pCameraObj != -1) {
                        strcpy(nameStr, (char *) (pNameList + (u32) pVolCamera->pCameraObj * NAME_WORDS));

                        if (strlen(nameStr) == 0 || strlen(nameStr) > MAX_NAME_LENGTH) {
                            continue;
                        }

                        pFindObj = pGameObjData + 1;

                        for (lp = 0; lp < gNumGameObjects; lp++) {
                            pObjGame_Search = (sObjGame *) *pFindObj;

                            if (strcmp(nameStr, pObjGame_Search->name) == 0) {
                                pVolCamera->pCameraObj = pObjGame_Search;
                                break;
                            }

                            pFindObj++;
                        }
                    }
                    break;
                }
                break;
            case OBJ_SUBTYPE_CHARACTER: {
                sObjCharacter *pChar = ((sObjInteractive *) pObjGame->pInfo)->pInfo;
                char *szName;
                sBCWorld *pWorld = gpFemaleChars;

                if (pChar->variant == OBJ_CHARACTER_VARIANT_NPC) {
                    if (gabCharacterNPCSkeleton[((sObjCharacterNPC *) pChar->pInfo)->eNPCType] == CHAR_SKELETON_BASIC_MALE) {
                        pWorld = gpMaleChars;
                    }
                }

                if ((s32) pChar->pSkin == -1 || (s32) pChar->pAnimSet == -1) {
                    pChar->pSkin = NULL;
                    pChar->pAnimSet = NULL;
                    break;
                }

                szName = (char *) (pNameList + (u32) pChar->pSkin * NAME_WORDS);
                pChar->pSkin = Obj_FindSkin(szName, pWorld);

                if (!pChar->pSkin) {
                    // Not in the file for this sex: try the other one
                    if (pWorld == gpFemaleChars) {
                        pWorld = gpMaleChars;
                    } else {
                        pWorld = gpFemaleChars;
                    }

                    pChar->pSkin = Obj_FindSkin(szName, pWorld);

                    if (!pChar->pSkin) {
                        break;
                    }
                }

                pChar->pAnimSet = Obj_FindAnimSet((char *) (pNameList + (u32) pChar->pAnimSet * NAME_WORDS), pWorld);

                if (!pChar->pAnimSet) {
                    break;
                }

                if (pChar->variant == OBJ_CHARACTER_VARIANT_NPC) {
                    sObjCharacterNPC *pCharNPC = ((sObjCharacter *) ((sObjInteractive *) pObjGame->pInfo)->pInfo)->pInfo;

                    if (pCharNPC->eNPCType == CHARACTER_NPC_TYPE_NONE) {
                        if (pWorld == gpFemaleChars) {
                            pCharNPC->eNPCType = CHARACTER_NPC_TYPE_MARTIAL_ARTS_MASTER;
                        } else {
                            pCharNPC->eNPCType = CHARACTER_NPC_TYPE_STANDARD_THUG;
                        }
                    }
                }
                break;
            }
            }
            break;
        }

        pOffset++;
    }
}

/*
================
Obj_Init

Calls the start function of each interactive object
================
*/
void Obj_Init(void)
{
    u32 i;
    u32 *pOffset = gpGameObjData + 1;

    for (i = 0; i < gNumGameObjects; i++, pOffset++) {
        sObjGame *pObjGame = (sObjGame *) *pOffset;

        if (pObjGame->type == OBJ_TYPE_INTERACTIVE) {
            sObjInteractive *pObjInteractive = pObjGame->pInfo;

            if (pObjInteractive->pFnInit) {
                pObjInteractive->pFnInit(pObjGame);
            }
        }
    }
}

/*
================
Obj_PrepareAll

Turns off the objects that a destroy message names: they only appear when the object that has the message goes, see Obj_ScriptSendDestroyMessage
================
*/
void Obj_PrepareAll(u32 *pGameObjData)
{
    u32 lp;
    s32 lp_msgs;
    sObjGame *pObjGame;
    sObjInteractive *pObjInteractive;
    sObjInteractive *pChldInteractive;
    sObjObject *pChldObject;
    u32 *pOffset = pGameObjData + 1;
    sObjScriptMsg *pObjScriptMsg;

    for (lp = 0; lp < gNumGameObjects; lp++) {
        pObjGame = (sObjGame *) *pOffset;

        if (pObjGame->type != OBJ_TYPE_INTERACTIVE) {
            pOffset++;
            continue;
        }

        pObjInteractive = pObjGame->pInfo;

        if (pObjInteractive->numScriptMsgs == 0) {
            pOffset++;
            continue;
        }

        pOffset++;
        pObjScriptMsg = pObjInteractive->pScriptMsg;

        for (lp_msgs = 0; lp_msgs < pObjInteractive->numScriptMsgs; lp_msgs++) {
            pObjGame = pObjScriptMsg->pObjGame;

            if (!pObjGame) {
                continue;
            }
            if (pObjGame->type != OBJ_TYPE_INTERACTIVE) {
                continue;
            }
            if (pObjScriptMsg->type != OBJ_SCRMSG_DESTROY) {
                continue;
            }

            pChldInteractive = pObjGame->pInfo;

            if (pChldInteractive->subType == OBJ_SUBTYPE_OBJECT) {
                pChldObject = pChldInteractive->pInfo;

                if (!(pChldObject->properties & OBJECT_IS_OFF)) {
                    pChldObject->properties |= OBJECT_IS_OFF;
                }
            }

            // BUG: this goes on by 12 messages instead of one, and the messages passed over above don't go on at all
            pObjScriptMsg += sizeof(sObjScriptMsg);
        }

        pObjGame = NULL; // guess: something is set here that nothing reads. What it was isn't known
    }
}

/*
================
Obj_GetByIndex

Returns NULL for a number that is too high
================
*/
sObjGame *Obj_GetByIndex(u32 objNum)
{
    u32 *pOffset;

    if (objNum >= gNumGameObjects) {
        return NULL;
    }

    pOffset = gpGameObjData + 1 + objNum;

    return (sObjGame *) *pOffset;
}

/*
================
Obj_PointAt

Turns an object towards a place, by a part of the way: 1 is all of it
================
*/
void Obj_PointAt(sObjGame *pObj, sVec3 *pPos, f32 fQuarternianLimit)
{
    sMat33 lookMat;
    sQtn desiredDirQtn;
    sQtn newDirQtn;
    sVec3 up = { 0.0f, -1.0f, 0.0f };

    if (!pPos) {
        return;
    }

    Mat33_SetLookAt(&lookMat, &pObj->pos, pPos, &up);
    Qtn_FromMat(&desiredDirQtn, &lookMat);

    Qtn_Slerp(&newDirQtn, &pObj->qtn, &desiredDirQtn, fQuarternianLimit);
    Qtn_Copy(&pObj->qtn, &newDirQtn);
    Qtn_ToMat(&pObj->mat, &pObj->qtn);
}

/*
================
Obj_SetTimer

Starts a timer, unless it is running already
================
*/
void Obj_SetTimer(u32 *pObjectTimer)
{
    if (*pObjectTimer == 0) {
        *pObjectTimer = Timer_GetTime();
    }
}

/*
================
Obj_UpdateTimer

Returns whether more than iTimerCheck has passed since Obj_SetTimer, and stops the timer then
================
*/
BOOL Obj_UpdateTimer(u32 *pObjectTimer, u32 iTimerCheck)
{
    BOOL bTimerExpired = FALSE;

    if (*pObjectTimer != 0) {
        bTimerExpired = *pObjectTimer + iTimerCheck < Timer_GetTime();
    }

    if (bTimerExpired) {
        *pObjectTimer = 0;
    }

    return bTimerExpired;
}

/*
================
Obj_ScriptGetX

Script: GetX(object). Returns a coordinate of an object
================
*/
s32 Obj_ScriptGetX(PtrVirtualMachine pMachine)
{
    Script_ReturnReal(pMachine, Script_GetGameObjectArg(pMachine, 1)->pos.x);

    return 1;
}

/*
================
Obj_ScriptGetY

Script: GetY(object). Returns a coordinate of an object
================
*/
s32 Obj_ScriptGetY(PtrVirtualMachine pMachine)
{
    Script_ReturnReal(pMachine, Script_GetGameObjectArg(pMachine, 1)->pos.y);

    return 1;
}

/*
================
Obj_ScriptGetZ

Script: GetZ(object). Returns a coordinate of an object
================
*/
s32 Obj_ScriptGetZ(PtrVirtualMachine pMachine)
{
    Script_ReturnReal(pMachine, Script_GetGameObjectArg(pMachine, 1)->pos.z);

    return 1;
}

/*
================
Obj_ScriptSetCoordinates

Script: SetCoordinates(object, x, y, z)
================
*/
s32 Obj_ScriptSetCoordinates(PtrVirtualMachine pMachine)
{
    sObjGame *pObject = Script_GetGameObjectArg(pMachine, 1);
    f32 x = Script_GetRealArg(pMachine, 2);
    f32 y = Script_GetRealArg(pMachine, 3);
    f32 z = Script_GetRealArg(pMachine, 4); // our name

    Vec3_Set(&pObject->pos, x, y, z);

    return 0;
}

/*
================
Obj_ScriptPointAtPosition

Script: PointAtPosition(object, x, y, z, part). Turns an object towards a place, by a part of the way
================
*/
s32 Obj_ScriptPointAtPosition(PtrVirtualMachine pMachine)
{
    sObjGame *pObj = Script_GetGameObjectArg(pMachine, 1);
    f32 x = Script_GetRealArg(pMachine, 2);
    f32 y = Script_GetRealArg(pMachine, 3);
    f32 z = Script_GetRealArg(pMachine, 4);
    f32 fQtnLimit = Script_GetRealArg(pMachine, 5); // our name
    sVec3 pos = { x, y, z };

    Obj_PointAt(pObj, &pos, fQtnLimit);

    return 0;
}

/*
================
Obj_ScriptPointAtObject

Script: PointAtObject(object, target, part). Turns an object towards another one, by a part of the way
================
*/
s32 Obj_ScriptPointAtObject(PtrVirtualMachine pMachine)
{
    sObjGame *pObj = Script_GetGameObjectArg(pMachine, 1);
    sObjGame *pTarget = Script_GetGameObjectArg(pMachine, 2);
    f32 fQtnLimit = Script_GetRealArg(pMachine, 3); // our name

    Obj_PointAt(pObj, &pTarget->pos, fQtnLimit);

    return 0;
}

/*
================
Obj_ScriptSetRotationX

Script: SetRotationX(object, angle, part). Turns an object by a part of the way towards an angle about the x axis, in degrees, that is
counted from the way it faced at the start
================
*/
s32 Obj_ScriptSetRotationX(PtrVirtualMachine pMachine)
{
    sObjGame *pObj = Script_GetGameObjectArg(pMachine, 1);
    f32 fAngle = Script_GetRealArg(pMachine, 2);
    f32 fQtnLimit = Script_GetRealArg(pMachine, 3);
    sObjInteractive *pInteractive = pObj->pInfo; // our name
    tAngle rot;
    sMat33 mat1;
    sMat33 mat2;
    sQtn desiredDirQtn;
    sQtn newDirQtn;

    if (fAngle >= 0.0f) {
        rot = DEG2ANGLE_65536(fAngle);
    } else {
        rot = DEG2ANGLE_65536(fAngle + 360.0f);
    }

    Mat33_SetIdentity(&mat1);
    Mat33_SetRotX(&mat1, rot);
    Mat33_Mul(&mat2, &pInteractive->startMat, &mat1);
    Qtn_FromMat(&desiredDirQtn, &mat2);

    Qtn_Slerp(&newDirQtn, &pObj->qtn, &desiredDirQtn, fQtnLimit);
    Qtn_Copy(&pObj->qtn, &newDirQtn);
    Qtn_ToMat(&pObj->mat, &pObj->qtn);

    return 0;
}

/*
================
Obj_ScriptSetRotationY

Script: SetRotationY(object, angle, part). Turns an object by a part of the way towards an angle about the y axis, in degrees, that is
counted from the way it faced at the start
================
*/
s32 Obj_ScriptSetRotationY(PtrVirtualMachine pMachine)
{
    sObjGame *pObj = Script_GetGameObjectArg(pMachine, 1);
    f32 fAngle = Script_GetRealArg(pMachine, 2);
    f32 fQtnLimit = Script_GetRealArg(pMachine, 3);
    sObjInteractive *pInteractive = pObj->pInfo; // our name
    tAngle rot;
    sMat33 mat1;
    sMat33 mat2;
    sQtn desiredDirQtn;
    sQtn newDirQtn;

    if (fAngle >= 0.0f) {
        rot = DEG2ANGLE_65536(fAngle);
    } else {
        rot = DEG2ANGLE_65536(fAngle + 360.0f);
    }

    Mat33_SetIdentity(&mat1);
    Mat33_SetRotY(&mat1, rot);
    Mat33_Mul(&mat2, &pInteractive->startMat, &mat1);
    Qtn_FromMat(&desiredDirQtn, &mat2);

    Qtn_Slerp(&newDirQtn, &pObj->qtn, &desiredDirQtn, fQtnLimit);
    Qtn_Copy(&pObj->qtn, &newDirQtn);
    Qtn_ToMat(&pObj->mat, &pObj->qtn);

    return 0;
}

/*
================
Obj_ScriptSetRotationZ

Script: SetRotationZ(object, angle, part). Turns an object by a part of the way towards an angle about the z axis, in degrees, that is
counted from the way it faced at the start
================
*/
s32 Obj_ScriptSetRotationZ(PtrVirtualMachine pMachine)
{
    sObjGame *pObj = Script_GetGameObjectArg(pMachine, 1);
    f32 fAngle = Script_GetRealArg(pMachine, 2);
    f32 fQtnLimit = Script_GetRealArg(pMachine, 3);
    sObjInteractive *pInteractive = pObj->pInfo; // our name
    tAngle rot;
    sMat33 mat1;
    sMat33 mat2;
    sQtn desiredDirQtn;
    sQtn newDirQtn;

    if (fAngle >= 0.0f) {
        rot = DEG2ANGLE_65536(fAngle);
    } else {
        rot = DEG2ANGLE_65536(fAngle + 360.0f);
    }

    Mat33_SetIdentity(&mat1);
    Mat33_SetRotZ(&mat1, rot);
    Mat33_Mul(&mat2, &pInteractive->startMat, &mat1);
    Qtn_FromMat(&desiredDirQtn, &mat2);

    Qtn_Slerp(&newDirQtn, &pObj->qtn, &desiredDirQtn, fQtnLimit);
    Qtn_Copy(&pObj->qtn, &newDirQtn);
    Qtn_ToMat(&pObj->mat, &pObj->qtn);

    return 0;
}

/*
================
Obj_ScriptCheckDistance

Script: CheckDistance(object, object, distance). Returns whether two objects are nearer to each other than a distance
================
*/
s32 Obj_ScriptCheckDistance(PtrVirtualMachine pMachine)
{
    sObjGame *pFrom = Script_GetGameObjectArg(pMachine, 1);
    sObjGame *pTo = Script_GetGameObjectArg(pMachine, 2);
    f32 fDistance = Script_GetRealArg(pMachine, 3); // our name
    s32 bClose;
    sVec3 tempVec = { 0.0f, 0.0f, 0.0f };

    Vec3_Sub(&tempVec, &pTo->pos, &pFrom->pos);

    bClose = Vec3_LenAcc(&tempVec) < fDistance;

    Script_ReturnInteger(pMachine, bClose);

    return 1;
}

/*
================
Obj_ScriptCheckDistance2D

Script: CheckDistance2D(object, object, distance). The same without the height
================
*/
s32 Obj_ScriptCheckDistance2D(PtrVirtualMachine pMachine)
{
    sObjGame *pFrom = Script_GetGameObjectArg(pMachine, 1);
    sObjGame *pTo = Script_GetGameObjectArg(pMachine, 2);
    f32 fDistance = Script_GetRealArg(pMachine, 3); // our name
    f32 fTotalDistance = 0.0f;
    s32 bClose;
    sVec3 tempVec = { 0.0f, 0.0f, 0.0f };

    Vec3_Sub(&tempVec, &pTo->pos, &pFrom->pos);

    tempVec.y = 0.0f;

    fTotalDistance = Vec3_LenAcc(&tempVec);
    bClose = fTotalDistance < fDistance;

    Script_ReturnInteger(pMachine, bClose);

    return 1;
}

/*
================
Obj_ScriptUnhideObjObject

Script: UnhideObjObject(object). Turns an object on. Returns 0 if no object is given
================
*/
s32 Obj_ScriptUnhideObjObject(PtrVirtualMachine pMachine)
{
    sObjGame *pObjGame = Script_GetGameObjectArg(pMachine, 1);
    sObjObject *pObject;

    if (!pObjGame) {
        return 0;
    }

    pObject = ((sObjInteractive *) pObjGame->pInfo)->pInfo;

    if (pObject->properties & OBJECT_IS_OFF) {
        pObject->properties ^= OBJECT_IS_OFF;
    }

    return 1;
}

/*
================
Obj_ScriptHideObjObject

Script: HideObjObject(object). Turns an object off. Returns 0 if no object is given
================
*/
s32 Obj_ScriptHideObjObject(PtrVirtualMachine pMachine)
{
    sObjGame *pObjGame = Script_GetGameObjectArg(pMachine, 1);
    sObjObject *pObject;

    if (!pObjGame) {
        return 0;
    }

    pObject = ((sObjInteractive *) pObjGame->pInfo)->pInfo;

    if (!(pObject->properties & OBJECT_IS_OFF)) {
        pObject->properties |= OBJECT_IS_OFF;
    }

    return 1;
}

/*
================
Obj_ScriptGetMessage

Script: GetMessage(object). Returns the message that an object has, and takes it away. Returns 0 if no object is given
================
*/
s32 Obj_ScriptGetMessage(PtrVirtualMachine pMachine)
{
    sObjGame *pObjGame = Script_GetGameObjectArg(pMachine, 1); // our name

    if (!pObjGame) {
        return 0;
    }

    Script_ReturnInteger(pMachine, pObjGame->objMsg.msg);

    pObjGame->objMsg.msg = OBJ_MSG_NONE;

    return 1;
}

/*
================
Obj_ScriptGetMessageParam

Script: GetMessageParam(object). The same for the number that comes with the message
================
*/
s32 Obj_ScriptGetMessageParam(PtrVirtualMachine pMachine)
{
    sObjGame *pObjGame = Script_GetGameObjectArg(pMachine, 1); // our name

    if (!pObjGame) {
        return 0;
    }

    Script_ReturnInteger(pMachine, pObjGame->objMsg.param);

    pObjGame->objMsg.param = 0;

    return 1;
}

/*
================
Obj_ScriptGetHealth

Script: GetHealth(object). Returns 0 for an object without health
================
*/
s32 Obj_ScriptGetHealth(PtrVirtualMachine pMachine)
{
    sObjGame *pObjGame;
    s32 health;

    pObjGame = Script_GetGameObjectArg(pMachine, 1);
    health = 0;

    if (!pObjGame) {
        return 0;
    }

    if (pObjGame->type == OBJ_TYPE_INTERACTIVE) {
        sObjInteractive *pObjInteractive = pObjGame->pInfo;

        if (pObjInteractive->subType == OBJ_SUBTYPE_OBJECT) {
            sObjObject *pObject = pObjInteractive->pInfo;

            health = pObject->health;
        }
    }

    Script_ReturnInteger(pMachine, health);

    return 1;
}

/*
================
Obj_ScriptSetHealth

Script: SetHealth(object, health). Returns 0 if no object is given
================
*/
s32 Obj_ScriptSetHealth(PtrVirtualMachine pMachine)
{
    sObjGame *pObjGame = Script_GetGameObjectArg(pMachine, 1);
    s32 health = Script_GetIntegerArg(pMachine, 2); // our name

    if (!pObjGame) {
        return 0;
    }

    if (pObjGame->type == OBJ_TYPE_INTERACTIVE) {
        sObjInteractive *pObjInteractive = pObjGame->pInfo;

        if (pObjInteractive->subType == OBJ_SUBTYPE_OBJECT) {
            sObjObject *pObject = pObjInteractive->pInfo;

            pObject->health = health;
        }
    }

    return 1;
}

/*
================
Obj_ScriptSendDestroyMessage

Script: SendDestroyMessage(object). Follows the destroy messages of an object: turns on the objects that they name, and takes the object itself
out of the game. Returns 0 if no object is given
================
*/
s32 Obj_ScriptSendDestroyMessage(PtrVirtualMachine pMachine)
{
    sObjGame *pObjGame = Script_GetGameObjectArg(pMachine, 1);
    sObjGame *pNewObjGame;
    sObjInteractive *pObjInteractive;
    sObjScriptMsg *pObjScriptMsg;
    u32 lp;
    sObjObject *pObject;

    if (!pObjGame) {
        return 0;
    }

    pObjInteractive = pObjGame->pInfo;
    pObjScriptMsg = pObjInteractive->pScriptMsg;

    for (lp = 0; lp < pObjInteractive->numScriptMsgs; lp++) {
        if (pObjScriptMsg->type != OBJ_SCRMSG_DESTROY) {
            pObjScriptMsg++;
            continue;
        }

        pNewObjGame = pObjScriptMsg->pObjGame;

        // BUG: a message without an object doesn't go on to the next message
        if (!pNewObjGame) {
            continue;
        }

        pObject = ((sObjInteractive *) pNewObjGame->pInfo)->pInfo;

        if (pObject->properties & OBJECT_IS_OFF) {
            pObject->properties ^= OBJECT_IS_OFF;
        }

        ObjActive_RemoveObj(pObjGame);
        pObjScriptMsg++;
    }

    return 1;
}

/*
================
Obj_ScriptGetTotalMessagesOfType

Script: GetTotalMessagesOfType(object, type). Returns how many script messages of a type an object has
================
*/
s32 Obj_ScriptGetTotalMessagesOfType(PtrVirtualMachine pMachine)
{
    sObjGame *pObjGame = Script_GetGameObjectArg(pMachine, 1);
    s32 nType = Script_GetIntegerArg(pMachine, 2); // our name
    s32 nTotMsgs = 0;
    sObjInteractive *pInteractive = pObjGame->pInfo;
    u32 nMsg;

    for (nMsg = 0; nMsg < pInteractive->numScriptMsgs; nMsg++) {
        if (pInteractive->pScriptMsg[nMsg].type == nType) {
            nTotMsgs++;
        }
    }

    Script_ReturnInteger(pMachine, nTotMsgs);

    return 1;
}

/*
================
Obj_ScriptSetUsable

Script: SetUsable(object, usable)
================
*/
s32 Obj_ScriptSetUsable(PtrVirtualMachine pMachine)
{
    sObjGame *pObjGame = Script_GetGameObjectArg(pMachine, 1);
    s32 bUsable = Script_GetIntegerArg(pMachine, 2); // our name

    ((sObjInteractive *) pObjGame->pInfo)->bUsable = bUsable;

    return 0;
}

/*
================
Obj_ScriptGetMessageOfType

Script: GetMessageOfType(object, type, number). Returns the object that a script message names: number counts the messages of that type from 0.
Returns nothing if there are fewer
================
*/
s32 Obj_ScriptGetMessageOfType(PtrVirtualMachine pMachine)
{
    sObjGame *pObjGame = Script_GetGameObjectArg(pMachine, 1);
    s32 nType = Script_GetIntegerArg(pMachine, 2);   // our name
    s32 nNumber = Script_GetIntegerArg(pMachine, 3); // our name
    s32 nTotMsgs = 0;
    sObjInteractive *pInteractive = pObjGame->pInfo; // our name
    u32 nMsg;

    for (nMsg = 0; nMsg < pInteractive->numScriptMsgs; nMsg++) {
        if (pInteractive->pScriptMsg[nMsg].type == nType) {
            if (nTotMsgs == nNumber) {
                Script_ReturnGameObject(pMachine, pInteractive->pScriptMsg[nMsg].pObjGame);
                break;
            }
            nTotMsgs++;
        }
    }

    return 1;
}

/*
================
Obj_ScriptSetCell

Script: SetCell(object, cell). Puts an object into one of the cells of the level
================
*/
s32 Obj_ScriptSetCell(PtrVirtualMachine pMachine)
{
    sObjGame *pObj = Script_GetGameObjectArg(pMachine, 1);
    s32 nCell = Script_GetIntegerArg(pMachine, 2); // our name

    pObj->pCell = (sCell *) ((u8 *) gpWorld->pCellData + gpWorld->pCellData[nCell + 1]);

    return 0;
}

/*
================
Obj_ScriptGetClosestObject

Script: GetClosestObject(object). Returns the nearest object that has a script
================
*/
s32 Obj_ScriptGetClosestObject(struct _sVirtualMachine *pMachine)
{
    sObjGame *pObj = Script_GetGameObjectArg(pMachine, 1);
    void *pClosest;
    f32 fBestDist;
    s32 i;
    s32 nID;
    PtrObjActiveObjTable pTable; // our name

    fBestDist = FLT_MAX;
    pClosest = NULL;
    nID = ObjActive_GetTablePosition(pObj);

    for (i = 0; i < ObjActive_GetNumActiveObj(); i++) {
        if (nID == i) {
            continue;
        }

        pObj = ObjActive_GetGameObj(i);

        if (Obj_IsScriptedObject(pObj)) {
            pTable = ObjActive_GetObjInfo(nID, i);

            if (pTable->fDistance < fBestDist) {
                fBestDist = pTable->fDistance;
                pClosest = pObj;
            }
        }
    }

    Script_ReturnGameObject(pMachine, pClosest);

    return 1;
}

/*
================
Obj_ScriptTriggerObject

Script: TriggerObject(object). Sends an object the message that it was triggered
================
*/
s32 Obj_ScriptTriggerObject(struct _sVirtualMachine *pMachine)
{
    sObjGame *pObj = Script_GetGameObjectArg(pMachine, 1); // our name

    if (!pObj) {
        return 0;
    }

    pObj->objMsg.msg = OBJ_MSG_TRIGGER;

    return 0;
}

/*
================
Obj_ScriptGetObjectByName

Script: GetObjectByName(name). Returns nothing if no object has the name
================
*/
s32 Obj_ScriptGetObjectByName(struct _sVirtualMachine *pMachine)
{
    char *pName;
    sObjGame *pObjGame;
    sObjGame *pResult;
    u32 i;

    pName = Script_GetStringArg(pMachine, 1);
    pResult = NULL;

    if (!pName) {
        Script_ReturnGameObject(pMachine, pResult);

        return 1;
    }

    for (i = 0; (pObjGame = Obj_GetByIndex(i)); i++) {
        if (strcmp(pObjGame->name, pName) == 0) {
            pResult = pObjGame;
            break;
        }
    }

    Script_ReturnGameObject(pMachine, pResult);

    return 1;
}

/*
================
Obj_ScriptTempMissionComplete

Script: TempMissionComplete(text). Shows a text
================
*/
s32 Obj_ScriptTempMissionComplete(struct _sVirtualMachine *pMachine)
{
    char *pText = Script_GetStringArg(pMachine, 1); // our name

    mFnt_Locate(210, 50);
    mFnt_PutString(pText);

    return 0;
}

/*
================
Obj_GetFixedPointInBox

Finds the place in a volume to which pMat looks from the target: where a line backwards along its z axis meets the plane of the volume. A place
outside is moved to the edge. Returns 0 if there is none, otherwise a mask: found, and for x and z whether it was inside
================
*/
u32 Obj_GetFixedPointInBox(sObjGame *pObjGame, sMat33 *pMat, sVec3 *pTarget, sVec3 *pCamera)
{
    f32 lineDist;
    sVec3 planeNormal = { 0.0f, 1.0f, 0.0f };
    f32 planeDistance = pObjGame->pos.y - pTarget->y;
    f32 numer;
    f32 denom;
    sVec3 lineNormal;
    sVec3 dest;
    f32 halfWidth;
    f32 halfLength;
    u32 retVal;
    sObjInteractive *pObjInteractive;
    sObjVolume *pBox;

    if (pObjGame->type != OBJ_TYPE_INTERACTIVE) {
        return 0;
    }

    pObjInteractive = pObjGame->pInfo;

    if (pObjInteractive->subType != OBJ_SUBTYPE_VOLUME) {
        return 0;
    }

    pBox = pObjInteractive->pInfo;

    Vec3_ScaleCopy(&lineNormal, (sVec3 *) &pMat->Zx, -1.0f);
    denom = Vec3_Dot(&lineNormal, &planeNormal);

    if (denom == 0.0f) {
        return 0;
    }

    numer = planeDistance - Vec3_Dot(pTarget, &planeNormal);
    lineDist = numer / denom;

    Vec3_ScaleCopy(&dest, &lineNormal, lineDist);
    Vec3_AddEq(&dest, pTarget);

    halfLength = pBox->size.x * 0.5f;
    halfWidth = pBox->size.y * 0.5f;
    retVal = FIXED_POINT_FOUND;

    if (dest.x < pObjGame->pos.x - halfWidth) {
        dest.x = pObjGame->pos.x - halfWidth;
    } else if (dest.x > pObjGame->pos.x + halfWidth) {
        dest.x = pObjGame->pos.x + halfWidth;
    } else {
        retVal |= FIXED_POINT_INSIDE_X;
    }

    if (dest.z < pObjGame->pos.z - halfLength) {
        dest.z = pObjGame->pos.z - halfLength;
    } else if (dest.z > pObjGame->pos.z + halfLength) {
        dest.z = pObjGame->pos.z + halfLength;
    } else {
        retVal |= FIXED_POINT_INSIDE_Z;
    }

    Vec3_Copy(pCamera, &dest);

    return retVal;
}

/*
================
Obj_FindDynamicObjectShape

Returns NULL if no moving object of the level has a shape of that name. Only the last 15 characters of the name count
================
*/
static sRdrShape *Obj_FindDynamicObjectShape(char *szName)
{
    u32 lp;
    u32 len;
    sRdrShape *pRdrShape;

    if (strlen(szName) == 0 || strlen(szName) > MAX_NAME_LENGTH) {
        return NULL;
    }

    for (lp = 0; lp < BCWorld_GetNumDynobs(gpWorld); lp++) {
        u32 *pDynObj = BCWorld_GetDynob(gpWorld, lp);
        u32 nShape;
        u32 nNumShapes = BCWorld_GetNumDynobShapes(pDynObj); // our name

        for (nShape = 0; nShape < nNumShapes; nShape++) {
            pRdrShape = BCWorld_GetDynobShape(pDynObj, nShape);
            len = strlen(szName);

            if (len > 15) {
                szName = szName + len - 15;
            }

            if (strcmp(szName, pRdrShape->name) == 0) {
                return pRdrShape;
            }
        }
    }

    return NULL;
}

/*
================
Obj_FindDynamicObjectCol

Returns NULL if the level has no shape for collisions of that name
================
*/
static sColDynobInfo *Obj_FindDynamicObjectCol(char *szName)
{
    u32 lp;
    sColDynobInfo *pInfo; // our name

    if (strlen(szName) == 0 || strlen(szName) > MAX_NAME_LENGTH) {
        return NULL;
    }

    for (lp = 0; lp < BCWorld_GetNumDynobCols(gpWorld); lp++) {
        pInfo = BCWorld_GetDynobCol(gpWorld, lp);

        if (strcmp(szName, pInfo->szName) == 0) {
            return pInfo;
        }
    }

    return NULL;
}

/*
================
Obj_FindDynamicObject

The same as Obj_FindDynamicObjectShape, but returns the whole object that the shape belongs to
================
*/
static sDynobAnimMesh *Obj_FindDynamicObject(char *szName)
{
    u32 lp;
    u32 len;
    sRdrShape *pRdrShape;

    if (strlen(szName) == 0 || strlen(szName) > MAX_NAME_LENGTH) {
        return NULL;
    }

    for (lp = 0; lp < BCWorld_GetNumDynobs(gpWorld); lp++) {
        u32 *pDynObj = BCWorld_GetDynob(gpWorld, lp);
        u32 nShape;
        u32 nNumShapes = BCWorld_GetNumDynobShapes(pDynObj); // our name

        for (nShape = 0; nShape < nNumShapes; nShape++) {
            pRdrShape = BCWorld_GetDynobShape(pDynObj, nShape);
            len = strlen(szName);

            if (len > 15) {
                szName = szName + len - 15;
            }

            if (strcmp(szName, pRdrShape->name) == 0) {
                return (sDynobAnimMesh *) pDynObj;
            }
        }
    }

    return NULL;
}

/*
================
Obj_FindDynamicObjectAnim

Returns NULL if the level has no animation of that name. Turns the name and those of the animations into small letters
================
*/
static sDynobAnim *Obj_FindDynamicObjectAnim(char *szName)
{
    u32 i;
    u32 lp;
    sDynobAnim *pAnim;

    if (strlen(szName) == 0 || strlen(szName) > MAX_NAME_LENGTH) {
        return NULL;
    }

    for (i = 0; i < strlen(szName); i++) {
        if (szName[i] >= 'A' && szName[i] <= 'Z') {
            szName[i] += 'a' - 'A';
        }
    }

    for (lp = 0; lp < BCWorld_GetNumDynobAnims(gpWorld); lp++) {
        pAnim = BCWorld_GetDynobAnim(gpWorld, lp);

        for (i = 0; i < strlen(pAnim->nameStr); i++) {
            if (pAnim->nameStr[i] >= 'A' && pAnim->nameStr[i] <= 'Z') {
                pAnim->nameStr[i] += 'a' - 'A';
            }
        }

        if (strcmp(szName, pAnim->nameStr) == 0) {
            return pAnim;
        }
    }

    return NULL;
}

/*
================
Obj_FindAnimSet

Returns NULL if a level has no set of animations of that name
================
*/
static sAnimSet *Obj_FindAnimSet(char *szName, sBCWorld *pWorld)
{
    u32 lp;
    sAnimSet *pAnimSet; // our name

    if (strlen(szName) == 0 || strlen(szName) > MAX_NAME_LENGTH) {
        return NULL;
    }

    for (lp = 0; lp < BCWorld_GetNumAnimSets(pWorld); lp++) {
        pAnimSet = BCWorld_GetAnimSet(pWorld, lp);

        if (strcmp(szName, pAnimSet->szFilename) == 0) {
            return pAnimSet;
        }
    }

    return NULL;
}

/*
================
Obj_FindSkin

Returns NULL if a level has no character of that name
================
*/
static sRdrSkin *Obj_FindSkin(char *szName, sBCWorld *pWorld)
{
    u32 lp;
    sRdrSkin *pSkin; // our name

    if (strlen(szName) == 0 || strlen(szName) > 16) {
        return NULL;
    }

    for (lp = 0; lp < BCWorld_GetNumSkins(pWorld); lp++) {
        pSkin = BCWorld_GetSkin(pWorld, lp);

        if (strcmp(szName, pSkin->name) == 0) {
            return pSkin;
        }
    }

    return NULL;
}

/*
================
Obj_PickClosestObject

Returns the first object that a line between two places meets, apart from pObjGame. Returns NULL if there is none
================
*/
sObjGame *Obj_PickClosestObject(sObjGame *pObjGame, sVec3 *pSrc, sVec3 *pDst)
{
    s32 i;
    sColRay ray;
    sColOBB objCol;
    sObjGame *pObj;
    sObjGame *pClosestObj = NULL;
    sObjObject *pObjObject;
    sObjCharacter *pObjCharacter;
    s32 kiNumObjects = ObjActive_GetNumActiveObj();
    f32 fDistance = 0.0f;
    f32 fMinColDistance;

    Vec3_Sub(&ray.n, pDst, pSrc);
    Vec3_Copy(&ray.o, pSrc);
    fMinColDistance = Vec3_Norm(&ray.n);

    for (i = 0; i < kiNumObjects; i++) {
        pObj = ObjActive_GetGameObj(i);

        if (pObjGame == pObj) {
            continue;
        }

        if (Obj_IsObject(pObj)) {
            pObjObject = ((sObjInteractive *) pObj->pInfo)->pInfo;

            if (!pObjObject->pColInfo) {
                continue;
            }
            if (pObjObject->properties & OBJECT_IS_OFF) {
                continue;
            }

            Vec3_Add(&objCol.pos, &pObj->pos, &pObjObject->collisionVolPos);
            Vec3_Copy(&objCol.h, &pObjObject->collisionVol);
            Mat33_Copy(&objCol.axes, &pObj->mat);
        } else if (Obj_IsCharacter(pObj)) {
            pObjCharacter = ((sObjInteractive *) pObj->pInfo)->pInfo;

            Vec3_Add(&objCol.pos, &pObj->pos, &pObjCharacter->colData.vColOffset);
            Vec3_Copy(&objCol.h, &pObjCharacter->colData.vColVol);
            Mat33_Copy(&objCol.axes, &pObj->mat);
        } else {
            continue;
        }

        if (Col_RayOBBIntersect(&ray, &objCol, &fDistance)) {
            if (fDistance < fMinColDistance) {
                fMinColDistance = fDistance;
                pClosestObj = pObj;
            }
        }
    }

    return pClosestObj;
}

/*
================
ObjScenery_Construct
================
*/
static void ObjScenery_Construct(sObjGame *pObjGame, sObjScenery *pObjScenery, u8 *pGameObjData)
{
    pObjScenery->pInfo = pGameObjData + (u32) pObjScenery->pInfo;

    switch (pObjScenery->subType) {
    case OBJ_SUBTYPE_SCENEOBJECT:
        ObjSceneObject_Construct(pObjGame, pObjScenery->pInfo, pGameObjData);
        break;
    case OBJ_SUBTYPE_SCENEVOLUME:
        ObjSceneVolume_Construct(pObjGame, pObjScenery->pInfo, pGameObjData);
        break;
    }
}

/*
================
ObjInteractive_Construct
================
*/
static void ObjInteractive_Construct(sObjGame *pObjGame, sObjInteractive *pObjInteractive, u8 *pGameObjData)
{
    pObjInteractive->pInfo = pGameObjData + (u32) pObjInteractive->pInfo;

    if (pObjInteractive->numScriptMsgs > 0) {
        pObjInteractive->pScriptMsg = (sObjScriptMsg *) (pGameObjData + (u32) pObjInteractive->pScriptMsg);
    }

    switch (pObjInteractive->subType) {
    case OBJ_SUBTYPE_OBJECT:
        ObjObject_Construct(pObjGame, pObjInteractive->pInfo, pGameObjData);
        break;
    case OBJ_SUBTYPE_CHARACTER:
        ObjCharacter_Construct(pObjGame, pObjInteractive->pInfo, pGameObjData);
        break;
    case OBJ_SUBTYPE_CAMERA:
        ObjCamera_Construct(pObjGame, pObjInteractive->pInfo, pGameObjData);
        break;
    case OBJ_SUBTYPE_POINT:
        ObjPoint_Construct(pObjGame, pObjInteractive->pInfo, pGameObjData);
        break;
    case OBJ_SUBTYPE_SPLINE:
        ObjSpline_Construct(pObjGame, pObjInteractive->pInfo, pGameObjData);
        break;
    case OBJ_SUBTYPE_VOLUME:
        ObjVolume_Construct(pObjGame, pObjInteractive->pInfo, pGameObjData);
        break;
    case OBJ_SUBTYPE_LIGHT:
        ObjLight_Construct(pObjGame, pObjInteractive->pInfo, pGameObjData);
        break;
    }
}

/*
================
ObjScript_Construct
================
*/
static void ObjScript_Construct(sObjGame *pObjGame, sObjScript *pObjScript, u8 *pGameObjData)
{
}

/*
================
Obj_GetClosestObject

Finds the nearest object that isn't turned off and is nearer than fMinDist. *ppClosest is NULL if there is none. Always returns TRUE
================
*/
s32 Obj_GetClosestObject(sObjGame *pChar, sObjGame **ppClosest, f32 fMinDist)
{
    PtrObjActiveObjTable pInfo;
    sObjGame *pObj;
    sObjGame *pClosest;
    f32 fBestDist = FLT_MAX;
    s32 i;
    s32 nID;

    nID = ObjActive_GetTablePosition(pChar);
    pClosest = NULL;

    for (i = 0; i < ObjActive_GetNumActiveObj(); i++) {
        if (nID == i) {
            continue;
        }

        pObj = ObjActive_GetGameObj(i);
        pInfo = ObjActive_GetObjInfo(nID, i);

        if (pInfo->fDistance < fBestDist && pInfo->fDistance < fMinDist) {
            if (pObj->type == OBJ_TYPE_INTERACTIVE) {
                sObjInteractive *pObjInter = pObj->pInfo;

                if (pObjInter->subType == OBJ_SUBTYPE_OBJECT) {
                    sObjObject *pObject = pObjInter->pInfo;

                    if (pObject->properties & OBJECT_IS_OFF) {
                        continue;
                    }
                }
            }

            fBestDist = pInfo->fDistance;
            pClosest = pObj;
        }
    }

    *ppClosest = pClosest;

    return TRUE;
}

/*
================
OBJ_INTERACTIVE_CLONE

Copies an interactive object into the memory at pMemPtr, with its script and what belongs to it. Only objects have a copy of the latter
================
*/
sObjInteractive *OBJ_INTERACTIVE_CLONE(sObjInteractive *pObjTemplate, u8 *pMemPtr)
{
    sObjInteractive *pClone = (sObjInteractive *) pMemPtr;

    memcpy(pClone, pObjTemplate, sizeof(sObjInteractive));
    pMemPtr += sizeof(sObjInteractive);

    if (pObjTemplate->pMachine) {
        pClone->pMachine = VirtualMachine_Clone(pObjTemplate->pMachine, &pMemPtr);
    }

    switch (pObjTemplate->subType) {
    case OBJ_SUBTYPE_OBJECT:
        pClone->pInfo = OBJ_OBJECT_CLONE(pObjTemplate->pInfo, pMemPtr);
        break;
    case OBJ_SUBTYPE_CHARACTER:
        pClone->pInfo = NULL;
        break;
    case OBJ_SUBTYPE_CAMERA:
        pClone->pInfo = NULL;
        break;
    case OBJ_SUBTYPE_POINT:
        pClone->pInfo = NULL;
        break;
    case OBJ_SUBTYPE_SPLINE:
        pClone->pInfo = NULL;
        break;
    case OBJ_SUBTYPE_VOLUME:
        pClone->pInfo = NULL;
        break;
    case OBJ_SUBTYPE_LIGHT:
        pClone->pInfo = NULL;
        break;
    default:
        pClone->pInfo = NULL;
        break;
    }

    return pClone;
}

/*
================
OBJ_GAME_CLONE

Copies an object into the memory at pMemPtr, with all that belongs to it
================
*/
sObjGame *OBJ_GAME_CLONE(sObjGame *pObjTemplate, u8 *pMemPtr)
{
    sObjGame *pClone = (sObjGame *) pMemPtr;

    memcpy(pClone, pObjTemplate, sizeof(sObjGame));
    pMemPtr += sizeof(sObjGame);

    if (pObjTemplate->type == OBJ_TYPE_INTERACTIVE) {
        pClone->pInfo = OBJ_INTERACTIVE_CLONE(pObjTemplate->pInfo, pMemPtr);
    }

    return pClone;
}
