// obj_scriptcamera.c -- what the scripts of the surveillance cameras can call

#include "common.h"
#include "Arden/game/scriptvm/inc/builtin.h"
#include "Arden/game/scriptvm/inc/stackobj.h"
#include "Core/game/maths/inc/ps2_vecmat.h"
#include "Core/game/maths/inc/maths.h"
#include "Core/game/maths/inc/ps2_qtn.h"
#include "Core/game/maths/inc/mathtrig.h"
#include "Arden/game/GameObj/inc/obj_characterplayer.h"
#include "Arden/game/GameObj/inc/obj_game.h"
#include "Arden/game/GameObj/inc/obj_character.h"

static sObjGame *ObjSimpleCamera_PickClosestObject(sObjGame *pObjGame, sVec3 *pSrc, sVec3 *pDst);

/*
================
ObjSimpleCamera_ScriptSetInitialPosition

Script: SetInitialPosition(object, x, y, z). Puts a camera somewhere, and makes that its start
================
*/
s32 ObjSimpleCamera_ScriptSetInitialPosition(PtrVirtualMachine pMachine)
{
    sObjGame *pObj = Script_GetGameObjectArg(pMachine, 1);
    sObjInteractive *pInteractive = pObj->pInfo;

    pObj->pos.x = Script_GetRealArg(pMachine, 2);
    pObj->pos.y = Script_GetRealArg(pMachine, 3);
    pObj->pos.z = Script_GetRealArg(pMachine, 4);

    Vec3_Copy(&pInteractive->startPos, &pObj->pos);

    return 0;
}

/*
================
ObjSimpleCamera_ScriptSetInitialOrientation

Script: SetInitialOrientation(object, x, y, z). Turns a camera towards a place, and makes that the way it faces at the start
================
*/
s32 ObjSimpleCamera_ScriptSetInitialOrientation(PtrVirtualMachine pMachine)
{
    sObjGame *pObj = Script_GetGameObjectArg(pMachine, 1);
    f32 x = Script_GetRealArg(pMachine, 2);
    f32 y = Script_GetRealArg(pMachine, 3);
    f32 z = Script_GetRealArg(pMachine, 4);         // our name
    sObjInteractive *pInteractive = pObj->pInfo;    // our name
    sVec3 aim = { x, y, z };
    sVec3 up = { 0.0f, 1.0f, 0.0f };

    Mat33_SetLookAt(&pObj->mat, &pObj->pos, &aim, &up);
    Qtn_FromMat(&pObj->qtn, &pObj->mat);
    Mat33_Copy(&pInteractive->startMat, &pObj->mat);

    return 0;
}

/*
================
ObjSimpleCamera_ScriptCheckTarget

Script: CheckTarget(camera, character, angle, range). Returns whether a camera sees a character: near enough, inside the angle to each side,
and with nothing in between
================
*/
s32 ObjSimpleCamera_ScriptCheckTarget(PtrVirtualMachine pMachine)
{
    sObjGame *pObj1 = Script_GetGameObjectArg(pMachine, 1);
    sObjGame *pObj2 = Script_GetGameObjectArg(pMachine, 2);
    f32 fFov = Script_GetRealArg(pMachine, 3);
    f32 fRange = Script_GetRealArg(pMachine, 4); // our name
    sObjCharacter *pPlayer = ((sObjInteractive *) pObj2->pInfo)->pInfo;
    f32 fCosFov = Math_Cos((tAngle) (fFov * (65536.0 / 360.0))); // our name
    f32 fDistance;
    sVec3 cameraVec = { 0.0f, 0.0f, 1.0f };
    sVec3 vec1;
    sVec3 target;
    BOOL bLOS = FALSE;
    s32 iObjectTablePos = ObjActive_GetTablePosition(pObj1);
    s32 iTargetTablePos = ObjActive_GetTablePosition(pObj2); // our name
    PtrObjActiveObjTable pTableInfo;

    Vec3_MulMat(&vec1, &cameraVec, &pObj1->mat);

    pTableInfo = ObjActive_GetObjInfo(iTargetTablePos, iObjectTablePos);
    fDistance = pTableInfo->fDistance;

    if (Vec3_Dot(&pTableInfo->dirNormal, &vec1) > fCosFov && fDistance <= fRange) {
        Vec3_Copy(&target, pPlayer->apvJointPos[1]);

        bLOS = !Col_LineOfSightBlocked(pObj1->pCell, &pObj1->pos, &target);

        if (bLOS) {
            bLOS = ObjSimpleCamera_PickClosestObject(pObj1, &pObj1->pos, &target) == pObj2;
        }
    }

    Script_ReturnInteger(pMachine, bLOS);

    return 1;
}

/*
================
ObjSimpleCamera_ScriptSetTarget

Script: SetTarget(camera, object). Turns a camera a little towards an object
================
*/
s32 ObjSimpleCamera_ScriptSetTarget(PtrVirtualMachine pMachine)
{
    sObjGame *pObj1 = Script_GetGameObjectArg(pMachine, 1);
    sObjGame *pObj2 = Script_GetGameObjectArg(pMachine, 2); // our name

    Obj_PointAt(pObj1, &pObj2->pos, 0.1f);

    return 0;
}

/*
================
ObjSimpleCamera_ScriptGetOrientation

Script: GetOrientation(object). Returns the cosine of the angle between the way an object faces and the z axis, seen from above
================
*/
s32 ObjSimpleCamera_ScriptGetOrientation(PtrVirtualMachine pMachine)
{
    sObjGame *pObj = Script_GetGameObjectArg(pMachine, 1); // our name
    sVec3 zaxis = { 0.0f, 0.0f, 1.0f };
    sVec3 camera = { pObj->mat.Zx, 0.0f, pObj->mat.Zz };

    Vec3_Normalise(&camera);

    Script_ReturnReal(pMachine, Vec3_Dot(&camera, &zaxis));

    return 1;
}

/*
================
ObjSimpleCamera_ScriptSetRotationY

Script: SetRotationY(camera, angle). Turns a camera a tenth of the way towards an angle, in degrees, that is counted from the way it
faced at the start
================
*/
s32 ObjSimpleCamera_ScriptSetRotationY(PtrVirtualMachine pMachine)
{
    sObjGame *pObj = Script_GetGameObjectArg(pMachine, 1);
    f32 fAngle = Script_GetRealArg(pMachine, 2);
    sObjInteractive *pInteractive = pObj->pInfo;
    tAngle rot;
    sMat33 mat1;
    sMat33 mat2;
    sQtn desiredDirQtn;
    sQtn newDirQtn;

    if (fAngle >= 0.0f) {
        rot = DEG2ANGLE_65536(fAngle);
    } else {
        rot = DEG2ANGLE_65536(fAngle + 360.0f);
    }

    Mat33_SetIdentity(&mat1);
    Mat33_SetRotY(&mat1, rot);
    Mat33_Mul(&mat2, &pInteractive->startMat, &mat1);
    Qtn_FromMat(&desiredDirQtn, &mat2);

    Qtn_Slerp(&newDirQtn, &pObj->qtn, &desiredDirQtn, 0.1f);
    Qtn_Copy(&pObj->qtn, &newDirQtn);
    Qtn_ToMat(&pObj->mat, &pObj->qtn);

    return 0;
}

/*
================
ObjSimpleCamera_ScriptGetLimit

Script: GetLimit(start, angle). Returns the cosine of an angle in degrees, added to a start value
================
*/
s32 ObjSimpleCamera_ScriptGetLimit(PtrVirtualMachine pMachine)
{
    f32 fStartPos = Script_GetRealArg(pMachine, 1);
    f32 fDegrees = Script_GetRealArg(pMachine, 2); // our name
    f32 fAngle = 0.0f;
    tAngle rot = DEG2ANGLE_65536(fDegrees); // our name
    sVec3 zAxis = { 0.0f, 0.0f, 1.0f };
    sVec3 tempVec = { 0.0f, 0.0f, 0.0f };
    sMat33 tempMat;

    Mat33_SetIdentity(&tempMat);
    Mat33_SetRotY(&tempMat, rot);
    Vec3_MulMat(&tempVec, &zAxis, &tempMat);

    fAngle = Vec3_Dot(&tempVec, &zAxis);
    fAngle += fStartPos;

    Script_ReturnReal(pMachine, fAngle);

    return 1;
}

/*
================
ObjSimpleCamera_ScriptCheckLimits

Script: CheckLimits(camera, angle, lower, upper). Returns whether the cosine of an angle in degrees is outside the two limits
================
*/
s32 ObjSimpleCamera_ScriptCheckLimits(PtrVirtualMachine pMachine)
{
    f32 fAngle = Script_GetRealArg(pMachine, 2);
    f32 fLowerLimit = Script_GetRealArg(pMachine, 3);
    f32 fUpperLimit = Script_GetRealArg(pMachine, 4); // our name
    sVec3 zaxis = { 0.0f, 0.0f, 1.0f };
    sVec3 tempVec = { 0.0f, 0.0f, 0.0f };
    sMat33 tempMat;
    BOOL bLimitReached = FALSE;

    Mat33_SetIdentity(&tempMat);
    Mat33_SetRotY(&tempMat, DEG2ANGLE_65536(fAngle));
    Vec3_MulMat(&tempVec, &zaxis, &tempMat);

    fAngle = Vec3_Dot(&tempVec, &zaxis);

    if (fAngle < fLowerLimit || fAngle > fUpperLimit) {
        bLimitReached = TRUE;
    }

    Script_ReturnInteger(pMachine, bLimitReached);

    return 1;
}

/*
================
ObjSimpleCamera_Draw

Draws a camera as two boxes, the body and the lens, and an arrow to where it looks
================
*/
void ObjSimpleCamera_Draw(sObjGame *pObj)
{
    sVec3 pos1;
    sVec3 pos2;
    sVec3 pos3;
    f32 width1 = 50.0f; // our name
    f32 height1 = 16.0f;
    f32 length1 = 16.0f; // our name
    f32 width2 = 8.0f;
    f32 height2 = 8.0f; // our name
    f32 length2 = 8.0f; // our name
    sRdrRGBA cyan = { 0, 255, 255, 255 };
    sRdrRGBA yellow = { 255, 255, 0, 255 };

    pos1.x = 0.0f;
    pos1.y = 0.0f;
    pos1.z = (width1 + width2) * 0.5f;

    Vec3_MulMat(&pos2, &pos1, &pObj->mat);
    Vec3_Add(&pos3, &pos2, &pObj->pos);

    Dbg_DrawBoxCentred(&pObj->pos, &pObj->mat, width1, length1, height1, &cyan);
    Dbg_DrawBoxCentred(&pos3, &pObj->mat, width2, length2, height2, &cyan);
    Dbg_DrawArrow(&pObj->pos, &pObj->mat, 75.0f, &yellow, 5);
}

/*
================
Sound_ScriptPlaySound

Script: PlaySound(sound). Plays a sound unless it is playing already. A number below 0 stops the sound of that number
================
*/
s32 Sound_ScriptPlaySound(PtrVirtualMachine pMachine)
{
    s32 nSound = Script_GetIntegerArg(pMachine, 1); // our name

    if (nSound < 0) {
        Snd_RemoveSampleIDSources(-nSound);

        return 0;
    }

    if (!Snd_IsSampleIDPlaying(nSound)) {
        Snd_AddSource(gSampleID[nSound]);
    }

    return 0;
}

/*
================
ObjCamera_ScriptGetPlayerDistance

Script: GetPlayerDistance(). Returns the square of the distance to the nearest player
================
*/
s32 ObjCamera_ScriptGetPlayerDistance(PtrVirtualMachine pMachine)
{
    sObjGame *pClosest = NULL;
    f32 fDistance1 = 0.0f; // guess: the 0. The debug info shows only that it has a start value
    f32 fDistance2 = FLT_MAX;
    sVec3 diff;
    sObjActive *pObjActive;

    pObjActive = ObjActive_GetObjGameActiveList()->interactive.character.all.pHead;

    while (pObjActive) {
        if (!Obj_IsCharacterPlayer(pObjActive->pObj)) {
            pObjActive = pObjActive->pNext;
            continue;
        }

        // BUG: pClosest is still NULL at the first player, so the distance is measured from whatever lies there in memory
        Vec3_Sub(&diff, &pClosest->pos, &pObjActive->pObj->pos);
        fDistance1 = Vec3_LenSquared(&diff);

        if (fDistance1 < fDistance2) {
            fDistance2 = fDistance1;
            pClosest = pObjActive->pObj;
        }

        pObjActive = pObjActive->pNext;
    }

    Script_ReturnReal(pMachine, fDistance2);

    return 1;
}

/*
================
ObjSimpleCamera_PickClosestObject

Returns the first object on the way between two places, apart from pObjGame
================
*/
static sObjGame *ObjSimpleCamera_PickClosestObject(sObjGame *pObjGame, sVec3 *pSrc, sVec3 *pDst)
{
    return Obj_PickClosestObject(pObjGame, pSrc, pDst);
}
