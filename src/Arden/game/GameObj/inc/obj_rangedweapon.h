// obj_rangedweapon.h -- guns

#ifndef OBJ_RANGEDWEAPON_H
#define OBJ_RANGEDWEAPON_H

#include "Arden/game/GameObj/inc/obj_object.h"

/*
================
ObjRangedWeapon_IsRangedWeapon

The same as Obj_IsGun
================
*/
static inline BOOL ObjRangedWeapon_IsRangedWeapon(sObjGame *pObj) // our name
{
    return Obj_IsGun(pObj);
}

#endif
