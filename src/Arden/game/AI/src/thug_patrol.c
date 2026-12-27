// thug_patrol.c -- the rules of an enemy that walks a patrol: from point to point, with a rest or a look round at some of them

#include "common.h"
#include "Core/game/maths/inc/ps2_vecmat.h"

static s32 Thug_PatrolEntry(sObjGame *pObj);
static s32 Thug_PatrolExec(sObjGame *pObj);
static s32 Thug_PatrolExit(sObjGame *pObj);
static s32 Thug_PatrolCheckEntry(sObjGame *pObj);
static s32 Thug_PatrolCheckExec(sObjGame *pObj);
static s32 Thug_PatrolCheckExit(sObjGame *pObj);
static s32 Thug_PatrolIdleEntry(sObjGame *pObj);
static s32 Thug_PatrolIdleExec(sObjGame *pObj);
static s32 Thug_PatrolIdleExit(sObjGame *pObj);
static BOOL Thug_PatrolRuleCheck(s32 iMessage, char *pMessage, BOOL bSupressMessage);

static sRuleElement gPatrolRules[] = {
    { "patrol", Thug_PatrolEntry, Thug_PatrolExec, Thug_PatrolExit },
    { "patrol check", Thug_PatrolCheckEntry, Thug_PatrolCheckExec, Thug_PatrolCheckExit },
    { "patrol idle", Thug_PatrolIdleEntry, Thug_PatrolIdleExec, Thug_PatrolIdleExit }
};
sRuleSystem gThugPatrolRules = { "thug patrol rules", gPatrolRules, 3, Thug_PatrolRuleCheck };

/*
================
Thug_PatrolEntry

Sends the character to the next point of its patrol. If it has none, or can't get there, it becomes a sentry
================
*/
static s32 Thug_PatrolEntry(sObjGame *pObj)
{
    sObjCharacterNPC *pCharacterNPC = ((sObjCharacter *) ((sObjInteractive *) pObj->pInfo)->pInfo)->pInfo;
    PtrPatrolPathNode pPatrolNode = pCharacterNPC->pCurrentPatrolNode;
    PtrSearchSpace pSearchSpace = pCharacterNPC->pSearchSpace;
    PtrPathNode pPath = NULL;
    BOOL bPatrol = pCharacterNPC->iSquadMessage == THUG_ACTION_PATROL;

    if (bPatrol) {
        pCharacterNPC->plan.iCurrentAction = 0;
        pCharacterNPC->plan.iNumActions = 0;

        if (!pCharacterNPC->paths[pCharacterNPC->eCurrentPathType].pPath && !pCharacterNPC->pSavedPatrolNode) {
            pPatrolNode = AgentUtil_GetNextPatrolPathNode(pObj, pPatrolNode);
        }

        if (!pPatrolNode) {
            sRuleSystem *pSentryDefaultRule = Thug_GetSentryDefaultRule(pObj);

            printf("*** ERROR: Thug NPC '%s' cannot find a patrol route ***\n", pObj->name);

            ObjCharacterNPC_ChangeLevel(pObj, pSentryDefaultRule, THUG_ACTION_IDLE);
            pCharacterNPC->eBaseAction = CHARACTER_NPC_BASE_ACTION_SENTRY;

            return FALSE;
        }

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
            sRuleSystem *pSentryDefaultRule = Thug_GetSentryDefaultRule(pObj);

            printf("*** ERROR: Thug NPC '%s' can't find path to patrol node ***\n", pObj->name);
            printf("changing from patroling to sentry mode\n");

            ObjCharacterNPC_ChangeLevel(pObj, pSentryDefaultRule, THUG_ACTION_IDLE);
            pCharacterNPC->eBaseAction = CHARACTER_NPC_BASE_ACTION_SENTRY;

            return FALSE;
        }
    }

    return bPatrol;
}

/*
================
Thug_PatrolExec

Does at the point what the level says as soon as the character is there. An alarm of the squad makes it look for the enemy, and so
does an enemy that it notices; one within 300 units it attacks
================
*/
static s32 Thug_PatrolExec(sObjGame *pObj)
{
    sObjCharacterNPC *pCharacterNPC = ((sObjCharacter *) ((sObjInteractive *) pObj->pInfo)->pInfo)->pInfo;
    PtrPatrolPathNode pPatrolNode = pCharacterNPC->pCurrentPatrolNode;
    sObjSquad *pSquad = pCharacterNPC->pSquad;

    AgentUtil_CharacterSetMessage(pObj, pCharacterNPC->pCurrentRule->rule);

    if (pCharacterNPC->plan.iNumActions == 0) {
        switch (pPatrolNode->eAction) {
        case PATROL_ACTION_LOOK:
        case PATROL_ACTION_ACCESS:
        case PATROL_ACTION_PATH:
            ObjCharacterNPC_ResetRule(pObj, THUG_ACTION_CHECK);
            break;

        default:
            ObjCharacterNPC_ResetRule(pObj, THUG_ACTION_IDLE);
            break;
        }
    }

    if (pCharacterNPC->eNPCAllegiance == CHARACTER_NPC_ALLEGIANCE_BAD) {
        BOOL bInSearchSpace = ObjCharacterNPC_TargetInSearchSpace(pObj); // our name

        if (bInSearchSpace) {
            if (pSquad->bAlert) {
                ObjCharacterNPC_ChangeLevel(pObj, &gThugInvestigateRules, THUG_ACTION_LOCATE_TARGET);
            }

            if (pCharacterNPC->target.bEnemySensed) {
                if (pCharacterNPC->target.fDistance < 300.0f) {
                    ObjCharacterNPC_ChangeLevel(pObj, &gThugCombatRules, THUG_ACTION_COMBAT);
                } else {
                    ObjCharacterNPC_ChangeLevel(pObj, &gThugInvestigateRules, THUG_ACTION_INVESTIGATE);
                }
            }
        }
    }

    return 0;
}

/*
================
Thug_PatrolExit
================
*/
static s32 Thug_PatrolExit(sObjGame *pObj)
{
    sObjCharacterNPC *pCharacterNPC = ((sObjCharacter *) ((sObjInteractive *) pObj->pInfo)->pInfo)->pInfo;
    BOOL bPatrol = pCharacterNPC->iSquadMessage == THUG_ACTION_PATROL; // our name

    return !bPatrol;
}

/*
================
Thug_PatrolCheckEntry

Stands still for a moment at a point where there is something to look at
================
*/
static s32 Thug_PatrolCheckEntry(sObjGame *pObj)
{
    sObjCharacterNPC *pCharacterNPC = ((sObjCharacter *) ((sObjInteractive *) pObj->pInfo)->pInfo)->pInfo;
    BOOL bPatrolCheck = pCharacterNPC->iSquadMessage == THUG_ACTION_CHECK;

    if (bPatrolCheck) {
        PtrPatrolPathNode pPatrolNode = pCharacterNPC->pCurrentPatrolNode;

        pCharacterNPC->plan.iCurrentAction = 0;
        pCharacterNPC->plan.iNumActions = 0;

        ObjCharacterNPC_StopMoving(pObj);

        if (pPatrolNode) {
            switch (pPatrolNode->eAction) {
            case PATROL_ACTION_LOOK:
                PlanAction_AddArgValue(pObj, &gIdle, 1500);
                break;

            case PATROL_ACTION_PATH:
                PlanAction_AddArgValue(pObj, &gIdle, 1500);
                break;

            case PATROL_ACTION_ACCESS:
                PlanAction_AddArgValue(pObj, &gIdle, 1500);
                break;
            }
        }
    }

    return bPatrolCheck;
}

/*
================
Thug_PatrolCheckExec

Goes on with the patrol afterwards. The enemy counts as in Thug_PatrolExec
================
*/
static s32 Thug_PatrolCheckExec(sObjGame *pObj)
{
    sObjCharacterNPC *pCharacterNPC = ((sObjCharacter *) ((sObjInteractive *) pObj->pInfo)->pInfo)->pInfo;
    sObjSquad *pSquad = pCharacterNPC->pSquad;

    AgentUtil_CharacterSetMessage(pObj, pCharacterNPC->pCurrentRule->rule);

    if (pCharacterNPC->plan.iNumActions == 0) {
        ObjCharacterNPC_ResetRule(pObj, THUG_ACTION_PATROL);
    }

    if (pCharacterNPC->eNPCAllegiance == CHARACTER_NPC_ALLEGIANCE_BAD) {
        BOOL bInSearchSpace = ObjCharacterNPC_TargetInSearchSpace(pObj); // our name

        if (bInSearchSpace) {
            if (pSquad->bAlert) {
                ObjCharacterNPC_ChangeLevel(pObj, &gThugInvestigateRules, THUG_ACTION_LOCATE_TARGET);
            }

            if (pCharacterNPC->target.bEnemySensed) {
                if (pCharacterNPC->target.fDistance < 300.0f) {
                    ObjCharacterNPC_ChangeLevel(pObj, &gThugCombatRules, THUG_ACTION_COMBAT);
                } else {
                    ObjCharacterNPC_ChangeLevel(pObj, &gThugInvestigateRules, THUG_ACTION_INVESTIGATE);
                }
            }
        }
    }

    return 0;
}

/*
================
Thug_PatrolCheckExit
================
*/
static s32 Thug_PatrolCheckExit(sObjGame *pObj)
{
    sObjCharacterNPC *pCharacterNPC = ((sObjCharacter *) ((sObjInteractive *) pObj->pInfo)->pInfo)->pInfo;
    BOOL bPatrolCheck = pCharacterNPC->iSquadMessage == THUG_ACTION_CHECK; // our name

    return !bPatrolCheck;
}

/*
================
Thug_PatrolIdleEntry

Rests at the point, as long as the level says or for a moment to use the radio
================
*/
static s32 Thug_PatrolIdleEntry(sObjGame *pObj)
{
    sObjCharacterNPC *pCharacterNPC = ((sObjCharacter *) ((sObjInteractive *) pObj->pInfo)->pInfo)->pInfo;
    BOOL bPatrolIdle = pCharacterNPC->iSquadMessage == THUG_ACTION_IDLE;

    if (bPatrolIdle) {
        PtrPatrolPathNode pPatrolNode = pCharacterNPC->pCurrentPatrolNode;

        pCharacterNPC->plan.iCurrentAction = 0;
        pCharacterNPC->plan.iNumActions = 0;

        ObjCharacterNPC_StopMoving(pObj);

        if (pPatrolNode) {
            switch (pPatrolNode->eAction) {
            case PATROL_ACTION_WAIT:
                PlanAction_AddArgValue(pObj, &gIdle, pPatrolNode->iParam);
                break;

            case PATROL_ACTION_RADIO:
                PlanAction_AddArgValue(pObj, &gIdle, 1500);
                break;
            }
        }
    }

    return bPatrolIdle;
}

/*
================
Thug_PatrolIdleExec

The same as Thug_PatrolCheckExec
================
*/
static s32 Thug_PatrolIdleExec(sObjGame *pObj)
{
    sObjCharacterNPC *pCharacterNPC = ((sObjCharacter *) ((sObjInteractive *) pObj->pInfo)->pInfo)->pInfo;
    sObjSquad *pSquad = pCharacterNPC->pSquad;

    AgentUtil_CharacterSetMessage(pObj, pCharacterNPC->pCurrentRule->rule);

    if (pCharacterNPC->plan.iNumActions == 0) {
        ObjCharacterNPC_ResetRule(pObj, THUG_ACTION_PATROL);
    }

    if (pCharacterNPC->eNPCAllegiance == CHARACTER_NPC_ALLEGIANCE_BAD) {
        BOOL bInSearchSpace = ObjCharacterNPC_TargetInSearchSpace(pObj); // our name

        if (bInSearchSpace) {
            if (pSquad->bAlert) {
                ObjCharacterNPC_ChangeLevel(pObj, &gThugInvestigateRules, THUG_ACTION_LOCATE_TARGET);
            }

            if (pCharacterNPC->target.bEnemySensed) {
                if (pCharacterNPC->target.fDistance < 300.0f) {
                    ObjCharacterNPC_ChangeLevel(pObj, &gThugCombatRules, THUG_ACTION_COMBAT);
                } else {
                    ObjCharacterNPC_ChangeLevel(pObj, &gThugInvestigateRules, THUG_ACTION_INVESTIGATE);
                }
            }
        }
    }

    return 0;
}

/*
================
Thug_PatrolIdleExit
================
*/
static s32 Thug_PatrolIdleExit(sObjGame *pObj)
{
    sObjCharacterNPC *pCharacterNPC = ((sObjCharacter *) ((sObjInteractive *) pObj->pInfo)->pInfo)->pInfo;
    BOOL bPatrolIdle = pCharacterNPC->iSquadMessage == THUG_ACTION_IDLE; // our name

    return !bPatrolIdle;
}

/*
================
Thug_PatrolRuleCheck

Tells whether iMessage is one of this file's actions. If not, it says so on the console, with pMessage for the place that asked
================
*/
static BOOL Thug_PatrolRuleCheck(s32 iMessage, char *pMessage, BOOL bSupressMessage)
{
    BOOL bReturn = FALSE;

    if (iMessage == THUG_ACTION_PATROL || iMessage == THUG_ACTION_CHECK || iMessage == THUG_ACTION_IDLE) {
        bReturn = TRUE;
    }

    if (!bReturn && !bSupressMessage) {
        printf("Thug Patrol Rule Check: called from %s\n", pMessage);
        printf("%s in Thug Patrol Rule Check\n\n", Thug_GetAction(iMessage));
    }

    return bReturn;
}
