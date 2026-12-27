// GamePlay_Embassy.c -- what belongs to the mission in the embassy

#include "common.h"
#include "Arden/game/GameObj/inc/obj_characternpc.h"
#include "Arden/game/GameObj/inc/obj_character.h"
#include "Arden/game/GameObj/inc/obj_game.h"
#include "Arden/game/scriptvm/inc/builtin.h"
#include "Core/game/maths/inc/ps2_vecmat.h"

/*
================
GamePlayEmbassy_ScriptRule1

The first rule of the embassy mission. Result: whether the player breaks it now by hitting somebody who is neutral
================
*/
s32 GamePlayEmbassy_ScriptRule1(PtrVirtualMachine pMachine)
{
    s32 isRuleBroken = FALSE;
    sObjCharacter *pObjChar = ((sObjInteractive *) gpPlayerCharacter->pInfo)->pInfo;
    sObjCharacterPlayer *pObjPlayer = pObjChar->pInfo;
    sObjGame *pUnderAttack = pObjPlayer->pobjAttackTarget;

    if (pUnderAttack && Obj_IsCharacterNPC(pUnderAttack)) {
        sObjCharacterNPC *pObjNPC = ((sObjCharacter *) ((sObjInteractive *) pUnderAttack->pInfo)->pInfo)->pInfo;

        if (pObjChar->eAction == CHAR_ACTION_HITTING && pObjNPC->eNPCAllegiance == CHARACTER_NPC_ALLEGIANCE_NEUTRAL) {
            isRuleBroken = TRUE;
        }
    }

    Script_ReturnInteger(pMachine, isRuleBroken);

    return 1;
}

/*
================
GamePlayEmbassy_Restart

Starts the mission again without loading the level: everybody goes back to the start with full health, and the player loses the weapon in the hand,
which goes back to its place
================
*/
void GamePlayEmbassy_Restart(void)
{
    s32 i;
    sObjGame *pObj;
    sObjGame *pHandWeapon;
    sObjInteractive *pHWInter;
    sObjInteractive *pObjInter = gpPlayerCharacter->pInfo;
    sObjCharacter *pObjChar = pObjInter->pInfo;

    ObjCharacter_ResetToStartPosition(gpPlayerCharacter);

    pObjChar->health = pObjChar->startHealth;
    pObjChar->Stamina = pObjChar->startStamina;

    pHandWeapon = pObjChar->pRightHandObj;

    if (pHandWeapon) {
        pHWInter = pHandWeapon->pInfo;

        if (pHWInter) {
            Vec3_Copy(&pHandWeapon->pos, &pHWInter->startPos);
            Mat33_Copy(&pHandWeapon->mat, &pHWInter->startMat);
        }
    }

    pObjChar->pRightHandObj = NULL;

    gpPlayerCharacter->pCell = pObjInter->pStartCell;
    Ptl_SetCurrentCell(gpPlayerCharacter->pCell);
    CamFollow_Init();

    for (i = 0; i < ObjActive_GetNumActiveObj(); i++) {
        pObj = ObjActive_GetGameObj(i);

        if (Obj_IsCharacterNPC(pObj)) {
            ObjCharacterNPC_Reset(pObj);

            pObjChar = ((sObjInteractive *) pObj->pInfo)->pInfo;
            pObjChar->health = pObjChar->startHealth;
            pObjChar->Stamina = pObjChar->startStamina;
            pObjChar->bDead = FALSE;
        }
    }

    Snd_RemoveSampleIDSources(5);
    Snd_RemoveSampleIDSources(6);

    Hud_FadeInLogoInit();
}

/*
================
GamePlayEmbassy_ScriptRestart
================
*/
s32 GamePlayEmbassy_ScriptRestart(PtrVirtualMachine pMachine)
{
    GamePlayEmbassy_Restart();

    return 0;
}
