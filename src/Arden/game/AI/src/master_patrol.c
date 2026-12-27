// master_patrol.c -- the rules of a master that walks a patrol: from point to point, with a rest at each of them

#include "common.h"
#include "Core/game/maths/inc/ps2_vecmat.h"

static s32 Master_PatrolEntry(sObjGame *pObj);
static s32 Master_PatrolExec(sObjGame *pObj);
static s32 Master_PatrolExit(sObjGame *pObj);
static s32 Master_IdleEntry(sObjGame *pObj);
static s32 Master_IdleExec(sObjGame *pObj);
static s32 Master_IdleExit(sObjGame *pObj);
static BOOL Master_PatrolRuleCheck(s32 iMessage, char *pMessage, BOOL bSupressMessage);

static sRuleElement gPatrolRules[] = {
    { "patrol", Master_PatrolEntry, Master_PatrolExec, Master_PatrolExit },
    { "patrol idle", Master_IdleEntry, Master_IdleExec, Master_IdleExit }
};
sRuleSystem gMasterPatrolRules = { "master patrol rules", gPatrolRules, 2, Master_PatrolRuleCheck };

/*
================
Master_PatrolEntry

Sends the character to the next point of its patrol. If it has none, or can't get there, it only rests
================
*/
static s32 Master_PatrolEntry(sObjGame *pObj)
{
    sObjCharacterNPC *pCharacterNPC = ((sObjCharacter *) ((sObjInteractive *) pObj->pInfo)->pInfo)->pInfo;
    PtrPatrolPathNode pPatrolNode = pCharacterNPC->pCurrentPatrolNode;
    BOOL bPatrol = pCharacterNPC->iSquadMessage == MASTER_ACTION_PATROL;

    if (bPatrol) {
        pCharacterNPC->plan.iCurrentAction = 0;
        pCharacterNPC->plan.iNumActions = 0;

        if (!pCharacterNPC->paths[pCharacterNPC->eCurrentPathType].pPath && !pCharacterNPC->pSavedPatrolNode) {
            pPatrolNode = AgentUtil_GetNextPatrolPathNode(pObj, pPatrolNode);
        }

        if (!pPatrolNode) {
            printf("*** ERROR: Master NPC '%s' cannot find a patrol route ***\n", pObj->name);

            ObjCharacterNPC_ChangeLevel(pObj, &gMasterPatrolRules, MASTER_ACTION_IDLE);

            return FALSE;
        } else {
            PtrSearchSpace pSearchSpace = pCharacterNPC->pSearchSpace;
            PtrPathNode pPath = NULL;

            pCharacterNPC->pCurrentPatrolNode = pPatrolNode;

            if (pCharacterNPC->pSavedPatrolNode) {
                pCharacterNPC->pSavedPatrolNode = NULL;
            }

            if (PathManager_RequestPath(pObj, pSearchSpace, &pPatrolNode->pos, &pPath) == PATH_STATE_SUCCEEDED) {
                ObjCharacterNPC_RemovePath(pObj, pCharacterNPC->eCurrentPathType);
                pCharacterNPC->eCurrentPathType = PATH_TYPE_GEOMETRY;

                ObjCharacterNPC_SetPath(pObj, pPath, PATH_TYPE_GEOMETRY);
                ObjCharacterNPC_SetMoveTargetPosition(pObj, &pPatrolNode->pos);

                PlanAction_AddArgValue(pObj, &gMoveTo, CHARACTER_SPEED_WALKING);
            }

            if (pCharacterNPC->plan.iNumActions == 0) {
                printf("*** ERROR: Master NPC '%s' can't find path to patrol node ***\n", pObj->name);

                ObjCharacterNPC_ChangeLevel(pObj, &gMasterPatrolRules, MASTER_ACTION_IDLE);

                return FALSE;
            }
        }
    }

    return bPatrol;
}

/*
================
Master_PatrolExec

Rests when it has arrived. An alarm of the squad makes it look for the enemy, and so does an enemy that it notices; one within 300
units it attacks
================
*/
static s32 Master_PatrolExec(sObjGame *pObj)
{
    sObjCharacterNPC *pCharacterNPC = ((sObjCharacter *) ((sObjInteractive *) pObj->pInfo)->pInfo)->pInfo;
    sObjSquad *pSquad = pCharacterNPC->pSquad;

    AgentUtil_CharacterSetMessage(pObj, pCharacterNPC->pCurrentRule->rule);

    if (pCharacterNPC->plan.iNumActions == 0) {
        ObjCharacterNPC_ResetRule(pObj, MASTER_ACTION_IDLE);
    }

    if (pCharacterNPC->eNPCAllegiance == CHARACTER_NPC_ALLEGIANCE_BAD) {
        BOOL bInSearchSpace = ObjCharacterNPC_TargetInSearchSpace(pObj); // our name

        if (bInSearchSpace) {
            if (pSquad->bAlert) {
                ObjCharacterNPC_ChangeLevel(pObj, &gMasterPursuitRules, MASTER_ACTION_HUNTING);
            }

            if (pCharacterNPC->target.bEnemySensed) {
                if (pCharacterNPC->target.fDistance < 300.0f) {
                    ObjCharacterNPC_ChangeLevel(pObj, &gMasterCombatRules, MASTER_ACTION_COMBAT);
                } else {
                    ObjCharacterNPC_ChangeLevel(pObj, &gMasterPursuitRules, MASTER_ACTION_PURSUIT);
                }
            }
        }
    }

    return 0;
}

/*
================
Master_PatrolExit
================
*/
static s32 Master_PatrolExit(sObjGame *pObj)
{
    sObjCharacterNPC *pCharacterNPC = ((sObjCharacter *) ((sObjInteractive *) pObj->pInfo)->pInfo)->pInfo;
    BOOL bPatrol = pCharacterNPC->iSquadMessage == MASTER_ACTION_PATROL; // our name

    return !bPatrol;
}

/*
================
Master_IdleEntry

Rests at the point, as long as the level says or for a moment
================
*/
static s32 Master_IdleEntry(sObjGame *pObj)
{
    sObjCharacterNPC *pCharacterNPC = ((sObjCharacter *) ((sObjInteractive *) pObj->pInfo)->pInfo)->pInfo;
    BOOL bIdle = pCharacterNPC->iSquadMessage == MASTER_ACTION_IDLE;

    if (bIdle) {
        PtrPatrolPathNode pPatrolNode = pCharacterNPC->pCurrentPatrolNode;

        pCharacterNPC->plan.iNumActions = 0;
        pCharacterNPC->plan.iCurrentAction = 0;

        if (pPatrolNode) {
            switch (pPatrolNode->eAction) {
            case PATROL_ACTION_WAIT:
                PlanAction_AddArgValue(pObj, &gIdle, pPatrolNode->iParam);
                break;

            case PATROL_ACTION_RADIO:
                PlanAction_AddArgValue(pObj, &gIdle, 1500);
                break;

            case PATROL_ACTION_LOOK:
                PlanAction_AddArgValue(pObj, &gIdle, 1500);
                break;

            case PATROL_ACTION_ACCESS:
                PlanAction_AddArgValue(pObj, &gIdle, 1500);
                break;

            case PATROL_ACTION_PATH:
                PlanAction_AddArgValue(pObj, &gIdle, 1500);
                break;

            default:
                PlanAction_AddArgValue(pObj, &gIdle, 1500);
                break;
            }
        }
    }

    return bIdle;
}

/*
================
Master_IdleExec

Goes on with the patrol afterwards. The enemy counts as in Master_PatrolExec
================
*/
static s32 Master_IdleExec(sObjGame *pObj)
{
    sObjCharacterNPC *pCharacterNPC = ((sObjCharacter *) ((sObjInteractive *) pObj->pInfo)->pInfo)->pInfo;
    sObjSquad *pSquad = pCharacterNPC->pSquad;

    AgentUtil_CharacterSetMessage(pObj, "master idle");

    if (pCharacterNPC->plan.iNumActions == 0) {
        ObjCharacterNPC_ResetRule(pObj, MASTER_ACTION_PATROL);
    }

    if (pCharacterNPC->eNPCAllegiance == CHARACTER_NPC_ALLEGIANCE_BAD) {
        BOOL bInSearchSpace = ObjCharacterNPC_TargetInSearchSpace(pObj); // our name

        if (bInSearchSpace) {
            if (pSquad->bAlert) {
                ObjCharacterNPC_ChangeLevel(pObj, &gMasterPursuitRules, MASTER_ACTION_HUNTING);
            }

            if (pCharacterNPC->target.bEnemySensed) {
                if (pCharacterNPC->target.fDistance < 300.0f) {
                    ObjCharacterNPC_ChangeLevel(pObj, &gMasterCombatRules, MASTER_ACTION_COMBAT);
                } else {
                    ObjCharacterNPC_ChangeLevel(pObj, &gMasterPursuitRules, MASTER_ACTION_PURSUIT);
                }
            }
        }
    }

    return 0;
}

/*
================
Master_IdleExit
================
*/
static s32 Master_IdleExit(sObjGame *pObj)
{
    sObjCharacterNPC *pCharacterNPC = ((sObjCharacter *) ((sObjInteractive *) pObj->pInfo)->pInfo)->pInfo;
    BOOL bIdle = pCharacterNPC->iSquadMessage == MASTER_ACTION_IDLE; // our name

    return !bIdle;
}

/*
================
Master_PatrolRuleCheck

Tells whether iMessage is one of the actions of these rules. If not, it says so on the console, with pMessage for the place that asked
================
*/
static BOOL Master_PatrolRuleCheck(s32 iMessage, char *pMessage, BOOL bSupressMessage)
{
    BOOL bReturn = iMessage >= MASTER_ACTION_IDLE && iMessage <= MASTER_ACTION_PATROL;

    if (!bReturn && !bSupressMessage) {
        printf("Master Patrol Rule Check: called from %s\n", pMessage);
        printf("%s in Master Patrol Rule Check\n\n", Master_GetAction(iMessage));
    }

    return bReturn;
}
