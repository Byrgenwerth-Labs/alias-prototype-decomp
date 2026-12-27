// GamePlay_Player.c -- rules of a mission about the player, for the scripts

#include "common.h"
#include "Core/game/maths/inc/ps2_vecmat.h"
#include "Arden/game/scriptvm/inc/builtin.h"

/*
================
GamePlayPlayer_HealthyRule

A rule of the mission: the player has to stay alive. Result: whether that is broken now
================
*/
s32 GamePlayPlayer_HealthyRule(PtrVirtualMachine pMachine)
{
    s32 isRuleBroken = FALSE;
    sObjCharacter *pObjChar = ((sObjInteractive *) gpPlayerCharacter->pInfo)->pInfo;

    if (pObjChar->health <= 1.0f) {
        isRuleBroken = TRUE;
    }

    Script_ReturnInteger(pMachine, isRuleBroken);

    return 1;
}
