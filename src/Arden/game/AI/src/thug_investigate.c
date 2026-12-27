// thug_investigate.c -- the rules of an enemy that has noticed something: it goes to look, or looks for its target or for help

#include "common.h"
#include "Core/game/maths/inc/ps2_vecmat.h"

static s32 Thug_InvestigateEntry(sObjGame *pObj);
static s32 Thug_InvestigateExec(sObjGame *pObj);
static s32 Thug_InvestigateExit(sObjGame *pObj);
static s32 Thug_LocateTargetEntry(sObjGame *pObj);
static s32 Thug_LocateTargetExec(sObjGame *pObj);
static s32 Thug_LocateTargetExit(sObjGame *pObj);
static s32 Thug_LocateAllyEntry(sObjGame *pObj);
static s32 Thug_LocateAllyExec(sObjGame *pObj);
static s32 Thug_LocateAllyExit(sObjGame *pObj);
static BOOL Thug_InvestigateRulesCheck(s32 iMessage, char *pMessage, BOOL bSupressMessage);

static sRuleElement gInvestigateRules[] = {
    { "investigating", Thug_InvestigateEntry, Thug_InvestigateExec, Thug_InvestigateExit },
    { "locate target", Thug_LocateTargetEntry, Thug_LocateTargetExec, Thug_LocateTargetExit },
    { "locate ally", Thug_LocateAllyEntry, Thug_LocateAllyExec, Thug_LocateAllyExit }
};
sRuleSystem gThugInvestigateRules = { "thug investigate rules", gInvestigateRules, 3, Thug_InvestigateRulesCheck };

/*
================
Thug_InvestigateEntry

Walks to where its target is now, and looks round there for a moment
================
*/
static s32 Thug_InvestigateEntry(sObjGame *pObj)
{
    sObjCharacter *pCharacter = ((sObjInteractive *) pObj->pInfo)->pInfo;
    sObjCharacterNPC *pCharacterNPC = pCharacter->pInfo;
    BOOL bInvestigating = pCharacterNPC->iSquadMessage == THUG_ACTION_INVESTIGATE;

    if (bInvestigating) {
        PtrSearchSpace pSearchSpace = pCharacterNPC->pSearchSpace;
        PtrPathNode pPath = NULL;
        sVec3 pos;

        pCharacterNPC->plan.iCurrentAction = 0;
        pCharacterNPC->plan.iNumActions = 0;

        PlanAction_AddArgValue(pObj, &gNormalAnim, 1);

        Vec3_Copy(&pos, &pCharacter->pCombatTarget->pos);
        pos.y += 20.0f;

        if (PathManager_RequestPath(pObj, pSearchSpace, &pos, &pPath) == PATH_STATE_SUCCEEDED) {
            ObjCharacterNPC_RemovePath(pObj, pCharacterNPC->eCurrentPathType);

            pCharacterNPC->eCurrentPathType = PATH_TYPE_GEOMETRY;

            ObjCharacterNPC_SetPath(pObj, pPath, PATH_TYPE_GEOMETRY);
            ObjCharacterNPC_SetMoveTargetPosition(pObj, &pos);

            PlanAction_AddArgValue(pObj, &gMoveTo, CHARACTER_SPEED_WALKING);
        }

        PlanAction_AddArgValue(pObj, &gIdle, 1500);
    }

    return bInvestigating;
}

/*
================
Thug_InvestigateExec

Attacks a target that comes within 300 units and that it can get to. Goes back to its first rules when there was nothing to find
================
*/
static s32 Thug_InvestigateExec(sObjGame *pObj)
{
    sObjCharacterNPC *pCharacterNPC = ((sObjCharacter *) ((sObjInteractive *) pObj->pInfo)->pInfo)->pInfo;
    sRuleSystem *pRules = ObjCharacterNPC_GetBaseRuleSystem(pObj);
    u32 iBaseAction = ObjCharacterNPC_GetBaseAction(pObj);

    AgentUtil_CharacterSetMessage(pObj, "thug investigate");

    if (pCharacterNPC->plan.iNumActions == 0) {
        ObjCharacterNPC_ChangeLevel(pObj, pRules, iBaseAction);
    }

    if (pCharacterNPC->target.bEnemySensed && pCharacterNPC->target.fDistance < 300.0
            && ObjCharacterNPC_TargetInSearchSpace(pObj)) {
        pCharacterNPC->bOnAlert = TRUE;
        ObjCharacterNPC_ChangeLevel(pObj, &gThugCombatRules, THUG_ACTION_COMBAT);
    }

    return 0;
}

/*
================
Thug_InvestigateExit
================
*/
static s32 Thug_InvestigateExit(sObjGame *pObj)
{
    sObjCharacterNPC *pCharacterNPC = ((sObjCharacter *) ((sObjInteractive *) pObj->pInfo)->pInfo)->pInfo;
    BOOL bInvestigating = pCharacterNPC->iSquadMessage == THUG_ACTION_INVESTIGATE; // our name

    return !bInvestigating;
}

/*
================
Thug_LocateTargetEntry

Runs to its target. It has five seconds to notice it on the way
================
*/
static s32 Thug_LocateTargetEntry(sObjGame *pObj)
{
    sObjCharacterNPC *pCharacterNPC = ((sObjCharacter *) ((sObjInteractive *) pObj->pInfo)->pInfo)->pInfo;
    BOOL bLocateTarget = pCharacterNPC->iSquadMessage == THUG_ACTION_LOCATE_TARGET;

    if (bLocateTarget) {
        PtrSearchSpace pSearchSpace = pCharacterNPC->pSearchSpace;
        PtrPathNode pPath = NULL;
        sPlanActionArg arg;
        sVec3 pos;
        sObjCharacter *pCharacter = ((sObjInteractive *) pObj->pInfo)->pInfo; // our name

        pCharacterNPC->plan.iCurrentAction = 0;
        pCharacterNPC->plan.iNumActions = 0;

        Vec3_Copy(&pos, &pCharacter->pCombatTarget->pos);
        pos.y += 20.0f;

        if (PathManager_RequestPath(pObj, pSearchSpace, &pos, &pPath) == PATH_STATE_SUCCEEDED) {
            ObjCharacterNPC_RemovePath(pObj, pCharacterNPC->eCurrentPathType);

            pCharacterNPC->eCurrentPathType = PATH_TYPE_GEOMETRY;

            ObjCharacterNPC_SetPath(pObj, pPath, PATH_TYPE_GEOMETRY);
            ObjCharacterNPC_SetMoveTargetObject(pObj, pCharacter->pCombatTarget);

            PlanAction_AddArgValue(pObj, &gMoveTo, CHARACTER_SPEED_RUNNING);
        }

        arg.eArgType = PLAN_ARG_TYPE_IVAL;
        arg.arg.iValue = 5000;

        ObjCharacterNPC_ResetTimer(pObj);
        ObjCharacterNPC_SetTimer(pObj, &arg);
    }

    return bLocateTarget;
}

/*
================
Thug_LocateTargetExec

Attacks the target as soon as it notices it. Gives up when the time is over or when it can't get to it
================
*/
static s32 Thug_LocateTargetExec(sObjGame *pObj)
{
    sObjCharacterNPC *pCharacterNPC = ((sObjCharacter *) ((sObjInteractive *) pObj->pInfo)->pInfo)->pInfo;
    sRuleSystem *pRules = ObjCharacterNPC_GetBaseRuleSystem(pObj);
    u32 iBaseAction = ObjCharacterNPC_GetBaseAction(pObj);
    BOOL bCanGetTarget = ObjCharacterNPC_TargetInSearchSpace(pObj);

    AgentUtil_CharacterSetMessage(pObj, "thug locate target");

    if ((pCharacterNPC->plan.iNumActions == 0 && ObjCharacterNPC_CheckTimer(pObj)) || !bCanGetTarget) {
        ObjCharacterNPC_ChangeLevel(pObj, pRules, iBaseAction);
    }

    if (pCharacterNPC->target.bEnemySensed && bCanGetTarget) {
        ObjCharacterNPC_ChangeLevel(pObj, &gThugCombatRules, THUG_ACTION_COMBAT);
    }

    return 0;
}

/*
================
Thug_LocateTargetExit
================
*/
static s32 Thug_LocateTargetExit(sObjGame *pObj)
{
    sObjCharacterNPC *pCharacterNPC = ((sObjCharacter *) ((sObjInteractive *) pObj->pInfo)->pInfo)->pInfo;
    BOOL bLocateTarget = pCharacterNPC->iSquadMessage == THUG_ACTION_LOCATE_TARGET; // our name

    return !bLocateTarget;
}

/*
================
Thug_LocateAllyEntry

Not written: nothing is planned here, so that Thug_LocateAllyExec goes back to the first rules at once
================
*/
static s32 Thug_LocateAllyEntry(sObjGame *pObj)
{
    sObjCharacterNPC *pCharacterNPC = ((sObjCharacter *) ((sObjInteractive *) pObj->pInfo)->pInfo)->pInfo;
    BOOL bLocateAlly = pCharacterNPC->iSquadMessage == THUG_ACTION_LOCATE_ALLY;

    if (bLocateAlly) {
        pCharacterNPC->plan.iCurrentAction = 0;
        pCharacterNPC->plan.iNumActions = 0;
    }

    return bLocateAlly;
}

/*
================
Thug_LocateAllyExec
================
*/
static s32 Thug_LocateAllyExec(sObjGame *pObj)
{
    sObjCharacterNPC *pCharacterNPC = ((sObjCharacter *) ((sObjInteractive *) pObj->pInfo)->pInfo)->pInfo;
    sRuleSystem *pRules = ObjCharacterNPC_GetBaseRuleSystem(pObj);
    u32 iBaseAction = ObjCharacterNPC_GetBaseAction(pObj);

    AgentUtil_CharacterSetMessage(pObj, "thug locate ally");

    if (pCharacterNPC->plan.iNumActions == 0) {
        ObjCharacterNPC_ChangeLevel(pObj, pRules, iBaseAction);
    }

    return 0;
}

/*
================
Thug_LocateAllyExit
================
*/
static s32 Thug_LocateAllyExit(sObjGame *pObj)
{
    sObjCharacterNPC *pCharacterNPC = ((sObjCharacter *) ((sObjInteractive *) pObj->pInfo)->pInfo)->pInfo;
    BOOL bLocateAlly = pCharacterNPC->iSquadMessage == THUG_ACTION_LOCATE_ALLY; // our name

    return !bLocateAlly;
}

/*
================
Thug_InvestigateRulesCheck

Tells whether iMessage is one of this file's actions. If not, it says so on the console, with pMessage for the place that asked
================
*/
static BOOL Thug_InvestigateRulesCheck(s32 iMessage, char *pMessage, BOOL bSupressMessage)
{
    BOOL bReturn = iMessage >= THUG_ACTION_INVESTIGATE && iMessage <= THUG_ACTION_LOCATE_ALLY;

    if (!bReturn && !bSupressMessage) {
        printf("Thug Investigate Rule Check: called from %s\n", pMessage);
        printf("%s in Thug Investigate Rule Check\n\n", Thug_GetAction(iMessage));
    }

    return bReturn;
}
