// obj_characterplayer.h -- the character that the player moves

#ifndef OBJ_CHARACTERPLAYER_H
#define OBJ_CHARACTERPLAYER_H

#include "Arden/game/GameObj/inc/obj_character.h"

/*
================
Obj_IsCharacterPlayer
================
*/
static inline BOOL Obj_IsCharacterPlayer(sObjGame *pObj) // our name
{
    BOOL bIsCharacter = Obj_IsCharacter(pObj);
    sObjCharacter *pCharacter;

    if (bIsCharacter) {
        pCharacter = ((sObjInteractive *) pObj->pInfo)->pInfo;

        return pCharacter->variant == OBJ_CHARACTER_VARIANT_PLAYER;
    }

    return FALSE;
}

/*
================
ObjPlayer_GetPendingActionTime

Notes what the player seems to be about to do and returns for how long it has been the same
================
*/
static inline u32 ObjPlayer_GetPendingActionTime(sObjGame *pObj, EPlayerPendingAction eAction) // our name
{
    sObjCharacter *pChar = ((sObjInteractive *) pObj->pInfo)->pInfo;
    sObjCharacterPlayer *pPlayer = pChar->pInfo;

    pPlayer->ePendingAction = eAction;

    if (pPlayer->eLastPendingAction != eAction) {
        pPlayer->nPendingActionStart = pChar->nTime;

        return 0;
    }

    return pChar->nTime - pPlayer->nPendingActionStart;
}

#endif
