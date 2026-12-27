// thug_sentry.c -- the rules of an enemy that stands guard at one place: it looks around, and goes to see what it has noticed

#include "common.h"
#include "Core/game/maths/inc/ps2_vecmat.h"
#include "Core/game/maths/inc/ps2_qtn.h"
#include "Core/game/maths/inc/maths.h"

static s32 Thug_SentryEntry(sObjGame *pObj);
static s32 Thug_SentryExec(sObjGame *pObj);
static s32 Thug_SentryExit(sObjGame *pObj);
static s32 Thug_SuperSentryEntry(sObjGame *pObj);
static s32 Thug_SuperSentryExec(sObjGame *pObj);
static s32 Thug_SuperSentryExit(sObjGame *pObj);
static s32 Thug_SentryIdleEntry(sObjGame *pObj);
static s32 Thug_SentryIdleExec(sObjGame *pObj);
static s32 Thug_SentryIdleExit(sObjGame *pObj);
static s32 Thug_SentryCheckEntry(sObjGame *pObj);
static s32 Thug_SentryCheckExec(sObjGame *pObj);
static s32 Thug_SentryCheckExit(sObjGame *pObj);
static BOOL Thug_SentryRuleCheck(s32 iMessage, char *pMessage, BOOL bSupressMessage);

static sRuleElement gSentryRules[] = {
    { "sentry", Thug_SentryEntry, Thug_SentryExec, Thug_SentryExit },
    { "super sentry", Thug_SuperSentryEntry, Thug_SuperSentryExec, Thug_SuperSentryExit },
    { "sentry idle", Thug_SentryIdleEntry, Thug_SentryIdleExec, Thug_SentryIdleExit },
    { "sentry check", Thug_SentryCheckEntry, Thug_SentryCheckExec, Thug_SentryCheckExit }
};
sRuleSystem gThugSentryRules = { "thug sentry rules", gSentryRules, 4, Thug_SentryRuleCheck };

/*
================
Thug_SentryEntry

Walks back to its post if it is more than 100 units away, and else stands still for ten seconds
================
*/
static s32 Thug_SentryEntry(sObjGame *pObj)
{
    sObjCharacterNPC *pCharacterNPC = ((sObjCharacter *) ((sObjInteractive *) pObj->pInfo)->pInfo)->pInfo;
    BOOL bSentry = pCharacterNPC->iSquadMessage == THUG_ACTION_SENTRY;

    if (bSentry) {
        sVec3 *pPos = &pObj->pos;
        sVec3 *pStart = &((sObjInteractive *) pObj->pInfo)->startPos;
        sVec3 diff;

        pCharacterNPC->plan.iCurrentAction = 0;
        pCharacterNPC->plan.iNumActions = 0;

        Vec3_Sub(&diff, pPos, pStart);

        if (Vec3_LenSquared(&diff) > 100.0f * 100.0f) {
            PtrSearchSpace pSearchSpace = pCharacterNPC->pSearchSpace;
            PtrPathNode pPath = NULL;

            if (PathManager_RequestPath(pObj, pSearchSpace, pStart, &pPath) == PATH_STATE_SUCCEEDED) {
                ObjCharacterNPC_RemovePath(pObj, pCharacterNPC->eCurrentPathType);

                pCharacterNPC->eCurrentPathType = PATH_TYPE_GEOMETRY;

                ObjCharacterNPC_SetPath(pObj, pPath, PATH_TYPE_GEOMETRY);
                ObjCharacterNPC_SetMoveTargetPosition(pObj, pStart);

                PlanAction_AddArgValue(pObj, &gMoveTo, CHARACTER_SPEED_WALKING);
            }
        } else {
            ObjCharacterNPC_StopMoving(pObj);

            PlanAction_AddArgValue(pObj, &gIdle, 10000);
        }
    }

    return bSentry;
}

/*
================
Thug_SentryExec

Goes to look when it sees an enemy within 400 units. One that is only sensed, or an alarm of the squad, makes it watch out better
================
*/
static s32 Thug_SentryExec(sObjGame *pObj)
{
    sObjCharacterNPC *pCharacterNPC = ((sObjCharacter *) ((sObjInteractive *) pObj->pInfo)->pInfo)->pInfo;
    sObjSquad *pSquad = pCharacterNPC->pSquad;

    AgentUtil_CharacterSetMessage(pObj, pCharacterNPC->pCurrentRule->rule);

    if (pCharacterNPC->plan.iNumActions == 0) {
        ObjCharacterNPC_ResetRule(pObj, THUG_ACTION_IDLE);
    }

    if (pCharacterNPC->eNPCAllegiance == CHARACTER_NPC_ALLEGIANCE_BAD) {
        if (pCharacterNPC->target.bEnemySpotted && pCharacterNPC->target.fDistance < 400.0) {
            ObjCharacterNPC_ChangeLevel(pObj, &gThugInvestigateRules, THUG_ACTION_INVESTIGATE);
        } else if (pCharacterNPC->target.bEnemySensed || pSquad->bAlert) {
            ObjCharacterNPC_ResetRule(pObj, THUG_ACTION_SUPER_SENTRY);
        }
    }

    return 0;
}

/*
================
Thug_SentryExit
================
*/
static s32 Thug_SentryExit(sObjGame *pObj)
{
    sObjCharacterNPC *pCharacterNPC = ((sObjCharacter *) ((sObjInteractive *) pObj->pInfo)->pInfo)->pInfo;
    BOOL bSentry = pCharacterNPC->iSquadMessage == THUG_ACTION_SENTRY; // our name

    return !bSentry;
}

/*
================
Thug_SuperSentryEntry
================
*/
static s32 Thug_SuperSentryEntry(sObjGame *pObj)
{
    sObjCharacterNPC *pCharacterNPC = ((sObjCharacter *) ((sObjInteractive *) pObj->pInfo)->pInfo)->pInfo;
    BOOL bSuperSentry = pCharacterNPC->iSquadMessage == THUG_ACTION_SUPER_SENTRY;

    if (bSuperSentry) {
        pCharacterNPC->plan.iCurrentAction = 0;
        pCharacterNPC->plan.iNumActions = 0;

        ObjCharacterNPC_StopMoving(pObj);
    }

    return bSuperSentry;
}

/*
================
Thug_SuperSentryExec

Goes to look when the enemy comes within 400 units, and calms down when there is nothing to notice any more
================
*/
static s32 Thug_SuperSentryExec(sObjGame *pObj)
{
    sObjCharacterNPC *pCharacterNPC = ((sObjCharacter *) ((sObjInteractive *) pObj->pInfo)->pInfo)->pInfo;
    sObjSquad *pSquad = pCharacterNPC->pSquad;

    AgentUtil_CharacterSetMessage(pObj, pCharacterNPC->pCurrentRule->rule);

    if (pCharacterNPC->eNPCAllegiance == CHARACTER_NPC_ALLEGIANCE_BAD) {
        if (pCharacterNPC->target.bEnemySensed) {
            if (pCharacterNPC->target.fDistance < 400.0) {
                ObjCharacterNPC_ChangeLevel(pObj, &gThugInvestigateRules, THUG_ACTION_INVESTIGATE);
            }
        } else if (!pSquad->bAlert) {
            ObjCharacterNPC_ResetRule(pObj, THUG_ACTION_SENTRY);
        }
    } else {
        ObjCharacterNPC_ResetRule(pObj, THUG_ACTION_SENTRY);
    }

    return 0;
}

/*
================
Thug_SuperSentryExit
================
*/
static s32 Thug_SuperSentryExit(sObjGame *pObj)
{
    sObjCharacterNPC *pCharacterNPC = ((sObjCharacter *) ((sObjInteractive *) pObj->pInfo)->pInfo)->pInfo;
    BOOL bSuperSentry = pCharacterNPC->iSquadMessage == THUG_ACTION_SUPER_SENTRY; // our name

    return !bSuperSentry;
}

/*
================
Thug_SentryIdleEntry

Turns the way it stood at the start and rests for three seconds
================
*/
static s32 Thug_SentryIdleEntry(sObjGame *pObj)
{
    sObjCharacterNPC *pCharacterNPC = ((sObjCharacter *) ((sObjInteractive *) pObj->pInfo)->pInfo)->pInfo;
    BOOL bSentryIdle = pCharacterNPC->iSquadMessage == THUG_ACTION_IDLE;

    if (bSentryIdle) {
        sObjInteractive *pInteractive = pObj->pInfo; // our name

        Mat33_Copy(&pObj->mat, &pInteractive->startMat);
        Qtn_FromMat(&pObj->qtn, &pInteractive->startMat);

        pCharacterNPC->plan.iCurrentAction = 0;
        pCharacterNPC->plan.iNumActions = 0;
        ObjCharacterNPC_StopMoving(pObj);

        PlanAction_AddArgValue(pObj, &gIdle, 3000);
    }

    return bSentryIdle;
}

/*
================
Thug_SentryIdleExec
================
*/
static s32 Thug_SentryIdleExec(sObjGame *pObj)
{
    sObjCharacterNPC *pCharacterNPC = ((sObjCharacter *) ((sObjInteractive *) pObj->pInfo)->pInfo)->pInfo;

    AgentUtil_CharacterSetMessage(pObj, pCharacterNPC->pCurrentRule->rule);

    if (pCharacterNPC->plan.iNumActions == 0) {
        ObjCharacterNPC_ResetRule(pObj, THUG_ACTION_SENTRY);
    }

    if (pCharacterNPC->eNPCAllegiance == CHARACTER_NPC_ALLEGIANCE_BAD) {
        if (pCharacterNPC->target.bEnemySpotted && pCharacterNPC->target.fDistance < 400.0) {
            ObjCharacterNPC_ChangeLevel(pObj, &gThugInvestigateRules, THUG_ACTION_INVESTIGATE);
        } else if (pCharacterNPC->target.bEnemySensed) {
            ObjCharacterNPC_ResetRule(pObj, THUG_ACTION_SUPER_SENTRY);
        }
    }

    return 0;
}

/*
================
Thug_SentryIdleExit
================
*/
static s32 Thug_SentryIdleExit(sObjGame *pObj)
{
    sObjCharacterNPC *pCharacterNPC = ((sObjCharacter *) ((sObjInteractive *) pObj->pInfo)->pInfo)->pInfo;
    BOOL bSentryIdle = pCharacterNPC->iSquadMessage == THUG_ACTION_IDLE; // our name

    return !bSentryIdle;
}

/*
================
Thug_SentryCheckEntry

Stands still for two seconds
================
*/
static s32 Thug_SentryCheckEntry(sObjGame *pObj)
{
    sObjCharacterNPC *pCharacterNPC = ((sObjCharacter *) ((sObjInteractive *) pObj->pInfo)->pInfo)->pInfo;
    BOOL bSentryCheck = pCharacterNPC->iSquadMessage == THUG_ACTION_CHECK;

    if (bSentryCheck) {
        pCharacterNPC->plan.iCurrentAction = 0;
        pCharacterNPC->plan.iNumActions = 0;

        ObjCharacterNPC_StopMoving(pObj);

        PlanAction_AddArgValue(pObj, &gIdle, 2000);
    }

    return bSentryCheck;
}

/*
================
Thug_SentryCheckExec
================
*/
static s32 Thug_SentryCheckExec(sObjGame *pObj)
{
    sObjCharacterNPC *pCharacterNPC = ((sObjCharacter *) ((sObjInteractive *) pObj->pInfo)->pInfo)->pInfo;

    AgentUtil_CharacterSetMessage(pObj, pCharacterNPC->pCurrentRule->rule);

    if (pCharacterNPC->plan.iNumActions == 0) {
        ObjCharacterNPC_ResetRule(pObj, THUG_ACTION_SENTRY);
    }

    if (pCharacterNPC->eNPCAllegiance == CHARACTER_NPC_ALLEGIANCE_BAD) {
        if (pCharacterNPC->target.bEnemySpotted && pCharacterNPC->target.fDistance < 400.0) {
            ObjCharacterNPC_ChangeLevel(pObj, &gThugInvestigateRules, THUG_ACTION_INVESTIGATE);
        } else if (pCharacterNPC->target.bEnemySensed) {
            ObjCharacterNPC_ResetRule(pObj, THUG_ACTION_SUPER_SENTRY);
        }
    }

    return 0;
}

/*
================
Thug_SentryCheckExit
================
*/
static s32 Thug_SentryCheckExit(sObjGame *pObj)
{
    sObjCharacterNPC *pCharacterNPC = ((sObjCharacter *) ((sObjInteractive *) pObj->pInfo)->pInfo)->pInfo;
    BOOL bSentryCheck = pCharacterNPC->iSquadMessage == THUG_ACTION_CHECK; // our name

    return !bSentryCheck;
}

/*
================
Thug_SentryRuleCheck

Tells whether iMessage is one of this file's actions. If not, it says so on the console, with pMessage for the place that asked
================
*/
static BOOL Thug_SentryRuleCheck(s32 iMessage, char *pMessage, BOOL bSupressMessage)
{
    BOOL bReturn = iMessage >= THUG_ACTION_IDLE && iMessage <= THUG_ACTION_SUPER_SENTRY;

    if (!bReturn && !bSupressMessage) {
        printf("Thug Sentry Rule Check: called from %s\n", pMessage);
        printf("%s in Thug Sentry Rule Check\n\n", Thug_GetAction(iMessage));
    }

    return bReturn;
}
