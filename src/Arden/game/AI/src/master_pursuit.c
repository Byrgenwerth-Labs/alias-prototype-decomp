// master_pursuit.c -- the rules of a master that goes after its target

#include "common.h"
#include "Core/game/maths/inc/ps2_vecmat.h"

static s32 Master_HuntEntry(sObjGame *pObj);
static s32 Master_HuntExec(sObjGame *pObj);
static s32 Master_HuntExit(sObjGame *pObj);
static s32 Master_PursuitEntry(sObjGame *pObj);
static s32 Master_PursuitExec(sObjGame *pObj);
static s32 Master_PursuitExit(sObjGame *pObj);
static BOOL Master_PursuitRuleCheck(s32 iMessage, char *pMessage, BOOL bSupressMessage);

static sRuleElement gPursuitRules[] = {
    { "hunt", Master_HuntEntry, Master_HuntExec, Master_HuntExit },
    { "pursuit", Master_PursuitEntry, Master_PursuitExec, Master_PursuitExit }
};
sRuleSystem gMasterPursuitRules = { "master pursuit rules", gPursuitRules, 2, Master_PursuitRuleCheck };

/*
================
Master_HuntEntry

Runs to its target. It has five seconds to notice it on the way
================
*/
static s32 Master_HuntEntry(sObjGame *pObj)
{
    sObjCharacterNPC *pCharacterNPC = ((sObjCharacter *) ((sObjInteractive *) pObj->pInfo)->pInfo)->pInfo;
    BOOL bHunting = pCharacterNPC->iSquadMessage == MASTER_ACTION_HUNTING;

    if (bHunting) {
        sPlanActionArg arg;
        PtrSearchSpace pSearchSpace = pCharacterNPC->pSearchSpace;
        PtrPathNode pPath = NULL;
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

    return bHunting;
}

/*
================
Master_HuntExec

Attacks a target that comes within 300 units and that it can get to. Goes back to its first rules when the time is over
================
*/
static s32 Master_HuntExec(sObjGame *pObj)
{
    sObjCharacterNPC *pCharacterNPC = ((sObjCharacter *) ((sObjInteractive *) pObj->pInfo)->pInfo)->pInfo;
    sRuleSystem *pRules = ObjCharacterNPC_GetBaseRuleSystem(pObj);
    u32 iBaseAction = ObjCharacterNPC_GetBaseAction(pObj);

    AgentUtil_CharacterSetMessage(pObj, "master locate target");

    if (pCharacterNPC->target.bEnemySensed && pCharacterNPC->target.fDistance < 300.0
            && ObjCharacterNPC_TargetInSearchSpace(pObj)) {
        ObjCharacterNPC_ChangeLevel(pObj, &gMasterCombatRules, MASTER_ACTION_COMBAT);
    }

    if (pCharacterNPC->plan.iNumActions == 0 && ObjCharacterNPC_CheckTimer(pObj)) {
        ObjCharacterNPC_ChangeLevel(pObj, pRules, iBaseAction);
    }

    return 0;
}

/*
================
Master_HuntExit
================
*/
static s32 Master_HuntExit(sObjGame *pObj)
{
    sObjCharacterNPC *pCharacterNPC = ((sObjCharacter *) ((sObjInteractive *) pObj->pInfo)->pInfo)->pInfo;
    BOOL bHunting = pCharacterNPC->iSquadMessage == MASTER_ACTION_HUNTING; // our name

    return !bHunting;
}

/*
================
Master_PursuitEntry

Runs to its target
================
*/
static s32 Master_PursuitEntry(sObjGame *pObj)
{
    sObjCharacter *pCharacter = ((sObjInteractive *) pObj->pInfo)->pInfo;
    sObjCharacterNPC *pCharacterNPC = pCharacter->pInfo;
    BOOL bPursuit = pCharacterNPC->iSquadMessage == MASTER_ACTION_PURSUIT;

    if (bPursuit) {
        PtrSearchSpace pSearchSpace = pCharacterNPC->pSearchSpace;
        PtrPathNode pPath = NULL;
        sVec3 pos;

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
    }

    return bPursuit;
}

/*
================
Master_PursuitExec

Attacks as Master_HuntExec does. When it has arrived and there is nobody, it goes back to its patrol
================
*/
static s32 Master_PursuitExec(sObjGame *pObj)
{
    sObjCharacterNPC *pCharacterNPC = ((sObjCharacter *) ((sObjInteractive *) pObj->pInfo)->pInfo)->pInfo;

    AgentUtil_CharacterSetMessage(pObj, "master pursuit");

    if (pCharacterNPC->plan.iNumActions == 0) {
        ObjCharacterNPC_ChangeLevel(pObj, &gMasterPatrolRules, MASTER_ACTION_IDLE);
    }

    if (pCharacterNPC->target.bEnemySensed && pCharacterNPC->target.fDistance < 300.0
            && ObjCharacterNPC_TargetInSearchSpace(pObj)) {
        ObjCharacterNPC_ChangeLevel(pObj, &gMasterCombatRules, MASTER_ACTION_COMBAT);
    }

    return 0;
}

/*
================
Master_PursuitExit
================
*/
static s32 Master_PursuitExit(sObjGame *pObj)
{
    sObjCharacterNPC *pCharacterNPC = ((sObjCharacter *) ((sObjInteractive *) pObj->pInfo)->pInfo)->pInfo;
    BOOL bPursuit = pCharacterNPC->iSquadMessage == MASTER_ACTION_PURSUIT; // our name

    return !bPursuit;
}

/*
================
Master_PursuitRuleCheck

Tells whether iMessage is one of the actions of these rules. If not, it says so on the console, with pMessage for the place that asked
================
*/
static BOOL Master_PursuitRuleCheck(s32 iMessage, char *pMessage, BOOL bSupressMessage)
{
    BOOL bReturn = iMessage >= MASTER_ACTION_HUNTING && iMessage <= MASTER_ACTION_PURSUIT;

    if (!bReturn && !bSupressMessage) {
        printf("Master Pursuit Rule Check: called from %s\n", pMessage);
        printf("%s in Master Pursuit Rule Check\n\n", Master_GetAction(iMessage));
    }

    return bReturn;
}
