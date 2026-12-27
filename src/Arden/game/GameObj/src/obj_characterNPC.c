// obj_characterNPC.c -- the characters that the computer moves: their paths and plans, what they see and hear, and what blows do to them

#include "common.h"

#include "Core/game/timer/inc/timer.h"
#include "Core/game/maths/inc/ps2_vecmat.h"
#include "Core/game/maths/inc/maths.h"
#include "Arden/game/scriptvm/inc/builtin.h"
#include "Arden/game/scriptvm/inc/stackobj.h"
#include "Arden/game/GameObj/inc/obj_game.h"
#include "Arden/game/GameObj/inc/obj_character.h"
#include "Arden/game/GameObj/inc/obj_characternpc.h"
#include "Arden/game/GameObj/inc/obj_characterplayer.h"
#include "Core/game/anim/inc/anim_animset.h"
#include "Core/game/maths/inc/ps2_qtn.h"
#include "Core/game/maths/inc/mathtrig.h"

static BOOL ObjCharacterNPC_Update(sObjGame *pObj);
static void ObjCharacterNPC_Render(sObjGame *pObj);
static BOOL ObjCharacterNPC_CanSeeTarget(sObjGame *pObj);
static sVec3 *ObjCharacterNPC_GetViewableTarget(sObjGame *pObj);
static void ObjCharacterNPC_ResetViewableTarget(sObjGame *pObj);
static void ObjCharacterNPC_UpdateDecisionMaking(struct _sObjGame *pObj, sVec3 *pvDirection, f32 *pfSpeed);
static BOOL ObjCharacterNPC_CheckMoveAndSpeed(sObjGame *pObj, sVec3 *pVec, f32 *pfSpeed);
static void ObjCharacterNPC_PerformPathMoveAction(sObjGame *pObj);
static void ObjCharacterNPC_PerformVectorMoveAction(sObjGame *pObj);
static void ObjCharacterNPC_PerformObjectMoveAction(sObjGame *pObj);
static void ObjCharacterNPC_CheckTarget(sObjGame *pObj);
static BOOL ObjCharacterNPC_ImpactResponse(sObjGame *pObj, f32 fStrength, ECharacterImpact eImpactType,
        BOOL bTriggerAnim, sVec3 *pPos, sVec3 *pDir, f32 fShoveOutDistance);
static BOOL ObjCharacterNPC_TargetFacing(sObjGame *pObj, sVec3 *pvDir);
static f32 ObjCharacterNPC_GetVolume(sObjGame *pObj, f32 fDistance);
static void ObjCharacterNPC_DrawCurrentPath(sObjGame *pObj);
static void ObjCharacterNPC_DrawTarget(sObjGame *pObj);

static sVec3 gvWorldUp = { 0.0f, 1.0f, 0.0f };
BOOL gbUseCharacterSenses = TRUE;
ECharSkeletonType gabCharacterNPCSkeleton[13] = {
    CHAR_SKELETON_BASIC_MALE, CHAR_SKELETON_BASIC_MALE, CHAR_SKELETON_BASIC_MALE, CHAR_SKELETON_BASIC_MALE,
    CHAR_SKELETON_BASIC_FEMALE, CHAR_SKELETON_BASIC_MALE, CHAR_SKELETON_BASIC_MALE, CHAR_SKELETON_BASIC_FEMALE,
    CHAR_SKELETON_BASIC_FEMALE
};
static void (*ObjCharacterNPC_PerformMoveAction)();

/*
================
ObjCharacterNPC_Construct

Gives a character that comes from a level's data the functions of its kind
================
*/
void ObjCharacterNPC_Construct(sObjGame *pObj, sObjCharacterNPC *pObjCharacterNPC)
{
    sObjInteractive *pObjInteractive = pObj->pInfo;

    pObj->pFnRender = ObjCharacterNPC_Render;
    pObjInteractive->pFnInit = ObjCharacterNPC_LoadedInit;
    pObjInteractive->pFnUpdate = ObjCharacterNPC_Update;
}

/*
================
ObjCharacterNPC_Create

Makes an empty one. ObjCharacterNPC_Init has to follow
================
*/
void ObjCharacterNPC_Create(sObjGame **ppObj)
{
    sObjGame *pObjGame = Mem_Malloc(sizeof(sObjGame), "sObjGame");
    sObjInteractive *pObjInteractive = Mem_Malloc(sizeof(sObjInteractive), "sObjInteractive");
    sObjCharacter *pObjCharacter = Mem_Malloc(sizeof(sObjCharacter), "ObjCharacter");
    sObjCharacterNPC *pObjCharacterNPC = Mem_Malloc(sizeof(sObjCharacterNPC), "ObjCharacterNPC"); // our name

    pObjGame->pInfo = pObjInteractive;
    pObjInteractive->pInfo = pObjCharacter;
    pObjCharacter->pInfo = pObjCharacterNPC;

    pObjGame->type = OBJ_TYPE_INTERACTIVE;
    pObjInteractive->subType = OBJ_SUBTYPE_CHARACTER;
    pObjCharacter->variant = OBJ_CHARACTER_VARIANT_NPC;

    *ppObj = pObjGame;

    pObjGame->pFnRender = ObjCharacterNPC_Render;
    pObjInteractive->pFnInit = ObjCharacterNPC_LoadedInit;
    pObjInteractive->pFnUpdate = ObjCharacterNPC_Update;

    pObjCharacter->startHealth = 60;
    pObjCharacter->startStamina = 20;
}

/*
================
ObjCharacterNPC_Delete
================
*/
void ObjCharacterNPC_Delete(sObjGame **ppObj)
{
    sObjGame *pObjGame = *ppObj;
    sObjInteractive *pObjInteractive = pObjGame->pInfo;
    sObjCharacter *pObjCharacter = pObjInteractive->pInfo;

    Mem_Free(pObjCharacter->pInfo);
    Mem_Free(pObjCharacter);
    Mem_Free(pObjInteractive);
    Mem_Free(pObjGame);
}

/*
================
ObjCharacterNPC_Init

Makes a character that ObjCharacterNPC_Create has made ready for the game, and sets how far it hears and sees
================
*/
void ObjCharacterNPC_Init(sObjGame *pObj, sRdrSkin *pSkin, sAnimSet *pAnimSet)
{
    sObjCharacterNPC *pCharacterNPC = ((sObjCharacter *) ((sObjInteractive *) pObj->pInfo)->pInfo)->pInfo;

    ObjCharacter_Init(pObj, pSkin, pAnimSet, OBJ_CHARACTER_VARIANT_NPC);
    ObjCharacterNPC_LoadedInit(pObj);

    pCharacterNPC->target.fPassiveFOV = 0.766f;
    pCharacterNPC->target.fPassiveHearingRange = 6.0f;
    pCharacterNPC->target.fPassiveSeeingRange = 600.0f;
    pCharacterNPC->target.fActiveFOV = 0.766f;
    pCharacterNPC->target.fActiveHearingRange = 4.0f;
    pCharacterNPC->target.fActiveSeeingRange = 900.0f;
}

/*
================
ObjCharacterNPC_Reset

Lets the character begin again with what it does by default
================
*/
void ObjCharacterNPC_Reset(sObjGame *pObj)
{
    sObjCharacterNPC *pCharacter = ((sObjCharacter *) ((sObjInteractive *) pObj->pInfo)->pInfo)->pInfo;

    pCharacter->iNumRules = 0;
    pCharacter->plan.iCurrentAction = 0;
    pCharacter->plan.iNumActions = 0;

    pCharacter->pCurrentLevel = ObjCharacterNPC_GetBaseRuleSystem(pObj);
    pCharacter->iSquadMessage = ObjCharacterNPC_GetBaseAction(pObj);

    ObjCharacterNPC_ChangeLevel(pObj, pCharacter->pCurrentLevel, pCharacter->iSquadMessage);
}

/*
================
ObjCharacterNPC_StopMoving
================
*/
void ObjCharacterNPC_StopMoving(sObjGame *pObj)
{
    sObjCharacterNPC *pCharacter = ((sObjCharacter *) ((sObjInteractive *) pObj->pInfo)->pInfo)->pInfo;

    if (pCharacter->paths[pCharacter->eCurrentPathType].pCurrent) {
        pCharacter->paths[pCharacter->eCurrentPathType].pCurrent = NULL;
    }

    pCharacter->moveTarget.eCurrentType = TARGET_TYPE_NONE;
    pCharacter->moveTarget.t.pCurrent = NULL;
    pCharacter->bMoving = FALSE;
}

/*
================
ObjCharacterNPC_SetTimer

Starts the character's timer. The argument of the plan's action has the time that it runs
================
*/
void ObjCharacterNPC_SetTimer(sObjGame *pObj, sPlanActionArg *pArg)
{
    sObjCharacterNPC *pCharacter = ((sObjCharacter *) ((sObjInteractive *) pObj->pInfo)->pInfo)->pInfo;

    pCharacter->iTimer = Timer_GetTime();
    pCharacter->iLimit = pArg->arg.iValue;
}

/*
================
ObjCharacterNPC_CheckTimer

Has the character's timer run out?
================
*/
BOOL ObjCharacterNPC_CheckTimer(sObjGame *pObj)
{
    sObjCharacterNPC *pCharacter = ((sObjCharacter *) ((sObjInteractive *) pObj->pInfo)->pInfo)->pInfo;

    return Timer_GetTime() > pCharacter->iTimer + pCharacter->iLimit;
}

/*
================
ObjCharacterNPC_ResetTimer
================
*/
void ObjCharacterNPC_ResetTimer(sObjGame *pObj)
{
    sObjCharacterNPC *pCharacter = ((sObjCharacter *) ((sObjInteractive *) pObj->pInfo)->pInfo)->pInfo;

    pCharacter->iTimer = 0;
    pCharacter->iLimit = 0;
}

/*
================
ObjCharacterNPC_IsAtMovePoint

Has the character reached what it moved to? While it has a target it hasn't
================
*/
BOOL ObjCharacterNPC_IsAtMovePoint(sObjGame *pObj)
{
    sObjCharacterNPC *pCharacter = ((sObjCharacter *) ((sObjInteractive *) pObj->pInfo)->pInfo)->pInfo;

    if (pCharacter->moveTarget.t.pCurrent) {
        return FALSE;
    } else {
        return pCharacter->moveTarget.bArrived;
    }
}

/*
================
ObjCharacterNPC_SetMoveTargetPosition

Lets the character walk to a place in a straight line. The place is copied
================
*/
void ObjCharacterNPC_SetMoveTargetPosition(sObjGame *pObj, sVec3 *pPos)
{
    sObjCharacterNPC *pCharacterNPC = ((sObjCharacter *) ((sObjInteractive *) pObj->pInfo)->pInfo)->pInfo;

    pCharacterNPC->moveTarget.t.pVec = &pCharacterNPC->moveTargetPosition;
    pCharacterNPC->moveTarget.eCurrentType = TARGET_TYPE_VECTOR;
    pCharacterNPC->bMoving = TRUE;

    Vec3_Copy(&pCharacterNPC->moveTargetPosition, pPos);
}

/*
================
ObjCharacterNPC_SetMoveTargetObject

Lets the character walk to an object in a straight line, also when the object moves
================
*/
void ObjCharacterNPC_SetMoveTargetObject(sObjGame *pObj, sObjGame *pTarget)
{
    sObjCharacterNPC *pCharacterNPC = ((sObjCharacter *) ((sObjInteractive *) pObj->pInfo)->pInfo)->pInfo;

    pCharacterNPC->moveTarget.t.pObject = pTarget;
    pCharacterNPC->moveTarget.eCurrentType = TARGET_TYPE_OBJECT;
    pCharacterNPC->bMoving = TRUE;
}

/*
================
ObjCharacterNPC_MoveToPosition

Finds a path to a place, or else to the waypoint next to it, and sends the character off. If there is none it stays where it is
================
*/
void ObjCharacterNPC_MoveToPosition(sObjGame *pObj, sVec3 *pDesiredPos)
{
    sObjCharacter *pCharacter = ((sObjInteractive *) pObj->pInfo)->pInfo;
    sObjCharacterNPC *pCharacterNPC = pCharacter->pInfo;
    PtrPathNode pPath = NULL;
    PtrWaypoint pClosest;
    PtrSearchSpace pSearchSpace = pCharacterNPC->pSearchSpace;
    EPathState eState; // our name

    ObjCharacterNPC_RemovePath(pObj, pCharacterNPC->eCurrentPathType);

    eState = PathManager_RequestPath(pObj, pSearchSpace, pDesiredPos, &pPath);

    if (eState != PATH_STATE_SUCCEEDED) {
        pClosest = SearchSpace_GetClosestWaypoint(pSearchSpace, pDesiredPos);
        eState = PathManager_RequestPath(pObj, pSearchSpace, &pClosest->pos, &pPath);
        pDesiredPos = &pClosest->pos;
    }

    if (eState == PATH_STATE_SUCCEEDED) {
        pCharacterNPC->eCurrentPathType = PATH_TYPE_GEOMETRY;

        if (pPath) {
            PathManager_FixPath(pObj, &pPath);
        }

        ObjCharacterNPC_SetPath(pObj, pPath, pCharacterNPC->eCurrentPathType);
        ObjCharacterNPC_SetMoveTargetPosition(pObj, pDesiredPos);
    }
}

/*
================
ObjCharacterNPC_MoveToObject

The same with an object: the character follows it when the path has led there. If only the waypoint next to the object can be reached
it walks to that
================
*/
void ObjCharacterNPC_MoveToObject(sObjGame *pObj, sObjGame *pTarget)
{
    sObjCharacter *pCharacter = ((sObjInteractive *) pObj->pInfo)->pInfo;
    sObjCharacterNPC *pCharacterNPC = pCharacter->pInfo;
    sVec3 *pTargetVec = &pTarget->pos;
    PtrPathNode pPath = NULL;
    PtrWaypoint pClosest;
    PtrSearchSpace pSearchSpace = pCharacterNPC->pSearchSpace;
    EPathState eState; // our name

    ObjCharacterNPC_RemovePath(pObj, pCharacterNPC->eCurrentPathType);

    eState = PathManager_RequestPath(pObj, pSearchSpace, pTargetVec, &pPath);

    if (eState != PATH_STATE_SUCCEEDED) {
        pClosest = SearchSpace_GetClosestWaypoint(pSearchSpace, pTargetVec);
        eState = PathManager_RequestPath(pObj, pSearchSpace, &pClosest->pos, &pPath);

        if (eState == PATH_STATE_SUCCEEDED) {
            pCharacterNPC->eCurrentPathType = PATH_TYPE_GEOMETRY;

            if (pPath) {
                PathManager_FixPath(pObj, &pPath);
            }

            ObjCharacterNPC_SetPath(pObj, pPath, pCharacterNPC->eCurrentPathType);
            ObjCharacterNPC_SetMoveTargetPosition(pObj, &pClosest->pos);
        }
    } else {
        pCharacterNPC->eCurrentPathType = PATH_TYPE_GEOMETRY;

        if (pPath) {
            PathManager_FixPath(pObj, &pPath);
        }

        ObjCharacterNPC_SetPath(pObj, pPath, pCharacterNPC->eCurrentPathType);
        ObjCharacterNPC_SetMoveTargetObject(pObj, pTarget);
    }
}

/*
================
ObjCharacterNPC_RemovePath
================
*/
void ObjCharacterNPC_RemovePath(sObjGame *pObj, EPathType ePath)
{
    sObjCharacterNPC *pCharacterNPC = ((sObjCharacter *) ((sObjInteractive *) pObj->pInfo)->pInfo)->pInfo;

    if (pCharacterNPC->paths[ePath].pPath) {
        PathManager_DeletePath(pCharacterNPC->paths[ePath].pPath);

        pCharacterNPC->paths[ePath].pPath = NULL;
        pCharacterNPC->paths[ePath].pCurrent = NULL;
    }
}

/*
================
ObjCharacterNPC_SetPath

Gives the character a path to follow. Without one nothing changes
================
*/
void ObjCharacterNPC_SetPath(sObjGame *pObj, PtrPathNode pPath, EPathType ePath)
{
    sObjCharacterNPC *pCharacterNPC = ((sObjCharacter *) ((sObjInteractive *) pObj->pInfo)->pInfo)->pInfo;

    if (pPath) {
        pCharacterNPC->paths[ePath].pPath = pPath;
    }
}

/*
================
ObjCharacterNPC_CanMoveToPoint

Can a character of this radius walk straight to a place? Two lines of sight decide it, one along its left side and one along its right
================
*/
BOOL ObjCharacterNPC_CanMoveToPoint(sObjGame *pObj, sVec3 *pDst, f32 fRadius)
{
    sCell *pCell = pObj->pCell;
    sVec3 testVec = { 0 };
    sVec3 posTest = { 0 };
    sVec3 up = { 0.0f, 1.0f, 0.0f };
    sVec3 offset = { 0.0f, 20.0f, 0.0f };
    sVec3 testPts[2];
    sVec3 pos;
    BOOL bBlocked; // our name

    Vec3_Add(&pos, &pObj->pos, &offset);
    Vec3_Sub(&testVec, pDst, &pos);

    // It stands there already
    if (testVec.x == 0.0f && testVec.z == 0.0f) {
        return TRUE;
    }

    Vec3_Cross(&posTest, &testVec, &up);
    Vec3_Normalise(&posTest);
    Vec3_Scale(&posTest, fRadius);

    Vec3_Add(&testPts[0], &posTest, &pos);
    Vec3_Add(&testPts[1], &posTest, pDst);

    bBlocked = Col_LineOfSightBlocked(pCell, &testPts[0], &testPts[1]);

    Vec3_Scale(&posTest, -1.0f);

    Vec3_Add(&testPts[0], &posTest, &pos);
    Vec3_Add(&testPts[1], &posTest, pDst);

    return !bBlocked && !Col_LineOfSightBlocked(pCell, &testPts[0], &testPts[1]);
}

/*
================
ObjCharacterNPC_ResetRule

Drops the character's plan and starts an action, a value of EThugAction or EMasterAction
================
*/
void ObjCharacterNPC_ResetRule(sObjGame *pObj, u32 iAction)
{
    sObjCharacterNPC *pCharacter = ((sObjCharacter *) ((sObjInteractive *) pObj->pInfo)->pInfo)->pInfo;

    pCharacter->plan.iCurrentAction = 0;
    pCharacter->plan.iNumActions = 0;
    pCharacter->pCurrentRule = NULL;

    pCharacter->iPreviousMessage = pCharacter->iSquadMessage;
    pCharacter->iSquadMessage = iAction;
}

/*
================
ObjCharacterNPC_ResetLevel
================
*/
void ObjCharacterNPC_ResetLevel(sObjGame *pObj, sRuleSystem *pSys)
{
    sObjCharacterNPC *pCharacter = ((sObjCharacter *) ((sObjInteractive *) pObj->pInfo)->pInfo)->pInfo;

    pCharacter->pCurrentLevel = pSys;
}

/*
================
ObjCharacterNPC_PushLevel

Notes the character's rules, action and patrol point, for ObjCharacterNPC_PopLevel
================
*/
void ObjCharacterNPC_PushLevel(sObjGame *pObj)
{
    sObjCharacterNPC *pCharacter = ((sObjCharacter *) ((sObjInteractive *) pObj->pInfo)->pInfo)->pInfo;

    if (pCharacter->iNumRules < 10) {
        pCharacter->iNumRules++;

        pCharacter->ruleStack[pCharacter->iNumRules - 1].iSavedMessage = pCharacter->iSquadMessage;
        pCharacter->ruleStack[pCharacter->iNumRules - 1].pNode = pCharacter->pCurrentPatrolNode;
        pCharacter->ruleStack[pCharacter->iNumRules - 1].pSys = pCharacter->pCurrentLevel;
    }
}

/*
================
ObjCharacterNPC_PopLevel
================
*/
void ObjCharacterNPC_PopLevel(sObjGame *pObj)
{
    sObjCharacterNPC *pCharacter = ((sObjCharacter *) ((sObjInteractive *) pObj->pInfo)->pInfo)->pInfo;

    if (pCharacter->iNumRules > 0) {
        pCharacter->iNumRules--;

        pCharacter->iSquadMessage = pCharacter->ruleStack[pCharacter->iNumRules].iSavedMessage;
        pCharacter->pSavedPatrolNode = pCharacter->ruleStack[pCharacter->iNumRules].pNode;
        pCharacter->pCurrentLevel = pCharacter->ruleStack[pCharacter->iNumRules].pSys;
    }
}

/*
================
ObjCharacterNPC_ChangeLevel

Leaves what the character is doing and goes over to other rules and an action of theirs
================
*/
void ObjCharacterNPC_ChangeLevel(sObjGame *pObj, sRuleSystem *pSys, u32 iAction)
{
    PlanAction_CallCurrentExit(pObj);

    ObjCharacterNPC_ResetLevel(pObj, pSys);
    ObjCharacterNPC_ResetRule(pObj, iAction);
}

/*
================
ObjCharacterNPC_GetBaseRuleSystem

The rules that the character follows by default, or NULL if its type has none
================
*/
sRuleSystem *ObjCharacterNPC_GetBaseRuleSystem(sObjGame *pObj)
{
    sObjCharacterNPC *pCharacterNPC = ((sObjCharacter *) ((sObjInteractive *) pObj->pInfo)->pInfo)->pInfo;

    switch (pCharacterNPC->eNPCType) {
        case CHARACTER_NPC_TYPE_STANDARD_THUG:
        case CHARACTER_NPC_TYPE_BATON_THUG:
        case CHARACTER_NPC_TYPE_GUNMAN:
            if (pCharacterNPC->eBaseAction == CHARACTER_NPC_BASE_ACTION_PATROL) {
                return Thug_GetPatrolDefaultRule(pObj);
            } else if (pCharacterNPC->eBaseAction == CHARACTER_NPC_BASE_ACTION_SENTRY) {
                return Thug_GetSentryDefaultRule(pObj);
            } else if (pCharacterNPC->eBaseAction == CHARACTER_NPC_BASE_ACTION_SPAWNED_ATTACK) {
                return &gThugSpawnedCombatRules;
            }

            // Falls through. guess: a break is missing, a thug without a base action gets the rules of a master
        case CHARACTER_NPC_TYPE_MARTIAL_ARTS_MASTER:
            return &gMasterPatrolRules;
    }

    return NULL;
}

/*
================
ObjCharacterNPC_GetBaseAction

The action that belongs to ObjCharacterNPC_GetBaseRuleSystem's rules: a value of EThugAction for a thug, of EMasterAction for a master
================
*/
u32 ObjCharacterNPC_GetBaseAction(sObjGame *pObj)
{
    sObjCharacterNPC *pCharacterNPC = ((sObjCharacter *) ((sObjInteractive *) pObj->pInfo)->pInfo)->pInfo;

    switch (pCharacterNPC->eNPCType) {
        case CHARACTER_NPC_TYPE_STANDARD_THUG:
        case CHARACTER_NPC_TYPE_BATON_THUG:
        case CHARACTER_NPC_TYPE_GUNMAN:
            if (pCharacterNPC->eBaseAction == CHARACTER_NPC_BASE_ACTION_PATROL) {
                return THUG_ACTION_PATROL;
            } else if (pCharacterNPC->eBaseAction == CHARACTER_NPC_BASE_ACTION_SENTRY) {
                return THUG_ACTION_SENTRY;
            } else if (pCharacterNPC->eBaseAction == CHARACTER_NPC_BASE_ACTION_SPAWNED_ATTACK) {
                return THUG_ACTION_COMBAT;
            }

            // Falls through, as above
        case CHARACTER_NPC_TYPE_MARTIAL_ARTS_MASTER:
            return MASTER_ACTION_PATROL;
    }

    return THUG_ACTION_IDLE;
}

/*
================
ObjCharacterNPC_ScriptIsNPC

Tells a script whether an object is a character that the computer moves
================
*/
s32 ObjCharacterNPC_ScriptIsNPC(PtrVirtualMachine pMachine)
{
    sObjGame *pObj;
    BOOL bIsCharacterNPC;

    pObj = Script_GetGameObjectArg(pMachine, 1);
    bIsCharacterNPC = Obj_IsCharacterNPC(pObj);
    Script_ReturnInteger(pMachine, bIsCharacterNPC);

    return 1;
}

/*
================
ObjCharacterNPC_ScriptSetScriptControl

Arguments: the character, and whether the script moves it from now on or its rules do. In both cases it drops its plan
================
*/
s32 ObjCharacterNPC_ScriptSetScriptControl(PtrVirtualMachine pMachine)
{
    sObjGame *pObj = Script_GetGameObjectArg(pMachine, 1);
    BOOL bScriptControl = Script_GetIntegerArg(pMachine, 2); // our name
    sObjCharacterNPC *pCharacterNPC = ((sObjCharacter *) ((sObjInteractive *) pObj->pInfo)->pInfo)->pInfo;

    pCharacterNPC->bScriptControl = bScriptControl;
    pCharacterNPC->plan.iCurrentAction = 0;
    pCharacterNPC->plan.iNumActions = 0;

    ObjCharacterNPC_ChangeLevel(pObj, ObjCharacterNPC_GetBaseRuleSystem(pObj), ObjCharacterNPC_GetBaseAction(pObj));

    return 0;
}

/*
================
ObjCharacterNPC_ScriptMoveToPosition

Arguments: the character, x, y and z of the place, and whether it walks (or else runs). It only starts if there is a path
================
*/
s32 ObjCharacterNPC_ScriptMoveToPosition(PtrVirtualMachine pMachine)
{
    sObjGame *pObj = Script_GetGameObjectArg(pMachine, 1);
    sObjCharacterNPC *pCharacterNPC = ((sObjCharacter *) ((sObjInteractive *) pObj->pInfo)->pInfo)->pInfo;
    f32 x = Script_GetRealArg(pMachine, 2);
    f32 y = Script_GetRealArg(pMachine, 3);
    f32 z = Script_GetRealArg(pMachine, 4);
    BOOL bWalk = Script_GetIntegerArg(pMachine, 5); // our name
    sVec3 pos = { x, y, z };
    ECharacterSpeed eSpeed = CHARACTER_SPEED_WALKING;
    PtrSearchSpace pSearchSpace = pCharacterNPC->pSearchSpace;
    PtrPathNode pPath = NULL;

    if (!bWalk) {
        eSpeed = CHARACTER_SPEED_RUNNING;
    }

    if (PathManager_RequestPath(pObj, pSearchSpace, &pos, &pPath) == PATH_STATE_SUCCEEDED) {
        pCharacterNPC->eCurrentPathType = PATH_TYPE_OBJECT;

        ObjCharacterNPC_RemovePath(pObj, PATH_TYPE_OBJECT);
        ObjCharacterNPC_SetPath(pObj, pPath, PATH_TYPE_OBJECT);
        ObjCharacterNPC_SetMoveTargetPosition(pObj, &pos);
        PlanAction_AddArgValue(pObj, &gMoveTo, eSpeed);
    }

    return 0;
}

/*
================
ObjCharacterNPC_ScriptMoveToObject

Arguments: the character, the object that it should walk to, and whether it walks (or else runs)
================
*/
s32 ObjCharacterNPC_ScriptMoveToObject(PtrVirtualMachine pMachine)
{
    sObjGame *pObj;
    BOOL bWalk; // our name
    ECharacterSpeed eSpeed;

    pObj = Script_GetGameObjectArg(pMachine, 1);

    // BUG: nothing reads the result, so the object to walk to is forgotten
    Script_GetGameObjectArg(pMachine, 2);

    bWalk = Script_GetIntegerArg(pMachine, 3);
    eSpeed = CHARACTER_SPEED_WALKING;

    if (!bWalk) {
        eSpeed = CHARACTER_SPEED_RUNNING;
    }

    PlanAction_AddArgValue(pObj, &gMoveTo, eSpeed);

    return 0;
}

/*
================
ObjCharacterNPC_ScriptIsDead
================
*/
s32 ObjCharacterNPC_ScriptIsDead(PtrVirtualMachine pMachine)
{
    sObjCharacter *pCharacter = ((sObjInteractive *) Script_GetGameObjectArg(pMachine, 1)->pInfo)->pInfo;
    BOOL bIsDead = pCharacter->bDead;

    Script_ReturnInteger(pMachine, bIsDead);

    return 1;
}

/*
================
ObjCharacterNPC_ScriptIsUnconscious
================
*/
s32 ObjCharacterNPC_ScriptIsUnconscious(PtrVirtualMachine pMachine)
{
    sObjCharacter *pCharacter = ((sObjInteractive *) Script_GetGameObjectArg(pMachine, 1)->pInfo)->pInfo;
    BOOL bIsUnconscious = pCharacter->bUnconscious;

    Script_ReturnInteger(pMachine, bIsUnconscious);

    return 1;
}

/*
================
ObjCharacterNPC_ScriptSensedTarget

Tells a script whether the character has noticed its enemy in any way
================
*/
s32 ObjCharacterNPC_ScriptSensedTarget(PtrVirtualMachine pMachine)
{
    sObjCharacterNPC *pCharacterNPC = ((sObjCharacter *) ((sObjInteractive *) Script_GetGameObjectArg(pMachine, 1)->pInfo)->pInfo)->pInfo;
    BOOL bSensedTarget = pCharacterNPC->target.bEnemySensed;

    Script_ReturnInteger(pMachine, bSensedTarget);

    return 1;
}

/*
================
ObjCharacterNPC_ScriptSpottedTarget

Tells a script whether the character sees its enemy
================
*/
s32 ObjCharacterNPC_ScriptSpottedTarget(PtrVirtualMachine pMachine)
{
    sObjCharacterNPC *pCharacterNPC = ((sObjCharacter *) ((sObjInteractive *) Script_GetGameObjectArg(pMachine, 1)->pInfo)->pInfo)->pInfo;
    BOOL bSpottedTarget = pCharacterNPC->target.bEnemySpotted;

    Script_ReturnInteger(pMachine, bSpottedTarget);

    return 1;
}

/*
================
ObjCharacterNPC_ScriptHeardTarget

Tells a script whether the character hears its enemy
================
*/
s32 ObjCharacterNPC_ScriptHeardTarget(PtrVirtualMachine pMachine)
{
    sObjCharacterNPC *pCharacterNPC = ((sObjCharacter *) ((sObjInteractive *) Script_GetGameObjectArg(pMachine, 1)->pInfo)->pInfo)->pInfo;
    BOOL bHeardTarget = pCharacterNPC->target.bEnemyHeard;

    Script_ReturnInteger(pMachine, bHeardTarget);

    return 1;
}

/*
================
ObjCharacterNPC_ScriptTargetDistance
================
*/
s32 ObjCharacterNPC_ScriptTargetDistance(PtrVirtualMachine pMachine)
{
    sObjCharacterNPC *pCharacterNPC = ((sObjCharacter *) ((sObjInteractive *) Script_GetGameObjectArg(pMachine, 1)->pInfo)->pInfo)->pInfo;
    f32 fTargetDistance = pCharacterNPC->target.fDistance;

    Script_ReturnReal(pMachine, fTargetDistance);

    return 1;
}

/*
================
ObjCharacterNPC_ScriptSetHealth

Sets the health that the character has and the one that it starts with
================
*/
s32 ObjCharacterNPC_ScriptSetHealth(PtrVirtualMachine pMachine)
{
    sObjCharacter *pCharacter = ((sObjInteractive *) Script_GetGameObjectArg(pMachine, 1)->pInfo)->pInfo;

    pCharacter->health = pCharacter->startHealth = Script_GetIntegerArg(pMachine, 2);

    return 0;
}

/*
================
ObjCharacterNPC_ScriptSetStamina
================
*/
s32 ObjCharacterNPC_ScriptSetStamina(PtrVirtualMachine pMachine)
{
    sObjCharacter *pCharacter = ((sObjInteractive *) Script_GetGameObjectArg(pMachine, 1)->pInfo)->pInfo;

    pCharacter->Stamina = pCharacter->startStamina = Script_GetIntegerArg(pMachine, 2);

    return 0;
}

/*
================
ObjCharacterNPC_ScriptIsAtMovePoint

Tells a script that the character has nothing to walk to any more
================
*/
s32 ObjCharacterNPC_ScriptIsAtMovePoint(PtrVirtualMachine pMachine)
{
    sObjCharacterNPC *pCharacterNPC = ((sObjCharacter *) ((sObjInteractive *) Script_GetGameObjectArg(pMachine, 1)->pInfo)->pInfo)->pInfo;

    Script_ReturnInteger(pMachine, pCharacterNPC->moveTarget.eCurrentType == TARGET_TYPE_NONE);

    return 1;
}

/*
================
ObjCharacterNPC_PassiveSenses

What a character without suspicion notices of its target: it sees it in front of its head, within its range and with nothing between, and
it hears it when it is loud enough. An unseen target is only half as loud. Returns whether it has noticed anything
================
*/
BOOL ObjCharacterNPC_PassiveSenses(sObjGame *pObj)
{
    sVec3 headVec = { 0.0f, 0.0f, 1.0f };
    sVec3 localVec = { 0 };
    f32 distance;
    sObjCharacter *pCharacter = ((sObjInteractive *) pObj->pInfo)->pInfo;
    sObjCharacterNPC *pCharacterNPC = pCharacter->pInfo;

    if (pCharacter->pCombatTarget) {
        sObjGame *pTarget = pCharacter->pCombatTarget; // our name
        sObjCharacter *pTargetCharacter = ((sObjInteractive *) pTarget->pInfo)->pInfo;
        s32 iTargetTablePos = ObjActive_GetTablePosition(pTarget);
        s32 iTablePos = ObjActive_GetTablePosition(pObj); // our name
        PtrObjActiveObjTable pTableInfo;
        f32 fDot; // our name

        // Where the head looks to
        Vec3_MulMat(&localVec, &headVec, pCharacter->apmatJointRot[CHARACTER_LIMB_HEAD]);

        pTableInfo = ObjActive_GetObjInfo(iTargetTablePos, iTablePos);
        distance = pTableInfo->fDistance;
        fDot = Vec3_Dot(&localVec, &pTableInfo->dirNormal);
        pCharacterNPC->target.fDistance = distance;

        if (fDot > pCharacterNPC->target.fPassiveFOV && distance < pCharacterNPC->target.fPassiveSeeingRange
                && ObjCharacterNPC_CanSeeTarget(pObj)) {
            pCharacterNPC->target.bEnemySpotted = TRUE;
            pCharacterNPC->target.pLookAt = ObjCharacterNPC_GetViewableTarget(pObj);
        } else {
            ObjCharacterNPC_ResetViewableTarget(pObj);
        }

        pCharacterNPC->target.fPlayerLoudness = pTargetCharacter->pFnGetVolume(pTarget, distance);

        if (!pCharacterNPC->target.bEnemySpotted) {
            pCharacterNPC->target.fPlayerLoudness *= 0.5f;
        }

        if (pCharacterNPC->target.fPlayerLoudness > pCharacterNPC->target.fPassiveHearingRange) {
            pCharacterNPC->target.bEnemyHeard = TRUE;
            pCharacterNPC->target.pLookAt = pTargetCharacter->apvJointPos[CHARACTER_LIMB_HEAD];
        }

        if (pCharacterNPC->target.bSensesOverride) {
            pCharacterNPC->target.bEnemyHeard = TRUE;
            pCharacterNPC->target.bEnemySpotted = TRUE;
            pCharacterNPC->target.pLookAt = pTargetCharacter->apvJointPos[CHARACTER_LIMB_HEAD];
        }

        pCharacterNPC->target.bEnemySensed = pCharacterNPC->target.bEnemyHeard || pCharacterNPC->target.bEnemySpotted;

        return pCharacterNPC->target.bEnemySensed;
    }

    return FALSE;
}

/*
================
ObjCharacterNPC_ActiveSenses

The same with the ranges of a character that is on its guard
================
*/
BOOL ObjCharacterNPC_ActiveSenses(sObjGame *pObj)
{
    sVec3 headVec = { 0.0f, 0.0f, 1.0f };
    sVec3 localVec = { 0 };
    f32 distance;
    sObjCharacter *pCharacter = ((sObjInteractive *) pObj->pInfo)->pInfo;
    sObjCharacterNPC *pCharacterNPC = pCharacter->pInfo;

    if (pCharacter->pCombatTarget) {
        sObjGame *pTarget = pCharacter->pCombatTarget; // our name
        sObjCharacter *pTargetCharacter = ((sObjInteractive *) pTarget->pInfo)->pInfo;
        s32 iTargetTablePos = ObjActive_GetTablePosition(pTarget);
        s32 iTablePos = ObjActive_GetTablePosition(pObj); // our name
        PtrObjActiveObjTable pTableInfo;
        f32 fDot; // our name

        // Where the head looks to
        Vec3_MulMat(&localVec, &headVec, pCharacter->apmatJointRot[CHARACTER_LIMB_HEAD]);

        pTableInfo = ObjActive_GetObjInfo(iTargetTablePos, iTablePos);
        distance = pTableInfo->fDistance;
        fDot = Vec3_Dot(&localVec, &pTableInfo->dirNormal);
        pCharacterNPC->target.fDistance = distance;

        if (fDot > pCharacterNPC->target.fActiveFOV && distance < pCharacterNPC->target.fActiveSeeingRange
                && ObjCharacterNPC_CanSeeTarget(pObj)) {
            pCharacterNPC->target.bEnemySpotted = TRUE;
            pCharacterNPC->target.pLookAt = ObjCharacterNPC_GetViewableTarget(pObj);
        } else {
            ObjCharacterNPC_ResetViewableTarget(pObj);
        }

        pCharacterNPC->target.fPlayerLoudness = pTargetCharacter->pFnGetVolume(pTarget, distance);

        if (!pCharacterNPC->target.bEnemySpotted) {
            pCharacterNPC->target.fPlayerLoudness *= 0.5f;
        }

        if (pCharacterNPC->target.fPlayerLoudness > pCharacterNPC->target.fActiveHearingRange) {
            pCharacterNPC->target.bEnemyHeard = TRUE;
            pCharacterNPC->target.pLookAt = pTargetCharacter->apvJointPos[CHARACTER_LIMB_HEAD];
        }

        if (pCharacterNPC->target.bSensesOverride) {
            pCharacterNPC->target.bEnemyHeard = TRUE;
            pCharacterNPC->target.bEnemySpotted = TRUE;
            pCharacterNPC->target.pLookAt = pTargetCharacter->apvJointPos[CHARACTER_LIMB_HEAD];
        }

        pCharacterNPC->target.bEnemySensed = pCharacterNPC->target.bEnemyHeard || pCharacterNPC->target.bEnemySpotted;

        return pCharacterNPC->target.bEnemySensed;
    }

    return FALSE;
}

/*
================
ObjCharacterNPC_TargetInSearchSpace

Is the target in the part of the level that the character has waypoints for?
================
*/
BOOL ObjCharacterNPC_TargetInSearchSpace(sObjGame *pObj)
{
    sObjCharacter *pCharacter = ((sObjInteractive *) pObj->pInfo)->pInfo;
    sObjCharacterNPC *pCharacterNPC = pCharacter->pInfo;
    sObjGame *pTarget = pCharacter->pCombatTarget;

    if (pTarget) {
        if (Obj_IsCharacterPlayer(pTarget)) {
            sObjCharacterPlayer *pPlayer = ((sObjCharacter *) ((sObjInteractive *) pTarget->pInfo)->pInfo)->pInfo;
            u32 kiNumWaypoints = pCharacterNPC->pSearchSpace->iNumWaypoints;
            PtrWaypoint pFirstWaypoint = pCharacterNPC->pSearchSpace->pWaypoints;
            PtrWaypoint pLastWaypoint = &pFirstWaypoint[kiNumWaypoints - 1];
            PtrWaypoint pClosestWaypoint = pPlayer->pClosestWaypoint;

            return pClosestWaypoint >= pFirstWaypoint && pClosestWaypoint <= pLastWaypoint;
        } else if (Obj_IsCharacterNPC(pTarget)) {
            sObjCharacterNPC *pTargetNPC = ((sObjCharacter *) ((sObjInteractive *) pTarget->pInfo)->pInfo)->pInfo;

            return pTargetNPC->pSearchSpace == pCharacterNPC->pSearchSpace;
        }
    }

    return FALSE;
}

/*
================
ObjCharacterNPC_SetNewCombatTarget

The character fights this other one from now on and looks out for its head, its pelvis and its feet. With NULL it only forgets what to
look out for, the old target stays
================
*/
void ObjCharacterNPC_SetNewCombatTarget(sObjGame *pObj, sObjGame *pNewTarget)
{
    sObjCharacterNPC *pCharacterNPC = ((sObjCharacter *) ((sObjInteractive *) pObj->pInfo)->pInfo)->pInfo;

    if (pNewTarget && Obj_IsCharacter(pNewTarget)) {
        sObjCharacter *pCharacter = ((sObjInteractive *) pObj->pInfo)->pInfo;
        sObjCharacter *pTarget = ((sObjInteractive *) pNewTarget->pInfo)->pInfo;

        pCharacter->pCombatTarget = pNewTarget;

        pCharacterNPC->viewPoints.iNumViewPoints = 3;
        pCharacterNPC->viewPoints.pPoints[0] = pTarget->apvJointPos[CHARACTER_LIMB_HEAD];
        pCharacterNPC->viewPoints.pPoints[1] = pTarget->apvJointPos[CHARACTER_LIMB_PELVIS];
        pCharacterNPC->viewPoints.pPoints[2] = &pNewTarget->pos;

        pCharacter->nNeighbourhoodOpps = 1;
        pCharacter->apNeighbourhoodOpps[0] = pNewTarget;
    } else {
        memset(&pCharacterNPC->viewPoints, 0, sizeof(pCharacterNPC->viewPoints));
    }
}

/*
================
ObjCharacterNPC_LoadedInit

Makes a character of a level ready for the game, once it has its skin and its animations. Without them it returns FALSE
================
*/
BOOL ObjCharacterNPC_LoadedInit(sObjGame *pObj)
{
    sObjCharacter *pCharacter = ((sObjInteractive *) pObj->pInfo)->pInfo;
    sObjCharacterNPC *pCharacterNPC = pCharacter->pInfo;
    s32 i;

    if (!pCharacter->pAnimSet || !pCharacter->pSkin) {
        return FALSE;
    }

    ObjCharacter_LoadedInit(pObj);

    pCharacter->pFnUpdateDecision = ObjCharacterNPC_UpdateDecisionMaking;
    pCharacter->pFnImpactResponse = ObjCharacterNPC_ImpactResponse;
    pCharacter->pFnGetVolume = ObjCharacterNPC_GetVolume;
    pCharacter->pFnTargetFacing = ObjCharacterNPC_TargetFacing;

    ObjCharacter_SetMoveSet(pObj, CHAR_NPC_MOVE_NORMAL);

    pCharacter->health = pCharacter->startHealth;
    pCharacter->Stamina = pCharacter->startStamina;

    // Which bones of the skeleton these are
    pCharacter->anJoint[CHARACTER_LIMB_PELVIS] = 0;
    pCharacter->anJoint[CHARACTER_LIMB_HEAD] = 15;
    pCharacter->anJoint[CHARACTER_LIMB_LFOOT] = 28;
    pCharacter->anJoint[CHARACTER_LIMB_RFOOT] = 24;
    pCharacter->anJoint[CHARACTER_LIMB_LHAND] = 20;
    pCharacter->anJoint[CHARACTER_LIMB_RHAND] = 12;

    for (i = 0; i < CHARACTER_LIMB_TOTAL; i++) {
        pCharacter->apvJointPos[i] = &pCharacter->animOutput.aPos[pCharacter->anJoint[i]];
        pCharacter->apmatJointRot[i] = &pCharacter->animOutput.aMat[pCharacter->anJoint[i]];
    }

    pCharacter->colData.vColVol.x = 30.0f;
    pCharacter->colData.vColVol.y = 80.0f;
    pCharacter->colData.vColVol.z = 30.0f;

    pCharacter->colData.vColOffset.x = 0.0f;
    pCharacter->colData.vColOffset.y = 80.0f;
    pCharacter->colData.vColOffset.z = 0.0f;

    pCharacterNPC->target.pUpdateSenses = ObjCharacterNPC_PassiveSenses;

    pCharacterNPC->maxSpeed[CHARACTER_SPEED_TIP_TOEING] = 25.0f;
    pCharacterNPC->maxSpeed[CHARACTER_SPEED_WALKING] = 50.0f;
    pCharacterNPC->maxSpeed[CHARACTER_SPEED_JOGGING] = 90.0f;
    pCharacterNPC->maxSpeed[CHARACTER_SPEED_RUNNING] = 127.0f;

    ObjCharacterNPC_SetNewCombatTarget(pObj, gpPlayerCharacter);

    pCharacterNPC->bMoving = FALSE;
    pCharacterNPC->bOnAlert = FALSE;
    pCharacterNPC->eCurrentPathType = PATH_TYPE_GEOMETRY;

    ObjCharacter_SetAnimation(pObj, 0, TRUE);

    pCharacterNPC->target.fPlayerLoudness = 0.0f;
    pCharacterNPC->pSearchSpace = NULL;

    ObjCharacter_DropToFloor(pObj);

    return TRUE;
}

/*
================
ObjCharacterNPC_Update
================
*/
static BOOL ObjCharacterNPC_Update(sObjGame *pObj)
{
    Timer_StartSection(TIMER_NPC_UPDATE);
    ObjCharacter_Update(pObj);
    Timer_StopSection(TIMER_NPC_UPDATE);

    return TRUE;
}

/*
================
ObjCharacterNPC_Render
================
*/
static void ObjCharacterNPC_Render(sObjGame *pObj)
{
    if (gpDbgDataAI->showAgentPaths) {
        ObjCharacterNPC_DrawCurrentPath(pObj);
        ObjCharacterNPC_DrawTarget(pObj);
    }

    ObjCharacter_Render(pObj);
}

/*
================
ObjCharacterNPC_CanSeeTarget

Is nothing between the character's head and its target? Each call looks at one of the target's points and remembers the answer until its
next turn. The target is seen as long as one of the points was
================
*/
static BOOL ObjCharacterNPC_CanSeeTarget(sObjGame *pObj)
{
    sObjCharacter *pCharacter = ((sObjInteractive *) pObj->pInfo)->pInfo;

    if (pCharacter->pCombatTarget) {
        sObjCharacterNPC *pCharacterNPC = pCharacter->pInfo;
        s32 iCurrent = pCharacterNPC->viewPoints.iCurrentViewPoint;
        s32 iCounter = 0;
        sVec3 *pCurrent = pCharacterNPC->viewPoints.pPoints[iCurrent];
        BOOL bCanSee = FALSE;
        sCell *pCell = pObj->pCell;
        f32 fDistance;

        if (pCharacterNPC->target.pUpdateSenses == ObjCharacterNPC_PassiveSenses) {
            fDistance = pCharacterNPC->target.fPassiveSeeingRange;
        } else {
            fDistance = pCharacterNPC->target.fActiveSeeingRange;
        }

        if (pCharacterNPC->target.fDistance < fDistance) {
            bCanSee = !Col_LineOfSightBlocked(pCell, pCharacter->apvJointPos[CHARACTER_LIMB_HEAD], pCurrent);

            if (bCanSee) {
                bCanSee = Obj_PickClosestObject(pObj, pCharacter->apvJointPos[CHARACTER_LIMB_HEAD], pCurrent) == pCharacter->pCombatTarget;
            }
        }

        pCharacterNPC->viewPoints.bCanSee[iCurrent] = bCanSee;
        pCharacterNPC->viewPoints.iCurrentViewPoint++;

        if (pCharacterNPC->viewPoints.iCurrentViewPoint == pCharacterNPC->viewPoints.iNumViewPoints) {
            pCharacterNPC->viewPoints.iCurrentViewPoint = 0;
        }

        bCanSee = FALSE;

        while (iCounter < pCharacterNPC->viewPoints.iNumViewPoints) {
            bCanSee = bCanSee || pCharacterNPC->viewPoints.bCanSee[iCounter];
            iCounter++;
        }

        return bCanSee;
    }

    return FALSE;
}

/*
================
ObjCharacterNPC_GetViewableTarget

The first of the target's points that the character sees, or NULL
================
*/
static sVec3 *ObjCharacterNPC_GetViewableTarget(sObjGame *pObj)
{
    sObjCharacterNPC *pCharacter = ((sObjCharacter *) ((sObjInteractive *) pObj->pInfo)->pInfo)->pInfo;
    s32 iMaxPoints = pCharacter->viewPoints.iNumViewPoints;
    s32 iCurrent = 0;

    while (iCurrent < iMaxPoints) {
        if (pCharacter->viewPoints.bCanSee[iCurrent]) {
            return pCharacter->viewPoints.pPoints[iCurrent];
        }

        iCurrent++;
    }

    return NULL;
}

/*
================
ObjCharacterNPC_ResetViewableTarget
================
*/
static void ObjCharacterNPC_ResetViewableTarget(sObjGame *pObj)
{
    sObjCharacterNPC *pCharacterNPC = ((sObjCharacter *) ((sObjInteractive *) pObj->pInfo)->pInfo)->pInfo;
    s32 kiNumPoints = pCharacterNPC->viewPoints.iNumViewPoints;
    s32 i = 0;

    while (i < kiNumPoints) {
        pCharacterNPC->viewPoints.bCanSee[i] = FALSE;
        i++;
    }
}

/*
================
ObjCharacterNPC_UpdateDecisionMaking

What the character does in this frame: it recovers, follows its plan, looks and listens, and moves. pvDirection and pfSpeed get where to
and how fast
================
*/
static void ObjCharacterNPC_UpdateDecisionMaking(struct _sObjGame *pObj, sVec3 *pvDirection, f32 *pfSpeed)
{
    sObjCharacter *pChar = ((sObjInteractive *) pObj->pInfo)->pInfo;
    sObjCharacterNPC *pCharacter = pChar->pInfo;
    s32 iAnimAction;

    // Somebody who lies unconscious gets up again when the stamina is back
    if (!pChar->bDead && pChar->bUnconscious && ObjCharacter_IsAnimFinished(pObj)) {
        pChar->Stamina += 0.08f;

        if (pChar->Stamina >= pChar->startStamina) {
            if (AnimSet_HasTransition(pChar->pAnimSet, pChar->nAnim, pChar->pAnimSet->pnActions[NPCACTIONS_GET_UP_FROM_WALL])) {
                iAnimAction = NPCACTIONS_GET_UP_FROM_WALL;
            } else {
                iAnimAction = NPCACTIONS_GET_UP;
            }

            if (ObjCharacter_QueueAnimation(pObj, pChar->pAnimSet->pnActions[iAnimAction], pChar->nTime, TRUE)) {
                pChar->bUnconscious = FALSE;
                pChar->Stamina = pChar->startStamina;
                pChar->nState |= 0x1;
                ObjCharacter_SetAction(pObj, CHAR_ACTION_MISC);
            }
        }
    }

    AgentUtil_AllowAgentDebug(pObj);

    if (pCharacter->pSquad || pCharacter->bScriptControl) {
        PlanAction_Run(pObj);
    }

    pCharacter->target.bEnemySensed = FALSE;
    pCharacter->target.bEnemyHeard = FALSE;
    pCharacter->target.bEnemySpotted = FALSE;
    pCharacter->target.fDistance = FLT_MAX;

    pCharacter->target.pUpdateSenses(pObj);

    // The developers' switch makes it blind and deaf
    if (gpDbgDataAI->agentSenses) {
        pCharacter->target.bEnemySensed = FALSE;
        pCharacter->target.bEnemyHeard = FALSE;
        pCharacter->target.bEnemySpotted = FALSE;
    }

    if (ObjCharacterNPC_CheckMoveAndSpeed(pObj, pvDirection, pfSpeed)) {
        ObjCharacterNPC_PerformMoveAction(pObj);
    }

    ObjCharacterNPC_CheckTarget(pObj);
}

/*
================
ObjCharacterNPC_CheckMoveAndSpeed

Works out where the character has to go, to the next point of its path or else straight to its target, and how fast. When it is there it
returns TRUE, and ObjCharacterNPC_PerformMoveAction is the function that goes on to what comes next
================
*/
static BOOL ObjCharacterNPC_CheckMoveAndSpeed(sObjGame *pObj, sVec3 *pVec, f32 *pfSpeed)
{
    sVec3 *pTarget = NULL;
    f32 speed = 0.0f;
    f32 fDist; // our name
    sObjCharacterNPC *pCharacter = ((sObjCharacter *) ((sObjInteractive *) pObj->pInfo)->pInfo)->pInfo;

    Vec3_Set(pVec, 0.0f, 0.0f, 0.0f);
    *pfSpeed = 0.0f;
    ObjCharacterNPC_PerformMoveAction = NULL;

    if (pCharacter->bMoving) {
        if (pCharacter->paths[pCharacter->eCurrentPathType].pPath) {
            if (!pCharacter->paths[pCharacter->eCurrentPathType].pCurrent) {
                pCharacter->paths[pCharacter->eCurrentPathType].pCurrent = pCharacter->paths[pCharacter->eCurrentPathType].pPath;
            }

            ObjCharacterNPC_PerformMoveAction = ObjCharacterNPC_PerformPathMoveAction;
            pTarget = pCharacter->paths[pCharacter->eCurrentPathType].pCurrent->pPos;
        } else if (pCharacter->moveTarget.eCurrentType != TARGET_TYPE_NONE) {
            if (pCharacter->moveTarget.eCurrentType == TARGET_TYPE_VECTOR) {
                ObjCharacterNPC_PerformMoveAction = ObjCharacterNPC_PerformVectorMoveAction;
                pTarget = pCharacter->moveTarget.t.pVec;
            } else if (pCharacter->moveTarget.eCurrentType == TARGET_TYPE_OBJECT) {
                ObjCharacterNPC_PerformMoveAction = ObjCharacterNPC_PerformObjectMoveAction;
                pTarget = &pCharacter->moveTarget.t.pObject->pos;
            } else {
                ObjCharacterNPC_StopMoving(pObj);
            }
        }

        if (pCharacter->paths[pCharacter->eCurrentPathType].pCurrent) {
            pCharacter->moveTarget.eIntermediaryType = TARGET_TYPE_WAYPOINT;
        } else {
            pCharacter->moveTarget.eIntermediaryType = TARGET_TYPE_NONE;
        }

        if (!pTarget) {
            return FALSE;
        }

        pVec->x = pTarget->x - pObj->pos.x;
        pVec->y = 0.0f;
        pVec->z = pTarget->z - pObj->pos.z;

        if (pVec->x == 0.0f && pVec->z == 0.0f) {
            pCharacter->moveTarget.bArrived = TRUE;
            return TRUE;
        }

        // The last bit of the way is walked slowly
        fDist = Vec3_Norm(pVec);
        speed = fDist * 100.0f;

        if (speed > pCharacter->maxSpeed[pCharacter->characterSpeed]) {
            speed = pCharacter->maxSpeed[pCharacter->characterSpeed];
        } else if (speed < 10.0f) {
            speed = 10.0f;
        }

        *pfSpeed = speed;

        if (pCharacter->moveTarget.eIntermediaryType == TARGET_TYPE_WAYPOINT) {
            pCharacter->moveTarget.bArrived = fDist < 50.0f;
        } else {
            pCharacter->moveTarget.bArrived = fDist <= Math_Sqr(speed * 0.1f);
        }

        return pCharacter->moveTarget.bArrived;
    }

    return FALSE;
}

/*
================
ObjCharacterNPC_PerformPathMoveAction

Goes on to the next point of the path. When a path of the type PATH_TYPE_OBJECT has ended and there is one of the other type, the character
goes on with that. Without a path it stops, or goes the rest straight to its target

================
*/
static void ObjCharacterNPC_PerformPathMoveAction(sObjGame *pObj)
{
    sObjCharacterNPC *pCharacterNPC = ((sObjCharacter *) ((sObjInteractive *) pObj->pInfo)->pInfo)->pInfo;

    pCharacterNPC->paths[pCharacterNPC->eCurrentPathType].pCurrent = pCharacterNPC->paths[pCharacterNPC->eCurrentPathType].pCurrent->pNext;

    if (!pCharacterNPC->paths[pCharacterNPC->eCurrentPathType].pCurrent) {
        PathManager_DeletePath(pCharacterNPC->paths[pCharacterNPC->eCurrentPathType].pPath);
        pCharacterNPC->paths[pCharacterNPC->eCurrentPathType].pPath = NULL;

        if (pCharacterNPC->eCurrentPathType == PATH_TYPE_OBJECT) {
            if (pCharacterNPC->paths[PATH_TYPE_GEOMETRY].pPath) {
                pCharacterNPC->eCurrentPathType = PATH_TYPE_GEOMETRY;
            }
        }

        pCharacterNPC->bMoving = pCharacterNPC->moveTarget.eCurrentType != TARGET_TYPE_NONE;
    }
}

/*
================
ObjCharacterNPC_PerformVectorMoveAction
================
*/
static void ObjCharacterNPC_PerformVectorMoveAction(sObjGame *pObj)
{
    sObjCharacterNPC *pCharacter = ((sObjCharacter *) ((sObjInteractive *) pObj->pInfo)->pInfo)->pInfo;

    pCharacter->bMoving = FALSE;
    pCharacter->moveTarget.t.pVec = NULL;
    pCharacter->moveTarget.eCurrentType = TARGET_TYPE_NONE;
}

/*
================
ObjCharacterNPC_PerformObjectMoveAction
================
*/
static void ObjCharacterNPC_PerformObjectMoveAction(sObjGame *pObj)
{
    sObjCharacterNPC *pCharacter = ((sObjCharacter *) ((sObjInteractive *) pObj->pInfo)->pInfo)->pInfo;

    pCharacter->bMoving = FALSE;
    pCharacter->moveTarget.t.pObject = NULL;
    pCharacter->moveTarget.eCurrentType = TARGET_TYPE_NONE;
}

/*
================
ObjCharacterNPC_CheckTarget

Finds a path when the character follows an object and something has come between them
================
*/
static void ObjCharacterNPC_CheckTarget(sObjGame *pObj)
{
    sObjCharacterNPC *pCharacterNPC = ((sObjCharacter *) ((sObjInteractive *) pObj->pInfo)->pInfo)->pInfo;

    if (pCharacterNPC->bMoving) {
        sVec3 offset = { 0.0f, 5.0f, 0.0f };
        sVec3 pos;
        sVec3 objPos;

        if (pCharacterNPC->moveTarget.eCurrentType == TARGET_TYPE_OBJECT) {
            Vec3_Add(&pos, &pCharacterNPC->moveTarget.t.pObject->pos, &offset);
            Vec3_Add(&objPos, &pObj->pos, &offset);

            if (!ObjCharacterNPC_CanMoveToPoint(pObj, &pos, 30.0f)) {
                if (!pCharacterNPC->paths[PATH_TYPE_GEOMETRY].pCurrent) {
                    PtrSearchSpace pSearchSpace = pCharacterNPC->pSearchSpace;
                    PtrPathNode pPath = NULL;

                    if (PathManager_RequestPath(pObj, pSearchSpace, &pos, &pPath) == PATH_STATE_SUCCEEDED) {
                        pCharacterNPC->eCurrentPathType = PATH_TYPE_GEOMETRY;

                        ObjCharacterNPC_RemovePath(pObj, PATH_TYPE_GEOMETRY);
                        ObjCharacterNPC_RemovePath(pObj, PATH_TYPE_OBJECT);
                        ObjCharacterNPC_SetPath(pObj, pPath, PATH_TYPE_GEOMETRY);
                    }
                }
            }
        }
    }
}

/*
================
ObjCharacterNPC_ImpactResponseBlocked

Is a wall behind the character, in the direction of the blow? Then it is thrown against it, and the function returns TRUE. fDist is the
length of pDir
================
*/
static BOOL ObjCharacterNPC_ImpactResponseBlocked(sObjGame *pObj, f32 fStrength, sVec3 *pDir, f32 fDist)
{
    sObjCharacter *pChar = ((sObjInteractive *) pObj->pInfo)->pInfo;
    sVec3 v1;
    sVec3 v2;
    f32 fWallDist;
    f32 fTestDist;
    f32 fPelvisDist;
    s32 nAnim;

    // How far away the wall may be, and how far from it the pelvis is in the animation
    if (pChar->bUnconscious || pChar->bDead) {
        fTestDist = 400.0f;
        fPelvisDist = 15.0f;
        nAnim = NPCACTIONS_HIT_KO_BLOCKED;
    } else {
        fTestDist = 150.0f;
        fPelvisDist = 25.0f;
        nAnim = NPCACTIONS_HIT_STAGGER_BLOCKED;
    }

    Vec3_Copy(&v1, pChar->apvJointPos[CHARACTER_LIMB_PELVIS]);
    Vec3_ScaleCopy(&v2, pDir, fTestDist / fDist);
    Vec3_AddEq(&v2, pChar->apvJointPos[CHARACTER_LIMB_PELVIS]);

    if (Col_FindFirstObstruction(pObj->pCell, &v1, &v2, NULL, NULL, &fWallDist)) {
        if (ObjCharacter_QueueAnimation(pObj, pChar->pAnimSet->pnActions[nAnim], pChar->nTime, TRUE)) {
            sVec3 vFudge;
            sCharPosFudge *pFudge;

            ObjCharacter_SetAction(pObj, CHAR_ACTION_HIT);

            // It faces where the blow came from
            Qtn_SetFromAxisAngle(&pObj->qtn, &gvWorldUp, Math_ArcTan2(-pDir->x, -pDir->z));
            Qtn_ToMat(&pObj->mat, &pObj->qtn);

            // The animation ends at the wall
            Vec3_Set(&vFudge, 0.0f, 0.0f, fPelvisDist - fWallDist);
            pFudge = ObjCharacter_InitPosFudgeStretch(pObj, &pChar->animCtrlBlend, &vFudge);
            pFudge->vSpeed.x = pFudge->vSpeed.y = 0.0f;
            Qtn_RotPoint(&pFudge->vSpeed, &pFudge->vSpeed, &pObj->qtn);

            return TRUE;
        }
    }

    return FALSE;
}

/*
================
ObjCharacterNPC_ImpactResponse

Something hits the character. Takes the strength of the blow off its health and stamina, plays the animation that suits it, and pushes the
character away until it is fShoveOutDistance from the attacker. pDir leads from the attacker to the character and can be NULL. Returns
FALSE if there was no animation for it
================
*/
static BOOL ObjCharacterNPC_ImpactResponse(sObjGame *pObj, f32 fStrength, ECharacterImpact eImpactType,
        BOOL bTriggerAnim, sVec3 *pPos, sVec3 *pDir, f32 fShoveOutDistance)
{
    sObjCharacter *pChar = ((sObjInteractive *) pObj->pInfo)->pInfo;
    s32 nAnim;
    BOOL bUnconsiousBefore = pChar->bUnconscious;
    f32 fDist;

    if (pDir) {
        fDist = Vec3_LenAcc(pDir);
    } else {
        fDist = 0.0f;
    }

    // While it stands in its fighting stance it blocks. From behind that takes more strength
    if (eImpactType != CHARACTER_IMPACT_UNBLOCKABLE && pChar->nAnim == pChar->pAnimSet->pMoveSets[2].nStaticAnim && !pChar->bBlending) {
        sVec3 vNormDir;

        Vec3_ScaleCopy(&vNormDir, pDir, 1.0f / fDist);

        if (Vec3_Dot(&vNormDir, (sVec3 *) &pObj->mat.Zx) < -0.34202015f) {
            fStrength -= 5.0f;
        }

        if (fStrength <= 0.0f) {
            ObjCharacter_PlaySound(CHAR_SOUND_IMPACT_BLOCKED);

            if (fDist < fShoveOutDistance) {
                sVec3 vFudge;

                Vec3_ScaleCopy(&vFudge, pDir, (fShoveOutDistance - fDist) / fDist);
                ObjCharacter_InitSimplePosFudge(pObj, &vFudge, pChar->nTime, pChar->nTime + 200);
            }

            return TRUE;
        }
    }

    if (pChar->health < fStrength) {
        pChar->health = 0.0f;
    } else {
        pChar->health -= fStrength;
    }

    if (!pChar->bUnconscious) {
        if (pChar->Stamina < fStrength) {
            pChar->Stamina = 0.0f;
        } else {
            pChar->Stamina -= fStrength;
        }
    }

    if (pChar->health == 0.0f) {
        pChar->bDead = TRUE;
    } else if (pChar->Stamina == 0.0f) {
        pChar->bUnconscious = TRUE;
    }

    if (!bTriggerAnim) {
        return TRUE;
    }

    if (bUnconsiousBefore) {
        pChar->nTime = MIN(pChar->animCtrl.endTime - 200, pChar->nTime);
        ObjCharacter_PlaySound(CHAR_SOUND_THUG_HIT_HEAD_KNOCKOUT);
        ObjCharacter_PlaySound(CHAR_SOUND_THUG_FALL);

        return TRUE;
    }

    if (ObjCharacterNPC_ImpactResponseBlocked(pObj, fStrength, pDir, fDist)) {
        return TRUE;
    }

    if (pChar->bUnconscious || pChar->bDead) {
        if (fStrength > 4.0f && rand() % 10 >= 3 && pChar->pAnimSet->pnActions[NPCACTIONS_HIT_KO_POWERFUL_1] != -1) {
            if (pChar->pAnimSet->pnActions[NPCACTIONS_HIT_KO_POWERFUL_2] == -1) {
                nAnim = NPCACTIONS_HIT_KO_POWERFUL_1;
            } else if (rand() % 10 >= 5) {
                nAnim = NPCACTIONS_HIT_KO_POWERFUL_1;
            } else {
                nAnim = NPCACTIONS_HIT_KO_POWERFUL_2;
            }
        } else if (pPos->y - pObj->pos.y < 140.0f) {
            // BUG: head and body are the wrong way round
            nAnim = NPCACTIONS_HIT_HEAD_FRONT_KO;
        } else {
            nAnim = NPCACTIONS_HIT_MID_FRONT_KO;
        }
    } else if (fShoveOutDistance - fDist > 60.0f) {
        nAnim = NPCACTIONS_HIT_HEAD_FRONT_STAGGER;
    } else if (pPos->y - pObj->pos.y < 140.0f) {
        nAnim = NPCACTIONS_HIT_MID_FRONT;
    } else if (fStrength > 4.0f && rand() % 10 >= 3 && pChar->pAnimSet->pnActions[NPCACTIONS_HIT_POWERFUL_1] != -1) {
        if (pChar->pAnimSet->pnActions[NPCACTIONS_HIT_POWERFUL_2] == -1) {
            nAnim = NPCACTIONS_HIT_POWERFUL_1;
        } else if (rand() % 10 >= 5) {
            nAnim = NPCACTIONS_HIT_POWERFUL_1;
        } else {
            nAnim = NPCACTIONS_HIT_POWERFUL_2;
        }
    } else {
        nAnim = NPCACTIONS_HIT_HEAD_FRONT;
    }

    if (ObjCharacter_QueueAnimation(pObj, pChar->pAnimSet->pnActions[nAnim], pChar->nTime, TRUE)) {
        // It faces where the blow came from
        Qtn_SetFromAxisAngle(&pObj->qtn, &gvWorldUp, Math_ArcTan2(-pDir->x, -pDir->z));
        Qtn_ToMat(&pObj->mat, &pObj->qtn);

        if (fDist < fShoveOutDistance) {
            sVec3 vFudge;

            Vec3_ScaleCopy(&vFudge, pDir, (fShoveOutDistance - fDist) / fDist);
            ObjCharacter_InitSimplePosFudge(pObj, &vFudge, pChar->nTime, pChar->nTime + 200);
        }

        ObjCharacter_SetAction(pObj, CHAR_ACTION_HIT);

        return TRUE;
    }

    // Without an animation it can't fall
    pChar->bDead = FALSE;
    pChar->bUnconscious = FALSE;

    return FALSE;
}

/*
================
ObjCharacterNPC_TargetFacing

In its second move set, and while it does nothing else, the character turns to its target: pvDir gets the direction. Otherwise the function
returns FALSE
================
*/
static BOOL ObjCharacterNPC_TargetFacing(sObjGame *pObj, sVec3 *pvDir)
{
    sObjCharacter *pChar = ((sObjInteractive *) pObj->pInfo)->pInfo;

    if (pChar->nMoveSet == CHAR_NPC_MOVE_COMBAT && pChar->pCombatTarget && pChar->eAction == CHAR_ACTION_NONE) {
        s32 nObjID = ObjActive_GetTablePosition(pObj);
        s32 nTargetID = ObjActive_GetTablePosition(pChar->pCombatTarget); // our name
        PtrObjActiveObjTable pInfo = ObjActive_GetObjInfo(nTargetID, nObjID);

        pvDir->x = pInfo->dirNormal.x;
        pvDir->y = 0.0f;
        pvDir->z = pInfo->dirNormal.z;
        Vec3_Normalise(pvDir);

        return TRUE;
    }

    return FALSE;
}

/*
================
ObjCharacterNPC_DrawCurrentPath

Shows the character's path and its way from there to its target, for the developers
================
*/
static void ObjCharacterNPC_DrawCurrentPath(sObjGame *pObj)
{
    sObjCharacterNPC *pCharacterNPC = ((sObjCharacter *) ((sObjInteractive *) pObj->pInfo)->pInfo)->pInfo;
    PtrPathNode pCurrent = pCharacterNPC->paths[pCharacterNPC->eCurrentPathType].pPath;
    PtrPathNode pPrevious = NULL;
    sRdrRGBA colour = { 0, 0, 63, 255 };

    while (pCurrent) {
        if (pPrevious) {
            Dbg_DrawLine(pPrevious->pPos, pCurrent->pPos, &colour);
        }

        pPrevious = pCurrent;
        pCurrent = pCurrent->pNext;
    }

    if (pPrevious && pCharacterNPC->moveTarget.eCurrentType == TARGET_TYPE_VECTOR) {
        Dbg_DrawLine(pPrevious->pPos, pCharacterNPC->moveTarget.t.pVec, &colour);
    } else if (pPrevious && pCharacterNPC->moveTarget.eCurrentType == TARGET_TYPE_OBJECT) {
        Dbg_DrawLine(pPrevious->pPos, &pCharacterNPC->moveTarget.t.pObject->pos, &colour);
    }
}

/*
================
ObjCharacterNPC_DrawTarget

Shows with a line where the character goes to at the moment, for the developers
================
*/
static void ObjCharacterNPC_DrawTarget(sObjGame *pObj)
{
    sObjCharacterNPC *pCharacterNPC = ((sObjCharacter *) ((sObjInteractive *) pObj->pInfo)->pInfo)->pInfo;
    sRdrRGBA colour = { 255, 128, 128, 255 };

    if (pCharacterNPC->moveTarget.eIntermediaryType == TARGET_TYPE_WAYPOINT && pCharacterNPC->paths[pCharacterNPC->eCurrentPathType].pCurrent) {
        Dbg_DrawLine(&pObj->pos, pCharacterNPC->paths[pCharacterNPC->eCurrentPathType].pCurrent->pPos, &colour);
    } else if (pCharacterNPC->moveTarget.eCurrentType == TARGET_TYPE_VECTOR) {
        Dbg_DrawLine(&pObj->pos, pCharacterNPC->moveTarget.t.pVec, &colour);
    } else if (pCharacterNPC->moveTarget.eCurrentType == TARGET_TYPE_OBJECT) {
        Dbg_DrawLine(&pObj->pos, &pCharacterNPC->moveTarget.t.pObject->pos, &colour);
    }
}
