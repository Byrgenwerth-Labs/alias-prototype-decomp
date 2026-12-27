// obj_volume.h -- volumes: parts of the world where something happens

#ifndef OBJ_VOLUME_H
#define OBJ_VOLUME_H

#include "Arden/game/GameObj/inc/obj_game.h"

/*
================
Obj_IsVolume
================
*/
static inline BOOL Obj_IsVolume(sObjGame *pObj) // our name
{
    sObjInteractive *pInteractive;

    if (Obj_IsInteractive(pObj)) {
        pInteractive = pObj->pInfo;

        return pInteractive->subType == OBJ_SUBTYPE_VOLUME;
    }

    return FALSE;
}

/*
================
Obj_IsInterestVolume
================
*/
static inline BOOL Obj_IsInterestVolume(sObjGame *pObj) // our name
{
    BOOL bIsVolume = Obj_IsVolume(pObj);
    sObjVolume *pVolume;

    if (bIsVolume) {
        pVolume = ((sObjInteractive *) pObj->pInfo)->pInfo;

        return pVolume->variant == OBJ_VOLUME_VARIANT_INTEREST;
    }

    return FALSE;
}

#endif
