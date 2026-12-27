// obj_character.c -- what the player and all other characters do alike: animations and what they hit, turning, holding and carrying things

#include "common.h"
#include "Core/game/maths/inc/ps2_vecmat.h"
#include "Core/game/maths/inc/ps2_qtn.h"
#include "Core/game/maths/inc/maths.h"
#include "Arden/game/GameObj/inc/obj_character.h"
#include "Arden/game/GameObj/inc/obj_game.h"
#include "Arden/game/GameObj/inc/obj_characternpc.h"
#include "Core/game/anim/inc/anim_animset.h"
#include "Core/game/maths/inc/mathtrig.h"
#include "Core/game/anim/inc/anim.h"
#include "Arden/game/scriptvm/inc/builtin.h"
#include "Arden/game/scriptvm/inc/stackobj.h"
#include "Arden/game/GameObj/inc/obj_objecthandweapon.h"
#include "Arden/game/GameObj/inc/obj_object.h"

static void ObjCharacter_DrawSkel(sObjCharacter *pChar, sRdrRGBA *pColPivot, sRdrRGBA *pColLink);
static void ObjCharacter_UpdateLeftHandObjPos(sObjGame *pObj);
static void ObjCharacter_UpdateRightHandObjPos(sObjGame *pObj);
static void ObjCharacter_UpdateAnimation(sObjGame *pObj);
static void ObjCharacter_InstallAnimation(sObjGame *pObj, sTransition *pTran, s32 nStartTime, s32 nAnim);
static void ObjCharacter_UpdateFacing(sObjGame *pObj, sVec3 *pvInput);
static void ObjCharacter_UpdateMovement(sObjGame *pObj, sVec3 *pMoveRelVec, f32 speed);
static void ObjCharacter_UpdateTriggers(sObjGame *pObj);
static BOOL ObjCharacter_UpdateAction(sObjGame *pObj);
static BOOL ObjCharacter_CheckTriangleCollision(sObjGame *pObj, sVec3 *pV1, sVec3 *pV2, sVec3 *pV3);
static BOOL ObjCharacter_UpdatePosFudge(sObjGame *pObj, u32 nTime, sVec3 *pvShift);
static void ObjCharacter_UpdateLimbRotation(sObjGame *pObj);

static sVec3 gvWorldUp = { 0.0f, 1.0f, 0.0f };
f32 gfCharFrameTime = 16.7f;
static s32 g_anSounds[16][12] = {
    { 8, 37, 38, 21, 19, 69, 70, 71, 72, -1, -1, -1 },
    { 7, 39, 40, 20, 65, 66, 67, 68, -1, -1, -1, -1 },
    { 10, 37, 38, 34, 16, 17, 18, 73, 74, 63, 64, -1 },
    { 3, 41, 42, 56, -1, -1, -1, -1, -1, -1, -1, -1 },
    { 3, 29, 31, 32, -1, -1, -1, -1, -1, -1, -1, -1 },
    { 7, 39, 40, 20, 69, 70, 71, 72, -1, -1, -1, -1 },
    { 7, 39, 40, 20, 65, 66, 67, 68, -1, -1, -1, -1 },
    { 7, 37, 38, 16, 17, 18, 73, 74, -1, -1, -1, -1 },
    { 2, 81, 82, -1, -1, -1, -1, -1, -1, -1, -1, -1 },
    { 2, 79, 80, -1, -1, -1, -1, -1, -1, -1, -1, -1 },
    { 2, 77, 78, -1, -1, -1, -1, -1, -1, -1, -1, -1 },
    { 2, 26, 27, -1, -1, -1, -1, -1, -1, -1, -1, -1 },
    { 1, 75, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1 },
    { 1, 61, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1 },
    { 1, 62, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1 },
    { 0, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1 }
};

/*
================
ObjCharacter_Construct

Adds the start of the level's data to the offset that a loaded character has
================
*/
void ObjCharacter_Construct(sObjGame *pObj, sObjCharacter *pObjCharacter, u8 *pGameObjData)
{
    pObjCharacter->pInfo = pGameObjData + (u32) pObjCharacter->pInfo;

    printf("0x%x\n", sizeof(sObjCharacter));

    switch (pObjCharacter->variant) {
        case OBJ_CHARACTER_VARIANT_PLAYER:
            ObjPlayer_Construct(pObj, pObjCharacter->pInfo);
            break;
        case OBJ_CHARACTER_VARIANT_NPC:
            ObjCharacterNPC_Construct(pObj, pObjCharacter->pInfo);
            break;
    }
}

/*
================
ObjCharacter_Init

Makes a character that the program has created ready for the game
================
*/
void ObjCharacter_Init(sObjGame *pObj, sRdrSkin *pSkin, sAnimSet *pAnimSet, eObjCharacterVariant eCharType)
{
    u32 i;
    sObjInteractive *pObjInteractive = pObj->pInfo;
    sObjCharacter *pChar = pObjInteractive->pInfo;

    pObj->type = OBJ_TYPE_INTERACTIVE;
    Mat33_SetIdentity(&pObj->mat);
    Qtn_Copy(&pObj->qtn, &gIdentityQtn);

    pObjInteractive->subType = OBJ_SUBTYPE_CHARACTER;
    Mat33_Copy(&pObjInteractive->startMat, &pObj->mat);

    pChar->variant = eCharType;
    pChar->isVisible = TRUE;
    pChar->pAnimSet = pAnimSet;
    pChar->pSkin = pSkin;
    pChar->nTime = 0;
    pChar->bBlending = FALSE;
    pChar->nLastAnim = -1;
    pChar->nAnim = -1;
    pChar->fPlaySpeed = 1.0f;
    pChar->fLastPlaySpeed = 1.0f;
    pChar->pMoveSet = NULL;
    pChar->nMoveSet = 0;
    pChar->eAction = CHAR_ACTION_NONE;
    pChar->fAutoFaceRange = 170.0f;
    pChar->fImpactShoveOutDistance = 60.0f;
    pChar->nSoundTrigger = -1;
    pChar->nSoundTrigger2 = -1;

    pChar->pFnUpdateDecision = NULL;
    pChar->pFnImpactResponse = NULL;
    pChar->pFnTargetFacing = NULL;

    pChar->bUseJointLocking = FALSE;

    pChar->colData.pObj = pObj;

    Vec3_Set(&pChar->camTargetPos, 0.0f, 0.0f, 0.0f);
    Vec3_Set(&pChar->camTargetPosOffset, 0.0f, 0.0f, 0.0f);

    pChar->nFudge = 0;

    for (i = 0; i < 5; i++) {
        Vec3_Set(&pChar->aFudgePos[i].vSpeed, 0.0f, 0.0f, 0.0f);
        pChar->aFudgePos[i].nStartTime = -1;
        pChar->aFudgePos[i].nEndTime = -1;
    }

    Anim_Init(&pChar->animCtrl, &pAnimSet->animSkel);
    Anim_Init(&pChar->animCtrlBlend, &pAnimSet->animSkel);
    Anim_InitOutput(&pChar->animOutput);
    pChar->transQuery.pSet = pAnimSet;
    pChar->transQuery.pCtrl = &pChar->animCtrl;

    // Only the head turns by itself. It takes the four joints below it along, each one less
    memset(pChar->aLimbTurn, 0, sizeof(pChar->aLimbTurn));
    pChar->aLimbTurn[CHARACTER_LIMB_HEAD].afWeighting[0] = 1.0f;
    pChar->aLimbTurn[CHARACTER_LIMB_HEAD].afWeighting[1] = 0.8f;
    pChar->aLimbTurn[CHARACTER_LIMB_HEAD].afWeighting[2] = 0.8f;
    pChar->aLimbTurn[CHARACTER_LIMB_HEAD].afWeighting[3] = 0.6f;
    pChar->aLimbTurn[CHARACTER_LIMB_HEAD].afWeighting[4] = 0.3f;
    pChar->aLimbTurn[CHARACTER_LIMB_HEAD].nParents = 4;
    pChar->aLimbTurn[CHARACTER_LIMB_HEAD].fChildPassdownPercentage = 0.4f;
    Vec3_Set(&pChar->aLimbTurn[CHARACTER_LIMB_HEAD].vForward, 0.0f, 0.0f, 1.0f);
    pChar->aLimbTurn[CHARACTER_LIMB_HEAD].fMinLimit = -0.1736482f;
    pChar->aLimbTurn[CHARACTER_LIMB_HEAD].fMaxLimit = 1.0f;

    Ptl_InitRuntimeLightInfo(&pChar->lightInfo);
}

/*
================
ObjCharacter_LoadedInit

The same for a character that came with the level: it has its skin, its animations and its place already
================
*/
void ObjCharacter_LoadedInit(sObjGame *pObj)
{
    u32 i;
    sObjCharacter *pChar = ((sObjInteractive *) pObj->pInfo)->pInfo;

    pChar->isVisible = TRUE;
    pChar->nTime = 0;
    pChar->bBlending = FALSE;
    pChar->nLastAnim = -1;
    pChar->nAnim = -1;
    pChar->fPlaySpeed = 1.0f;
    pChar->fLastPlaySpeed = 1.0f;
    pChar->pMoveSet = NULL;
    pChar->nMoveSet = 0;
    pChar->eAction = CHAR_ACTION_NONE;
    pChar->fAutoFaceRange = 170.0f;
    pChar->fImpactShoveOutDistance = 60.0f;
    pChar->nSoundTrigger = -1;
    pChar->nSoundTrigger2 = -1;

    pChar->pFnUpdateDecision = NULL;
    pChar->pFnImpactResponse = NULL;
    pChar->pFnTargetFacing = NULL;

    pChar->bUseJointLocking = FALSE;

    pChar->colData.pObj = pObj;

    Vec3_Set(&pChar->camTargetPos, 0.0f, 0.0f, 0.0f);
    Vec3_Set(&pChar->camTargetPosOffset, 0.0f, 0.0f, 0.0f);

    pChar->nFudge = 0;

    for (i = 0; i < 5; i++) {
        Vec3_Set(&pChar->aFudgePos[i].vSpeed, 0.0f, 0.0f, 0.0f);
        pChar->aFudgePos[i].nStartTime = -1;
        pChar->aFudgePos[i].nEndTime = -1;
    }

    Anim_Init(&pChar->animCtrl, &pChar->pAnimSet->animSkel);
    Anim_Init(&pChar->animCtrlBlend, &pChar->pAnimSet->animSkel);
    Anim_InitOutput(&pChar->animOutput);
    pChar->transQuery.pSet = pChar->pAnimSet;
    pChar->transQuery.pCtrl = &pChar->animCtrl;

    memset(pChar->aLimbTurn, 0, sizeof(pChar->aLimbTurn));
    pChar->aLimbTurn[CHARACTER_LIMB_HEAD].afWeighting[0] = 1.0f;
    pChar->aLimbTurn[CHARACTER_LIMB_HEAD].afWeighting[1] = 0.8f;
    pChar->aLimbTurn[CHARACTER_LIMB_HEAD].afWeighting[2] = 0.8f;
    pChar->aLimbTurn[CHARACTER_LIMB_HEAD].afWeighting[3] = 0.6f;
    pChar->aLimbTurn[CHARACTER_LIMB_HEAD].afWeighting[4] = 0.3f;
    pChar->aLimbTurn[CHARACTER_LIMB_HEAD].nParents = 4;
    pChar->aLimbTurn[CHARACTER_LIMB_HEAD].fChildPassdownPercentage = 0.4f;
    Vec3_Set(&pChar->aLimbTurn[CHARACTER_LIMB_HEAD].vForward, 0.0f, 0.0f, 1.0f);
    pChar->aLimbTurn[CHARACTER_LIMB_HEAD].fMinLimit = -0.1736482f;
    pChar->aLimbTurn[CHARACTER_LIMB_HEAD].fMaxLimit = 1.0f;

    Ptl_InitRuntimeLightInfo(&pChar->lightInfo);
}

/*
================
ObjCharacter_Update

One frame of a character: its action goes on, it decides what to do, turns, moves and is animated
================
*/
BOOL ObjCharacter_Update(sObjGame *pObj)
{
    sObjCharacter *pChar = ((sObjInteractive *) pObj->pInfo)->pInfo;
    sVec3 vDirection;
    f32 fPlaySpeed;

    // ObjCharacter_Pause holds it still for a while
    if (pChar->nState & 0x80) {
        pChar->nPause -= Math_FToLTrunc(gfCharFrameTime * pChar->fPlaySpeed);

        if (pChar->nPause < 0) {
            pChar->nState &= ~0x80;
        } else {
            return FALSE;
        }
    }

    pChar->nTime += Math_FToLTrunc(gfCharFrameTime * pChar->fPlaySpeed);
    pChar->Stamina = MIN(pChar->startStamina, pChar->Stamina + 0.01f);

    // An action has started when its animation has come in. When that has ended the action goes over to the still pose of the move set, and
    // with it the action is over
    if (!pChar->bUnconscious && !pChar->bDead && pChar->eAction != CHAR_ACTION_NONE) {
        if (pChar->nState & 2) {
            if (!pChar->bBlending) {
                pChar->nState &= ~0xF;
                pChar->eAction = CHAR_ACTION_NONE;
            }
        } else if (ObjCharacter_IsAnimFinished(pObj)) {
            if (pChar->pMoveSet->nStaticAnim != -1) {
                if (ObjCharacter_SetAnimation(pObj, pChar->pMoveSet->nStaticAnim, FALSE)) {
                    pChar->nState |= 0x2;
                }
            }
        } else if (!(pChar->nState & 1)) {
            if (!pChar->bBlending) {
                pChar->nState |= 0x1;

                if (pChar->nState & 4) {
                    pChar->nState |= 0x8;
                }
            }
        } else if (pChar->bBlending) {
            pChar->nState |= 0x2;
        }
    }

    Timer_StartSection(TIMER_CHAR_DECISION);
    pChar->pFnUpdateDecision(pObj, &vDirection, &fPlaySpeed);
    Timer_StopSection(TIMER_CHAR_DECISION);

    Timer_StartSection(TIMER_CHAR_FACING);
    ObjCharacter_UpdateFacing(pObj, &vDirection);
    Timer_StopSection(TIMER_CHAR_FACING);

    Timer_StartSection(TIMER_CHAR_MOVEMENT);
    ObjCharacter_UpdateMovement(pObj, &vDirection, fPlaySpeed);
    Timer_StopSection(TIMER_CHAR_MOVEMENT);

    ObjCharacter_UpdateAnimation(pObj);

    if (Obj_IsCharacterNPC(pObj)) {
        pObj->pCell = Ptl_GetNextCell(&pChar->vLastPelvisPos, pChar->apvJointPos[CHARACTER_LIMB_PELVIS], pObj->pCell);
        Vec3_Copy(&pChar->colData.vLastPos, &pObj->pos);
        Vec3_Copy(&pChar->vLastPelvisPos, pChar->apvJointPos[CHARACTER_LIMB_PELVIS]);
    }

    return TRUE;
}

/*
================
ObjCharacter_Render

Draws a character, for the developers also its skeleton or the box that it collides with
================
*/
void ObjCharacter_Render(sObjGame *pObj)
{
    sObjCharacter *pChar = ((sObjInteractive *) pObj->pInfo)->pInfo;
    sRdrRGBA yellow = { 255, 255, 0, 160 };
    sRdrRGBA red = { 255, 0, 0, 160 };
    sRdrRGBA green = { 0, 255, 0, 160 };
    sVec3 vPos;
    u32 i;

    Ptl_UpdateRuntimeLightInfo(&pObj->pos, pObj->pCell, 3, &pChar->lightInfo);
    Ptl_SetRuntimeLighting(&pObj->pos, &pObj->mat, &pChar->lightInfo);

    if (pChar->isVisible) {
        if (pChar->pSkin) {
            if (gpDbgDataSkinViewer->wireMode) {
                if (Obj_IsCharacterNPC(pObj)) {
                    ObjCharacter_DrawSkel(pChar, &yellow, &red);
                } else {
                    ObjCharacter_DrawSkel(pChar, &yellow, &green);
                }
            } else {
                Rdr_SkinRender(pChar->pSkin, &pChar->animOutput, &pChar->pAnimSet->animSkel);
            }
        } else {
            ObjCharacter_DrawSkel(pChar, &yellow, &red);
        }
    }

    if (pChar->bDrawBB) {
        Vec3_Add(&vPos, &pObj->pos, &pChar->colData.vColOffset);
        Dbg_DrawBoxCentred(&vPos, NULL, pChar->colData.vColVol.x * 2.0f, pChar->colData.vColVol.z * 2.0f, pChar->colData.vColVol.y * 2.0f, &yellow);
    }

    Vec3_Copy(&vPos, &pObj->pos);
    vPos.y += pChar->animCtrl.nCycles * pChar->animCtrl.pAnim->vTotalDistance.y;

    // Where its blows went through. Nothing is drawn any more
    if (pChar->eAction == CHAR_ACTION_HITTING) {
        for (i = 0; i < pChar->nLastImpact; i++) {
            Vec3_Sub(&vPos, &pChar->avImpactHistory[i][1], &pChar->avImpactHistory[i][0]);
        }
    }
}

/*
================
ObjCharacter_SetAnimation

Starts an animation if what the character does allows it: an action is only broken off when there is a transition for it, or when it is
over. bRetrigger starts it again when it is running already. Returns whether it is running then
================
*/
BOOL ObjCharacter_SetAnimation(sObjGame *pObj, s32 nAnim, BOOL bRetrigger)
{
    sObjCharacter *pChar = ((sObjInteractive *) pObj->pInfo)->pInfo;

    if (pChar->eAction != CHAR_ACTION_NONE) {
        if (!bRetrigger && pChar->nAnim == nAnim) {
            return FALSE;
        }

        if (pChar->eAction == CHAR_ACTION_HITTING) {
            if (ObjCharacter_IsAnimFinished(pObj)) {
                return ObjCharacter_QueueAnimation(pObj, nAnim, -1, TRUE);
            } else if (bRetrigger == TRUE && AnimSet_HasTransition(pChar->pAnimSet, pChar->nAnim, nAnim)) {
                return ObjCharacter_QueueAnimation(pObj, nAnim, -1, FALSE);
            }

            return FALSE;
        }

        if (!(pChar->nState & 1)) {
            return FALSE;
        }

        if (pChar->bBlending) {
            if (AnimSet_HasTransition(pChar->pAnimSet, pChar->nLastAnim, nAnim)) {
                return ObjCharacter_QueueAnimation(pObj, nAnim, -1, FALSE);
            }
        } else {
            if (AnimSet_HasTransition(pChar->pAnimSet, pChar->nAnim, nAnim)) {
                return ObjCharacter_QueueAnimation(pObj, nAnim, -1, FALSE);
            } else if (ObjCharacter_IsAnimFinished(pObj)) {
                return ObjCharacter_QueueAnimation(pObj, nAnim, -1, TRUE);
            }
        }
    } else {
        if (!bRetrigger && pChar->nAnim == nAnim) {
            return TRUE;
        }

        return ObjCharacter_QueueAnimation(pObj, nAnim, -1, TRUE);
    }

    return FALSE;
}

/*
================
ObjCharacter_RotateAroundPoint

Turns a character about a vertical axis through a point, together with its animations
================
*/
void ObjCharacter_RotateAroundPoint(sObjGame *pObj, sVec3 *pvPoint, tAngle angleRot)
{
    sObjCharacter *pChar = ((sObjInteractive *) pObj->pInfo)->pInfo;
    sVec3 vOffset;
    sVec3 vMove;
    sQtn qtnTurn;
    sQtn qtnTemp;

    Vec3_Sub(&vOffset, pvPoint, &pObj->pos);
    Qtn_SetFromAxisAngle(&qtnTurn, &gvWorldUp, angleRot);
    Qtn_RotPoint(&vOffset, &vOffset, &qtnTurn);

    Qtn_Mult(&qtnTemp, &pObj->qtn, &qtnTurn);
    Qtn_Copy(&pObj->qtn, &qtnTemp);
    Qtn_ToMat(&pObj->mat, &pObj->qtn);

    Vec3_Sub(&vMove, pvPoint, &vOffset);
    Vec3_SubEq(&vMove, &pObj->pos);

    Vec3_AddEq(&pObj->pos, &vMove);
    Vec3_AddEq(&pChar->animCtrl.vCurPos, &vMove);
    Vec3_AddEq(&pChar->animCtrlBlend.vCurPos, &vMove);
    Vec3_AddEq(&pChar->animCtrl.vJointLockPos, &vMove);
}

/*
================
ObjCharacter_PlaySound

Plays one of the samples for this sound, by chance
================
*/
void ObjCharacter_PlaySound(ECharSounds eSoundType)
{
    if (g_anSounds[eSoundType][0] > 0) {
        s32 nSound = rand() % g_anSounds[eSoundType][0] + 1;

        Snd_Play(g_anSounds[eSoundType][nSound]);
    }
}

/*
================
ObjCharacter_FindOpp

The nearest opponent within a distance but for pExclude, or NULL
================
*/
sObjGame *ObjCharacter_FindOpp(sObjGame *pObj, f32 fRadius, sObjGame *pExclude)
{
    sObjGame *pTarget = NULL;
    sObjCharacter *pChar = ((sObjInteractive *) pObj->pInfo)->pInfo;
    u32 i;
    s32 nID = ObjActive_GetTablePosition(pObj);
    s32 nOppID; // our name

    // They are in the order of their distance
    for (i = 0; i < pChar->nNeighbourhoodOpps; i++) {
        if (pChar->apNeighbourhoodOpps[i] != pExclude) {
            nOppID = ObjActive_GetTablePosition(pChar->apNeighbourhoodOpps[i]);

            if (ObjActive_GetObjInfo(nID, nOppID)->fDistance < fRadius) {
                pTarget = pChar->apNeighbourhoodOpps[i];
                break;
            }
        }
    }

    return pTarget;
}

/*
================
ObjCharacter_FindOppWithinAngles

The nearest opponent within a distance and between two directions of the world, or NULL. Somebody who is awake is taken before somebody
who is nearer but unconscious
================
*/
sObjGame *ObjCharacter_FindOppWithinAngles(sObjGame *pObj, f32 fRadius, tAngle angleMin, tAngle angleMax, sObjGame *pExclude)
{
    sObjGame *pTarget = NULL;
    f32 fBestDistance = FLT_MAX;
    sObjCharacter *pChar = ((sObjInteractive *) pObj->pInfo)->pInfo;
    sObjCharacter *pTargetChar;
    u32 i;
    PtrObjActiveObjTable pDistInfo;
    s32 nID = ObjActive_GetTablePosition(pObj);
    BOOL bInclusive = angleMin < angleMax;
    BOOL bFoundConscious = FALSE;
    tAngle angle; // our name

    for (i = 0; i < pChar->nNeighbourhoodOpps; i++) {
        if (pChar->apNeighbourhoodOpps[i] == pExclude) {
            continue;
        }

        pTargetChar = ((sObjInteractive *) pChar->apNeighbourhoodOpps[i]->pInfo)->pInfo;

        if (pTargetChar->bUnconscious && bFoundConscious) {
            continue;
        }

        pDistInfo = ObjActive_GetObjInfo(ObjActive_GetTablePosition(pChar->apNeighbourhoodOpps[i]), nID);

        if (pDistInfo->fDistance > fRadius) {
            continue;
        }

        angle = Math_ArcTan2(pDistInfo->dirNormal.x, pDistInfo->dirNormal.z);

        // The angles can lie on both sides of 0
        if (bInclusive) {
            if (angle < angleMin || angle > angleMax) {
                continue;
            }
        } else {
            if (angle > angleMax && angle < angleMin) {
                continue;
            }
        }

        if (pDistInfo->fDistance < fBestDistance || (!bFoundConscious && !pTargetChar->bUnconscious)) {
            pTarget = pChar->apNeighbourhoodOpps[i];
            fBestDistance = pDistInfo->fDistance;

            if (!pTargetChar->bUnconscious) {
                bFoundConscious = TRUE;
            }
        }
    }

    return pTarget;
}

/*
================
ObjCharacter_FindOppInDirection

The opponent within a distance that is closest to a direction of the world, or NULL. *pangleDiff gets how far it is off, if pangleDiff
isn't NULL. Unconscious ones only count with bIncUnconscious, and only as long as nobody is awake
================
*/
sObjGame *ObjCharacter_FindOppInDirection(sObjGame *pObj, f32 fRadius, tAngle angleFacing, sObjGame *pExclude, tAngle *pangleDiff,
        BOOL bIncUnconscious)
{
    sObjGame *pBestTarget = NULL;
    sObjCharacter *pChar = ((sObjInteractive *) pObj->pInfo)->pInfo;
    sObjCharacter *pTargetChar;
    u32 i;
    PtrObjActiveObjTable pDistInfo;
    s32 nID = ObjActive_GetTablePosition(pObj);
    tAngle angle; // our name
    tAngle angleDiff;
    tAngle angleMinDiff = 0xFFFF;
    BOOL bFoundConscious = FALSE;

    for (i = 0; i < pChar->nNeighbourhoodOpps; i++) {
        if (pChar->apNeighbourhoodOpps[i] == pExclude) {
            continue;
        }

        pTargetChar = ((sObjInteractive *) pChar->apNeighbourhoodOpps[i]->pInfo)->pInfo;

        if (pTargetChar->bUnconscious && (bFoundConscious || !bIncUnconscious)) {
            continue;
        }

        pDistInfo = ObjActive_GetObjInfo(ObjActive_GetTablePosition(pChar->apNeighbourhoodOpps[i]), nID);

        if (pDistInfo->fDistance > fRadius) {
            break;
        }

        angle = Math_ArcTan2(pDistInfo->dirNormal.x, pDistInfo->dirNormal.z);
        angleDiff = angle - angleFacing;

        if ((s16) angleDiff < 0) {
            angleDiff = 0xFFFF - angleDiff;
        }

        if (angleDiff < angleMinDiff || (!bFoundConscious && !pTargetChar->bUnconscious)) {
            pBestTarget = pChar->apNeighbourhoodOpps[i];
            angleMinDiff = angleDiff;

            if (!pTargetChar->bUnconscious) {
                bFoundConscious = TRUE;
            }

            if (pangleDiff) {
                *pangleDiff = angle - angleFacing;
            }
        }
    }

    return pBestTarget;
}

/*
================
ObjCharacter_AddOppToNeighbourhood

Puts an opponent into the character's list, which is in the order of their distance
================
*/
void ObjCharacter_AddOppToNeighbourhood(sObjGame *pObj, sObjGame *pOpp)
{
    u32 i;
    u32 j;
    s32 nID = ObjActive_GetTablePosition(pObj);
    s32 nOppID = ObjActive_GetTablePosition(pOpp); // our name
    sObjCharacter *pChar = ((sObjInteractive *) pObj->pInfo)->pInfo;
    PtrObjActiveObjTable pData = ObjActive_GetObjInfo(nID, nOppID);
    PtrObjActiveObjTable pOther; // our name

    for (i = 0; i < pChar->nNeighbourhoodOpps; i++) {
        nOppID = ObjActive_GetTablePosition(pChar->apNeighbourhoodOpps[i]);
        pOther = ObjActive_GetObjInfo(nID, nOppID);

        if (pData->fDistance < pOther->fDistance) {
            break;
        }
    }

    if (i < pChar->nNeighbourhoodOpps) {
        for (j = pChar->nNeighbourhoodOpps; j > i; j--) {
            pChar->apNeighbourhoodOpps[j] = pChar->apNeighbourhoodOpps[j - 1];
        }
    }

    pChar->apNeighbourhoodOpps[i] = pOpp;
    pChar->nNeighbourhoodOpps++;
}

/*
================
ObjCharacter_SetCombatTarget
================
*/
void ObjCharacter_SetCombatTarget(sObjGame *pObj, sObjGame *pTargetObj)
{
    sObjCharacter *pChar = ((sObjInteractive *) pObj->pInfo)->pInfo;

    pChar->pCombatTarget = pTargetObj;
}

/*
================
ObjCharacter_SetPosition

Puts the character's feet at a place and moves everything that belongs to it along: skeleton, animations, what it holds, and the point
that the camera looks at
================
*/
void ObjCharacter_SetPosition(sObjGame *pObj, sVec3 *pvPos)
{
    sVec3 vNewPos;
    sObjCharacter *pChar = ((sObjInteractive *) pObj->pInfo)->pInfo;

    Vec3_Sub(&vNewPos, pvPos, &pChar->animOutput.vFloorOffset);

    if (!Vec3_Eq(&vNewPos, &pChar->animOutput.aPos[0])) {
        sVec3 vMove;
        s32 nNode;

        Vec3_Sub(&vMove, &vNewPos, &pChar->animOutput.aPos[0]);

        for (nNode = 0; nNode < pChar->pAnimSet->animSkel.numNodes; nNode++) {
            Vec3_AddEq(&pChar->animOutput.aPos[nNode], &vMove);
        }

        Vec3_AddEq(&pChar->animCtrl.vCurPos, &vMove);
        Vec3_AddEq(&pChar->animCtrlBlend.vCurPos, &vMove);
        Vec3_AddEq(&pChar->animCtrl.vJointLockPos, &vMove);

        Vec3_Copy(&pObj->pos, pvPos);

        ObjCharacter_UpdateLeftHandObjPos(pObj);
        ObjCharacter_UpdateRightHandObjPos(pObj);

        Vec3_AddEq(&pChar->camTargetPos, &vMove);
    }
}

/*
================
ObjCharacter_SetStartPosition

Puts the character at a place, and notes it for ObjCharacter_ResetToStartPosition
================
*/
void ObjCharacter_SetStartPosition(sObjGame *pObj, sVec3 *pvPos, sMat33 *pMat)
{
    sObjInteractive *pObjInteractive = pObj->pInfo;
    sObjCharacter *pChar = pObjInteractive->pInfo;

    Vec3_Copy(&pObjInteractive->startPos, pvPos);
    Mat33_Copy(&pObjInteractive->startMat, pMat);

    Mat33_Copy(&pObj->mat, pMat);
    ObjCharacter_SetPosition(pObj, pvPos);

    Vec3_Copy(&pChar->colData.vLastPos, &pObj->pos);
    Vec3_Copy(&pChar->vLastPelvisPos, &pObj->pos);
}

/*
================
ObjCharacter_ResetToStartPosition
================
*/
void ObjCharacter_ResetToStartPosition(sObjGame *pObj)
{
    sObjInteractive *pObjInteractive = pObj->pInfo;
    sObjCharacter *pChar = pObjInteractive->pInfo;

    Mat33_Copy(&pObj->mat, &pObjInteractive->startMat);
    ObjCharacter_SetPosition(pObj, &pObjInteractive->startPos);

    Vec3_Copy(&pChar->colData.vLastPos, &pObj->pos);
    Vec3_Copy(&pChar->vLastPelvisPos, &pObj->pos);
}

/*
================
ObjCharacter_SetCamTargetOffset
================
*/
void ObjCharacter_SetCamTargetOffset(sObjGame *pObj, sVec3 *pvOffsetPos)
{
    sObjCharacter *pChar = ((sObjInteractive *) pObj->pInfo)->pInfo;

    Vec3_Copy(&pChar->camTargetPosOffset, pvOffsetPos);
}

/*
================
ObjCharacter_SetLeftHandObj
================
*/
void ObjCharacter_SetLeftHandObj(sObjGame *pObj, sObjGame *pLeftHandObj)
{
    sObjCharacter *pChar = ((sObjInteractive *) pObj->pInfo)->pInfo;

    pChar->pLeftHandObj = pLeftHandObj;
}

/*
================
ObjCharacter_SetRightHandObj
================
*/
void ObjCharacter_SetRightHandObj(sObjGame *pObj, sObjGame *pRightHandObj)
{
    sObjCharacter *pChar = ((sObjInteractive *) pObj->pInfo)->pInfo;

    pChar->pRightHandObj = pRightHandObj;
}

/*
================
ObjCharacter_SetJointTurnTarget

Lets a limb turn to a point, which has to stay where it is in memory. NULL lets it go
================
*/
void ObjCharacter_SetJointTurnTarget(sObjGame *pObj, ECharacterLimb eLimb, sVec3 *pvPos)
{
    sObjCharacter *pChar = ((sObjInteractive *) pObj->pInfo)->pInfo;

    pChar->aLimbTurn[eLimb].pvTargetNew = pvPos;
}

/*
================
ObjCharacter_GetAttackRange

How far away an opponent can be for the animation of this action to hit it. With bIncMove the way that the animation itself moves counts, too
================
*/
f32 ObjCharacter_GetAttackRange(sObjGame *pObj, s32 nAction, BOOL bIncMove)
{
    sObjCharacter *pChar = ((sObjInteractive *) pObj->pInfo)->pInfo;
    sAnim *pAnim = pChar->pAnimSet->ppAnims[pChar->pAnimSet->pnActions[nAction]];
    s32 nImpactTrigger = Anim_FindTrigger(pAnim, -1, 0x2);
    f32 fDist = 0.0f;

    if (nImpactTrigger != -1) {
        fDist += pAnim->pTriggers[nImpactTrigger].nData3;
    }

    if (bIncMove) {
        fDist += pAnim->vTotalDistance.z;
    }

    return fDist + 20.0f;
}

/*
================
ObjCharacter_StartInterestPoints

Empties the list of what the character could look at. ObjCharacter_AddInterestPoint fills it, ObjCharacter_EndInterestPoints chooses
================
*/
void ObjCharacter_StartInterestPoints(sObjGame *pObj)
{
    sObjCharacter *pChar = ((sObjInteractive *) pObj->pInfo)->pInfo;

    pChar->nInterestPoints = 0;
    pChar->fTotalPriority = 0.0f;
}

/*
================
ObjCharacter_EndInterestPoints

Chooses what the character looks at. It stays with the old one for a time that depends on its share in all the priorities. Then chance
decides between the others, and a higher priority makes one more likely
================
*/
void ObjCharacter_EndInterestPoints(sObjGame *pObj)
{
    sObjCharacter *pChar = ((sObjInteractive *) pObj->pInfo)->pInfo;
    u32 i;

    if (pChar->nInterestPoints != 0) {
        f32 fSelection;
        f32 fRand;
        sCharInterestPoint *pInterest;

        if (pChar->pobjInterest) {
            pInterest = NULL;

            for (i = 0; i < pChar->nInterestPoints; i++) {
                if (pChar->aInterestPoints[i].pObjGame == pChar->pobjInterest) {
                    pInterest = &pChar->aInterestPoints[i];
                    break;
                }
            }

            if (pInterest) {
                f32 fTotalTime;

                pChar->fInterestTime += gfCharFrameTime;

                // Up to five seconds, less when it runs
                fTotalTime = (5000.0f - pChar->colData.fSpeed * 500.0f) / pChar->fTotalPriority * pInterest->fPriority;
                fTotalTime = MAX(fTotalTime, 500.0f);

                if (pChar->fInterestTime < fTotalTime) {
                    return;
                }
            }
        }

        if (pChar->nInterestPoints == 1) {
            pInterest = pChar->aInterestPoints;
        } else {
            pInterest = NULL;

            while (!pInterest) {
                fRand = fmod((f32) rand(), pChar->fTotalPriority);
                fSelection = 0.0f;

                for (i = 0; i < pChar->nInterestPoints; i++) {
                    fSelection += pChar->aInterestPoints[i].fPriority;

                    if (fRand < fSelection) {
                        if (pChar->aInterestPoints[i].pObjGame != pChar->pobjInterest) {
                            pInterest = &pChar->aInterestPoints[i];
                        }

                        break;
                    }
                }
            }
        }

        pChar->pobjInterest = pInterest->pObjGame;
        pChar->fInterestTime = 0.0f;

        if (pChar->animCtrl.pAnim->nFlags & 0x8) {
            pChar->fInterestTime -= rand() % 1000;
        }
    } else {
        pChar->pobjInterest = NULL;
    }
}

/*
================
ObjCharacter_AddInterestPoint

Something that the character could look at. It goes into the list, which is in the order of the priorities, when the head can turn to it.
What is near has a higher priority
================
*/
void ObjCharacter_AddInterestPoint(sObjGame *pObj, sObjGame *pInterest, f32 fInterest)
{
    u32 i;
    u32 j;
    s32 nID = ObjActive_GetTablePosition(pObj);
    s32 nInterestID = ObjActive_GetTablePosition(pInterest); // our name
    sObjCharacter *pChar = ((sObjInteractive *) pObj->pInfo)->pInfo;
    PtrObjActiveObjTable pData = ObjActive_GetObjInfo(nInterestID, nID);
    f32 fPriority = fInterest * 100.0f / MAX(pData->fDistance, 1.0f);
    sVec3 vForward;
    f32 fDot; // our name

    Vec3_MulMat(&vForward, &pChar->aLimbTurn[CHARACTER_LIMB_HEAD].vForward, &pObj->mat);
    fDot = Vec3_Dot(&vForward, &pData->dirNormal);

    if (fDot < pChar->aLimbTurn[CHARACTER_LIMB_HEAD].fMinLimit || fDot > pChar->aLimbTurn[CHARACTER_LIMB_HEAD].fMaxLimit) {
        return;
    }

    for (i = 0; i < pChar->nInterestPoints; i++) {
        if (pChar->aInterestPoints[i].fPriority < fPriority) {
            break;
        }
    }

    if (i < pChar->nInterestPoints) {
        for (j = pChar->nInterestPoints; j > i; j--) {
            pChar->aInterestPoints[j] = pChar->aInterestPoints[j - 1];
        }
    }

    pChar->nInterestPoints++;
    pChar->aInterestPoints[i].pObjGame = pInterest;
    pChar->aInterestPoints[i].fInterest = fInterest;
    pChar->aInterestPoints[i].fPriority = fPriority;
    pChar->fTotalPriority += fPriority;
}

/*
================
ObjCharacter_SetMoveSet

Gives the character another set of movements, with the settings for its limbs that belong to it
================
*/
void ObjCharacter_SetMoveSet(sObjGame *pObj, u32 nMoveSet)
{
    sObjCharacter *pChar = ((sObjInteractive *) pObj->pInfo)->pInfo;
    u32 i;
    u32 k;

    pChar->pMoveSet = &pChar->pAnimSet->pMoveSets[nMoveSet];
    pChar->nMoveSet = nMoveSet;

    for (i = 0; i < CHARACTER_LIMB_TOTAL; i++) {
        if (pChar->aLimbTurn[i].pSettings) {
            pChar->aLimbTurn[i].fChildPassdownPercentage = pChar->aLimbTurn[i].pSettings[nMoveSet].fChildPassdownPercentage;
            pChar->aLimbTurn[i].nParents = pChar->aLimbTurn[i].pSettings[nMoveSet].nParents;

            for (k = 0; k < pChar->aLimbTurn[i].nParents + 1; k++) {
                pChar->aLimbTurn[i].afWeighting[k] = pChar->aLimbTurn[i].pSettings[nMoveSet].afWeighting[k];
            }

            Vec3_Copy(&pChar->aLimbTurn[i].vForward, &pChar->aLimbTurn[i].pSettings[nMoveSet].vForward);
            pChar->aLimbTurn[i].fMinLimit = pChar->aLimbTurn[i].pSettings[nMoveSet].fMinLimit;
            pChar->aLimbTurn[i].fMaxLimit = pChar->aLimbTurn[i].pSettings[nMoveSet].fMaxLimit;
        }
    }
}

/*
================
ObjCharacter_AddInventoryItem

Puts a number of things into the character's inventory, to the ones of the same name if it has some. Returns their place
================
*/
u32 ObjCharacter_AddInventoryItem(sObjGame *pObj, sObjGame *pObjItem, s32 nItems)
{
    sObjCharacter *pChar = ((sObjInteractive *) pObj->pInfo)->pInfo;
    u32 i;

    for (i = 0; i < pChar->nInventoryItems; i++) {
        if (pChar->apObjInventory[i] == pObjItem || strcmp(pChar->apObjInventory[i]->name, pObjItem->name) == 0) {
            pChar->anObjInventory[i] += nItems;
            return i;
        }
    }

    pChar->anObjInventory[pChar->nInventoryItems] = nItems;
    pChar->apObjInventory[pChar->nInventoryItems] = pObjItem;

    pChar->nInventoryItems++;

    return pChar->nInventoryItems - 1;
}

/*
================
ObjCharacter_RemoveInventoryItem

Takes one thing out of the inventory. If there are more of it the caller gets a copy. Returns NULL if the character hasn't got it
================
*/
sObjGame *ObjCharacter_RemoveInventoryItem(sObjGame *pObj, sObjGame *pObjItem)
{
    sObjCharacter *pChar = ((sObjInteractive *) pObj->pInfo)->pInfo;
    u32 i;
    u32 k;

    for (i = 0; i < pChar->nInventoryItems; i++) {
        if (pChar->apObjInventory[i] == pObjItem) {
            break;
        }
    }

    if (i < pChar->nInventoryItems) {
        if (pChar->anObjInventory[i] == 1) {
            for (k = i; k < pChar->nInventoryItems - 1; k++) {
                pChar->apObjInventory[k] = pChar->apObjInventory[k + 1];
                pChar->anObjInventory[k] = pChar->anObjInventory[k + 1];
            }

            pChar->nInventoryItems--;

            return pObjItem;
        } else {
            pChar->anObjInventory[i]--;

            return OBJ_GAME_CLONE(pObjItem, ObjInstanceManager_Allocate());
        }
    }

    return NULL;
}

/*
================
ObjCharacter_FindObjectInInventory
================
*/
sObjGame *ObjCharacter_FindObjectInInventory(sObjGame *pObj, char *szName)
{
    sObjCharacter *pChar = ((sObjInteractive *) pObj->pInfo)->pInfo;
    u32 i;

    for (i = 0; i < pChar->nInventoryItems; i++) {
        if (strcmp(pChar->apObjInventory[i]->name, szName) == 0) {
            return pChar->apObjInventory[i];
        }
    }

    return NULL;
}

/*
================
ObjCharacter_StartAttack

Starts a blow, nAnim is its action. Without an opponent it looks for one: near the direction that the character faces with bAutoFace, or
in the quarter behind it (bBackFace) or in front of it. The character turns to the opponent, or its back with bBackFace, and a blow that
moves it far is stretched so that it reaches it. Returns FALSE if the animation can't start
================
*/
BOOL ObjCharacter_StartAttack(sObjGame *pObj, u32 nAnim, sObjGame *pOpp, BOOL bBackFace, BOOL bAutoFace)
{
    sObjCharacter *pChar = ((sObjInteractive *) pObj->pInfo)->pInfo;
    u32 i;

    if (ObjCharacter_TriggerAction(pObj, nAnim, CHAR_ACTION_HITTING)) {
        sObjGame *pObjEnemy = pOpp;
        tAngle angle = Math_ArcTan2(pObj->mat.Zx, pObj->mat.Zz); // our name

        pChar->nImpactTrigger = -1;
        pChar->nLastImpact = 0;
        pChar->pCombatTarget = pObjEnemy;

        if (!pObjEnemy) {
            if (bAutoFace) {
                pObjEnemy = ObjCharacter_FindOppInDirection(pObj, pChar->fAutoFaceRange, angle, NULL, NULL, FALSE);
                pChar->pCombatTarget = pObjEnemy;
            } else if (bBackFace) {
                pObjEnemy = ObjCharacter_FindOppWithinAngles(pObj, pChar->fAutoFaceRange, angle + DEG2ANGLE_65535(135.0f), angle + DEG2ANGLE_65535(225.0f), NULL);
            } else {
                pObjEnemy = ObjCharacter_FindOppWithinAngles(pObj, pChar->fAutoFaceRange, angle - DEG2ANGLE_65535(45.0f), angle + DEG2ANGLE_65535(45.0f), NULL);
            }
        }

        if (pObjEnemy) {
            sObjCharacter *pEnemy = ((sObjInteractive *) pObjEnemy->pInfo)->pInfo;
            sVec3 vPunchDir;

            Vec3_Sub(&vPunchDir, pEnemy->apvJointPos[CHARACTER_LIMB_HEAD], &pObj->pos);

            if (bBackFace) {
                Qtn_SetFromAxisAngle(&pObj->qtn, &gvWorldUp, Math_ArcTan2(-vPunchDir.x, -vPunchDir.z));
            } else {
                Qtn_SetFromAxisAngle(&pObj->qtn, &gvWorldUp, Math_ArcTan2(vPunchDir.x, vPunchDir.z));
            }

            Qtn_ToMat(&pObj->mat, &pObj->qtn);

            if (Math_Fabs(pChar->pActionAnim->vTotalDistance.z) > 80.0f) {
                s32 nID = ObjActive_GetTablePosition(pObj);
                s32 nEnemyID = ObjActive_GetTablePosition(pObjEnemy); // our name
                PtrObjActiveObjTable pInfo = ObjActive_GetObjInfo(nID, nEnemyID);
                sVec3 vDist = { 0 };
                sCharPosFudge *pPosFudge;

                // What is missing between the animation's own way and the opponent
                vDist.z = pInfo->fDistance;
                vDist.z -= pChar->pActionAnim->pTriggers[Anim_FindTrigger(pChar->pActionAnim, -1, 0x2)].nData3;
                vDist.z += 15.0f;
                vDist.z -= pChar->pActionAnim->vTotalDistance.z;

                pPosFudge = ObjCharacter_InitSimplePosFudgeStretch(pObj, &pChar->animCtrlBlend, &vDist);
                Qtn_RotPoint(&pPosFudge->vSpeed, &pPosFudge->vSpeed, &pObj->qtn);
            }
        }

        pChar->nImpactCount += 10;

        for (i = 0; i < 10; i++) {
            pChar->anImpactHistory[i] = 0;
        }

        pChar->nImpacts = 0;

        return TRUE;
    }

    return FALSE;
}

/*
================
ObjCharacter_InitPosFudgeStretch

The same over the part of the animation that its trigger for stretching marks, or over all of it if it has none
================
*/
sCharPosFudge *ObjCharacter_InitPosFudgeStretch(sObjGame *pObj, sAnimCtrl *pCtrl, sVec3 *pvTargetDist)
{
    sObjCharacter *pChar = ((sObjInteractive *) pObj->pInfo)->pInfo;
    s32 nTrigger = Anim_FindTrigger(pCtrl->pAnim, -1, 0x10);

    if (nTrigger == -1) {
        return ObjCharacter_InitPosFudge(pObj, pCtrl, pvTargetDist, pChar->nTime, 0, pCtrl->pAnim->numFrames);
    }

    return ObjCharacter_InitPosFudge(pObj, pCtrl, pvTargetDist, pChar->nTime, pCtrl->pAnim->pTriggers[nTrigger].nStart,
            pCtrl->pAnim->pTriggers[nTrigger].nEnd);
}

/*
================
ObjCharacter_InitSimplePosFudge

Moves the character by pvOffset between two times, in addition to its animation. The caller can still turn the direction of what the
function returns
================
*/
sCharPosFudge *ObjCharacter_InitSimplePosFudge(sObjGame *pObj, sVec3 *pvOffset, s32 nTimeStart, s32 nTimeEnd)
{
    sObjCharacter *pChar = ((sObjInteractive *) pObj->pInfo)->pInfo;
    s32 nFudge = pChar->nFudge;

    pChar->aFudgePos[nFudge].nStartTime = MAX(nTimeStart, (s32) pChar->nTime);
    pChar->aFudgePos[nFudge].nEndTime = nTimeEnd;

    printf("Pos FUDGE:      (%f, %f, %f)\n", pvOffset->x, pvOffset->y, pvOffset->z);
    printf("Pos FUDGE FRMS: (%d, %d)\n", pChar->aFudgePos[nFudge].nStartTime, pChar->aFudgePos[nFudge].nEndTime);

    Vec3_ScaleCopy(&pChar->aFudgePos[nFudge].vSpeed, pvOffset, 1.0f / (pChar->aFudgePos[nFudge].nEndTime - pChar->aFudgePos[nFudge].nStartTime));

    return &pChar->aFudgePos[nFudge];
}

/*
================
ObjCharacter_InitSimplePosFudgeStretch

The same over the part of the animation that its trigger for stretching marks, or over all of it if it has none
================
*/
sCharPosFudge *ObjCharacter_InitSimplePosFudgeStretch(sObjGame *pObj, sAnimCtrl *pCtrl, sVec3 *pvOffset)
{
    sObjCharacter *pChar = ((sObjInteractive *) pObj->pInfo)->pInfo;
    s32 nTrigger = Anim_FindTrigger(pCtrl->pAnim, -1, 0x10);
    u32 nStartTime;
    u32 nEndTime;

    if (nTrigger == -1) {
        nStartTime = pCtrl->startTime;
        nEndTime = pCtrl->endTime;
        nStartTime = MAX((s32) nStartTime, (s32) pChar->nTime);
    } else {
        nStartTime = pCtrl->startTime + Math_FToLTrunc((pCtrl->pAnim->pTriggers[nTrigger].nStart - pCtrl->startFrame) * pCtrl->frameLen);
        nEndTime = pCtrl->startTime + Math_FToLTrunc((pCtrl->pAnim->pTriggers[nTrigger].nEnd - pCtrl->startFrame) * pCtrl->frameLen);
        nStartTime = MAX(nStartTime, pChar->nTime);
        nEndTime = MAX(nEndTime, pChar->nTime);
    }

    return ObjCharacter_InitSimplePosFudge(pObj, pvOffset, nStartTime, nEndTime);
}

/*
================
ObjCharacter_FudgeAnimToPosition

Turns and moves the character so that a joint is at pvTargetPos in a frame of the animation that is on its way in. The height doesn't count
================
*/
void ObjCharacter_FudgeAnimToPosition(sObjGame *pObj, s32 nJoint, s32 nFrame, sVec3 *pvTargetPos)
{
    sObjCharacter *pChar = ((sObjInteractive *) pObj->pInfo)->pInfo;
    sVec3 vAnimOffset;
    sVec3 vTargetOffset;
    sVec3 vFudge;
    tAngle angle;
    f32 fAnimDist; // our name
    f32 fTargetDist; // our name

    Vec3_Sub(&vTargetOffset, pvTargetPos, &pObj->pos);
    Anim_FindAnimPosAtFrame(&pChar->animCtrlBlend, nFrame, nJoint, &vAnimOffset);
    vTargetOffset.y = 0.0f;
    vAnimOffset.y = 0.0f;

    fAnimDist = Vec3_Norm(&vAnimOffset);
    fTargetDist = Vec3_Norm(&vTargetOffset);

    angle = Math_ArcCos(Vec3_Dot(&vTargetOffset, &vAnimOffset));
    Vec3_Set(&vFudge, vTargetOffset.z, 0.0f, -vTargetOffset.x);

    if (Vec3_Dot(&vFudge, &vAnimOffset) > 0.0f) {
        angle = -angle;
    }

    Anim_KillTranslation(&pChar->animCtrl);
    Qtn_SetFromAxisAngle(&pObj->qtn, &gvWorldUp, angle);

    Vec3_Set(&vFudge, 0.0f, 0.0f, fTargetDist - fAnimDist);
    Qtn_RotPoint(&vFudge, &vFudge, &pObj->qtn);
    ObjCharacter_InitSimplePosFudge(pObj, &vFudge, pChar->nTime + 20, pChar->nTime + 220);
}

/*
================
ObjCharacter_ScriptSetCombatTarget

Arguments: the character and its new target
================
*/
s32 ObjCharacter_ScriptSetCombatTarget(PtrVirtualMachine pMachine)
{
    sObjGame *pObj = Script_GetGameObjectArg(pMachine, 1);
    sObjGame *pTarget = Script_GetGameObjectArg(pMachine, 2); // our name
    sObjCharacter *pCharacter = ((sObjInteractive *) pObj->pInfo)->pInfo;

    pCharacter->pCombatTarget = pTarget;

    return 0;
}

/*
================
ObjCharacter_ScriptGetClosestCharacter

Gives a script the active character that is nearest to an object. A character itself is the nearest to it
================
*/
s32 ObjCharacter_ScriptGetClosestCharacter(PtrVirtualMachine pMachine)
{
    sObjGame *pCaller = Script_GetGameObjectArg(pMachine, 1);
    void *pClosest = NULL;
    f32 fDistance1 = 0.0f; // guess: the 0. The debug info shows only that it has a start value
    f32 fDistance2 = FLT_MAX;
    sVec3 diff;
    sObjActive *pObjActive = ObjActive_GetObjGameActiveList()->interactive.character.all.pHead;

    while (pObjActive) {
        Vec3_Sub(&diff, &pCaller->pos, &pObjActive->pObj->pos);
        fDistance1 = Vec3_LenSquared(&diff);

        if (fDistance1 < fDistance2) {
            fDistance2 = fDistance1;
            pClosest = pObjActive->pObj;
        }

        pObjActive = pObjActive->pNext;
    }

    Script_ReturnGameObject(pMachine, pClosest);

    return 1;
}

/*
================
ObjCharacter_DropToFloor

Puts the character's place in the level on the floor below it, and the character there
================
*/
void ObjCharacter_DropToFloor(sObjGame *pObj)
{
    sObjInteractive *pInteractive = pObj->pInfo;
    sObjCharacter *pChar = pInteractive->pInfo;
    sVec3 point0;
    sVec3 point1;
    f32 dist;

    // From the top of the box that it collides with 1000 units down
    Vec3_Add(&point0, &pObj->pos, &pChar->colData.vColOffset);
    point0.y += pChar->colData.vColVol.y;
    Vec3_Copy(&point1, &point0);
    point1.y -= 1000.0f;

    if (Col_FindFirstObstruction(pObj->pCell, &point0, &point1, NULL, NULL, &dist)) {
        dist -= pChar->colData.vColOffset.y + pChar->colData.vColVol.y;
        pInteractive->startPos.y -= dist;
        Vec3_Copy(&pObj->pos, &pInteractive->startPos);
    }

    Vec3_Copy(&pChar->animOutput.vFloorOffset, &pChar->pAnimSet->animSkel.aNode[0].pos);
    Vec3_Copy(&pChar->animOutput.aPos[0], &pObj->pos);
    Vec3_AddEq(&pChar->animOutput.aPos[0], &pChar->animOutput.vFloorOffset);
    Vec3_AddEq(&pChar->animCtrl.vCurPos, &pChar->animOutput.aPos[0]);
}

/*
================
ObjCharacter_DrawSkel

Draws the bones of a character, for the developers. The colour for the joints isn't used
================
*/
static void ObjCharacter_DrawSkel(sObjCharacter *pChar, sRdrRGBA *pColPivot, sRdrRGBA *pColLink)
{
    sVec3 vDir;
    s32 nNode;
    s32 nParent;

    for (nNode = 0; nNode < pChar->pAnimSet->animSkel.numNodes; nNode++) {
        nParent = pChar->pAnimSet->animSkel.aNode[nNode].parent;

        if (nParent != -1) {
            Vec3_Sub(&vDir, &pChar->animOutput.aPos[nParent], &pChar->animOutput.aPos[nNode]);
            Dbg_DrawVector(&pChar->animOutput.aPos[nNode], &vDir, pColLink);
        }
    }
}

/*
================
ObjCharacter_UpdateLeftHandObjPos

What the character holds in its left hand goes with the hand
================
*/
static void ObjCharacter_UpdateLeftHandObjPos(sObjGame *pObj)
{
    sObjCharacter *pChar = ((sObjInteractive *) pObj->pInfo)->pInfo;

    if (pChar->pLeftHandObj) {
        s32 nNode = pChar->anJoint[CHARACTER_LIMB_LHAND] + 2;
        sObjObject *pHandObj = ((sObjInteractive *) pChar->pLeftHandObj->pInfo)->pInfo;

        Vec3_Copy(&pChar->pLeftHandObj->pos, &pChar->animOutput.aPos[nNode]);
        Mat33_Copy(&pChar->pLeftHandObj->mat, &pChar->animOutput.aMat[nNode]);

        if (pHandObj->variant == OBJ_OBJECT_VARIANT_HANDWEAPON) {
            ObjObjectHandWeapon_Update(pChar->pLeftHandObj);
        }
    }
}

/*
================
ObjCharacter_UpdateRightHandObjPos

What the character holds in its right hand goes with the hand. A weapon for the hand points at a place that is fixed in the hand's space

================
*/
static void ObjCharacter_UpdateRightHandObjPos(sObjGame *pObj)
{
    sObjCharacter *pChar = ((sObjInteractive *) pObj->pInfo)->pInfo;

    if (pChar->pRightHandObj) {
        s32 nNode = pChar->anJoint[CHARACTER_LIMB_RHAND] + 2;
        sObjObject *pHandObj = ((sObjInteractive *) pChar->pRightHandObj->pInfo)->pInfo;

        Vec3_Copy(&pChar->pRightHandObj->pos, &pChar->animOutput.aPos[nNode]);
        Mat33_Copy(&pChar->pRightHandObj->mat, &pChar->animOutput.aMat[nNode]);

        if (pHandObj->variant == OBJ_OBJECT_VARIANT_HANDWEAPON) {
            sVec3 vPos1 = { -22.32f, -45.552f, 86.176f };
            sVec3 vPos2;

            Vec3_MulMat(&vPos2, &vPos1, &pChar->animOutput.aMat[nNode]);
            Vec3_AddEq(&vPos2, &pChar->animOutput.aPos[nNode]);
            Mat33_SetLookAtUp(&pChar->pRightHandObj->mat, &pChar->animOutput.aPos[nNode], &vPos2);
            ObjObjectHandWeapon_Update(pChar->pRightHandObj);
        }
    }
}

/*
================
ObjCharacter_UpdateAnimation

Works out the character's skeleton for this frame and puts the character where its animation has moved it
================
*/
static void ObjCharacter_UpdateAnimation(sObjGame *pObj)
{
    sObjCharacter *pChar = ((sObjInteractive *) pObj->pInfo)->pInfo;

    Timer_StartSection(TIMER_CHAR_ANIMATION);

    if (pChar->nAnim != -1) {
        sVec3 vDir;

        if (pChar->bBlending) {
            Anim_OutputBlend(&pChar->animOutput, &pChar->animCtrl, &pChar->animCtrlBlend, pChar->nTime, &gNullVec3, &pObj->qtn);
        } else {
            Anim_OutputFrame(&pChar->animOutput, &pChar->animCtrl, MAX(pChar->animCtrl.startTime, pChar->nTime), &gNullVec3, &pObj->qtn);
        }

        if (pChar->variant == OBJ_CHARACTER_VARIANT_PLAYER) {
            if (pChar->nMoveSet == PLAYER_MOVE_STAIR_CLIMB_UP || pChar->nMoveSet == PLAYER_MOVE_STAIR_CLIMB_DOWN) {
                pChar->animOutput.vFloorOffset.y += 15.0f;
            }
        }

        pChar->animOutput.vFloorOffset.y -= 5.0f;
        Vec3_Add(&pObj->pos, &pChar->animOutput.aPos[0], &pChar->animOutput.vFloorOffset);

        if (ObjCharacter_UpdatePosFudge(pObj, pChar->nTime, &vDir)) {
            Vec3_AddEq(&pObj->pos, &vDir);
            ObjCharacter_SetPosition(pObj, &pObj->pos);
        }
    }

    // The change to the next animation is complete: that one is the present one now
    if (pChar->bBlending == TRUE && pChar->nTime > pChar->animCtrl.endBlendTime) {
        sQtn qtnTemp;

        Qtn_Mult(&qtnTemp, &pChar->animCtrl.qatBlndRot, &pObj->qtn);
        Qtn_Copy(&pObj->qtn, &qtnTemp);
        Qtn_ToMat(&pObj->mat, &pObj->qtn);

        pChar->animCtrl = pChar->animCtrlBlend;
        pChar->bBlending = FALSE;
        pChar->animCtrl.startTime = Math_FToLTrunc(MAX((f32) pChar->animCtrlBlend.startTime
                - (f32) pChar->animCtrlBlend.startFrame * pChar->animCtrlBlend.frameLen, 0.0f));
        pChar->animCtrl.startFrame = 0;
    }

    ObjCharacter_UpdateLimbRotation(pObj);

    ObjCharacter_UpdateLeftHandObjPos(pObj);
    ObjCharacter_UpdateRightHandObjPos(pObj);

    ObjCharacter_UpdateTriggers(pObj);

    ObjCharacter_UpdateAction(pObj);

    Timer_StopSection(TIMER_CHAR_ANIMATION);
}

/*
================
ObjCharacter_InstallAnimation

Starts an animation: with a transition from the present one, or at once without one. -1 is none
================
*/
static void ObjCharacter_InstallAnimation(sObjGame *pObj, sTransition *pTran, s32 nStartTime, s32 nAnim)
{
    sObjCharacter *pChar = ((sObjInteractive *) pObj->pInfo)->pInfo;

    pChar->nLastAnim = pChar->nAnim;
    pChar->nAnim = nAnim;

    if (nAnim == -1) {
        pChar->bBlending = FALSE;
    } else if (!pTran) {
        Anim_Install(&pChar->animCtrl, pChar->pAnimSet->ppAnims[nAnim]);
        pChar->animCtrl.startTime = pChar->nTime + nStartTime;
        Anim_SetRate(&pChar->animCtrl, 30.0f);
        pChar->bBlending = FALSE;
    } else {
        Anim_Install(&pChar->animCtrlBlend, pChar->pAnimSet->ppAnims[nAnim]);
        Anim_SetRate(&pChar->animCtrlBlend, 30.0f);
        Anim_InitBlend(&pChar->animCtrl, &pChar->animCtrlBlend, pTran->nOffset1, pTran->nOffset2, pTran->nBlendWd, pChar->nTime);

        if (pChar->bUseJointLocking) {
            pChar->animCtrl.nJointLock = pTran->nJointLock;
        }

        if (pTran->angleBlend) {
            Qtn_SetFromAxisAngle(&pChar->animCtrl.qatBlndRot, &gvWorldUp, pTran->angleBlend);
        }

        pChar->bBlending = TRUE;
    }
}

/*
================
ObjCharacter_UpdateFacing

Turns the character. It faces where its function for that says, or keeps its direction if its movements go to all sides, or faces where
it is told to go, and each time it goes 40% of the way there. While it plays a turning animation only the rotation for the end of that one
is worked out
================
*/
static void ObjCharacter_UpdateFacing(sObjGame *pObj, sVec3 *pvInput)
{
    sQtn desiredDirQtn;
    sQtn newDirQtn;
    sMat33 moveMat;
    sObjCharacter *pChar = ((sObjInteractive *) pObj->pInfo)->pInfo;
    BOOL bTurn = FALSE;
    sVec3 vFacing;

    Mat33_SetIdentity(&moveMat);

    if (pChar->pFnTargetFacing && pChar->pFnTargetFacing(pObj, &vFacing)) {
        moveMat.Zx = vFacing.x;
        moveMat.Zz = vFacing.z;
    } else if (pChar->eAction != CHAR_ACTION_NONE && pChar->eAction != CHAR_ACTION_TURNABLE) {
        if (pChar->eAction != CHAR_ACTION_TURN || !(pChar->nState & 0x1)) {
            return;
        }

        bTurn = TRUE;

        if (pvInput->x == 0.0f && pvInput->z == 0.0f) {
            return;
        }

        moveMat.Zx = pvInput->x;
        moveMat.Zz = pvInput->z;
    } else if (pChar->pMoveSet->nFlags & 0x1) {
        moveMat.Zx = pObj->mat.Zx;
        moveMat.Zz = pObj->mat.Zz;
    } else {
        if (pvInput->x == 0.0f && pvInput->z == 0.0f) {
            return;
        }

        moveMat.Zx = pvInput->x;
        moveMat.Zz = pvInput->z;
    }

    moveMat.Xx = moveMat.Zz;
    moveMat.Xz = -moveMat.Zx;

    Qtn_FromMat(&desiredDirQtn, &moveMat);

    if (bTurn) {
        Qtn_MultInvRight(&pChar->animCtrl.qatBlndRot, &desiredDirQtn, &pChar->qtnActionStartRot);
    } else {
        // What the animation on its way in turns the character by is left out
        if (pChar->bBlending && !Qtn_IsIdentity(&pChar->animCtrl.qatBlndRot)) {
            sQtn qtnTmp;

            Qtn_MultInvRight(&qtnTmp, &desiredDirQtn, &pChar->animCtrl.qatBlndRot);
            Qtn_Copy(&desiredDirQtn, &qtnTmp);
        }

        Qtn_Slerp(&newDirQtn, &pObj->qtn, &desiredDirQtn, 0.4f);
        Qtn_Copy(&pObj->qtn, &newDirQtn);
        Qtn_ToMat(&pObj->mat, &pObj->qtn);

        if (pChar->pMoveSet->nFlags & 0x1) {
            if (pChar->pMoveSet->nFlags & 0x4) {
                pChar->angleFacingToMove = Math_ArcTan2(pvInput->x, pvInput->z);
                pChar->angleFacingToMove -= Math_ArcTan2(moveMat.Zx, moveMat.Zz);
            } else {
                pChar->angleFacingToMove = Math_ArcTan2(pvInput->x, pvInput->z);
            }
        } else {
            pChar->angleFacingToMove = 0;
        }
    }

    Qtn_Normalise(&pObj->qtn);
}

/*
================
ObjCharacter_UpdateAction

Goes on with what the character is doing. For a blow it looks which of the opponents in reach the hand, the foot or the weapon hits in the
frames that the animation's triggers mark. When things are picked up, put down, used or placed, the trigger tells when that happens
================
*/
static BOOL ObjCharacter_UpdateAction(sObjGame *pObj)
{
    sObjCharacter *pChar = ((sObjInteractive *) pObj->pInfo)->pInfo;

    switch (pChar->eAction) {
        case CHAR_ACTION_HITTING: {
            s32 nFrame = pChar->animCtrl.currFrame;
            s32 nImpactTrigger;

            if (!(pChar->nState & 0x1)) {
                return FALSE;
            }

            nImpactTrigger = Anim_FindTriggerAtFrame(pChar->pActionAnim, nFrame, 0x2);

            if (nImpactTrigger != -1) {
                sVec3 vJointPos;
                sAnimTrigger *pTrigger = &pChar->pActionAnim->pTriggers[nImpactTrigger];
                s32 nHitJoint = pTrigger->nJoint;
                f32 fPushOutDistance = pTrigger->nData2;
                u32 nOpp;
                sVec3 vDist;
                sVec3 vWeaponMin;
                sVec3 vWeaponMax;
                BOOL bUsingWeapon = FALSE;
                sVec3 vImpactPos;

                // Which hit of the animation is this one?
                pChar->nImpacts = 0;

                for (nOpp = 0; nOpp < nImpactTrigger; nOpp++) {
                    if (pChar->pActionAnim->pTriggers[nOpp].nFlags & 0x2) {
                        pChar->nImpacts++;
                    }
                }

                if (nHitJoint != -1) {
                    Vec3_Copy(&vJointPos, &pChar->animOutput.aPos[nHitJoint]);

                    // The trigger can say how far the blow reaches, whatever the animation does
                    if (pTrigger->nData3 != 0) {
                        f32 fHeight = vJointPos.y;

                        Vec3_Sub(&vJointPos, &vJointPos, &pChar->animOutput.aPos[0]);
                        vJointPos.y = 0.0f;
                        Vec3_Normalise(&vJointPos);
                        Vec3_Scale(&vJointPos, pTrigger->nData3);
                        Vec3_AddEq(&vJointPos, &pChar->animOutput.aPos[0]);
                        vJointPos.y = fHeight;
                    }
                }

                if (pChar->pRightHandObj && Obj_IsHandWeapon(pChar->pRightHandObj)) {
                    sObjObjectHandWeapon *pHandWeapon = ((sObjObject *) ((sObjInteractive *) pChar->pRightHandObj->pInfo)->pInfo)->pInfo;

                    Vec3_Copy(&vWeaponMax, &pHandWeapon->vCollisionMaxPos);
                    Vec3_Copy(&vWeaponMin, &pHandWeapon->vCollisionMinPos);
                    bUsingWeapon = TRUE;

                    if (pTrigger->nData3 != 0) {
                        f32 fHeight = vWeaponMax.y;

                        Vec3_Sub(&vWeaponMax, &vWeaponMax, &pChar->animOutput.aPos[0]);
                        vWeaponMax.y = 0.0f;
                        Vec3_Normalise(&vWeaponMax);
                        Vec3_Scale(&vWeaponMax, pTrigger->nData3);
                        Vec3_AddEq(&vWeaponMax, &pChar->animOutput.aPos[0]);
                        vWeaponMax.y = fHeight;
                    }
                }

                // From the second frame of a hit on there is a last position, too
                if (nImpactTrigger == pChar->nImpactTrigger) {
                    for (nOpp = 0; nOpp < pChar->nNeighbourhoodOpps; nOpp++) {
                        sObjGame *pOpp = pChar->apNeighbourhoodOpps[nOpp];
                        sObjCharacter *pCharOpp = ((sObjInteractive *) pOpp->pInfo)->pInfo;
                        f32 fStrength = pTrigger->nData1;
                        s32 nCharID = ObjActive_GetTablePosition(pObj);
                        s32 nOppID = ObjActive_GetTablePosition(pOpp); // our name
                        PtrObjActiveObjTable pDistInfo = ObjActive_GetObjInfo(nOppID, nCharID);
                        BOOL bHit = FALSE;

                        if (pCharOpp->nLastImpactReceived == pChar->nImpactCount + nImpactTrigger) {
                            if (pChar->variant == OBJ_CHARACTER_VARIANT_PLAYER && pChar->anImpactHistory[pChar->nImpacts] == 0) {
                                printf("\n%d : Impact Missed: Hit before?\n", pChar->nTime);
                            }

                            continue;
                        }

                        if (nHitJoint != -1) {
                            Vec3_Set(&vImpactPos, pObj->pos.x, vJointPos.y, pObj->pos.z);

                            if (ObjCharacter_CheckTriangleCollision(pOpp, &vJointPos, &pChar->vLastImpactPos, &pObj->pos)) {
                                bHit = TRUE;
                            }
                        }

                        if (!bHit && bUsingWeapon) {
                            Vec3_Set(&vImpactPos, pObj->pos.x, vWeaponMax.y, pObj->pos.z);

                            if (ObjCharacter_CheckTriangleCollision(pOpp, &vWeaponMax, &pChar->vLastWeaponMax, &pObj->pos)) {
                                bHit = TRUE;
                            } else if (ObjCharacter_CheckTriangleCollision(pOpp, &vWeaponMin, &pChar->vLastWeaponMin, &pObj->pos)) {
                                bHit = TRUE;
                            } else if (ObjCharacter_CheckTriangleCollision(pOpp, &vWeaponMin, &vWeaponMax, &pObj->pos)) {
                                bHit = TRUE;
                            } else if (ObjCharacter_CheckTriangleCollision(pOpp, &pChar->vLastWeaponMin, &pChar->vLastWeaponMax, &pObj->pos)) {
                                bHit = TRUE;
                            }
                        }

                        if (bHit) {
                            pChar->anImpactHistory[pChar->nImpacts]++;
                            pCharOpp->nLastImpactReceived = pChar->nImpactCount + nImpactTrigger;

                            // The opponent blocks this character: the blow stops here
                            if (pCharOpp->eAction == CHAR_ACTION_BLOCK && pCharOpp->pObjPendingAction == pObj) {
                                ObjCharacter_Pause(pObj, 100);
                                ObjCharacter_QueueAnimation(pObj, pChar->pMoveSet->nStaticAnim, pChar->nTime, TRUE);
                                ObjCharacter_SetAction(pObj, CHAR_ACTION_MISC);
                                return TRUE;
                            }

                            Vec3_Copy(&vDist, &pDistInfo->dirVector);
                            vDist.y = 0.0f;

                            if (!ObjCharacter_IsOutsideBlend(pOpp)) {
                                printf("\n%d : Impact: Can't react SNAPPING OUT OF ANIM!\n", pCharOpp->nTime);
                                ObjCharacter_SnapBlendCurrentTransition(pOpp);
                            }

                            pCharOpp->pFnImpactResponse(pOpp, fStrength, CHARACTER_IMPACT_BLUNT, TRUE, &vImpactPos, &vDist, fPushOutDistance);
                        }
                    }
                }

                Vec3_Copy(&pChar->avImpactHistory[pChar->nLastImpact][0], pChar->apvJointPos[CHARACTER_LIMB_PELVIS]);

                if (bUsingWeapon) {
                    Vec3_Copy(&pChar->avImpactHistory[pChar->nLastImpact][1], &vWeaponMax);
                } else {
                    Vec3_Copy(&pChar->avImpactHistory[pChar->nLastImpact][1], &vJointPos);
                }

                pChar->nLastImpact++;

                if (pChar->nLastImpact >= 100) {
                    pChar->nLastImpact = 0;
                }

                Vec3_Copy(&pChar->vLastImpactPos, &vJointPos);
                Vec3_Copy(&pChar->vLastWeaponMin, &vWeaponMin);
                Vec3_Copy(&pChar->vLastWeaponMax, &vWeaponMax);
            }

            pChar->nImpactTrigger = nImpactTrigger;
            break;
        }

        case CHAR_ACTION_PUSH_OBJECT:
        case CHAR_ACTION_PULL_OBJECT: {
            sObjObject *pObject;
            sVec3 vMove;

            // The object goes as far as the character has gone
            Vec3_Sub(&vMove, &pObj->pos, &pChar->colData.vLastPos);
            vMove.y = 0.0f;
            Vec3_AddEq(&pChar->pObjPendingAction->pos, &vMove);
            pObject = ((sObjInteractive *) pChar->pObjPendingAction->pInfo)->pInfo;
            Vec3_AddEq(&pObject->dynobOutput.pos, &vMove);
            break;
        }

        case CHAR_ACTION_TRIGGER: {
            s32 nTrigger = Anim_FindTrigger(pChar->pActionAnim, -1, 0x20);

            if (!(pChar->nState & 0x1)) {
                return FALSE;
            }

            if (nTrigger != -1 && (s32) pChar->pActionAnim->pTriggers[nTrigger].nStart < pChar->animCtrl.currFrame) {
                pChar->pObjPendingAction->objMsg.msg = OBJ_MSG_TRIGGER;
                pChar->eAction = CHAR_ACTION_MISC;
            }

            break;
        }

        case CHAR_ACTION_PLACE_OBJECT: {
            s32 nTrigger = Anim_FindTrigger(pChar->pActionAnim, -1, 0x20);

            if (!(pChar->nState & 0x1)) {
                return FALSE;
            }

            if (nTrigger != -1 && (s32) pChar->pActionAnim->pTriggers[nTrigger].nStart < pChar->animCtrl.currFrame) {
                sObjGame *pObjUse;

                pObjUse = ObjCharacter_RemoveInventoryItem(pObj, pChar->pObjPendingUse);
                ((sObjObject *) ((sObjInteractive *) pObjUse->pInfo)->pInfo)->properties &= ~0x2;
                pObjUse->objMsg.msg = OBJ_MSG_TRIGGER;
                Vec3_Copy(&pObjUse->pos, &pChar->pObjPendingAction->pos);
                Mat33_Copy(&pObjUse->mat, &pChar->pObjPendingAction->mat);

                if (pObjUse != pChar->pObjPendingUse) {
                    ObjActive_AddObj(pObjUse);
                }

                if (!Obj_IsProjectile(pObjUse)) {
                    pChar->pObjPendingAction->objMsg.msg = OBJ_MSG_TRIGGER;
                }

                pChar->eAction = CHAR_ACTION_MISC;
            }

            break;
        }

        case CHAR_ACTION_PICK_UP: {
            s32 nTrigger = Anim_FindTrigger(pChar->pActionAnim, -1, 0x20);

            if (!(pChar->nState & 0x1)) {
                return FALSE;
            }

            if (nTrigger != -1 && (s32) pChar->pActionAnim->pTriggers[nTrigger].nStart < pChar->animCtrl.currFrame) {
                sObjInteractive *pObjInt = pChar->pObjPendingAction->pInfo;

                if (pObjInt->usage == OBJ_USAGE_CARRY || ((sObjObject *) pObjInt->pInfo)->variant == OBJ_OBJECT_VARIANT_HANDWEAPON) {
                    ObjCharacter_SetRightHandObj(pObj, pChar->pObjPendingAction);
                } else {
                    s32 i;
                    BOOL bFoundChild = FALSE;

                    // What the object holds goes into the inventory instead of it
                    for (i = 0; i < pObjInt->numScriptMsgs; i++) {
                        if (pObjInt->pScriptMsg[i].type == OBJ_SCRMSG_CREATE) {
                            sObjGame *pChild = pObjInt->pScriptMsg[i].pObjGame; // our name

                            ObjCharacter_AddInventoryItem(pObj, pChild, pObjInt->pScriptMsg[i].value);

                            bFoundChild = TRUE;
                            ObjActive_RemoveObj(pChar->pObjPendingAction);
                        }
                    }

                    if (!bFoundChild) {
                        u32 nInv = ObjCharacter_AddInventoryItem(pObj, pChar->pObjPendingAction, 1);

                        ObjActive_RemoveObj(pChar->pObjPendingAction);

                        // It has only raised the number of what was there
                        if (pChar->apObjInventory[nInv] != pChar->pObjPendingAction) {
                            ObjInstanceManager_Free(pChar->pObjPendingAction);
                        }
                    }
                }

                pChar->eAction = CHAR_ACTION_MISC;
            }

            break;
        }

        case CHAR_ACTION_PUT_DOWN: {
            s32 nTrigger = Anim_FindTrigger(pChar->pActionAnim, -1, 0x20);

            if (!(pChar->nState & 0x1)) {
                return FALSE;
            }

            if (nTrigger != -1 && (s32) pChar->pActionAnim->pTriggers[nTrigger].nStart < pChar->animCtrl.currFrame) {
                if (pChar->pLeftHandObj) {
                    Mat33_SetIdentity(&pChar->pLeftHandObj->mat);
                    Qtn_Set(&pChar->pLeftHandObj->qtn, 1.0f, 0.0f, 0.0f, 0.0f);
                }

                if (pChar->pRightHandObj) {
                    Mat33_SetIdentity(&pChar->pRightHandObj->mat);
                    Qtn_Set(&pChar->pRightHandObj->qtn, 1.0f, 0.0f, 0.0f, 0.0f);
                }

                ObjCharacter_SetLeftHandObj(pObj, NULL);
                ObjCharacter_SetRightHandObj(pObj, NULL);
                pChar->eAction = CHAR_ACTION_MISC;
            }

            break;
        }
    }

    return FALSE;
}

/*
================
ObjCharacter_CheckTriangleCollision

Does the character touch this triangle? The character is an upright cylinder, lower and wider when unconscious. From above the triangle
counts with all its area, however high it is there
================
*/
static BOOL ObjCharacter_CheckTriangleCollision(sObjGame *pObj, sVec3 *pV1, sVec3 *pV2, sVec3 *pV3)
{
    sObjCharacter *pChar = ((sObjInteractive *) pObj->pInfo)->pInfo;
    f32 fMinY = pV1->y;
    f32 fMaxY = pV1->y;
    sVec2 vPos;
    sVec2 pvTri[3];
    f32 fHeight;
    f32 fRadius;

    if (pChar->bUnconscious) {
        fHeight = 30.0f;
        fRadius = 80.0f;
    } else {
        fHeight = 170.0f;
        fRadius = 40.0f;
    }

    if (pV2->y < fMinY) {
        fMinY = pV2->y;
    } else {
        fMaxY = pV2->y;
    }

    if (pV3->y < fMinY) {
        fMinY = pV2->y; // BUG: should be pV3
    } else if (pV3->y > fMaxY) {
        fMaxY = pV3->y;
    }

    if (pObj->pos.y + fHeight < fMinY) {
        return FALSE;
    }

    if (pObj->pos.y > fMaxY) {
        return FALSE;
    }

    Vec2_Set(&pvTri[0], pV1->x, pV1->z);
    Vec2_Set(&pvTri[1], pV2->x, pV2->z);
    Vec2_Set(&pvTri[2], pV3->x, pV3->z);
    Vec2_Set(&vPos, pObj->pos.x, pObj->pos.z);

    return Col_Tri2DCircleIntersect(pvTri, &vPos, fRadius);
}

/*
================
ObjCharacter_CheckImpact

Does a hand or foot of the character, which has moved from pvLast to pvPos, hit an opponent? It does when it comes within 40 units of
them. An opponent on their feet is hit at any height. pvLast is NULL when there is no earlier point
================
*/
static BOOL ObjCharacter_CheckImpact(sObjGame *pObj, sObjGame *pOpp, sVec3 *pvPos, sVec3 *pvLast)
{
    sObjCharacter *pChar = ((sObjInteractive *) pObj->pInfo)->pInfo;
    sObjCharacter *pCharOpp = ((sObjInteractive *) pOpp->pInfo)->pInfo;
    sVec3 vOppPos;
    sVec3 vDist;

    if (pCharOpp->bUnconscious) {
        Vec3_ClosestPointOnLineSeg(&vOppPos, pCharOpp->apvJointPos[CHARACTER_LIMB_LFOOT], pCharOpp->apvJointPos[CHARACTER_LIMB_HEAD], pvPos);
    } else {
        Vec3_Copy(&vOppPos, &pOpp->pos);
    }

    if (pvLast) {
        if (!pCharOpp->bUnconscious) {
            sVec2 vPos;
            sVec2 pvTri[3];

            // From above: is the opponent in what the arm or the leg has swept over?
            Vec2_Set(&pvTri[0], pvLast->x, pvLast->z);
            Vec2_Set(&pvTri[1], pvPos->x, pvPos->z);
            Vec2_Set(&pvTri[2], pObj->pos.x, pObj->pos.z);
            Vec2_Set(&vPos, vOppPos.x, vOppPos.z);

            if (Col_PtInTri2D(&vPos, pvTri)) {
                return TRUE;
            }
        }

        // The way of the hand or foot
        Vec3_ClosestPointOnLineSeg(&vDist, pvLast, pvPos, &vOppPos);
        Vec3_SubEq(&vDist, &vOppPos);

        if (!pCharOpp->bUnconscious) {
            vDist.y = 0.0f;
        }

        if (Vec3_LenSquared(&vDist) <= 1600.0f) {
            return TRUE;
        }
    }

    // The arm or the leg itself, from the pelvis on
    Vec3_ClosestPointOnLineSeg(&vDist, pChar->apvJointPos[CHARACTER_LIMB_PELVIS], pvPos, &vOppPos);
    Vec3_SubEq(&vDist, &vOppPos);

    if (!pCharOpp->bUnconscious) {
        vDist.y = 0.0f;
    }

    if (Vec3_LenSquared(&vDist) < 1600.0f) {
        return TRUE;
    }

    return FALSE;
}

/*
================
ObjCharacter_UpdatePosFudge

How far the character has to be moved since the last time, apart from its animation. The movements for that stand one behind the other in
a ring, those that are over make way for the next. Returns FALSE if there is nothing to move
================
*/
static BOOL ObjCharacter_UpdatePosFudge(sObjGame *pObj, u32 nTime, sVec3 *pvShift)
{
    sObjCharacter *pChar = ((sObjInteractive *) pObj->pInfo)->pInfo;
    u32 nLastTime = pChar->nLastFudgeTime;
    BOOL bFudge = FALSE;

    pChar->nLastFudgeTime = nTime;

    while (pChar->aFudgePos[pChar->nFudge].nStartTime != -1) {
        u32 nEndTime;
        sCharPosFudge *pFudge = &pChar->aFudgePos[pChar->nFudge];

        if (pFudge->nStartTime >= nTime) {
            return bFudge;
        }

        nLastTime = MAX(pFudge->nStartTime, nLastTime);

        if (pFudge->nEndTime <= nTime) {
            nEndTime = pFudge->nEndTime;
            pFudge->nStartTime = -1;
            pChar->nFudge = (pChar->nFudge + 1) % 5;
        } else {
            nEndTime = nTime;
        }

        if (nLastTime < nEndTime) {
            if (bFudge) {
                sVec3 vTmp;

                Vec3_ScaleCopy(&vTmp, &pFudge->vSpeed, nEndTime - nLastTime);
                Vec3_AddEq(pvShift, &vTmp);
            } else {
                Vec3_ScaleCopy(pvShift, &pFudge->vSpeed, nEndTime - nLastTime);
            }

            bFudge = TRUE;
        }

        if (nEndTime == nTime) {
            return TRUE;
        }
    }

    return bFudge;
}

/*
================
ObjCharacter_FindDistanceForAnim

How far an animation will move the character. The part that is lost in the transition to it is taken off
================
*/
static void ObjCharacter_FindDistanceForAnim(sObjGame *pObj, s32 nAnim, sVec3 *pvAnimDist)
{
    sObjCharacter *pChar = ((sObjInteractive *) pObj->pInfo)->pInfo;
    sAnim *pAnim = pChar->pAnimSet->ppAnims[nAnim];
    sTransitionSet *pTransSet;
    sVec3 vPos1;
    sVec3 vPos2;

    Vec3_Copy(pvAnimDist, &pAnim->vTotalDistance);

    pTransSet = AnimSet_GetTransitionSet(pChar->pAnimSet, pChar->nAnim, nAnim);

    if (pTransSet && pTransSet->nTransitions != 0) {
        if (pTransSet->pTrans->nJointLock != -1) {
            Anim_GetFrame(pAnim, 0, FALSE, NULL, &vPos1);
            Anim_GetFrame(pAnim, pTransSet->pTrans->nOffset2 + pTransSet->pTrans->nBlendWd, FALSE, NULL, &vPos2);
            Vec3_SubEq(&vPos2, &vPos1);
            Vec3_SubEq(pvAnimDist, &vPos2);
        }
    }

    pvAnimDist->y += pChar->animCtrl.pAnim->vTotalDistance.y;
}

/*
================
ObjCharacter_UpdateLimbRotation

Turns the limbs that have something to look at or to point to towards it, over what the animation does with them. Each limb goes there
and back in 20 steps, and changes from one point to another in as many. A point outside of a limb's limits counts as none
================
*/
static void ObjCharacter_UpdateLimbRotation(sObjGame *pObj)
{
    sObjCharacter *pChar = ((sObjInteractive *) pObj->pInfo)->pInfo;
    sQtn qtnTurn;
    float fNorm;
    u32 i;
    u32 k;
    sCharLimbTurn *pLimbTurn;
    sVec3 *pvTarget;
    f32 afWeight[6];

    for (i = 0; i < CHARACTER_LIMB_TOTAL; i++) {
        pLimbTurn = &pChar->aLimbTurn[i];

        if (pChar->eAction == CHAR_ACTION_NONE || pChar->eAction == CHAR_ACTION_TURNABLE) {
            pvTarget = pLimbTurn->pvTargetNew;
        } else {
            pvTarget = NULL;
        }

        if (pvTarget) {
            sVec3 vDist;
            f32 fAngleDiff;
            sVec3 vForward;

            Vec3_Sub(&vDist, pvTarget, pChar->apvJointPos[i]);
            Vec3_Normalise(&vDist);
            Vec3_MulMat(&vForward, &pLimbTurn->vForward, &pObj->mat);
            fAngleDiff = Vec3_Dot(&vDist, &vForward);

            if (fAngleDiff < pLimbTurn->fMinLimit || fAngleDiff > pLimbTurn->fMaxLimit) {
                pvTarget = NULL;
            } else {
                sVec3 vRight;

                Vec3_Set(&vRight, vForward.z, vForward.y, -vForward.x);

                if (Vec3_Dot(&vDist, &vRight) > 0.0f) {
                    fAngleDiff = (1.0f - fAngleDiff) * 0.5f;
                } else {
                    fAngleDiff = (fAngleDiff - 1.0f) * 0.5f;
                }

                // Nothing reads what comes out of this. The original works out both absolute values and has room for two statements; what they did
                // with them is a guess
                fAngleDiff = Math_Fabs(fAngleDiff) - Math_Fabs(pLimbTurn->fTurn);
                fAngleDiff = MAX(MIN(fAngleDiff, 1.0f), 0.0f);
            }
        }

        if (!pvTarget != !pLimbTurn->pvTarget) {
            if (pvTarget) {
                pLimbTurn->bTurn = TRUE;
                pLimbTurn->fTurn = MAX(MIN(pLimbTurn->fTurn, 1.0f), 0.0f);
            } else {
                pLimbTurn->bTurn = FALSE;
                pLimbTurn->fTurn = MAX(MIN(pLimbTurn->fTurn, 1.0f), 0.0f);
            }
        }

        if (pLimbTurn->bTurn && pLimbTurn->pvTarget != pvTarget) {
            if (pLimbTurn->pvTarget) {
                pLimbTurn->fTargetSwitch = 0.0f;
                Qtn_Copy(&pLimbTurn->qtnBlendFrom, &pLimbTurn->qtnLast);
            }

            pLimbTurn->pvTarget = pvTarget;
        }

        if (!pLimbTurn->bTurn) {
            if (pLimbTurn->fTurn < 0.05f) {
                pLimbTurn->fTurn = 0.0f;
                pLimbTurn->pvTarget = NULL;
                continue;
            }

            pLimbTurn->fTurn -= 0.05f;
        } else {
            pLimbTurn->fTurn = MIN(pLimbTurn->fTurn + 0.05f, 1.0f);
        }

        {
            sQtn qtnHoriz;
            sQtn qtnVert;
            sVec3 vRight;
            sVec3 vDist;
            tAngle angleForward; // our name
            tAngle angleTarget; // our name
            f32 fDist; // our name

            Vec3_Sub(&vDist, pLimbTurn->pvTarget, pChar->apvJointPos[i]);

            // To the side
            angleForward = Math_ArcTan2(pLimbTurn->vForward.x, pLimbTurn->vForward.z);
            angleTarget = Math_ArcTan2(vDist.x, vDist.z);
            Qtn_SetFromAxisAngle(&qtnHoriz, &gvWorldUp, angleTarget - angleForward);

            // Up and down
            angleForward = Math_ArcTan2(Math_Sqrt(pLimbTurn->vForward.x * pLimbTurn->vForward.x + pLimbTurn->vForward.z * pLimbTurn->vForward.z),
                    pLimbTurn->vForward.y);
            fDist = Math_Sqrt(vDist.x * vDist.x + vDist.z * vDist.z);
            angleTarget = Math_ArcTan2(fDist, vDist.y);
            Vec3_Set(&vRight, vDist.z / fDist, 0.0f, -vDist.x / fDist);
            Qtn_SetFromAxisAngle(&qtnVert, &vRight, angleTarget - angleForward);

            Qtn_Mult(&qtnTurn, &qtnVert, &qtnHoriz);
        }

        pLimbTurn->fTargetSwitch += 0.05f;

        if (pLimbTurn->fTargetSwitch < 1.0f) {
            fNorm = Math_Sin((tAngle) (pLimbTurn->fTargetSwitch * 32768.0f) - 0x4000);
            fNorm = (fNorm + 1.0f) * 0.5f;
            Qtn_Slerp(&qtnTurn, &pLimbTurn->qtnBlendFrom, &qtnTurn, fNorm);
        }

        Qtn_Copy(&pLimbTurn->qtnLast, &qtnTurn);

        if (!pLimbTurn->bTurn) {
            fNorm = Math_Sqr(pLimbTurn->fTurn);
        } else {
            fNorm = pLimbTurn->fTurn;
        }

        for (k = 0; k < pLimbTurn->nParents + 1; k++) {
            afWeight[k] = pLimbTurn->afWeighting[k] * fNorm;
        }

        Anim_RotateNodeHier(&pChar->pAnimSet->animSkel, &pChar->animOutput, pChar->anJoint[i], &qtnTurn, afWeight,
                pLimbTurn->fChildPassdownPercentage, pLimbTurn->nParents);
    }
}

/*
================
ObjCharacter_SnapBlendCurrentTransition

Ends the change to the next animation at once: that one is the present one now
================
*/
void ObjCharacter_SnapBlendCurrentTransition(sObjGame *pObj)
{
    sObjCharacter *pChar = ((sObjInteractive *) pObj->pInfo)->pInfo;

    if (pChar->bBlending) {
        sQtn qtnTemp;

        Qtn_Mult(&qtnTemp, &pChar->animCtrl.qatBlndRot, &pObj->qtn);
        Qtn_Copy(&pObj->qtn, &qtnTemp);
        Qtn_ToMat(&pObj->mat, &pObj->qtn);

        pChar->animCtrl = pChar->animCtrlBlend;
        pChar->bBlending = FALSE;
        pChar->animCtrl.startTime = Math_FToLTrunc(MAX((f32) pChar->animCtrlBlend.startTime
                - (f32) pChar->animCtrlBlend.startFrame * pChar->animCtrlBlend.frameLen, 0.0f));
        pChar->animCtrl.startFrame = 0;
    }
}
