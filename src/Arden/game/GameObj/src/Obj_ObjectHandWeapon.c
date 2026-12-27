// Obj_ObjectHandWeapon.c -- weapons to hit with

#include "common.h"
#include "Core/game/maths/inc/ps2_vecmat.h"

static void ObjObjectHandWeapon_Render(sObjGame *pObj);

/*
================
ObjObjectHandWeapon_Construct
================
*/
void ObjObjectHandWeapon_Construct(sObjGame *pObj, sObjObjectHandWeapon *pObjObjectHandWeapon)
{
    pObj->pFnRender = ObjObjectHandWeapon_Render;
}

/*
================
ObjObjectHandWeapon_Create

Makes a new hand weapon. Only the types are set: ObjObjectHandWeapon_Init has to follow
================
*/
void ObjObjectHandWeapon_Create(sObjGame **ppObj)
{
    sObjGame *pGameObj = Mem_Malloc(sizeof(sObjGame), "sObjGame");
    sObjInteractive *pInteractiveObj = Mem_Malloc(sizeof(sObjInteractive), "sObjInteractive");
    sObjObject *pObjectObj = Mem_Malloc(sizeof(sObjObject), "sObjObject");
    sObjObjectHandWeapon *pHandWeaponObj = Mem_Malloc(sizeof(sObjObjectHandWeapon), "ObjObjectHandWeapon"); // our name

    pGameObj->pInfo = pInteractiveObj;
    pInteractiveObj->pInfo = pObjectObj;
    pObjectObj->pInfo = pHandWeaponObj;

    pGameObj->type = OBJ_TYPE_INTERACTIVE;
    pInteractiveObj->subType = OBJ_SUBTYPE_OBJECT;
    pObjectObj->variant = OBJ_OBJECT_VARIANT_HANDWEAPON;

    *ppObj = pGameObj;
}

/*
================
ObjObjectHandWeapon_Init

fMin and fMax are where on its y axis the part of the weapon that hits begins and ends
================
*/
void ObjObjectHandWeapon_Init(sObjGame *pObj, sRdrSkin *pSkin, sAnimSkel *pSkel, f32 fMin, f32 fMax)
{
    sObjObjectHandWeapon *pHandWeapon = ((sObjObject *) ((sObjInteractive *) pObj->pInfo)->pInfo)->pInfo;

    pHandWeapon->pSkel = pSkel;
    pHandWeapon->pSkin = (struct _sRdrSkin *) pSkin;
    pHandWeapon->animOut.numNodes = 1;

    Vec3_Set(&pHandWeapon->vCollisionMinOffset, 0.0f, fMin, 0.0f);
    Vec3_Set(&pHandWeapon->vCollisionMaxOffset, 0.0f, fMax, 0.0f);
}

/*
================
ObjObjectHandWeapon_Draw

Draws the line that hits, for the developers
================
*/
void ObjObjectHandWeapon_Draw(sObjGame *pObj)
{
    sObjObjectHandWeapon *pHandWeapon = ((sObjObject *) ((sObjInteractive *) pObj->pInfo)->pInfo)->pInfo;

    {
        sVec3 vLength;
        sRdrRGBA red;

        red.a = 16;
        red.r = 255;
        red.g = 0;
        red.b = 0;

        Vec3_Sub(&vLength, &pHandWeapon->vCollisionMaxPos, &pHandWeapon->vCollisionMinPos);
        Dbg_DrawVector(&pHandWeapon->vCollisionMinPos, &vLength, &red);
    }
}

/*
================
ObjObjectHandWeapon_Update

Works out where the part of the weapon that hits is now, and for a weapon with a skin the position of its only bone
================
*/
void ObjObjectHandWeapon_Update(sObjGame *pObj)
{
    sObjObjectHandWeapon *pHandWeapon = ((sObjObject *) ((sObjInteractive *) pObj->pInfo)->pInfo)->pInfo;

    if (pHandWeapon->pSkin) {
        Vec3_Copy(&pHandWeapon->animOut.aPos[0], &pObj->pos);
        Mat33_Mul(&pHandWeapon->animOut.aMat[0], &pHandWeapon->pSkel->aNode[0].mat, &pObj->mat);

        Vec3_MulMat(&pHandWeapon->vCollisionMinPos, &pHandWeapon->vCollisionMinOffset, &pHandWeapon->animOut.aMat[0]);
        Vec3_AddEq(&pHandWeapon->vCollisionMinPos, &pHandWeapon->animOut.aPos[0]);

        Vec3_MulMat(&pHandWeapon->vCollisionMaxPos, &pHandWeapon->vCollisionMaxOffset, &pHandWeapon->animOut.aMat[0]);
        Vec3_AddEq(&pHandWeapon->vCollisionMaxPos, &pHandWeapon->animOut.aPos[0]);
    } else {
        Vec3_MulMat(&pHandWeapon->vCollisionMinPos, &pHandWeapon->vCollisionMinOffset, &pObj->mat);
        Vec3_AddEq(&pHandWeapon->vCollisionMinPos, &pObj->pos);

        Vec3_MulMat(&pHandWeapon->vCollisionMaxPos, &pHandWeapon->vCollisionMaxOffset, &pObj->mat);
        Vec3_AddEq(&pHandWeapon->vCollisionMaxPos, &pObj->pos);
    }
}

/*
================
ObjObjectHandWeapon_Render
================
*/
static void ObjObjectHandWeapon_Render(sObjGame *pObj)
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
