// obj_point.h -- points: where something starts, or is of interest

#ifndef OBJ_POINT_H
#define OBJ_POINT_H

#include "Arden/game/GameObj/inc/obj_game.h"

/*
================
Obj_IsPoint
================
*/
static inline BOOL Obj_IsPoint(sObjGame *pObj) // our name
{
    sObjInteractive *pInteractive;

    if (Obj_IsInteractive(pObj)) {
        pInteractive = pObj->pInfo;

        return pInteractive->subType == OBJ_SUBTYPE_POINT;
    }

    return FALSE;
}

/*
================
Obj_IsInterestPoint
================
*/
static inline BOOL Obj_IsInterestPoint(sObjGame *pObj) // our name
{
    BOOL bIsPoint = Obj_IsPoint(pObj);
    sObjPoint *pPoint;

    if (bIsPoint) {
        pPoint = ((sObjInteractive *) pObj->pInfo)->pInfo;

        return pPoint->variant == OBJ_POINT_VARIANT_INTEREST;
    }

    return FALSE;
}

#endif
