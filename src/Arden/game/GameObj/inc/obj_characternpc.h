// obj_characternpc.h -- the characters that the computer moves

#ifndef OBJ_CHARACTERNPC_H
#define OBJ_CHARACTERNPC_H

#include "Arden/game/GameObj/inc/obj_character.h"

/*
================
Obj_IsCharacterNPC
================
*/
static inline BOOL Obj_IsCharacterNPC(sObjGame *pObj) // our name
{
    BOOL bIsCharacter = Obj_IsCharacter(pObj);
    sObjCharacter *pCharacter;

    if (bIsCharacter) {
        pCharacter = ((sObjInteractive *) pObj->pInfo)->pInfo;

        return pCharacter->variant == OBJ_CHARACTER_VARIANT_NPC;
    }

    return FALSE;
}

#endif
