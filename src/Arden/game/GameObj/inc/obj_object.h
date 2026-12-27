// obj_object.h -- objects: things that can be used, carried or fired

#ifndef OBJ_OBJECT_H
#define OBJ_OBJECT_H

#include "Arden/game/GameObj/inc/obj_game.h"

/*
================
Obj_IsObject
================
*/
static inline BOOL Obj_IsObject(sObjGame *pObj) // our name
{
    sObjInteractive *pInteractive;

    if (Obj_IsInteractive(pObj)) {
        pInteractive = pObj->pInfo;

        return pInteractive->subType == OBJ_SUBTYPE_OBJECT;
    }

    return FALSE;
}

/*
================
Obj_IsSimpleObject
================
*/
static inline BOOL Obj_IsSimpleObject(sObjGame *pObj) // our name
{
    BOOL bIsObject = Obj_IsObject(pObj);
    sObjObject *pObject;

    if (bIsObject) {
        pObject = ((sObjInteractive *) pObj->pInfo)->pInfo;

        return pObject->variant == OBJ_OBJECT_VARIANT_SIMPLE;
    }

    return FALSE;
}

/*
================
Obj_IsScriptedObject
================
*/
static inline BOOL Obj_IsScriptedObject(sObjGame *pObj) // our name
{
    BOOL bIsObject = Obj_IsObject(pObj);
    sObjObject *pObject;

    if (bIsObject) {
        pObject = ((sObjInteractive *) pObj->pInfo)->pInfo;

        return pObject->variant == OBJ_OBJECT_VARIANT_SCRIPTED;
    }

    return FALSE;
}

/*
================
Obj_IsGun
================
*/
static inline BOOL Obj_IsGun(sObjGame *pObj) // our name
{
    BOOL bIsObject = Obj_IsObject(pObj);
    sObjObject *pObject;

    if (bIsObject) {
        pObject = ((sObjInteractive *) pObj->pInfo)->pInfo;

        return pObject->variant == OBJ_OBJECT_VARIANT_GUN;
    }

    return FALSE;
}

/*
================
Obj_IsProjectile
================
*/
static inline BOOL Obj_IsProjectile(sObjGame *pObj) // our name
{
    BOOL bIsObject = Obj_IsObject(pObj);
    sObjObject *pObject;

    if (bIsObject) {
        pObject = ((sObjInteractive *) pObj->pInfo)->pInfo;

        return pObject->variant == OBJ_OBJECT_VARIANT_PROJECTILE;
    }

    return FALSE;
}

#endif
