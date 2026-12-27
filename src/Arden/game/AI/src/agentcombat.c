// agentcombat.c -- who stands in the line of fire, and the kinds of attack by their names

#include "common.h"
#include "Core/game/maths/inc/ps2_vecmat.h"
#include "Core/game/maths/inc/maths.h"
#include "Arden/game/GameObj/inc/obj_game.h"
#include "Arden/game/GameObj/inc/obj_character.h"

static char *gCombatMoveTypes[] = {
    "none", "jab", "hook", "kick", "jump kick", "power move", "3 hit combo", "2 hit baton combo", "baton attack 1",
    "baton attack 2"
};

/*
================
CombatMove_CheckLineOfFire

Tells whether another character stands between pObj's weapon and pTarget. pObj has to hold something
================
*/
BOOL CombatMove_CheckLineOfFire(sObjGame *pObj, sObjGame *pTarget)
{
    s32 i;
    s32 kiNumActiveObjects = ObjActive_GetNumActiveObj();
    f32 fDistance = 0.0f;
    sObjGame *pTempObj;
    sObjCharacter *pTempCharacter;
    sObjGame *pHandObj;
    sColRay ray;
    sColAABB collisionVol;
    sVec3 target;
    f32 fLength; // our name

    pTempCharacter = ((sObjInteractive *) pObj->pInfo)->pInfo;
    pHandObj = pTempCharacter->pLeftHandObj ? pTempCharacter->pLeftHandObj : pTempCharacter->pRightHandObj;

    Vec3_Add(&target, &pTarget->pos, &((sObjCharacter *) ((sObjInteractive *) pTarget->pInfo)->pInfo)->colData.vColOffset);

    Vec3_Copy(&ray.o, &pHandObj->pos);
    Vec3_Sub(&ray.n, &target, &pHandObj->pos);
    fLength = Vec3_Norm(&ray.n);

    for (i = 0; i < kiNumActiveObjects; i++) {
        pTempObj = ObjActive_GetGameObj(i);

        if (!Obj_IsCharacter(pTempObj)) {
            continue;
        }

        if (pTempObj == pObj || pTempObj == pTarget) {
            continue;
        }

        pTempCharacter = ((sObjInteractive *) pTempObj->pInfo)->pInfo;

        Vec3_Copy(&collisionVol.pos, &pTempObj->pos);
        Vec3_Add(&collisionVol.pos, &collisionVol.pos, &pTempCharacter->colData.vColOffset);
        Vec3_Copy(&collisionVol.h, &pTempCharacter->colData.vColVol);

        if (Col_RayABBIntersect(&ray, &collisionVol, &fDistance)) {
            if (fDistance < fLength) {
                return TRUE;
            }
        }
    }

    return FALSE;
}

/*
================
CombatMove_CheckLineOfFirePosition

The same for a shot from pPos
================
*/
BOOL CombatMove_CheckLineOfFirePosition(sObjGame *pObj, sVec3 *pPos, sObjGame *pTarget)
{
    s32 i;
    s32 kiNumActiveObjects = ObjActive_GetNumActiveObj();
    f32 fDistance = 0.0f;
    sObjGame *pTempObj;
    sObjCharacter *pTempCharacter;
    sColRay ray;
    sColAABB collisionVol;
    sVec3 target;
    f32 fLength; // our name

    Vec3_Add(&target, &pTarget->pos, &((sObjCharacter *) ((sObjInteractive *) pTarget->pInfo)->pInfo)->colData.vColOffset);

    Vec3_Copy(&ray.o, pPos);
    Vec3_Sub(&ray.n, &target, pPos);
    fLength = Vec3_Norm(&ray.n);

    for (i = 0; i < kiNumActiveObjects; i++) {
        pTempObj = ObjActive_GetGameObj(i);

        if (!Obj_IsCharacter(pTempObj)) {
            continue;
        }

        if (pTempObj == pObj || pTempObj == pTarget) {
            continue;
        }

        pTempCharacter = ((sObjInteractive *) pTempObj->pInfo)->pInfo;

        Vec3_Copy(&collisionVol.pos, &pTempObj->pos);
        Vec3_Add(&collisionVol.pos, &collisionVol.pos, &pTempCharacter->colData.vColOffset);
        Vec3_Copy(&collisionVol.h, &pTempCharacter->colData.vColVol);

        if (Col_RayABBIntersect(&ray, &collisionVol, &fDistance)) {
            if (fDistance < fLength) {
                return TRUE;
            }
        }
    }

    return FALSE;
}

/*
================
CombatMove_GetLineOfFireObject

Returns the first character that is found between pObj's weapon and pTarget
================
*/
sObjGame *CombatMove_GetLineOfFireObject(sObjGame *pObj, sObjGame *pTarget)
{
    s32 i;
    s32 kiNumActiveObjects = ObjActive_GetNumActiveObj();
    f32 fDistance = 0.0f;
    sObjGame *pTempObj = NULL;
    sObjGame *pHandObj;
    sObjCharacter *pTempCharacter;
    sColRay ray;
    sColAABB collisionVol;
    sVec3 target;
    f32 fLength; // our name

    pTempCharacter = ((sObjInteractive *) pObj->pInfo)->pInfo;
    pHandObj = pTempCharacter->pLeftHandObj ? pTempCharacter->pLeftHandObj : pTempCharacter->pRightHandObj;

    Vec3_Add(&target, &pTarget->pos, &((sObjCharacter *) ((sObjInteractive *) pTarget->pInfo)->pInfo)->colData.vColOffset);

    Vec3_Copy(&ray.o, &pHandObj->pos);
    Vec3_Sub(&ray.n, &target, &pHandObj->pos);
    fLength = Vec3_Norm(&ray.n);

    for (i = 0; i < kiNumActiveObjects; i++) {
        pTempObj = ObjActive_GetGameObj(i);

        if (!Obj_IsCharacter(pTempObj)) {
            continue;
        }

        if (pTempObj == pObj || pTempObj == pTarget) {
            continue;
        }

        pTempCharacter = ((sObjInteractive *) pTempObj->pInfo)->pInfo;

        Vec3_Copy(&collisionVol.pos, &pTempObj->pos);
        Vec3_Add(&collisionVol.pos, &collisionVol.pos, &pTempCharacter->colData.vColOffset);
        Vec3_Copy(&collisionVol.h, &pTempCharacter->colData.vColVol);

        if (Col_RayABBIntersect(&ray, &collisionVol, &fDistance)) {
            if (fDistance < fLength) {
                return pTempObj;
            }
        }
    }

    // BUG: with nobody in the way this is the last object of the level that was looked at, not NULL
    return pTempObj;
}

/*
================
CombatMove_GetMoveType
================
*/
ECombatMoveType CombatMove_GetMoveType(char *pCombatMove)
{
    ECombatMoveType eMove;

    for (eMove = COMBAT_MOVE_TYPE_NONE; eMove < COMBAT_MOVE_TYPE_MAX_TYPES; eMove++) {
        if (strcmp(pCombatMove, gCombatMoveTypes[eMove]) == 0) {
            return eMove;
        }
    }

    return COMBAT_MOVE_TYPE_NONE;
}
