// rule.c -- the rules that characters act by: a list in the order of their importance, each with a condition, an action and an end

#include "common.h"
#include "Core/game/maths/inc/ps2_vecmat.h"

/*
================
Rule_RunFirstSuccessful

Goes through the rules of the character's level, or of pSys if it has none, from the most important one on. The first one whose Entry
returns TRUE becomes the character's rule and is run once
================
*/
void Rule_RunFirstSuccessful(sRuleSystem *pSys, sObjGame *pObj)
{
    sObjCharacterNPC *pCharacter = ((sObjCharacter *) ((sObjInteractive *) pObj->pInfo)->pInfo)->pInfo;
    PtrRuleSystem pCurrentLevel = pCharacter->pCurrentLevel;
    PtrRuleElement pStack;
    s32 i;
    s32 j;

    if (!pCurrentLevel) {
        pCurrentLevel = pSys;
        pCharacter->pCurrentLevel = pCurrentLevel;
    }

    pStack = pCurrentLevel->pStack;
    j = pCurrentLevel->iStackSize;

    for (i = 0; i < j; i++) {
        if (pStack->Entry(pObj)) {
            pCharacter->pCurrentRule = pStack;
            pStack->Exec(pObj);
            return;
        }

        pStack++;
    }
}

/*
================
Rule_RunPlan

Runs the character's rule. Looks for a new one when it has none or when Exit says that the rule is over
================
*/
void Rule_RunPlan(sRuleSystem *pSys, sObjGame *pObj)
{
    sObjCharacterNPC *pCharacter = ((sObjCharacter *) ((sObjInteractive *) pObj->pInfo)->pInfo)->pInfo;
    PtrRuleElement pCurrentRule = pCharacter->pCurrentRule;

    if (pCurrentRule && !pCurrentRule->Exit(pObj)) {
        pCurrentRule->Exec(pObj);
        return;
    }

    Rule_RunFirstSuccessful(pSys, pObj);
}
