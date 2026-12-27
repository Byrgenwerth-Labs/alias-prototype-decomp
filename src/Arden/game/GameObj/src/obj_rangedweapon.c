// obj_rangedweapon.c -- rifles, pistols and flame throwers in the hands of characters

#include "common.h"
#include "Core/game/maths/inc/ps2_vecmat.h"
#include "Core/game/maths/inc/ps2_qtn.h"
#include "Core/game/maths/inc/maths.h"

static BOOL ObjRangedWeapon_Update(sObjGame *pObj);
static void ObjRangedWeapon_SetRifleAttributes(sObjRangedWeapon *pRifle);
static void ObjRangedWeapon_SetPistolAttributes(sObjRangedWeapon *pPistol);
static void ObjRangedWeapon_SetFlamerAttributes(sObjRangedWeapon *pFlamer);

sObjGame gRangedRifle;
sObjGame gRangedPistol;
sObjGame gRangedFlamer;

/*
================
ObjRangedWeapon_Create

Makes a new ranged weapon. Only the types are set: ObjRangedWeapon_Init has to follow
================
*/
void ObjRangedWeapon_Create(sObjGame **ppObj)
{
    sObjGame *pGame = Mem_Malloc(sizeof(sObjGame), "sObjGame");
    sObjInteractive *pInteractive = Mem_Malloc(sizeof(sObjInteractive), "sObjInteractive");
    sObjObject *pObject = Mem_Malloc(sizeof(sObjObject), "sObjObject");
    sObjRangedWeapon *pRangedWeapon = Mem_Malloc(sizeof(sObjRangedWeapon), "sObjRangedWeapon"); // our name

    pGame->pInfo = pInteractive;
    pInteractive->pInfo = pObject;
    pObject->pInfo = pRangedWeapon;

    pGame->type = OBJ_TYPE_INTERACTIVE;
    pInteractive->subType = OBJ_SUBTYPE_OBJECT;
    pObject->variant = OBJ_OBJECT_VARIANT_GUN;

    *ppObj = pGame;
}

/*
================
ObjRangedWeapon_Delete
================
*/
void ObjRangedWeapon_Delete(sObjGame **ppObj)
{
    sObjGame *pGame = *ppObj;
    sObjInteractive *pInteractive = pGame->pInfo;
    sObjObject *pObject = pInteractive->pInfo;

    Mem_Free(pObject->pInfo);
    Mem_Free(pObject);
    Mem_Free(pInteractive);
    Mem_Free(pGame);
}

/*
================
ObjRangedWeapon_Init

Gives a new weapon to the character pHolder, loaded and ready to fire
================
*/
void ObjRangedWeapon_Init(sObjGame *pObj, ERangedWeaponType eType, sObjGame *pHolder)
{
    sObjRangedWeapon *pRangedWeapon = ((sObjObject *) ((sObjInteractive *) pObj->pInfo)->pInfo)->pInfo;
    sObjInteractive *pInteractive = pObj->pInfo; // our name

    if (eType == RANGED_WEAPON_TYPE_RIFLE) {
        ObjRangedWeapon_SetRifleAttributes(pRangedWeapon);
    } else if (eType == RANGED_WEAPON_TYPE_PISTOL) {
        ObjRangedWeapon_SetPistolAttributes(pRangedWeapon);
    } else if (eType == RANGED_WEAPON_TYPE_FLAMER) {
        ObjRangedWeapon_SetFlamerAttributes(pRangedWeapon);
    }

    pRangedWeapon->pHolder = pHolder;
    pRangedWeapon->pSound = NULL;
    pRangedWeapon->bFiring = FALSE;
    pRangedWeapon->bCanFire = TRUE;
    pRangedWeapon->bReloaded = TRUE;
    pRangedWeapon->bFire = FALSE;
    pRangedWeapon->bLoaded = TRUE;
    pRangedWeapon->iReloadTimer = 0;
    pRangedWeapon->iFiringTimer = 0;
    pRangedWeapon->iLengthTimer = 0;
    pRangedWeapon->fAccuracy = 0.1f;

    pInteractive->pFnUpdate = ObjRangedWeapon_Update;
}

/*
================
ObjRangedWeapon_Draw

Draws the weapon for the developers: a red box, and while it fires a line as long as it reaches
================
*/
void ObjRangedWeapon_Draw(sObjGame *pObj)
{
    sObjRangedWeapon *pRangedWeapon = ((sObjObject *) ((sObjInteractive *) pObj->pInfo)->pInfo)->pInfo;
    f32 height1 = 5.0f;
    sRdrRGBA red = { 255, 0, 0, 255 };

    Dbg_DrawBoxCentred(&pObj->pos, &pObj->mat, 30.0f, 5.0f, height1, &red);

    if (pRangedWeapon->bFire) {
        sVec3 tempVec = { 0.0f, 0.0f, pRangedWeapon->fRange };
        sVec3 hitPoint = { 0.0f, 0.0f, 0.0f };

        Vec3_MulMat(&hitPoint, &tempVec, &pObj->mat);
        Dbg_DrawVector(&pObj->pos, &hitPoint, &red);
    }
}

/*
================
ObjRangedWeapon_Fire

Uses up one round. A weapon without a rate of fire goes on for its length of fire, and is empty afterwards
================
*/
void ObjRangedWeapon_Fire(sObjGame *pObj)
{
    sObjRangedWeapon *pRangedWeapon = ((sObjObject *) ((sObjInteractive *) pObj->pInfo)->pInfo)->pInfo;

    if (pRangedWeapon->iRateOfFire >= 0) {
        pRangedWeapon->bLoaded = FALSE;
        pRangedWeapon->iNumRounds--;
    } else {
        Obj_SetTimer(&pRangedWeapon->iLengthTimer);
        pRangedWeapon->bLoaded = !Obj_UpdateTimer(&pRangedWeapon->iLengthTimer, pRangedWeapon->iLengthOfFire);

        if (!pRangedWeapon->bLoaded) {
            pRangedWeapon->iNumRounds = 0;
        }
    }

    pRangedWeapon->bReloaded = pRangedWeapon->iNumRounds != 0;
}

/*
================
ObjRangedWeapon_Reload

Fills an empty weapon again when its reload time is over
================
*/
void ObjRangedWeapon_Reload(sObjGame *pObj)
{
    sObjRangedWeapon *pRangedWeapon = ((sObjObject *) ((sObjInteractive *) pObj->pInfo)->pInfo)->pInfo;
    u32 iReloadTime = pRangedWeapon->iReloadTime;

    if (!pRangedWeapon->bReloaded) {
        Obj_SetTimer(&pRangedWeapon->iReloadTimer);
        pRangedWeapon->bReloaded = Obj_UpdateTimer(&pRangedWeapon->iReloadTimer, iReloadTime);

        if (pRangedWeapon->bReloaded) {
            pRangedWeapon->iNumRounds = pRangedWeapon->iMaxNumRounds;
        }
    }
}

/*
================
ObjRangedWeapon_Load

Makes the next round ready
================
*/
void ObjRangedWeapon_Load(sObjGame *pObj)
{
    sObjRangedWeapon *pRangedWeapon = ((sObjObject *) ((sObjInteractive *) pObj->pInfo)->pInfo)->pInfo;

    // guess: iRateOfFire was meant. The rifle and the pistol have no length of fire, so that they stay unloaded after their first shot
    if (pRangedWeapon->bReloaded && pRangedWeapon->iLengthOfFire >= 0 && !pRangedWeapon->bLoaded) {
        Obj_SetTimer(&pRangedWeapon->iFiringTimer);
        pRangedWeapon->bLoaded = Obj_UpdateTimer(&pRangedWeapon->iFiringTimer, pRangedWeapon->iRateOfFire);
    }
}

/*
================
ObjRangedWeapon_SetTarget

The weapon keeps the pointer: the position has to stay where it is
================
*/
void ObjRangedWeapon_SetTarget(sObjGame *pObj, sVec3 *pTarget)
{
    sObjRangedWeapon *pRangedWeapon = ((sObjObject *) ((sObjInteractive *) pObj->pInfo)->pInfo)->pInfo;

    pRangedWeapon->pTarget = pTarget;
}

/*
================
ObjRangedWeapon_CanFire

Points the weapon at its target. Returns whether it is loaded, is being fired, and pPos is in its range
================
*/
BOOL ObjRangedWeapon_CanFire(sObjGame *pObj, sVec3 *pPos)
{
    sObjRangedWeapon *pRangedWeapon = ((sObjObject *) ((sObjInteractive *) pObj->pInfo)->pInfo)->pInfo;
    sVec3 targetVec = { 0.0f, 0.0f, 0.0f };

    Vec3_Sub(&targetVec, pPos, &pObj->pos);
    pRangedWeapon->bCanFire = Vec3_LenSquared(&targetVec) <= pRangedWeapon->fRangeSquared;

    Obj_PointAt(pObj, pRangedWeapon->pTarget, pRangedWeapon->fAccuracy);

    return pRangedWeapon->bCanFire && pRangedWeapon->bLoaded && pRangedWeapon->bFiring;
}

/*
================
ObjRangedWeapon_SetPosition
================
*/
void ObjRangedWeapon_SetPosition(sObjGame *pObj, sVec3 *pNewPos)
{
    Vec3_Copy(&pObj->pos, pNewPos);
}

/*
================
ObjRangedWeapon_SetOrientation

Turns the weapon a little further into the direction of the hand that holds it
================
*/
void ObjRangedWeapon_SetOrientation(sObjGame *pObj)
{
    sObjRangedWeapon *pRangedWeapon = ((sObjObject *) ((sObjInteractive *) pObj->pInfo)->pInfo)->pInfo;
    sObjCharacter *pCharacter;
    s32 iHand = CHARACTER_LIMB_RHAND;
    sQtn desiredDirQtn;
    sQtn newDirQtn;

    if (pRangedWeapon->pHolder) {
        pCharacter = ((sObjInteractive *) pRangedWeapon->pHolder->pInfo)->pInfo;

        if (pCharacter->pRightHandObj != pObj) {
            iHand = CHARACTER_LIMB_LHAND;
        }

        Qtn_FromMat(&desiredDirQtn, pCharacter->apmatJointRot[iHand]);
        Qtn_Slerp(&newDirQtn, &pObj->qtn, &desiredDirQtn, 0.1f);
        Qtn_Copy(&pObj->qtn, &newDirQtn);
        Qtn_ToMat(&pObj->mat, &pObj->qtn);
    }
}

/*
================
ObjRangedWeapon_IsWeaponType
================
*/
BOOL ObjRangedWeapon_IsWeaponType(sObjGame *pObj, ERangedWeaponType eType)
{
    sObjRangedWeapon *pRangedWeapon = ((sObjObject *) ((sObjInteractive *) pObj->pInfo)->pInfo)->pInfo;

    return pRangedWeapon->eType == eType;
}

/*
================
ObjRangedWeapon_IsWeaponAction
================
*/
BOOL ObjRangedWeapon_IsWeaponAction(sObjGame *pObj, ERangedWeaponAction eAction)
{
    sObjRangedWeapon *pRangedWeapon = ((sObjObject *) ((sObjInteractive *) pObj->pInfo)->pInfo)->pInfo;

    return pRangedWeapon->eAction == eAction;
}

/*
================
ObjRangedWeapon_Update

Always returns FALSE
================
*/
static BOOL ObjRangedWeapon_Update(sObjGame *pObj)
{
    sObjRangedWeapon *pRangedWeapon = ((sObjObject *) ((sObjInteractive *) pObj->pInfo)->pInfo)->pInfo;

    if (pRangedWeapon->pHolder) {
        ObjRangedWeapon_Reload(pObj);
        ObjRangedWeapon_Load(pObj);

        pRangedWeapon->bFire = ObjRangedWeapon_CanFire(pObj, pRangedWeapon->pTarget);

        if (pRangedWeapon->bFire) {
            ObjRangedWeapon_Fire(pObj);
        }
    }

    return FALSE;
}

/*
================
ObjRangedWeapon_SetRifleAttributes
================
*/
static void ObjRangedWeapon_SetRifleAttributes(sObjRangedWeapon *pRifle)
{
    pRifle->iMaxNumRounds = 30;
    pRifle->iNumRounds = 30;
    pRifle->iReloadTime = 2000;
    pRifle->iRateOfFire = 50;
    pRifle->iLengthOfFire = -1;
    pRifle->fRange = 500.0f;
    pRifle->fRangeSquared = Math_Sqr(pRifle->fRange);
}

/*
================
ObjRangedWeapon_SetPistolAttributes
================
*/
static void ObjRangedWeapon_SetPistolAttributes(sObjRangedWeapon *pPistol)
{
    pPistol->iMaxNumRounds = 15;
    pPistol->iNumRounds = 15;
    pPistol->iReloadTime = 3000;
    pPistol->iRateOfFire = 500;
    pPistol->iLengthOfFire = -1;
    pPistol->fRange = 300.0f;
    pPistol->fRangeSquared = Math_Sqr(pPistol->fRange);
}

/*
================
ObjRangedWeapon_SetFlamerAttributes
================
*/
static void ObjRangedWeapon_SetFlamerAttributes(sObjRangedWeapon *pFlamer)
{
    pFlamer->iMaxNumRounds = 10;
    pFlamer->iNumRounds = 10;
    pFlamer->iReloadTime = 5000;
    pFlamer->iRateOfFire = -1;
    pFlamer->iLengthOfFire = 3000;
    pFlamer->fRange = 400.0f;
    pFlamer->fRangeSquared = Math_Sqr(pFlamer->fRange);
}
