// obj_objecthandweapon.h -- weapons to hit with

#ifndef OBJ_OBJECTHANDWEAPON_H
#define OBJ_OBJECTHANDWEAPON_H

#include "Arden/game/GameObj/inc/obj_object.h"

/*
================
Obj_IsHandWeapon
================
*/
static inline BOOL Obj_IsHandWeapon(sObjGame *pObj) // our name
{
    BOOL bIsObject = Obj_IsObject(pObj);
    sObjObject *pObject;

    if (bIsObject) {
        pObject = ((sObjInteractive *) pObj->pInfo)->pInfo;

        return pObject->variant == OBJ_OBJECT_VARIANT_HANDWEAPON;
    }

    return FALSE;
}

#endif
