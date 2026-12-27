// obj_object.c -- objects that stand or lie in a level: simple and scripted ones, containers, guns, projectiles

#include "common.h"
#include "Core/game/maths/inc/ps2_vecmat.h"
#include "Arden/game/scriptvm/inc/builtin.h"
#include "Arden/game/scriptvm/inc/stackobj.h"
#include "Core/game/maths/inc/maths.h"

static void ObjObjectSimple_Construct(sObjGame *pObj, sObjObjectSimple *pObjObjectSimple);
static void ObjObjectScripted_Construct(sObjGame *pObj, sObjObjectScripted *pObjObjectScripted);
static void ObjObjectContainer_Construct(sObjGame *pObj, sObjObjectContainer *pObjObjectContainer);
static void ObjObjectGun_Construct(sObjGame *pObj, sObjObjectGun *pObjObjectGun);
static void ObjObjectProjectile_Construct(sObjGame *pObj, sObjObjectProjectile *pObjObjectProjectile);
static void ObjObjectSquad_Construct(sObjGame *pObj, sObjSquad *pObjSquad);
static void ObjObjectSimple_Render(sObjGame *pObj);
static void ObjObjectScripted_Render(sObjGame *pObj);
static void ObjObjectContainer_Render(sObjGame *pObj);
static void ObjObjectGun_Render(sObjGame *pObj);
static void ObjObjectProjectile_Render(sObjGame *pObj);
static BOOL ObjObject_Update(sObjGame *pObj);

/*
================
ObjObject_Construct

Prepares an object after loading: the offset of its own data becomes an address, and it gets its full health
================
*/
void ObjObject_Construct(sObjGame *pObj, sObjObject *pObjObject, u8 *pGameObjData)
{
    pObjObject->pInfo = pGameObjData + (u32) pObjObject->pInfo;
    pObjObject->health = pObjObject->startHealth;

    switch (pObjObject->variant) {
    case OBJ_OBJECT_VARIANT_SIMPLE:
        ObjObjectSimple_Construct(pObj, pObjObject->pInfo);
        break;
    case OBJ_OBJECT_VARIANT_SCRIPTED:
        ObjObjectScripted_Construct(pObj, pObjObject->pInfo);
        break;
    case OBJ_OBJECT_VARIANT_CONTAINER:
        ObjObjectContainer_Construct(pObj, pObjObject->pInfo);
        break;
    case OBJ_OBJECT_VARIANT_GUN:
        ObjObjectGun_Construct(pObj, pObjObject->pInfo);
        break;
    case OBJ_OBJECT_VARIANT_HANDWEAPON:
        ObjObjectHandWeapon_Construct(pObj, pObjObject->pInfo);
        break;
    case OBJ_OBJECT_VARIANT_PROJECTILE:
        ObjObjectProjectile_Construct(pObj, pObjObject->pInfo);
        break;
    case OBJ_OBJECT_VARIANT_SQUAD:
        ObjObjectSquad_Construct(pObj, pObjObject->pInfo);
        break;
    }

    Vec3_Copy(&pObjObject->colData.vLastPos, &pObj->pos);
    pObjObject->colData.pObj = pObj;
    pObjObject->bOutsideControl = FALSE;
    Ptl_InitRuntimeLightInfo(&pObjObject->dynobLightInfo);

    ((sObjInteractive *) pObj->pInfo)->pFnUpdate = ObjObject_Update;
}

/*
================
ObjObjectScripted_Create

Makes a new scripted object. Only the types are set
================
*/
void ObjObjectScripted_Create(sObjGame **ppObj)
{
    sObjGame *pGameObj = Mem_Malloc(sizeof(sObjGame), "sObjGame");
    sObjInteractive *pInteractiveObj = Mem_Malloc(sizeof(sObjInteractive), "sObjInteractive");
    sObjObject *pObjectObj = Mem_Malloc(sizeof(sObjObject), "sObjObject");

    pGameObj->type = OBJ_TYPE_INTERACTIVE;
    pInteractiveObj->subType = OBJ_SUBTYPE_OBJECT;
    pObjectObj->variant = OBJ_OBJECT_VARIANT_SCRIPTED;

    pGameObj->pInfo = pInteractiveObj;
    pInteractiveObj->pInfo = pObjectObj;

    *ppObj = pGameObj;
}

/*
================
ObjObjectSimple_Construct
================
*/
static void ObjObjectSimple_Construct(sObjGame *pObj, sObjObjectSimple *pObjObjectSimple)
{
    pObj->pFnRender = ObjObjectSimple_Render;
}

/*
================
ObjObjectScripted_Construct
================
*/
static void ObjObjectScripted_Construct(sObjGame *pObj, sObjObjectScripted *pObjObjectScripted)
{
    pObj->pFnRender = ObjObjectScripted_Render;
}

/*
================
ObjObjectContainer_Construct
================
*/
static void ObjObjectContainer_Construct(sObjGame *pObj, sObjObjectContainer *pObjObjectContainer)
{
    pObj->pFnRender = ObjObjectContainer_Render;
}

/*
================
ObjObjectGun_Construct
================
*/
static void ObjObjectGun_Construct(sObjGame *pObj, sObjObjectGun *pObjObjectGun)
{
    pObj->pFnRender = ObjObjectGun_Render;
}

/*
================
ObjObjectProjectile_Construct
================
*/
static void ObjObjectProjectile_Construct(sObjGame *pObj, sObjObjectProjectile *pObjObjectProjectile)
{
    pObj->pFnRender = ObjObjectProjectile_Render;
}

/*
================
ObjObjectSquad_Construct

Does nothing
================
*/
static void ObjObjectSquad_Construct(sObjGame *pObj, sObjSquad *pObjSquad)
{
}

/*
================
ObjObject_ConstructColisionVolume

Works out the smallest box around all the collision triangles and quads of an object: half its size, and where its middle is
================
*/
void ObjObject_ConstructColisionVolume(sObjGame *pObj)
{
    sObjObject *pObjObject = ((sObjInteractive *) pObj->pInfo)->pInfo;
    s32 i;
    s32 j;
    s32 k;
    sColDynobInfo *pColInfo = pObjObject->pColInfo;
    sColDynobMeshInfo *pColMesh;
    sColTriInfo *pColTriInfo;
    sColQuadInfo *pColQuadInfo;
    s32 kNumMeshes = pColInfo->numMeshes;
    sVec3 vMax = { FLT_MIN, FLT_MIN, FLT_MIN }; // BUG: should be -FLT_MAX. A box that lies on the negative side of an axis reaches to 0
    sVec3 vMin = { FLT_MAX, FLT_MAX, FLT_MAX };

    for (i = 0; i < kNumMeshes; i++) {
        pColMesh = &pColInfo->pColMesh[i];

        pColTriInfo = pColMesh->pColTriInfo;

        for (j = 0; j < (s32) pColMesh->numColTriInfos; j++) {
            sColTri *pColTri = &pColTriInfo[j].colTri;

            for (k = 0; k < 3; k++) {
                sVec3 *pVert = pColTri->v;

                pVert += k;

                if (pVert->x < vMin.x) {
                    vMin.x = pVert->x;
                }
                if (pVert->y < vMin.y) {
                    vMin.y = pVert->y;
                }
                if (pVert->z < vMin.z) {
                    vMin.z = pVert->z;
                }
                if (pVert->x > vMax.x) {
                    vMax.x = pVert->x;
                }
                if (pVert->y > vMax.y) {
                    vMax.y = pVert->y;
                }
                if (pVert->z > vMax.z) {
                    vMax.z = pVert->z;
                }
            }
        }

        pColQuadInfo = pColMesh->pColQuadInfo;

        for (j = 0; j < (s32) pColMesh->numColQuadInfos; j++) {
            sColQuad *pColQuad = &pColQuadInfo[j].colQuad;

            for (k = 0; k < 4; k++) {
                sVec3 *pVert = pColQuad->v;

                pVert += k;

                if (pVert->x < vMin.x) {
                    vMin.x = pVert->x;
                }
                if (pVert->y < vMin.y) {
                    vMin.y = pVert->y;
                }
                if (pVert->z < vMin.z) {
                    vMin.z = pVert->z;
                }
                if (pVert->x > vMax.x) {
                    vMax.x = pVert->x;
                }
                if (pVert->y > vMax.y) {
                    vMax.y = pVert->y;
                }
                if (pVert->z > vMax.z) {
                    vMax.z = pVert->z;
                }
            }
        }
    }

    Vec3_Sub(&pObjObject->collisionVol, &vMax, &vMin);
    Vec3_Scale(&pObjObject->collisionVol, 0.5f);
    Vec3_Add(&pObjObject->collisionVolPos, &pObjObject->collisionVol, &vMin);
}

/*
================
ObjObjectSimple_Render
================
*/
static void ObjObjectSimple_Render(sObjGame *pObj)
{
    sObjObject *pObjObject = ((sObjInteractive *) pObj->pInfo)->pInfo;

    if (!(pObjObject->properties & OBJECT_IS_OFF)) {
        if (pObjObject->dynobOutput.pShapeData) {
            if (!pObjObject->dynobCtrl.pAnim) {
                DynobAnim_OutputStandardFrame(&pObjObject->dynobOutput, &pObjObject->dynobCtrl, &pObj->pos, NULL, &pObj->mat);
            }

            DynobAnim_Render(&pObjObject->dynobOutput, &pObjObject->dynobLightInfo, pObj);
        }
    }
}

/*
================
ObjObjectScripted_Render
================
*/
static void ObjObjectScripted_Render(sObjGame *pObj)
{
    sObjObject *pObjObject = ((sObjInteractive *) pObj->pInfo)->pInfo;

    if (!(pObjObject->properties & OBJECT_IS_OFF)) {
        if (pObjObject->dynobOutput.pShapeData) {
            if (!pObjObject->dynobCtrl.pAnim) {
                DynobAnim_OutputStandardFrame(&pObjObject->dynobOutput, &pObjObject->dynobCtrl, &pObj->pos, NULL, &pObj->mat);
            }

            DynobAnim_Render(&pObjObject->dynobOutput, &pObjObject->dynobLightInfo, pObj);
        }
    }
}

/*
================
ObjObjectContainer_Render
================
*/
static void ObjObjectContainer_Render(sObjGame *pObj)
{
    sObjObject *pObjObject = ((sObjInteractive *) pObj->pInfo)->pInfo;

    if (!(pObjObject->properties & OBJECT_IS_OFF)) {
        if (pObjObject->dynobOutput.pShapeData) {
            if (!pObjObject->dynobCtrl.pAnim) {
                DynobAnim_OutputStandardFrame(&pObjObject->dynobOutput, &pObjObject->dynobCtrl, &pObj->pos, NULL, &pObj->mat);
            }

            DynobAnim_Render(&pObjObject->dynobOutput, &pObjObject->dynobLightInfo, pObj);
        }
    }
}

/*
================
ObjObjectGun_Render

Does nothing: whoever carries the gun draws it
================
*/
static void ObjObjectGun_Render(sObjGame *pObj)
{
}

/*
================
ObjObjectProjectile_Render
================
*/
static void ObjObjectProjectile_Render(sObjGame *pObj)
{
    sObjObject *pObjObject = ((sObjInteractive *) pObj->pInfo)->pInfo;

    if (!(pObjObject->properties & OBJECT_IS_OFF)) {
        if (pObjObject->dynobOutput.pShapeData) {
            if (!pObjObject->dynobCtrl.pAnim) {
                DynobAnim_OutputStandardFrame(&pObjObject->dynobOutput, &pObjObject->dynobCtrl, &pObj->pos, NULL, &pObj->mat);
            }

            DynobAnim_Render(&pObjObject->dynobOutput, &pObjObject->dynobLightInfo, pObj);
        }
    }
}

/*
================
ObjObject_ScriptUpdateDynobAnim

Shows an object's animation at a time. Arguments: the object, and the time in thousandths of a second. Result: how long the whole
animation takes, or 0
================
*/
s32 ObjObject_ScriptUpdateDynobAnim(PtrVirtualMachine pMachine)
{
    sDynobAnimData *pAnimData;
    sObjGame *pCaller = Script_GetGameObjectArg(pMachine, 1);
    s32 time = Script_GetIntegerArg(pMachine, 2); // our name
    s32 ret = 0;
    sObjObject *pObject; // our name
    f32 frame; // our name

    if (pCaller && pCaller->pInfo && pCaller->type == OBJ_TYPE_INTERACTIVE) {
        if (((sObjInteractive *) pCaller->pInfo)->pInfo && ((sObjInteractive *) pCaller->pInfo)->subType == OBJ_SUBTYPE_OBJECT) {
            pObject = ((sObjInteractive *) pCaller->pInfo)->pInfo;

            if (pObject->dynobCtrl.pAnim) {
                frame = time * 0.06f;

                DynobAnim_OutputGameFrame(&pObject->dynobOutput, &pObject->dynobCtrl, frame, &pCaller->pos, NULL, &pCaller->mat);

                // The frames lie behind the head of the animation
                pAnimData = (sDynobAnimData *) ((u8 *) (pObject->dynobCtrl.pAnim + 1)
                        + (pObject->dynobCtrl.pAnim->numFrames - 1) * sizeof(sDynobAnimData));
                ret = pAnimData->frame * 16.7f;
            }
        }
    }

    Script_ReturnInteger(pMachine, ret);

    return 1;
}

/*
================
ObjObject_ResolveCollision

Moves an object from where it was in the last frame to where it is now, as far as nothing is in its way
================
*/
void ObjObject_ResolveCollision(sObjGame *pObj)
{
    sVec3 vNewPos;
    sVec3 vMovement;
    sObjObject *pObjObject = ((sObjInteractive *) pObj->pInfo)->pInfo;

    Vec3_Copy(&vNewPos, &pObj->pos);

    Vec3_Sub(&pObjObject->colData.vVelocity, &pObj->pos, &pObjObject->colData.vLastPos);
    pObjObject->colData.fSpeed = Vec3_LenAcc(&pObjObject->colData.vVelocity);

    Vec3_Copy(&pObj->pos, &pObjObject->colData.vLastPos);
    Vec3_Copy(&pObjObject->colData.vNewPos, &pObjObject->colData.vLastPos);

    Col_UpdateCollisionAABB(&pObjObject->colData, !pObjObject->bOutsideControl);

    Vec3_Copy(&pObj->pos, &pObjObject->colData.vNewPos);

    if (!Vec3_Eq(&vNewPos, &pObj->pos)) {
        Vec3_Sub(&vMovement, &pObj->pos, &vNewPos);
        Vec3_AddEq(&pObjObject->dynobOutput.pos, &vMovement);
    }

    Vec3_Copy(&pObjObject->colData.vLastPos, &pObj->pos);
}

/*
================
ObjObject_Update

An object that is attached to another one follows it. One that nothing else moves collides
================
*/
static BOOL ObjObject_Update(sObjGame *pObj)
{
    sObjObject *pObject = ((sObjInteractive *) pObj->pInfo)->pInfo;

    if (pObject->colData.pAttachment) {
        Col_DynobAttachmentUpdate(&pObject->colData);

        Vec3_Copy(&pObject->dynobOutput.pos, &pObj->pos);
        Mat33_Copy(&pObject->dynobOutput.mat, &pObj->mat);
    }

    if (!pObject->bOutsideControl && pObject->pColInfo && !pObject->dynobCtrl.pAnim) {
        ObjObject_ResolveCollision(pObj);
    }

    return TRUE;
}

/*
================
ObjObjectProjectile_GetFuseTime

Argument: a projectile. Result: the time until it goes off, in thousandths of a second
================
*/
s32 ObjObjectProjectile_GetFuseTime(PtrVirtualMachine pMachine)
{
    sObjObjectProjectile *pProjectile;

    pProjectile = ((sObjObject *) ((sObjInteractive *) Script_GetGameObjectArg(pMachine, 1)->pInfo)->pInfo)->pInfo;

    Script_ReturnInteger(pMachine, Math_FToLTrunc(pProjectile->fuseTime * 1000.0f));

    return 1;
}

/*
================
ObjObjectProjectile_GetDamage

Argument: a projectile. Result: the damage that it does
================
*/
s32 ObjObjectProjectile_GetDamage(struct _sVirtualMachine *pMachine)
{
    sObjObjectProjectile *pProjectile;

    pProjectile = ((sObjObject *) ((sObjInteractive *) Script_GetGameObjectArg(pMachine, 1)->pInfo)->pInfo)->pInfo;

    Script_ReturnInteger(pMachine, pProjectile->damageAmount);

    return 1;
}

/*
================
ObjObjectProjectile_GetRange

Argument: a projectile. Result: how far it reaches
================
*/
s32 ObjObjectProjectile_GetRange(struct _sVirtualMachine *pMachine)
{
    sObjObjectProjectile *pProjectile;

    pProjectile = ((sObjObject *) ((sObjInteractive *) Script_GetGameObjectArg(pMachine, 1)->pInfo)->pInfo)->pInfo;

    Script_ReturnReal(pMachine, pProjectile->fRange);

    return 1;
}

/*
================
OBJ_OBJECT_SIMPLE_CLONE
================
*/
sObjObjectSimple *OBJ_OBJECT_SIMPLE_CLONE(sObjObjectSimple *pObjTemplate, u8 *pMemPtr)
{
    sObjObjectSimple *pClone = (sObjObjectSimple *) pMemPtr; // our name

    memcpy(pClone, pObjTemplate, sizeof(sObjObjectSimple));

    return pClone;
}

/*
================
OBJ_OBJECT_SCRIPTED_CLONE
================
*/
sObjObjectScripted *OBJ_OBJECT_SCRIPTED_CLONE(sObjObjectScripted *pObjTemplate, u8 *pMemPtr)
{
    sObjObjectScripted *pClone = (sObjObjectScripted *) pMemPtr; // our name

    memcpy(pClone, pObjTemplate, sizeof(sObjObjectScripted));

    return pClone;
}

/*
================
OBJ_OBJECT_CONTAINER_CLONE
================
*/
sObjObjectContainer *OBJ_OBJECT_CONTAINER_CLONE(sObjObjectContainer *pObjTemplate, u8 *pMemPtr)
{
    sObjObjectContainer *pClone = (sObjObjectContainer *) pMemPtr; // our name

    memcpy(pClone, pObjTemplate, sizeof(sObjObjectContainer));

    return pClone;
}

/*
================
OBJ_OBJECT_GUN_CLONE
================
*/
sObjObjectGun *OBJ_OBJECT_GUN_CLONE(sObjObjectGun *pObjTemplate, u8 *pMemPtr)
{
    sObjObjectGun *pClone = (sObjObjectGun *) pMemPtr; // our name

    memcpy(pClone, pObjTemplate, sizeof(sObjObjectGun));

    return pClone;
}

/*
================
OBJ_OBJECT_PROJECTILE_CLONE
================
*/
sObjObjectProjectile *OBJ_OBJECT_PROJECTILE_CLONE(sObjObjectProjectile *pObjTemplate, u8 *pMemPtr)
{
    sObjObjectProjectile *pClone = (sObjObjectProjectile *) pMemPtr; // our name

    memcpy(pClone, pObjTemplate, sizeof(sObjObjectProjectile));

    return pClone;
}

/*
================
OBJ_OBJECT_HANDWEAPON_CLONE
================
*/
struct _sObjObjectHandWeapon *OBJ_OBJECT_HANDWEAPON_CLONE(sObjObjectHandWeapon *pObjTemplate, u8 *pMemPtr)
{
    sObjObjectHandWeapon *pClone = (sObjObjectHandWeapon *) pMemPtr;

    memcpy(pClone, pObjTemplate, sizeof(sObjObjectHandWeapon));

    return pClone;
}

/*
================
OBJ_OBJECT_SQUAD_CLONE
================
*/
struct _sObjSquad *OBJ_OBJECT_SQUAD_CLONE(sObjSquad *pObjTemplate, u8 *pMemPtr)
{
    sObjSquad *pClone = (sObjSquad *) pMemPtr;

    memcpy(pClone, pObjTemplate, sizeof(sObjSquad));

    return pClone;
}

/*
================
OBJ_OBJECT_CLONE

Copies an object with what belongs to its kind into the memory at pMemPtr, one behind the other. It has to be large enough. Returns the copy
================
*/
sObjObject *OBJ_OBJECT_CLONE(sObjObject *pObjTemplate, u8 *pMemPtr)
{
    sObjObject *pClone = (sObjObject *) pMemPtr;

    memcpy(pClone, pObjTemplate, sizeof(sObjObject));

    pMemPtr += sizeof(sObjObject);

    switch (pObjTemplate->variant) {
    case OBJ_OBJECT_VARIANT_SIMPLE:
        pClone->pInfo = OBJ_OBJECT_SIMPLE_CLONE(pObjTemplate->pInfo, pMemPtr);
        break;
    case OBJ_OBJECT_VARIANT_SCRIPTED:
        pClone->pInfo = OBJ_OBJECT_SCRIPTED_CLONE(pObjTemplate->pInfo, pMemPtr);
        break;
    case OBJ_OBJECT_VARIANT_CONTAINER:
        pClone->pInfo = OBJ_OBJECT_CONTAINER_CLONE(pObjTemplate->pInfo, pMemPtr);
        break;
    case OBJ_OBJECT_VARIANT_GUN:
        pClone->pInfo = OBJ_OBJECT_GUN_CLONE(pObjTemplate->pInfo, pMemPtr);
        break;
    case OBJ_OBJECT_VARIANT_PROJECTILE:
        pClone->pInfo = OBJ_OBJECT_PROJECTILE_CLONE(pObjTemplate->pInfo, pMemPtr);
        break;
    case OBJ_OBJECT_VARIANT_HANDWEAPON:
        pClone->pInfo = OBJ_OBJECT_HANDWEAPON_CLONE(pObjTemplate->pInfo, pMemPtr);
        break;
    case OBJ_OBJECT_VARIANT_SQUAD:
        pClone->pInfo = OBJ_OBJECT_SQUAD_CLONE(pObjTemplate->pInfo, pMemPtr);
        break;
    }

    return pClone;
}

/*
================
ObjObject_ScriptGetIntegerParameter

Arguments: a scripted object, and the number of one of its parameters. Result: the parameter. Returns 0 if no object is given
================
*/
s32 ObjObject_ScriptGetIntegerParameter(PtrVirtualMachine pMachine)
{
    sObjGame *pObjGame = Script_GetGameObjectArg(pMachine, 1);
    s32 result = Script_GetIntegerArg(pMachine, 2);
    sObjObjectScripted *pObjScript;

    if (!pObjGame) {
        return 0;
    }

    pObjScript = ((sObjObject *) ((sObjInteractive *) pObjGame->pInfo)->pInfo)->pInfo;
    result = pObjScript->params[result];

    Script_ReturnInteger(pMachine, result);

    return 1;
}

/*
================
ObjObject_ScriptGetRealParameter

Like ObjObject_ScriptGetIntegerParameter, with the parameter as a real number
================
*/
s32 ObjObject_ScriptGetRealParameter(PtrVirtualMachine pMachine)
{
    sObjGame *pObjGame = Script_GetGameObjectArg(pMachine, 1);
    s32 index = Script_GetIntegerArg(pMachine, 2); // our name
    f32 result;
    sObjObjectScripted *pObjScript;

    if (!pObjGame) {
        return 0;
    }

    pObjScript = ((sObjObject *) ((sObjInteractive *) pObjGame->pInfo)->pInfo)->pInfo;
    result = pObjScript->params[index];

    Script_ReturnReal(pMachine, result);

    return 1;
}
