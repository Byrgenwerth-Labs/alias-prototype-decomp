// agenthealth.c -- the rules of an enemy that is unconscious or dead: it does nothing else until it wakes up

#include "common.h"
#include "Core/game/maths/inc/ps2_vecmat.h"

static s32 AgentHealth_UnconsciousEntry(sObjGame *pObj);
static s32 AgentHealth_UnconsciousExec(sObjGame *pObj);
static s32 AgentHealth_UnconsciousExit(sObjGame *pObj);
static s32 AgentHealth_DeadEntry(sObjGame *pObj);
static s32 AgentHealth_DeadExec(sObjGame *pObj);
static s32 AgentHealth_DeadExit(sObjGame *pObj);
static BOOL AgentHealth_CheckHealthRules(s32 iMessage, char *pMessage, BOOL bSupressMessage);
static void AgentHealth_ClearCollionsRules(sObjGame *pObj);

static sRuleElement gAgentHealth[] = {
    { "unconscious", AgentHealth_UnconsciousEntry, AgentHealth_UnconsciousExec, AgentHealth_UnconsciousExit },
    { "dead", AgentHealth_DeadEntry, AgentHealth_DeadExec, AgentHealth_DeadExit }
};
sRuleSystem gActionAgentHealthRules = { "health rules", gAgentHealth, 2, AgentHealth_CheckHealthRules };

/*
================
AgentHealth_CheckHealthState

Tells whether the character is unconscious or dead
================
*/
BOOL AgentHealth_CheckHealthState(sObjGame *pObj)
{
    sObjCharacter *pCharacter = ((sObjInteractive *) pObj->pInfo)->pInfo;

    return pCharacter->bUnconscious || pCharacter->bDead;
}

/*
================
AgentHealth_SetHealthRule

Makes a character that has just become unconscious or died follow the rules of this file. The ones that it had stay below them
================
*/
void AgentHealth_SetHealthRule(sObjGame *pObj)
{
    sObjCharacter *pCharacter = ((sObjInteractive *) pObj->pInfo)->pInfo;
    sObjCharacterNPC *pCharacterNPC = pCharacter->pInfo;

    if (pCharacterNPC->iSquadMessage == HEALTH_ACTION_UNCONSCIOUS || pCharacterNPC->iSquadMessage == HEALTH_ACTION_DEAD) {
        return;
    }

    if (pCharacter->bDead) {
        ObjCharacterNPC_PushLevel(pObj);
        ObjCharacterNPC_ChangeLevel(pObj, &gActionAgentHealthRules, HEALTH_ACTION_DEAD);
    } else if (pCharacter->bUnconscious) {
        ObjCharacterNPC_PushLevel(pObj);
        ObjCharacterNPC_ChangeLevel(pObj, &gActionAgentHealthRules, HEALTH_ACTION_UNCONSCIOUS);
    }
}

/*
================
AgentHealth_UnconsciousEntry
================
*/
static s32 AgentHealth_UnconsciousEntry(sObjGame *pObj)
{
    sObjCharacterNPC *pCharacterNPC = ((sObjCharacter *) ((sObjInteractive *) pObj->pInfo)->pInfo)->pInfo;
    BOOL bUnconscious = pCharacterNPC->iSquadMessage == HEALTH_ACTION_UNCONSCIOUS;

    if (bUnconscious) {
        AgentHealth_ClearCollionsRules(pObj);
    }

    return bUnconscious;
}

/*
================
AgentHealth_UnconsciousExec

Waits until the character comes round. Then it begins again with its first rules
================
*/
static s32 AgentHealth_UnconsciousExec(sObjGame *pObj)
{
    sObjCharacter *pCharacter = ((sObjInteractive *) pObj->pInfo)->pInfo;

    AgentUtil_CharacterSetMessage(pObj, "Unconscious");

    if (!pCharacter->bUnconscious && !pCharacter->bDead) {
        sObjCharacterNPC *pCharacterNPC = ((sObjCharacter *) ((sObjInteractive *) pObj->pInfo)->pInfo)->pInfo;
        sRuleSystem *pBaseSystem = ObjCharacterNPC_GetBaseRuleSystem(pObj);
        u32 iBaseAction = ObjCharacterNPC_GetBaseAction(pObj);

        if (pCharacterNPC->target.bSensesOverride) {
            pCharacterNPC->target.bSensesOverride = FALSE;
        }

        ObjCharacterNPC_PopLevel(pObj);
        ObjCharacterNPC_ChangeLevel(pObj, pBaseSystem, iBaseAction);
    }

    return 0;
}

/*
================
AgentHealth_UnconsciousExit
================
*/
static s32 AgentHealth_UnconsciousExit(sObjGame *pObj)
{
    sObjCharacterNPC *pCharacterNPC = ((sObjCharacter *) ((sObjInteractive *) pObj->pInfo)->pInfo)->pInfo;

    BOOL bUnconscious = pCharacterNPC->iSquadMessage == HEALTH_ACTION_UNCONSCIOUS; // our name

    return !bUnconscious;
}

/*
================
AgentHealth_DeadEntry
================
*/
static s32 AgentHealth_DeadEntry(sObjGame *pObj)
{
    sObjCharacterNPC *pCharacterNPC = ((sObjCharacter *) ((sObjInteractive *) pObj->pInfo)->pInfo)->pInfo;
    BOOL bDead = pCharacterNPC->iSquadMessage == HEALTH_ACTION_DEAD;

    if (bDead) {
        AgentHealth_ClearCollionsRules(pObj);
    }

    return bDead;
}

/*
================
AgentHealth_DeadExec

The same as for unconsciousness: a character that is no longer dead begins again with its first rules
================
*/
static s32 AgentHealth_DeadExec(sObjGame *pObj)
{
    sObjCharacter *pCharacter = ((sObjInteractive *) pObj->pInfo)->pInfo;

    AgentUtil_CharacterSetMessage(pObj, "Dead");

    if (!pCharacter->bUnconscious && !pCharacter->bDead) {
        sObjCharacterNPC *pCharacterNPC = ((sObjCharacter *) ((sObjInteractive *) pObj->pInfo)->pInfo)->pInfo;
        sRuleSystem *pBaseSystem = ObjCharacterNPC_GetBaseRuleSystem(pObj);
        u32 iBaseAction = ObjCharacterNPC_GetBaseAction(pObj);

        if (pCharacterNPC->target.bSensesOverride) {
            pCharacterNPC->target.bSensesOverride = FALSE;
        }

        ObjCharacterNPC_PopLevel(pObj);
        ObjCharacterNPC_ChangeLevel(pObj, pBaseSystem, iBaseAction);
    }

    return 0;
}

/*
================
AgentHealth_DeadExit
================
*/
static s32 AgentHealth_DeadExit(sObjGame *pObj)
{
    sObjCharacterNPC *pCharacterNPC = ((sObjCharacter *) ((sObjInteractive *) pObj->pInfo)->pInfo)->pInfo;

    BOOL bDead = pCharacterNPC->iSquadMessage == HEALTH_ACTION_DEAD; // our name

    return !bDead;
}

/*
================
AgentHealth_CheckHealthRules

Tells whether iMessage is one of this file's actions. If not, it says so on the console, with pMessage for the place that asked
================
*/
static BOOL AgentHealth_CheckHealthRules(s32 iMessage, char *pMessage, BOOL bSupressMessage)
{
    BOOL bReturn = iMessage == HEALTH_ACTION_UNCONSCIOUS || iMessage == HEALTH_ACTION_DEAD;

    if (!bReturn && !bSupressMessage) {
        printf("Agent Health Rule Check: called from %s\n", pMessage);
        printf("%d in agent health rules check\n\n", iMessage);
    }

    return bReturn;
}

/*
================
AgentHealth_ClearCollionsRules

Takes the rules for getting out of the way off the character's stack of rules
================
*/
static void AgentHealth_ClearCollionsRules(sObjGame *pObj)
{
    sObjCharacterNPC *pCharacterNPC = ((sObjCharacter *) ((sObjInteractive *) pObj->pInfo)->pInfo)->pInfo;
    s32 iCurrent = 0;
    s32 i;
    sRuleStack *pStack = pCharacterNPC->ruleStack;
    sRuleStack ruleStack[10];

    for (i = 0; i < pCharacterNPC->iNumRules; i++) {
        if (!AgentCollision_CheckRuleStack(pObj, i)) {
            ruleStack[iCurrent++] = pStack[i];
        }
    }

    if (iCurrent != 0) {
        memcpy(pStack, ruleStack, iCurrent * sizeof(sRuleStack));
    }

    pCharacterNPC->iNumRules = iCurrent;

    AgentCollision_ClearAvoidanceList(pObj);
}
