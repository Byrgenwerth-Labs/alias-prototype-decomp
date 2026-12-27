// master_retreat.c -- the rules of a master that gives way. Nothing comes of them yet: both only stop what it was about to do

#include "common.h"
#include "Core/game/maths/inc/ps2_vecmat.h"

static s32 Master_RetreatEntry(sObjGame *pObj);
static s32 Master_RetreatExec(sObjGame *pObj);
static s32 Master_RetreatExit(sObjGame *pObj);
static s32 Master_LurkEntry(sObjGame *pObj);
static s32 Master_LurkExec(sObjGame *pObj);
static s32 Master_LurkExit(sObjGame *pObj);
static BOOL Master_RetreatRuleCheck(s32 iMessage, char *pMessage, BOOL bSupressMessage);

static sRuleElement gRetreatRules[] = {
    { "retreat", Master_RetreatEntry, Master_RetreatExec, Master_RetreatExit },
    { "lurk", Master_LurkEntry, Master_LurkExec, Master_LurkExit }
};
sRuleSystem gMasterRetreatRules = { "master retreat rules", gRetreatRules, 2, Master_RetreatRuleCheck };

/*
================
Master_RetreatEntry
================
*/
static s32 Master_RetreatEntry(sObjGame *pObj)
{
    sObjCharacterNPC *pCharacterNPC = ((sObjCharacter *) ((sObjInteractive *) pObj->pInfo)->pInfo)->pInfo;
    BOOL bRetreat = pCharacterNPC->iSquadMessage == MASTER_ACTION_RETREAT;

    if (bRetreat) {
        pCharacterNPC->plan.iCurrentAction = 0;
        pCharacterNPC->plan.iNumActions = 0;
    }

    return bRetreat;
}

/*
================
Master_RetreatExec

guess: not finished. It only shows its name, and nothing here ends the rule
================
*/
static s32 Master_RetreatExec(sObjGame *pObj)
{
    AgentUtil_CharacterSetMessage(pObj, "retreat");

    return 0;
}

/*
================
Master_RetreatExit
================
*/
static s32 Master_RetreatExit(sObjGame *pObj)
{
    sObjCharacterNPC *pCharacterNPC = ((sObjCharacter *) ((sObjInteractive *) pObj->pInfo)->pInfo)->pInfo;
    BOOL bRetreat = pCharacterNPC->iSquadMessage == MASTER_ACTION_RETREAT; // our name

    return !bRetreat;
}

/*
================
Master_LurkEntry
================
*/
static s32 Master_LurkEntry(sObjGame *pObj)
{
    sObjCharacterNPC *pCharacterNPC = ((sObjCharacter *) ((sObjInteractive *) pObj->pInfo)->pInfo)->pInfo;
    BOOL bLurk = pCharacterNPC->iSquadMessage == MASTER_ACTION_LURK;

    if (bLurk) {
        pCharacterNPC->plan.iCurrentAction = 0;
        pCharacterNPC->plan.iNumActions = 0;
    }

    return bLurk;
}

/*
================
Master_LurkExec

guess: not finished. It only shows its name, and nothing here ends the rule
================
*/
static s32 Master_LurkExec(sObjGame *pObj)
{
    AgentUtil_CharacterSetMessage(pObj, "lurk");

    return 0;
}

/*
================
Master_LurkExit
================
*/
static s32 Master_LurkExit(sObjGame *pObj)
{
    sObjCharacterNPC *pCharacterNPC = ((sObjCharacter *) ((sObjInteractive *) pObj->pInfo)->pInfo)->pInfo;
    BOOL bLurk = pCharacterNPC->iSquadMessage == MASTER_ACTION_LURK; // our name

    return !bLurk;
}

/*
================
Master_RetreatRuleCheck

Tells whether iMessage is one of the actions of these rules. If not, it says so on the console, with pMessage for the place that asked
================
*/
static BOOL Master_RetreatRuleCheck(s32 iMessage, char *pMessage, BOOL bSupressMessage)
{
    BOOL bReturn = iMessage >= MASTER_ACTION_RETREAT && iMessage <= MASTER_ACTION_LURK;

    if (!bReturn && !bSupressMessage) {
        printf("Master Retreat Rule Check: called from %s\n", pMessage);
        printf("%s in Master Retreat Rule Check\n\n", Master_GetAction(iMessage));
    }

    return bReturn;
}
