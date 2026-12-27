// obj_characterplayer.c -- the player's character: what the buttons make it do, and what it does by itself at edges, walls and ladders

#include "common.h"
#include "Core/game/maths/inc/ps2_vecmat.h"
#include "Core/game/maths/inc/ps2_qtn.h"
#include "Core/game/maths/inc/maths.h"
#include "Arden/game/GameObj/inc/obj_character.h"
#include "Arden/game/scriptvm/inc/builtin.h"
#include "Core/game/anim/inc/anim_animset.h"
#include "Core/game/maths/inc/mathtrig.h"
#include "Core/game/anim/inc/anim.h"
#include "Arden/game/GameObj/inc/obj_objecthandweapon.h"
#include "Arden/game/GameObj/inc/obj_object.h"
#include "Arden/game/GameObj/inc/obj_game.h"
#include "Arden/game/GameObj/inc/obj_characterplayer.h"
#include "Arden/game/GameObj/inc/obj_characternpc.h"
#include "Arden/game/GameObj/inc/obj_point.h"
#include "Arden/game/GameObj/inc/obj_volume.h"

static BOOL ObjPlayer_Update(sObjGame *pObj);
static void ObjPlayer_Render(sObjGame *pObj);
static BOOL ObjPlayer_TargetFacing(sObjGame *pObj, sVec3 *pvDir);
static BOOL ObjPlayer_CheckForCombatMode(sObjGame *pObj);
static void ObjPlayer_UpdateDecisionMaking(sObjGame *pObj, sVec3 *pvDirection, f32 *pfSpeed);
static BOOL ObjPlayer_ImpactResponse(sObjGame *pObj, f32 fStrength, ECharacterImpact eImpactType,
        BOOL bTriggerAnim, sVec3 *pPos, sVec3 *pDir, f32 fShoveOutDistance);
static void ObjPlayer_SetCombatMode(sObjGame *pObj, BOOL bCombatMode);
static BOOL ObjPlayer_TriggerAction(sObjGame *pObj);
static BOOL ObjPlayer_TriggerAttackAction(sObjGame *pObj);
static BOOL ObjPlayer_TriggerDefensiveAction(sObjGame *pObj);
static BOOL ObjPlayer_TriggerNormalAction(sObjGame *pObj);
static BOOL ObjPlayer_TriggerHangingAction(sObjGame *pObj);
static BOOL ObjPlayer_TriggerClimbingPoleAction(sObjGame *pObj);
static BOOL ObjPlayer_ActionJumpUp(sObjGame *pObj);
static BOOL ObjPlayer_TriggerAutomaticAction(sObjGame *pObj);
static BOOL ObjPlayer_TriggerAutoJump(sObjGame *pObj);
static EPlayerAttack ObjPlayer_FindAttack(sObjGame *pObj, sObjGame **ppOpp);
static sObjGame *ObjPlayer_FindUsableObject(sObjGame *pObj);
static BOOL ObjPlayer_IsCollisionEnabled(sObjGame *pObj);
static f32 ObjPlayer_GetVolume(sObjGame *pObj, f32 fDistance);
static void ObjPlayer_UpdateFacingCycles(sObjGame *pObj);
static void ObjPlayer_UpdateNeighbourhoodOpps(sObjGame *pObj);
static PtrWaypoint ObjPlayer_GetClosestVisibleWaypoint(sObjGame *pObj);

f32 DROPEDGE_DIST_HANGING = 9.0f;
f32 DROPEDGE_HEIGHT_HANGING = -9.0f;
static sVec3 gvWorldUp = { 0.0f, 1.0f, 0.0f };
static sCharacterLimbTurnSettings gPlayerHeadTurnSettings[13] = {
    { 0.4f, 4, { 1.0f, 0.8f, 0.8f, 0.6f, 0.3f }, { 0.0f, 0.0f, 1.0f }, -0.1736482f, 1.0f },
    { 1.0f, 4, { 1.0f, 1.0f, 1.0f, 0.6f, 0.3f }, { 0.0f, 0.0f, 1.0f }, -0.1736482f, 1.0f },
    { 1.0f, 4, { 1.0f, 1.0f, 1.0f, 0.6f, 0.3f }, { 0.0f, 1.0f, 1.0f }, -0.1736482f, 1.0f },
    { 0.1f, 2, { 1.0f, 0.6f, 0.4f, 0.3f, 0.1f }, { 0.0f, 0.0f, 1.0f }, -0.1736482f, 1.0f },
    { 0.0f, 3, { 1.0f, 0.5f, 0.2f, 0.6f, 0.3f }, { 0.0f, 0.0f, 1.0f }, -0.1736482f, 1.0f },
    { 0.0f, 3, { 1.0f, 0.7f, 0.5f, 0.3f, 0.3f }, { 0.0f, 0.0f, 1.0f }, -1.0f, 0.1736482f },
    { 0.0f, 3, { 1.0f, 0.7f, 0.5f, 0.3f, 0.3f }, { 0.0f, 0.0f, 1.0f }, -1.0f, 0.1736482f },
    { 0.0f, 3, { 1.0f, 0.7f, 0.5f, 0.3f, 0.3f }, { 0.0f, 0.0f, 1.0f }, -1.0f, 0.1736482f },
    { 0.0f, 3, { 1.0f, 0.7f, 0.5f, 0.3f, 0.3f }, { 0.0f, 0.0f, 1.0f }, -0.1736482f, 1.0f },
    { 0.0f, 3, { 1.0f, 0.7f, 0.5f, 0.3f, 0.3f }, { 0.0f, 0.0f, 1.0f }, -0.1736482f, 1.0f }
};

/*
================
ObjPlayer_Construct

The player that a level comes with isn't moved: only one that ObjPlayer_Create makes gets ObjPlayer_Update
================
*/
void ObjPlayer_Construct(sObjGame *pObj, sObjCharacterPlayer *pObjCharacterPlayer)
{
    sObjInteractive *pObjInteractive = pObj->pInfo;

    pObj->pFnRender = ObjPlayer_Render;

    pObjInteractive->pFnInit = NULL;
    pObjInteractive->pFnUpdate = NULL;
}

/*
================
ObjPlayer_Create

Makes an empty one. ObjPlayer_Init has to follow
================
*/
void ObjPlayer_Create(sObjGame **ppObj)
{
    sObjGame *pObjGame = Mem_Malloc(sizeof(sObjGame), "sObjGame");
    sObjInteractive *pObjInteractive = Mem_Malloc(sizeof(sObjInteractive), "sObjInteractive");
    sObjCharacter *pObjCharacter = Mem_Malloc(sizeof(sObjCharacter), "ObjCharacter");
    sObjCharacterPlayer *pObjCharacterPlayer = Mem_Malloc(sizeof(sObjCharacterPlayer), "ObjCharacterPlayer"); // our name

    pObjGame->pInfo = pObjInteractive;
    pObjInteractive->pInfo = pObjCharacter;
    pObjCharacter->pInfo = pObjCharacterPlayer;

    pObjGame->type = OBJ_TYPE_INTERACTIVE;
    pObjInteractive->subType = OBJ_SUBTYPE_CHARACTER;
    pObjCharacter->variant = OBJ_CHARACTER_VARIANT_PLAYER;

    *ppObj = pObjGame;

    pObjGame->pFnRender = ObjPlayer_Render;

    pObjInteractive->pFnInit = NULL;
    pObjInteractive->pFnUpdate = ObjPlayer_Update;
}

/*
================
ObjPlayer_Delete

Gives the memory of one that ObjPlayer_Create has made back
================
*/
void ObjPlayer_Delete(sObjGame **ppObj)
{
    sObjGame *pObjGame = *ppObj;
    sObjInteractive *pObjInteractive = pObjGame->pInfo;
    sObjCharacter *pObjCharacter = pObjInteractive->pInfo;

    Mem_Free(pObjCharacter->pInfo);
    Mem_Free(pObjCharacter);
    Mem_Free(pObjInteractive);
    Mem_Free(pObjGame);
}

/*
================
ObjPlayer_Init

Makes the player's character, which ObjPlayer_Create has created, ready for the game
================
*/
void ObjPlayer_Init(sObjGame *pObj, sRdrSkin *pSkin, sAnimSet *pAnimSet)
{
    sObjInteractive *pObjInteractive = pObj->pInfo;
    sObjCharacter *pChar = pObjInteractive->pInfo;
    sObjCharacterPlayer *pPlayer = pChar->pInfo;
    u32 i;

    ObjCharacter_Init(pObj, pSkin, pAnimSet, OBJ_CHARACTER_VARIANT_PLAYER);

    Vec3_Set(&pObj->pos, 0.0f, 0.0f, 0.0f);
    Mat33_SetIdentity(&pObj->mat);
    Qtn_Copy(&pObj->qtn, &gIdentityQtn);

    Mat33_Copy(&pObjInteractive->startMat, &pObj->mat);
    Vec3_Copy(&pObjInteractive->startPos, &pObj->pos);

    pChar->pFnUpdateDecision = ObjPlayer_UpdateDecisionMaking;
    pChar->pFnImpactResponse = ObjPlayer_ImpactResponse;
    pChar->pFnGetVolume = ObjPlayer_GetVolume;
    pChar->pFnTargetFacing = ObjPlayer_TargetFacing;

    pChar->health = pChar->startHealth = 100;
    pChar->Stamina = pChar->startStamina = 30;

    ObjCharacter_SetMoveSet(pObj, PLAYER_MOVE_NORMAL);

    pChar->anJoint[CHARACTER_LIMB_PELVIS] = 0;
    pChar->anJoint[CHARACTER_LIMB_HEAD] = 9;
    pChar->anJoint[CHARACTER_LIMB_LFOOT] = 24;
    pChar->anJoint[CHARACTER_LIMB_RFOOT] = 28;
    pChar->anJoint[CHARACTER_LIMB_LHAND] = 14;
    pChar->anJoint[CHARACTER_LIMB_RHAND] = 20;

    for (i = 0; i < CHARACTER_LIMB_TOTAL; i++) {
        pChar->apvJointPos[i] = &pChar->animOutput.aPos[pChar->anJoint[i]];
        pChar->apmatJointRot[i] = &pChar->animOutput.aMat[pChar->anJoint[i]];
    }

    pChar->colData.vColVol.x = 30.0f;
    pChar->colData.vColVol.y = 80.0f;
    pChar->colData.vColVol.z = 30.0f;

    pChar->colData.vColOffset.x = 0.0f;
    pChar->colData.vColOffset.y = 80.0f;
    pChar->colData.vColOffset.z = 0.0f;

    pPlayer->bAutoFace = TRUE;
    pPlayer->bAutoSelectCombo = TRUE;
    pPlayer->eWeapon = PLAYER_WEAPON_NONE;
    pPlayer->fAttackRange = 150.0f;

    // The blows with bare hands, with a short weapon and with a long one
    pPlayer->anAttackAnim[PLAYER_WEAPON_NONE][PLAYER_ATTACK_SINGLE] = PLAYERACTIONS_ATK_SINGLE;
    pPlayer->anAttackAnim[PLAYER_WEAPON_NONE][PLAYER_ATTACK_MULTI] = PLAYERACTIONS_ATK_MULTI;
    pPlayer->anAttackAnim[PLAYER_WEAPON_NONE][PLAYER_ATTACK_BACKWARDS] = PLAYERACTIONS_ATK_BACK;
    pPlayer->anAttackAnim[PLAYER_WEAPON_NONE][PLAYER_ATTACK_JUMP] = PLAYERACTIONS_ATK_JUMP;
    pPlayer->anAttackAnim[PLAYER_WEAPON_NONE][PLAYER_ATTACK_ADVANCE] = PLAYERACTIONS_ATK_FAR;
    pPlayer->anAttackAnim[PLAYER_WEAPON_NONE][PLAYER_ATTACK_CLOSEUP] = PLAYERACTIONS_ATK_NEAR;
    pPlayer->anAttackAnim[PLAYER_WEAPON_NONE][PLAYER_ATTACK_FROM_REAR] = PLAYERACTIONS_ATK_REAR;
    pPlayer->anAttackAnim[PLAYER_WEAPON_NONE][PLAYER_ATTACK_SNEAK_KILL] = PLAYERACTIONS_ATK_SNEAK;
    pPlayer->anAttackAnim[PLAYER_WEAPON_NONE][PLAYER_ATTACK_CROUCH] = PLAYERACTIONS_ATK_CROUCH;

    pPlayer->anAttackAnim[PLAYER_WEAPON_SHORT][PLAYER_ATTACK_SINGLE] = PLAYERACTIONS_ATK_BATON_SINGLE;
    pPlayer->anAttackAnim[PLAYER_WEAPON_SHORT][PLAYER_ATTACK_MULTI] = PLAYERACTIONS_ATK_BATON_MULTI;
    pPlayer->anAttackAnim[PLAYER_WEAPON_SHORT][PLAYER_ATTACK_BACKWARDS] = PLAYERACTIONS_ATK_BATON_BACK;
    pPlayer->anAttackAnim[PLAYER_WEAPON_SHORT][PLAYER_ATTACK_JUMP] = PLAYERACTIONS_ATK_BATON_JUMP;
    pPlayer->anAttackAnim[PLAYER_WEAPON_SHORT][PLAYER_ATTACK_ADVANCE] = PLAYERACTIONS_ATK_BATON_FAR;
    pPlayer->anAttackAnim[PLAYER_WEAPON_SHORT][PLAYER_ATTACK_CLOSEUP] = PLAYERACTIONS_ATK_BATON_NEAR;
    pPlayer->anAttackAnim[PLAYER_WEAPON_SHORT][PLAYER_ATTACK_FROM_REAR] = PLAYERACTIONS_ATK_BATON_REAR;
    pPlayer->anAttackAnim[PLAYER_WEAPON_SHORT][PLAYER_ATTACK_SNEAK_KILL] = PLAYERACTIONS_ATK_BATON_SNEAK;
    pPlayer->anAttackAnim[PLAYER_WEAPON_SHORT][PLAYER_ATTACK_CROUCH] = PLAYERACTIONS_ATK_CROUCH;

    pPlayer->anAttackAnim[PLAYER_WEAPON_LONG][PLAYER_ATTACK_SINGLE] = PLAYERACTIONS_ATK_POLE_SINGLE;
    pPlayer->anAttackAnim[PLAYER_WEAPON_LONG][PLAYER_ATTACK_MULTI] = PLAYERACTIONS_ATK_POLE_MULTI;
    pPlayer->anAttackAnim[PLAYER_WEAPON_LONG][PLAYER_ATTACK_BACKWARDS] = PLAYERACTIONS_ATK_POLE_BACK;
    pPlayer->anAttackAnim[PLAYER_WEAPON_LONG][PLAYER_ATTACK_JUMP] = PLAYERACTIONS_ATK_POLE_JUMP;
    pPlayer->anAttackAnim[PLAYER_WEAPON_LONG][PLAYER_ATTACK_ADVANCE] = PLAYERACTIONS_ATK_POLE_FAR;
    pPlayer->anAttackAnim[PLAYER_WEAPON_LONG][PLAYER_ATTACK_CLOSEUP] = PLAYERACTIONS_ATK_POLE_NEAR;
    pPlayer->anAttackAnim[PLAYER_WEAPON_LONG][PLAYER_ATTACK_FROM_REAR] = PLAYERACTIONS_ATK_POLE_REAR;
    pPlayer->anAttackAnim[PLAYER_WEAPON_LONG][PLAYER_ATTACK_SNEAK_KILL] = PLAYERACTIONS_ATK_POLE_SNEAK;
    pPlayer->anAttackAnim[PLAYER_WEAPON_LONG][PLAYER_ATTACK_CROUCH] = PLAYERACTIONS_ATK_CROUCH;

    for (i = 0; i < PLAYER_MOVE_TOTAL; i++) {
        Vec3_Normalise(&gPlayerHeadTurnSettings[i].vForward);
    }

    pChar->aLimbTurn[CHARACTER_LIMB_HEAD].pSettings = gPlayerHeadTurnSettings;
}

/*
================
ObjPlayer_ResolveCollision

Corrects the place to which the player has moved in this frame: by what they run into, together with the object that they push, by an edge
that they mustn't walk over, and by the ends of the edge that they hang from. Then works out what depends on it: the cell, the nearest
waypoint, and the point that the camera looks at
================
*/
void ObjPlayer_ResolveCollision(sObjGame *pObj)
{
    sObjCharacter *pChar = ((sObjInteractive *) pObj->pInfo)->pInfo;
    sObjCharacterPlayer *pPlayer = pChar->pInfo;
    sVec3 vNewPos;
    f32 fBoxDist = pChar->eAction == CHAR_ACTION_PUSH_OBJECT ? 65.0f : 38.0f;

    Vec3_Copy(&vNewPos, &pObj->pos);

    if (pChar->eAction == CHAR_ACTION_PUSH_OBJECT || pChar->eAction == CHAR_ACTION_PULL_OBJECT) {
        sVec3 vTestPos;
        sVec3 vTestVol;
        sObjObject *pObjObject = ((sObjInteractive *) pChar->pObjPendingAction->pInfo)->pInfo;

        ObjObject_ResolveCollision(pChar->pObjPendingAction);

        // With nothing below it the object falls, and the player lets go
        Vec3_Add(&vTestPos, &pChar->pObjPendingAction->pos, &pObjObject->colData.vColOffset);
        vTestPos.y -= pObjObject->collisionVol.y;
        Vec3_Set(&vTestVol, pObjObject->colData.vColVol.x, 10.0f, pObjObject->colData.vColVol.z);

        if (!Col_TestAABBWorldCollision(&vTestPos, &vTestVol, pChar->pObjPendingAction)) {
            ObjCharacter_SetAction(pObj, CHAR_ACTION_MISC);
            ObjCharacter_SetMoveSet(pObj, PLAYER_MOVE_NORMAL);
            pObjObject->bOutsideControl = FALSE;
            pObjObject->colData.bFalling = TRUE;
        }

        // The player stays in front of the side that they face
        if (Math_Fabs(pObj->mat.Zx) > Math_Fabs(pObj->mat.Zz)) {
            if (pObj->mat.Zx < 0.0f) {
                pObj->pos.x = pChar->pObjPendingAction->pos.x + pObjObject->colData.vColVol.x + fBoxDist;
            } else {
                pObj->pos.x = pChar->pObjPendingAction->pos.x - pObjObject->colData.vColVol.x - fBoxDist;
            }
        } else {
            if (pObj->mat.Zz < 0.0f) {
                pObj->pos.z = pChar->pObjPendingAction->pos.z + pObjObject->colData.vColVol.z + fBoxDist;
            } else {
                pObj->pos.z = pChar->pObjPendingAction->pos.z - pObjObject->colData.vColVol.z - fBoxDist;
            }
        }
    }

    if (ObjPlayer_IsCollisionEnabled(pObj)) {
        Vec3_Sub(&pChar->colData.vVelocity, &pObj->pos, &pChar->colData.vLastPos);
        pChar->colData.fSpeed = Vec3_LenAcc(&pChar->colData.vVelocity);

        Vec3_Copy(&pObj->pos, &pChar->colData.vLastPos);
        Vec3_Copy(&pChar->colData.vNewPos, &pChar->colData.vLastPos);

        Col_UpdateCollisionAABB(&pChar->colData, pChar->eAction == CHAR_ACTION_NONE);

        Vec3_Copy(&pObj->pos, &pChar->colData.vNewPos);

        // Somebody who walks towards an edge is kept 20 units away from it
        if (pPlayer->nState & PLAYER_STATE_DROP_EDGE) {
            sVec2 v2Move;
            sVec2 v2Pos;
            f32 fDist;

            v2Move.x = pObj->pos.x - pChar->colData.vLastPos.x;
            v2Move.y = pObj->pos.z - pChar->colData.vLastPos.z;

            if (Vec2_Dot(&pPlayer->dropEdge.vN, &v2Move) > 0.0f) {
                v2Pos.x = pChar->colData.vLastPos.x;
                v2Pos.y = pChar->colData.vLastPos.z;

                if (Vec2_Dot(&pPlayer->dropEdge.vN, &v2Pos) - pPlayer->dropEdge.fD < 0.0f) {
                    v2Pos.x = pObj->pos.x;
                    v2Pos.y = pObj->pos.z;

                    fDist = Vec2_Dot(&pPlayer->dropEdge.vN, &v2Pos);

                    if (fDist - pPlayer->dropEdge.fD > -20.0f) {
                        fDist = pPlayer->dropEdge.fD - fDist - 20.0f;

                        pObj->pos.x += fDist * pPlayer->dropEdge.vN.x;
                        pObj->pos.z += fDist * pPlayer->dropEdge.vN.y;
                    }
                }
            }
        }

        // Where the player was stopped the object stops, too
        if (!Vec3_Eq(&vNewPos, &pObj->pos)) {
            if (pChar->eAction == CHAR_ACTION_PUSH_OBJECT || pChar->eAction == CHAR_ACTION_PULL_OBJECT) {
                sObjObject *pObjObject = ((sObjInteractive *) pChar->pObjPendingAction->pInfo)->pInfo;

                if (Math_Fabs(pObj->mat.Zx) > Math_Fabs(pObj->mat.Zz)) {
                    if (pObj->mat.Zx < 0.0f) {
                        pChar->pObjPendingAction->pos.x = pObj->pos.x - pObjObject->colData.vColVol.x - fBoxDist;
                    } else {
                        pChar->pObjPendingAction->pos.x = pObj->pos.x + pObjObject->colData.vColVol.x + fBoxDist;
                    }
                } else {
                    if (pObj->mat.Zz < 0.0f) {
                        pChar->pObjPendingAction->pos.z = pObj->pos.z - pObjObject->colData.vColVol.z - fBoxDist;
                    } else {
                        pChar->pObjPendingAction->pos.z = pObj->pos.z + pObjObject->colData.vColVol.z + fBoxDist;
                    }
                }
            }

            ObjCharacter_SetPosition(pObj, &pObj->pos);
        }
    } else if (pChar->nMoveSet == PLAYER_MOVE_HANGING) {
        sVec3 vMove;
        sVec3 *pvEdgeDir = &pPlayer->dropEdge.vDirection;
        f32 fEdgeDist;
        f32 fEdge;

        Vec3_Sub(&vMove, &pObj->pos, &pChar->colData.vLastPos);

        // At its end the edge goes on in its neighbour, or the hands stay 20 units away from it
        if (Vec3_Dot(&vMove, pvEdgeDir) < 0.0f) {
            fEdge = Vec3_Dot(pvEdgeDir, &pPlayer->dropEdge.v1);
            fEdgeDist = Vec3_Dot(pvEdgeDir, &pObj->pos);

            if (pPlayer->dropEdge.pNeighbour1 && pPlayer->dropEdge.pNeighbour1->eType != DROPEDGE_STAIRS
                    && pPlayer->dropEdge.pNeighbour1->eType != DROPEDGE_POLE) {
                if (fEdgeDist - fEdge < 0.0f) {
                    memcpy(&pPlayer->dropEdge, pPlayer->dropEdge.pNeighbour1, sizeof(sColDropEdge));
                }
            } else if (fEdgeDist - fEdge < 20.0f) {
                Vec3_ScaleCopy(&vMove, pvEdgeDir, fEdge - fEdgeDist + 20.0f);
                Vec3_AddEq(&pObj->pos, &vMove);
            }
        } else {
            fEdge = Vec3_Dot(pvEdgeDir, &pPlayer->dropEdge.v2);
            fEdgeDist = Vec3_Dot(pvEdgeDir, &pObj->pos);

            if (pPlayer->dropEdge.pNeighbour2 && pPlayer->dropEdge.pNeighbour2->eType != DROPEDGE_STAIRS
                    && pPlayer->dropEdge.pNeighbour2->eType != DROPEDGE_POLE) {
                if (fEdge - fEdgeDist < 0.0f) {
                    memcpy(&pPlayer->dropEdge, pPlayer->dropEdge.pNeighbour2, sizeof(sColDropEdge));
                }
            } else if (fEdge - fEdgeDist < 20.0f) {
                Vec3_ScaleCopy(&vMove, pvEdgeDir, fEdge - fEdgeDist - 20.0f);
                Vec3_AddEq(&pObj->pos, &vMove);
            }
        }

        ObjCharacter_SetPosition(pObj, &pObj->pos);
    }

    pObj->pCell = Ptl_GetNextCell(&pChar->vLastPelvisPos, pChar->apvJointPos[CHARACTER_LIMB_PELVIS], pObj->pCell);

    if (pChar->pLeftHandObj) {
        pChar->pLeftHandObj->pCell = pObj->pCell;
    }

    if (pChar->pRightHandObj) {
        pChar->pRightHandObj->pCell = pObj->pCell;
    }

    pPlayer->pClosestWaypoint = ObjPlayer_GetClosestVisibleWaypoint(pObj);

    Vec3_Copy(&pChar->colData.vLastPos, &pObj->pos);
    Vec3_Copy(&pChar->vLastPelvisPos, pChar->apvJointPos[CHARACTER_LIMB_PELVIS]);

    Vec3_Add(&pChar->camTargetPos, &pObj->pos, &pChar->colData.vColOffset);
    pChar->camTargetPos.y += pChar->colData.vColVol.y;
    Vec3_AddEq(&pChar->camTargetPos, &pChar->camTargetPosOffset);
}

/*
================
ObjPlayer_ScriptGetPlayerCharacter

Script function without arguments. Result: the player's character
================
*/
s32 ObjPlayer_ScriptGetPlayerCharacter(PtrVirtualMachine pMachine)
{
    sObjGame *pPlayer = gpPlayerCharacter;

    Script_ReturnGameObject(pMachine, pPlayer);

    return 1;
}

/*
================
ObjPlayer_Update

Moves the player's character on by one frame. A message OBJ_MSG_ATTACK, with the strength as its number, hits it first
================
*/
static BOOL ObjPlayer_Update(sObjGame *pObj)
{
    Timer_StartSection(6);

    if (pObj->objMsg.msg == OBJ_MSG_ATTACK) {
        sObjCharacter *pChar = ((sObjInteractive *) pObj->pInfo)->pInfo;

        if (ObjCharacter_QueueAnimation(pObj, pChar->pAnimSet->pnActions[PLAYERACTIONS_HIT_UA_HD_FRONT_MED], pChar->nTime, TRUE)) {
            ObjCharacter_PlaySound(CHAR_SOUND_ARDEN_HIT_HEAD_HARD);
            ObjCharacter_SetAction(pObj, CHAR_ACTION_HIT);
            ObjPlayer_ImpactResponse(pObj, pObj->objMsg.param, CHARACTER_IMPACT_FIRE, FALSE, NULL, NULL, 0.0f);

            pObj->objMsg.msg = OBJ_MSG_NONE;
        }
    }

    ObjCharacter_Update(pObj);

    Timer_StopSection(6);

    return TRUE;
}

/*
================
ObjPlayer_Render

Draws the player like every other character
================
*/
static void ObjPlayer_Render(sObjGame *pObj)
{
    ObjCharacter_Render(pObj);
}

/*
================
ObjPlayer_CanStandUp

Is there room above a crouching player?
================
*/
BOOL ObjPlayer_CanStandUp(sObjGame *pObj)
{
    sVec3 vPos;
    sVec3 vVol;

    Vec3_Set(&vPos, pObj->pos.x, pObj->pos.y + 145.0f, pObj->pos.z);
    Vec3_Set(&vVol, 25.0f, 45.0f, 25.0f);

    return !Col_TestAABBWorldCollision(&vPos, &vVol, NULL);
}

/*
================
ObjPlayer_UpdateMoveSet

Chooses the movements that fit: stairs, a fight, blocking, crouching or none of these. While the player holds the buttons for blocking or
crouching these go first, and nobody stands up where there is no room
================
*/
static void ObjPlayer_UpdateMoveSet(sObjGame *pObj)
{
    sObjCharacter *pChar = ((sObjInteractive *) pObj->pInfo)->pInfo;
    sObjCharacterPlayer *pPlayer = pChar->pInfo;

    if (pChar->nMoveSet == PLAYER_MOVE_STAIR_CLIMB_UP || pChar->nMoveSet == PLAYER_MOVE_STAIR_CLIMB_DOWN) {
        if (Vec3_Dot(&pPlayer->vStairNormal, &pPlayer->vInputDirection) > 0.0f) {
            ObjCharacter_SetMoveSet(pObj, PLAYER_MOVE_STAIR_CLIMB_DOWN);
        } else {
            ObjCharacter_SetMoveSet(pObj, PLAYER_MOVE_STAIR_CLIMB_UP);
        }

        // It stays on the stairs while they are below it, and in the air
        if (!pChar->colData.pColQuadInfoDown && !pChar->colData.pColTriInfoDown) {
            return;
        }

        if (pChar->colData.pColQuadInfoDown && pChar->colData.pColQuadInfoDown->pMaterial->surface == COL_MTL_SURFACE_STAIRS) {
            return;
        }

        if (pChar->colData.pColTriInfoDown && pChar->colData.pColTriInfoDown->pMaterial->surface == COL_MTL_SURFACE_STAIRS) {
            return;
        }
    } else {
        if (pChar->colData.pColQuadInfoDown && pChar->colData.pColQuadInfoDown->pMaterial->surface == COL_MTL_SURFACE_STAIRS) {
            Vec3_Copy(&pPlayer->vStairNormal, &pChar->colData.pColQuadInfoDown->colQuad.n);

            if (Vec3_Dot(&pPlayer->vStairNormal, &pPlayer->vInputDirection) > 0.0f) {
                ObjCharacter_SetMoveSet(pObj, PLAYER_MOVE_STAIR_CLIMB_DOWN);
            } else {
                ObjCharacter_SetMoveSet(pObj, PLAYER_MOVE_STAIR_CLIMB_UP);
            }

            return;
        } else if (pChar->colData.pColTriInfoDown && pChar->colData.pColTriInfoDown->pMaterial->surface == COL_MTL_SURFACE_STAIRS) {
            Vec3_Copy(&pPlayer->vStairNormal, &pChar->colData.pColTriInfoDown->colTri.n);

            if (Vec3_Dot(&pPlayer->vStairNormal, &pPlayer->vInputDirection) > 0.0f) {
                ObjCharacter_SetMoveSet(pObj, PLAYER_MOVE_STAIR_CLIMB_DOWN);
            } else {
                ObjCharacter_SetMoveSet(pObj, PLAYER_MOVE_STAIR_CLIMB_UP);
            }

            return;
        } else if (pChar->colData.pColQuadInfoFore && pChar->colData.pColQuadInfoFore->pMaterial->surface == COL_MTL_SURFACE_STAIRS) {
            Vec3_Copy(&pPlayer->vStairNormal, &pChar->colData.pColQuadInfoFore->colQuad.n);

            if (Vec3_Dot(&pPlayer->vStairNormal, &pPlayer->vInputDirection) > 0.0f) {
                ObjCharacter_SetMoveSet(pObj, PLAYER_MOVE_STAIR_CLIMB_DOWN);
            } else {
                ObjCharacter_SetMoveSet(pObj, PLAYER_MOVE_STAIR_CLIMB_UP);
            }

            return;
        } else if (pChar->colData.pColTriInfoFore && pChar->colData.pColTriInfoFore->pMaterial->surface == COL_MTL_SURFACE_STAIRS) {
            Vec3_Copy(&pPlayer->vStairNormal, &pChar->colData.pColTriInfoFore->colTri.n);

            if (Vec3_Dot(&pPlayer->vStairNormal, &pPlayer->vInputDirection) > 0.0f) {
                ObjCharacter_SetMoveSet(pObj, PLAYER_MOVE_STAIR_CLIMB_DOWN);
            } else {
                ObjCharacter_SetMoveSet(pObj, PLAYER_MOVE_STAIR_CLIMB_UP);
            }

            return;
        }
    }

    ObjPlayer_SetCombatMode(pObj, ObjPlayer_CheckForCombatMode(pObj));

    if (pPlayer->nState & PLAYER_STATE_DEFEND_HELD) {
        switch (pChar->nMoveSet) {
        case PLAYER_MOVE_CROUCH:
            if (ObjPlayer_CanStandUp(pObj) && ObjCharacter_TriggerAction(pObj, PLAYERACTIONS_STAND_UP, CHAR_ACTION_MISC)) {
                ObjCharacter_SetMoveSet(pObj, PLAYER_MOVE_COMBAT_BLOCK);
            }

            break;
        case PLAYER_MOVE_NORMAL:
        case PLAYER_MOVE_COMBAT:
        case PLAYER_MOVE_STAIR_CLIMB_UP:
        case PLAYER_MOVE_STAIR_CLIMB_DOWN:
            ObjCharacter_SetMoveSet(pObj, PLAYER_MOVE_COMBAT_BLOCK);
            break;
        }
    } else if (pPlayer->nState & PLAYER_STATE_CROUCH) {
        switch (pChar->nMoveSet) {
        case PLAYER_MOVE_NORMAL:
        case PLAYER_MOVE_COMBAT:
        case PLAYER_MOVE_COMBAT_BLOCK:
            if (ObjCharacter_TriggerAction(pObj, PLAYERACTIONS_CROUCH, CHAR_ACTION_MISC)) {
                ObjCharacter_SetMoveSet(pObj, PLAYER_MOVE_CROUCH);
            }

            break;
        }
    } else {
        s32 nNewMoveSet;

        if (pChar->nState & 0x10) {
            nNewMoveSet = PLAYER_MOVE_COMBAT;
        } else {
            nNewMoveSet = PLAYER_MOVE_NORMAL;
        }

        switch (pChar->nMoveSet) {
        case PLAYER_MOVE_CROUCH:
            if (ObjPlayer_CanStandUp(pObj) && ObjCharacter_TriggerAction(pObj, PLAYERACTIONS_STAND_UP, CHAR_ACTION_MISC)) {
                ObjCharacter_SetMoveSet(pObj, nNewMoveSet);
            }

            break;
        case PLAYER_MOVE_COMBAT_BLOCK:
        case PLAYER_MOVE_STAIR_CLIMB_UP:
        case PLAYER_MOVE_STAIR_CLIMB_DOWN:
            ObjCharacter_SetMoveSet(pObj, nNewMoveSet);
            break;
        }
    }
}

/*
================
ObjPlayer_UpdateVelocity

Reads the left stick: pvDirection gets where to, with length 1, seen from the camera if bCameraRelative is set, and pfSpeed how far the
stick is pushed, 0 to 127. While the player walks normally the upper buttons on the left make it run at once, those on the right keep it
at a walk. Nothing moves while a menu is on the screen
================
*/
static void ObjPlayer_UpdateVelocity(sObjGame *pObj, BOOL bCameraRelative, sVec3 *pvDirection, f32 *pfSpeed)
{
    sObjCharacter *pChar = ((sObjInteractive *) pObj->pInfo)->pInfo;
    s32 moveX;
    s32 moveZ;

    if (Menu_IsDisplayed()) {
        moveX = moveZ = 0;
    } else {
        moveX = Inp_AxisPos(gController[0], INP_AXIS_LEFT_X);
        moveZ = Inp_AxisPos(gController[0], INP_AXIS_LEFT_Y);
    }

    if (moveX == 0 && moveZ == 0) {
        *pfSpeed = 0.0f;
        Vec3_Set(pvDirection, 0.0f, 0.0f, 0.0f);

        return;
    }

    pvDirection->x = moveX;
    pvDirection->y = 0.0f;
    pvDirection->z = moveZ;

    *pfSpeed = Vec3_Norm(pvDirection);

    if (bCameraRelative) {
        sMat33 camRelMat;
        sVec3 vCamRelDirection;

        // The camera's turn without its tilt
        Mat33_SetIdentity(&camRelMat);
        camRelMat.Zx = gPreRotCameraMat.Zx;
        camRelMat.Zz = gPreRotCameraMat.Zz;
        Vec3_Normalise((sVec3 *) &camRelMat.Zx);
        camRelMat.Xx = camRelMat.Zz;
        camRelMat.Xz = -camRelMat.Zx;

        Vec3_MulMat(&vCamRelDirection, pvDirection, &camRelMat);
        Vec3_Copy(pvDirection, &vCamRelDirection);
    }

    if (pChar->nMoveSet == PLAYER_MOVE_NORMAL) {
        s32 nPressed = Inp_AxisPos(gController[0], INP_AXIS_L1_L2); // our name
        sAnimMove *pMoves = pChar->pMoveSet->aMoveDir[0].pMoves;

        if (nPressed > 50) {
            // From the rate of the third movement upwards
            *pfSpeed = *pfSpeed * (127.0f - pMoves[2].nStartRate) / 127.0f;
            *pfSpeed += pMoves[2].nStartRate;
        } else {
            nPressed = Inp_AxisPos(gController[0], INP_AXIS_R1_R2);

            // Between the rates of the first and the second one
            if (nPressed > 50 && *pfSpeed >= pMoves[0].nStartRate) {
                *pfSpeed -= pMoves[0].nStartRate;
                *pfSpeed /= 127.0f - pMoves[0].nStartRate;
                *pfSpeed *= (f32) pMoves[1].nStartRate - (f32) pMoves[0].nStartRate;
                *pfSpeed += pMoves[0].nStartRate;
            }
        }
    }
}

/*
================
ObjPlayer_TargetFacing

Works out in pvDir, with length 1, where the character has to turn when that isn't the way it moves: to the nearest opponent while it
blocks, to the one that it hits during a blow. Returns FALSE when there is nothing to face
================
*/
static BOOL ObjPlayer_TargetFacing(sObjGame *pObj, sVec3 *pvDir)
{
    sObjCharacter *pChar = ((sObjInteractive *) pObj->pInfo)->pInfo;
    sObjCharacterPlayer *pPlayer = pChar->pInfo;

    if (pChar->nMoveSet == PLAYER_MOVE_COMBAT_BLOCK && pChar->eAction == CHAR_ACTION_NONE) {
        sObjGame *pOpp = ObjCharacter_FindOpp(pObj, 400.0f, NULL);

        if (pOpp) {
            s32 nObjID = ObjActive_GetTablePosition(pObj);
            s32 nOppID = ObjActive_GetTablePosition(pOpp); // our name
            PtrObjActiveObjTable pInfo = ObjActive_GetObjInfo(nOppID, nObjID);

            if (pChar->nState & 0x20) {
                pvDir->x = -pInfo->dirNormal.x;
                pvDir->y = 0.0f;
                pvDir->z = -pInfo->dirNormal.z;
            } else {
                pvDir->x = pInfo->dirNormal.x;
                pvDir->y = 0.0f;
                pvDir->z = pInfo->dirNormal.z;
            }

            Vec3_Normalise(pvDir);

            return TRUE;
        }
    } else if (pPlayer->bAutoFace && pChar->eAction == CHAR_ACTION_HITTING && pChar->pCombatTarget) {
        switch (pPlayer->eAttackType) {
        case PLAYER_ATTACK_JUMP:
        case PLAYER_ATTACK_ADVANCE:
        case PLAYER_ATTACK_FROM_REAR:
        case PLAYER_ATTACK_SNEAK_KILL:
        case PLAYER_ATTACK_CROUCH:
            break;
        case PLAYER_ATTACK_BACKWARDS:
            Vec3_Set(pvDir, pObj->pos.x - pChar->pCombatTarget->pos.x, 0.0f, pObj->pos.z - pChar->pCombatTarget->pos.z);

            if (Vec3_Norm(pvDir) > 30.0f) {
                return TRUE;
            }

            break;
        default:
            Vec3_Set(pvDir, pChar->pCombatTarget->pos.x - pObj->pos.x, 0.0f, pChar->pCombatTarget->pos.z - pObj->pos.z);

            if (Vec3_Norm(pvDir) > 30.0f) {
                return TRUE;
            }

            break;
        }
    }

    return FALSE;
}

/*
================
ObjPlayer_CheckForCombatMode

Is an opponent near who fights, or one who lies unconscious?
================
*/
static BOOL ObjPlayer_CheckForCombatMode(sObjGame *pObj)
{
    sObjCharacter *pChar = ((sObjInteractive *) pObj->pInfo)->pInfo;
    s32 nID = ObjActive_GetTablePosition(pObj);
    u32 i;
    s32 nOppID; // our name
    PtrObjActiveObjTable pInfo; // our name
    sObjCharacterNPC *pNPC;
    sObjCharacter *pCharOpp;

    for (i = 0; i < pChar->nNeighbourhoodOpps; i++) {
        nOppID = ObjActive_GetTablePosition(pChar->apNeighbourhoodOpps[i]);
        pInfo = ObjActive_GetObjInfo(nID, nOppID);

        if (pInfo->fDistance < 800.0f) {
            pCharOpp = ((sObjInteractive *) pChar->apNeighbourhoodOpps[i]->pInfo)->pInfo;
            pNPC = pCharOpp->pInfo;

            if (pNPC->iSquadMessage >= THUG_ACTION_LEG_IT || pCharOpp->bUnconscious) {
                return TRUE;
            }
        }
    }

    return FALSE;
}

/*
================
ObjPlayer_UpdateDecisionMaking

What the player does in this frame: recovers when unconscious, or else reads the controller, looks for edges, and starts actions.
pvDirection and pfSpeed get where to and how fast
================
*/
static void ObjPlayer_UpdateDecisionMaking(sObjGame *pObj, sVec3 *pvDirection, f32 *pfSpeed)
{
    sObjCharacter *pChar = ((sObjInteractive *) pObj->pInfo)->pInfo;
    sObjCharacterPlayer *pPlayer = pChar->pInfo;
    BOOL bTriggeredAction;

    pPlayer->pObjUsable = ObjPlayer_FindUsableObject(pObj);

    // On something that moves, the player and the edge move with it
    if (pChar->colData.pAttachment) {
        Col_DynobAttachmentUpdate(&pChar->colData);
        ObjCharacter_SetPosition(pObj, &pObj->pos);

        if (pPlayer->nState & PLAYER_STATE_DROP_EDGE) {
            sObjObject *pObjObject = ((sObjInteractive *) pChar->colData.pAttachment->pInfo)->pInfo;

            Col_TransformDropEdge(&pPlayer->dropEdge, pPlayer->pDropEdge, &pObjObject->dynobOutput.mat, &pObjObject->dynobOutput.pos);
        }
    }

    if (pChar->bDead) {
        return;
    }

    if (pChar->bUnconscious) {
        s32 nAnim;

        // The player recovers twenty times as fast as the others
        pChar->Stamina += 0.08f * 20.0f;

        if (AnimSet_HasTransition(pChar->pAnimSet, pChar->nAnim, pChar->pAnimSet->pnActions[PLAYERACTIONS_GET_UP_FROM_WALL])) {
            nAnim = PLAYERACTIONS_GET_UP_FROM_WALL;
        } else if (AnimSet_HasTransition(pChar->pAnimSet, pChar->nAnim, pChar->pAnimSet->pnActions[PLAYERACTIONS_GET_UP])) {
            nAnim = PLAYERACTIONS_GET_UP;
        } else {
            nAnim = PLAYERACTIONS_GET_UP_FROM_FRONT;
        }

        if (pChar->Stamina >= pChar->startStamina && ObjCharacter_QueueAnimation(pObj, pChar->pAnimSet->pnActions[nAnim], pChar->nTime, TRUE)) {
            pChar->bUnconscious = FALSE;
            pChar->Stamina = pChar->startStamina;
            pChar->nState |= 0x1;
            ObjCharacter_SetAction(pObj, CHAR_ACTION_MISC);
        }
    } else {
        ObjPlayer_UpdateNeighbourhoodOpps(pObj);
        ObjPlayer_UpdateFacingCycles(pObj);

        ObjPlayer_UpdateVelocity(pObj, pChar->pMoveSet->nFlags & 0x4, pvDirection, pfSpeed);
        Vec3_Copy(&pPlayer->vInputDirection, pvDirection);
        pPlayer->fInputSpeed = *pfSpeed;

        if (Inp_KeyDown(gController[0], INP_BUTTON_CROSS)) {
            pPlayer->nState |= PLAYER_STATE_ATTACK;
        }

        if (Inp_KeyDown(gController[0], INP_BUTTON_TRIANGLE)) {
            pPlayer->nState |= PLAYER_STATE_DEFEND;
        }

        if (Inp_KeyDown(gController[0], INP_BUTTON_SQUARE)) {
            pPlayer->nState |= PLAYER_STATE_USE;
        }

        if (Inp_Pressed(gController[0], INP_BUTTON_CIRCLE)) {
            pPlayer->nState |= PLAYER_STATE_CROUCH;
        }

        if (Inp_Pressed(gController[0], INP_BUTTON_TRIANGLE)) {
            pPlayer->nState |= PLAYER_STATE_DEFEND_HELD;
        } else {
            pPlayer->nState &= ~PLAYER_STATE_DEFEND_HELD;
        }

        if (Inp_Pressed(gController[0], INP_BUTTON_SQUARE)) {
            pPlayer->nState |= PLAYER_STATE_USE_HELD;
        } else {
            pPlayer->nState &= ~PLAYER_STATE_USE_HELD;
        }

        // Look for an edge where the player goes, or else where the character faces. One that hangs or climbs keeps the edge that it has
        switch (pChar->nMoveSet) {
        case PLAYER_MOVE_HANGING:
        case PLAYER_MOVE_POLE_CLIMB:
        case PLAYER_MOVE_LADDER_CLIMB:
            break;
        default:
            if (*pfSpeed < 2.0f) {
                Col_FindPlayerDropEdge(pObj, pObj->pCell, (sVec3 *) &pObj->mat.Zx, 150.0f);
            } else {
                Col_FindPlayerDropEdge(pObj, pObj->pCell, pvDirection, 150.0f);
            }

            pPlayer->fClimbHeight += 0.2f;
            break;
        }

        bTriggeredAction = ObjPlayer_TriggerAction(pObj);

        // A blow is over behind the last moment at which another one could have followed it
        if (pChar->eAction == CHAR_ACTION_HITTING && (pChar->nState & 0x1) && pPlayer->nComboTrigger != -1
                && pChar->animCtrl.currFrame > pChar->pActionAnim->pTriggers[pPlayer->nComboTrigger].nEnd) {
            if (pChar->pActionAnim->pTriggers[pPlayer->nComboTrigger].nData2) {
                if (ObjCharacter_SetAnimation(pObj, pChar->pActionAnim->pTriggers[pPlayer->nComboTrigger].nData2, TRUE)) {
                    ObjCharacter_SetAction(pObj, CHAR_ACTION_MISC);
                } else {
                    ObjCharacter_SetAction(pObj, CHAR_ACTION_NONE);
                }
            } else {
                ObjCharacter_SetAction(pObj, CHAR_ACTION_NONE);
            }
        }

        if (!bTriggeredAction) {
            ObjPlayer_UpdateMoveSet(pObj);
        }

        // An attack is remembered until ObjPlayer_TriggerAttackAction has dealt with it
        pPlayer->nState &= ~(PLAYER_STATE_USE | PLAYER_STATE_DEFEND | PLAYER_STATE_CROUCH);
    }
}

/*
================
ObjPlayer_ImpactResponseBlocked

Is a wall behind the character, in the direction of the blow? Then it is thrown against it, and the function returns TRUE. fDist is the
length of pDir
================
*/
static BOOL ObjPlayer_ImpactResponseBlocked(sObjGame *pObj, f32 fStrength, sVec3 *pDir, f32 fDist)
{
    sObjCharacter *pChar = ((sObjInteractive *) pObj->pInfo)->pInfo;
    sVec3 v1;
    sVec3 v2;
    f32 fWallDist;
    f32 fTestDist;
    f32 fPelvisDist;
    s32 nAnim;

    // How far away the wall may be, and how far from it the pelvis is in the animation
    if (pChar->bUnconscious || pChar->bDead) {
        fTestDist = 400.0f;
        fPelvisDist = 15.0f;
        nAnim = PLAYERACTIONS_HIT_KO_BLOCKED;
    } else {
        fTestDist = 150.0f;
        fPelvisDist = 25.0f;
        nAnim = PLAYERACTIONS_HIT_STAGGER_BLOCKED;
    }

    Vec3_Copy(&v1, pChar->apvJointPos[CHARACTER_LIMB_PELVIS]);
    Vec3_ScaleCopy(&v2, pDir, fTestDist / fDist);
    Vec3_AddEq(&v2, pChar->apvJointPos[CHARACTER_LIMB_PELVIS]);

    if (Col_FindFirstObstruction(pObj->pCell, &v1, &v2, NULL, NULL, &fWallDist)) {
        if (ObjCharacter_QueueAnimation(pObj, pChar->pAnimSet->pnActions[nAnim], pChar->nTime, TRUE)) {
            sVec3 vFudge;
            sCharPosFudge *pFudge;

            ObjCharacter_SetAction(pObj, CHAR_ACTION_HIT);

            // It faces where the blow came from
            Qtn_SetFromAxisAngle(&pObj->qtn, &gvWorldUp, Math_ArcTan2(-pDir->x, -pDir->z));
            Qtn_ToMat(&pObj->mat, &pObj->qtn);

            // The animation ends at the wall
            Vec3_Set(&vFudge, 0.0f, 0.0f, fPelvisDist - fWallDist);
            pFudge = ObjCharacter_InitPosFudgeStretch(pObj, &pChar->animCtrlBlend, &vFudge);
            pFudge->vSpeed.x = pFudge->vSpeed.y = 0.0f;
            Qtn_RotPoint(&pFudge->vSpeed, &pFudge->vSpeed, &pObj->qtn);

            return TRUE;
        }
    }

    return FALSE;
}

/*
================
ObjPlayer_ImpactResponse

Something hits the player. Takes the strength of the blow off the health and the stamina, plays the animation that suits it, and pushes the
player away until they are fShoveOutDistance from the attacker. pDir leads from the attacker to the player; it and pPos, the place that is
hit, may be NULL only if bTriggerAnim is FALSE. Returns FALSE if the player is dead already or there was no animation for it
================
*/
static BOOL ObjPlayer_ImpactResponse(sObjGame *pObj, f32 fStrength, ECharacterImpact eImpactType,
        BOOL bTriggerAnim, sVec3 *pPos, sVec3 *pDir, f32 fShoveOutDistance)
{
    sObjCharacter *pChar = ((sObjInteractive *) pObj->pInfo)->pInfo;
    sObjCharacterPlayer *pPlayer = pChar->pInfo;
    s32 nAnim;
    tAngle angleDiff;
    BOOL bUnconsiousBefore = pChar->bUnconscious;
    ECharacterMoveDir eMoveDir;
    f32 fDist;

    if (bTriggerAnim) {
        fDist = Vec3_LenAcc(pDir);
    }

    if (pChar->bDead == TRUE) {
        return FALSE;
    }

    // While the player blocks, a blow from the front loses strength
    if (eImpactType != CHARACTER_IMPACT_UNBLOCKABLE && pChar->nMoveSet == PLAYER_MOVE_COMBAT_BLOCK) {
        sVec3 vNormDir;

        // BUG: fire comes without a direction, so pDir is NULL here and fDist has no value
        Vec3_ScaleCopy(&vNormDir, pDir, 1.0f / fDist);

        if (Vec3_Dot(pDir, (sVec3 *) &pObj->mat.Zx) < -0.34202015f) {
            fStrength -= 5.0f;
        }

        if (fStrength <= 0.0f) {
            ObjCharacter_PlaySound(CHAR_SOUND_IMPACT_BLOCKED);

            if (fDist < fShoveOutDistance) {
                sVec3 vFudge;

                Vec3_ScaleCopy(&vFudge, pDir, (fShoveOutDistance - fDist) / fDist);
                ObjCharacter_InitSimplePosFudge(pObj, &vFudge, pChar->nTime, pChar->nTime + 200);
            }

            return TRUE;
        }
    }

    if (pChar->health < fStrength) {
        pChar->health = 0.0f;
    } else {
        pChar->health -= fStrength;
    }

    if (!pChar->bUnconscious) {
        if (pChar->Stamina < fStrength) {
            pChar->Stamina = 0.0f;
        } else {
            pChar->Stamina -= fStrength;
        }
    }

    if (pChar->health == 0.0f) {
        pChar->bDead = TRUE;
    } else if (pChar->Stamina == 0.0f) {
        pChar->bUnconscious = TRUE;
    }

    if (!bTriggerAnim) {
        return TRUE;
    }

    if (bUnconsiousBefore) {
        ObjCharacter_PlaySound(CHAR_SOUND_THUG_HIT_HEAD_KNOCKOUT);
        ObjCharacter_PlaySound(CHAR_SOUND_THUG_FALL);

        return TRUE;
    }

    if (ObjPlayer_ImpactResponseBlocked(pObj, fStrength, pDir, fDist)) {
        return TRUE;
    }

    // Which side of the player is hit?
    angleDiff = Math_ArcTan2(-pDir->x, -pDir->z) - Math_ArcTan2(pObj->mat.Zx, pObj->mat.Zz);

    if (angleDiff > DEG2ANGLE_65535(315.0f)) {
        eMoveDir = CHARACTER_MOVEDIR_FORWARD;
    } else if (angleDiff > DEG2ANGLE_65535(225.0f)) {
        eMoveDir = CHARACTER_MOVEDIR_LEFT;
    } else if (angleDiff > DEG2ANGLE_65535(135.0f)) {
        eMoveDir = CHARACTER_MOVEDIR_BACKWARD;
    } else if (angleDiff > DEG2ANGLE_65535(45.0f)) {
        eMoveDir = CHARACTER_MOVEDIR_RIGHT;
    } else {
        eMoveDir = CHARACTER_MOVEDIR_FORWARD;
    }

    switch (eMoveDir) {
    case CHARACTER_MOVEDIR_FORWARD:
        if (pChar->nMoveSet == PLAYER_MOVE_CROUCH) {
            nAnim = PLAYERACTIONS_HIT_CROUCH_FRONT;
            pChar->bUnconscious = TRUE;
        } else if (!bUnconsiousBefore && (pChar->bUnconscious || pChar->bDead)) {
            nAnim = PLAYERACTIONS_HIT_UA_HD_FRONT_KO;
        } else if (pChar->nMoveSet == PLAYER_MOVE_NORMAL || pPlayer->eWeapon != PLAYER_WEAPON_NONE) {
            if (pPos->y - pObj->pos.y < 140.0f) {
                if (fStrength > 4.0f) {
                    nAnim = PLAYERACTIONS_HIT_RMD_MD_FRONT_MED;
                } else {
                    nAnim = PLAYERACTIONS_HIT_RMD_MD_FRONT_WEAK;
                }
            } else {
                if (fStrength > 4.0f) {
                    nAnim = PLAYERACTIONS_HIT_RMD_HD_FRONT_MED;
                } else {
                    nAnim = PLAYERACTIONS_HIT_RMD_HD_FRONT_WEAK;
                }
            }
        } else if (pPos->y - pObj->pos.y < 140.0f) {
            nAnim = PLAYERACTIONS_HIT_UA_MD_FRONT_WEAK;
        } else if (fStrength > 4.0f) {
            nAnim = PLAYERACTIONS_HIT_UA_HD_FRONT_MED;
        } else {
            nAnim = PLAYERACTIONS_HIT_UA_HD_FRONT_WEAK;
        }

        break;
    case CHARACTER_MOVEDIR_LEFT:
        if (pChar->nMoveSet == PLAYER_MOVE_CROUCH) {
            nAnim = PLAYERACTIONS_HIT_CROUCH_LEFT;
            pChar->bUnconscious = TRUE;
        } else if (!bUnconsiousBefore && (pChar->bUnconscious || pChar->bDead)) {
            nAnim = PLAYERACTIONS_HIT_UA_HD_LEFT_KO;
        } else if (pChar->nMoveSet == PLAYER_MOVE_NORMAL || pPlayer->eWeapon != PLAYER_WEAPON_NONE) {
            if (pPos->y - pObj->pos.y < 140.0f) {
                if (fStrength > 4.0f) {
                    nAnim = PLAYERACTIONS_HIT_RMD_MD_LEFT_MED;
                } else {
                    nAnim = PLAYERACTIONS_HIT_RMD_MD_LEFT_WEAK;
                }
            } else {
                if (fStrength > 4.0f) {
                    nAnim = PLAYERACTIONS_HIT_RMD_HD_FRONT_MED;
                } else {
                    nAnim = PLAYERACTIONS_HIT_RMD_HD_FRONT_WEAK;
                }
            }
        } else if (pPos->y - pObj->pos.y < 140.0f) {
            nAnim = PLAYERACTIONS_HIT_UA_MD_LEFT_WEAK;
        } else if (fStrength > 4.0f) {
            nAnim = PLAYERACTIONS_HIT_UA_HD_LEFT_MED;
        } else {
            nAnim = PLAYERACTIONS_HIT_UA_HD_LEFT_WEAK;
        }

        break;
    case CHARACTER_MOVEDIR_BACKWARD:
        if (pChar->nMoveSet == PLAYER_MOVE_CROUCH) {
            nAnim = PLAYERACTIONS_HIT_CROUCH_BEHIND;
            pChar->bUnconscious = TRUE;
        } else if (!bUnconsiousBefore && (pChar->bUnconscious || pChar->bDead)) {
            nAnim = PLAYERACTIONS_HIT_UA_HD_BEHIND_KO;
        } else if (pChar->nMoveSet == PLAYER_MOVE_NORMAL || pPlayer->eWeapon != PLAYER_WEAPON_NONE) {
            if (pPos->y - pObj->pos.y < 140.0f) {
                if (fStrength > 4.0f) {
                    nAnim = PLAYERACTIONS_HIT_RMD_MD_BEHIND_MED;
                } else {
                    nAnim = PLAYERACTIONS_HIT_RMD_MD_BEHIND_WEAK;
                }
            } else {
                if (fStrength > 4.0f) {
                    nAnim = PLAYERACTIONS_HIT_RMD_HD_FRONT_MED;
                } else {
                    nAnim = PLAYERACTIONS_HIT_RMD_HD_FRONT_WEAK;
                }
            }
        } else if (pPos->y - pObj->pos.y < 140.0f) {
            nAnim = PLAYERACTIONS_HIT_UA_MD_BEHIND_WEAK;
        } else if (fStrength > 4.0f) {
            nAnim = PLAYERACTIONS_HIT_UA_HD_BEHIND_MED;
        } else {
            nAnim = PLAYERACTIONS_HIT_UA_HD_BEHIND_WEAK;
        }

        break;
    case CHARACTER_MOVEDIR_RIGHT:
        if (pChar->nMoveSet == PLAYER_MOVE_CROUCH) {
            nAnim = PLAYERACTIONS_HIT_CROUCH_RIGHT;
            pChar->bUnconscious = TRUE;
        } else if (!bUnconsiousBefore && (pChar->bUnconscious || pChar->bDead)) {
            nAnim = PLAYERACTIONS_HIT_UA_HD_RIGHT_KO;
        } else if (pChar->nMoveSet == PLAYER_MOVE_NORMAL || pPlayer->eWeapon != PLAYER_WEAPON_NONE) {
            if (pPos->y - pObj->pos.y < 140.0f) {
                if (fStrength > 4.0f) {
                    nAnim = PLAYERACTIONS_HIT_RMD_MD_RIGHT_MED;
                } else {
                    nAnim = PLAYERACTIONS_HIT_RMD_MD_RIGHT_WEAK;
                }
            } else {
                if (fStrength > 4.0f) {
                    nAnim = PLAYERACTIONS_HIT_RMD_HD_FRONT_MED;
                } else {
                    nAnim = PLAYERACTIONS_HIT_RMD_HD_FRONT_WEAK;
                }
            }
        } else if (pPos->y - pObj->pos.y < 140.0f) {
            nAnim = PLAYERACTIONS_HIT_UA_MD_RIGHT_WEAK;
        } else if (fStrength > 4.0f) {
            nAnim = PLAYERACTIONS_HIT_UA_HD_RIGHT_MED;
        } else {
            nAnim = PLAYERACTIONS_HIT_UA_HD_RIGHT_WEAK;
        }

        break;
    }

    if (ObjCharacter_QueueAnimation(pObj, pChar->pAnimSet->pnActions[nAnim], pChar->nTime, TRUE)) {
        if (fDist < fShoveOutDistance) {
            sVec3 vFudge;

            Vec3_ScaleCopy(&vFudge, pDir, (fShoveOutDistance - fDist) / fDist);
            ObjCharacter_InitSimplePosFudge(pObj, &vFudge, pChar->nTime, pChar->nTime + 200);
        }

        ObjCharacter_SetAction(pObj, CHAR_ACTION_HIT);

        if (pChar->nMoveSet == PLAYER_MOVE_CROUCH) {
            ObjCharacter_SetMoveSet(pObj, PLAYER_MOVE_COMBAT);
        }

        return TRUE;
    }

    // Without an animation the player can't fall
    pChar->bDead = FALSE;
    pChar->bUnconscious = FALSE;

    return FALSE;
}

/*
================
ObjPlayer_SetCombatMode

Gives the character the movements of a fight, or takes them away again. While it crouches, hangs or climbs its movements stay
================
*/
static void ObjPlayer_SetCombatMode(sObjGame *pObj, BOOL bCombatMode)
{
    sObjCharacter *pChar = ((sObjInteractive *) pObj->pInfo)->pInfo;
    sObjCharacterPlayer *pPlayer = pChar->pInfo;

    if (bCombatMode) {
        if (!(pChar->nState & 0x10)) {
            pPlayer->nCombatTime = 0;
        }

        switch (pChar->nMoveSet) {
        case PLAYER_MOVE_NORMAL:
        case PLAYER_MOVE_WALL_PRESS:
        case PLAYER_MOVE_WALL_PEER_LEFT:
        case PLAYER_MOVE_WALL_PEER_RIGHT:
        case PLAYER_MOVE_STAIR_CLIMB_UP:
        case PLAYER_MOVE_STAIR_CLIMB_DOWN:
            ObjCharacter_SetMoveSet(pObj, PLAYER_MOVE_COMBAT);
            break;
        }

        pChar->nState |= 0x10;
    } else {
        if (pChar->nMoveSet == PLAYER_MOVE_COMBAT) {
            ObjCharacter_SetMoveSet(pObj, PLAYER_MOVE_NORMAL);
        }

        pChar->nState &= ~0x10;
    }
}

/*
================
ObjPlayer_TriggerAction

Starts what the player wants the character to do, or else what it does by itself. Returns TRUE if it has started something
================
*/
static BOOL ObjPlayer_TriggerAction(sObjGame *pObj)
{
    sObjCharacter *pChar = ((sObjInteractive *) pObj->pInfo)->pInfo;
    sObjCharacterPlayer *pPlayer = pChar->pInfo;

    pPlayer->eLastPendingAction = pPlayer->ePendingAction;
    pPlayer->ePendingAction = PLAYER_PENDINGACTION_NONE;

    if (!ObjCharacter_IsOutsideBlend(pObj)) {
        return FALSE;
    }

    if (pPlayer->nState & PLAYER_STATE_ATTACK) {
        return ObjPlayer_TriggerAttackAction(pObj);
    } else if (pPlayer->nState & PLAYER_STATE_DEFEND) {
        return ObjPlayer_TriggerDefensiveAction(pObj);
    } else if (pPlayer->nState & PLAYER_STATE_USE) {
        switch (pChar->nMoveSet) {
        case PLAYER_MOVE_NORMAL:
        case PLAYER_MOVE_COMBAT:
        case PLAYER_MOVE_WALL_PRESS:
        case PLAYER_MOVE_WALL_PEER_LEFT:
        case PLAYER_MOVE_WALL_PEER_RIGHT:
            return ObjPlayer_TriggerNormalAction(pObj);
        case PLAYER_MOVE_HANGING:
            return ObjPlayer_TriggerHangingAction(pObj);
        case PLAYER_MOVE_POLE_CLIMB:
        case PLAYER_MOVE_LADDER_CLIMB:
            return ObjPlayer_TriggerClimbingPoleAction(pObj);
        default:
            return FALSE;
        }
    }

    return ObjPlayer_TriggerAutomaticAction(pObj);
}

/*
================
ObjPlayer_TriggerAttackAction

The button for blows. The first one starts what ObjPlayer_FindAttack chooses: from behind an opponent goes down at once, any other blow has to
hit. Pressed again during a blow it goes on with the next one, if it comes neither too early nor, where the blow asks for it, after a miss.
Returns TRUE if a new attack has started
================
*/
static BOOL ObjPlayer_TriggerAttackAction(sObjGame *pObj)
{
    sObjCharacter *pChar = ((sObjInteractive *) pObj->pInfo)->pInfo;
    sObjCharacterPlayer *pPlayer = pChar->pInfo;

    switch (pChar->nMoveSet) {
    case PLAYER_MOVE_NORMAL:
    case PLAYER_MOVE_COMBAT:
    case PLAYER_MOVE_COMBAT_BLOCK:
    case PLAYER_MOVE_CROUCH:
        break;
    default:
        pPlayer->nState &= ~PLAYER_STATE_ATTACK;
        return FALSE;
    }

    switch (pPlayer->eWeapon) {
    case PLAYER_WEAPON_LONG:
        pChar->fAutoFaceRange = 250.0f;
        pChar->fImpactShoveOutDistance = 100.0f;
        break;
    case PLAYER_WEAPON_SHORT:
        pChar->fAutoFaceRange = 200.0f;
        pChar->fImpactShoveOutDistance = 60.0f;
        break;
    case PLAYER_WEAPON_NONE:
    default:
        pChar->fAutoFaceRange = 170.0f;
        pChar->fImpactShoveOutDistance = 60.0f;
        break;
    }

    if (pChar->eAction != CHAR_ACTION_HITTING || pPlayer->nComboTrigger == -1) {
        s32 nCharID = ObjActive_GetTablePosition(pObj);

        pPlayer->eAttackType = ObjPlayer_FindAttack(pObj, &pPlayer->pobjAttackTarget);

        if (pPlayer->eAttackType == PLAYER_ATTACK_FROM_REAR || pPlayer->eAttackType == PLAYER_ATTACK_SNEAK_KILL) {
            s32 nAnim = pPlayer->anAttackAnim[pPlayer->eWeapon][pPlayer->eAttackType];

            if (ObjCharacter_TriggerAction(pObj, nAnim, CHAR_ACTION_MISC)) {
                sCharPosFudge *pFudge;
                sVec3 vDir;
                sObjCharacter *pOppChar = ((sObjInteractive *) pPlayer->pobjAttackTarget->pInfo)->pInfo;
                PtrObjActiveObjTable pDist;
                int nOppAnim;
                tAngle angle; // our name

                // Both look the same way, the player stands behind
                pDist = ObjActive_GetObjInfo(nCharID, ObjActive_GetTablePosition(pPlayer->pobjAttackTarget));
                angle = Math_ArcTan2(-pDist->dirVector.x, -pDist->dirVector.z);

                if (pPlayer->eAttackType == PLAYER_ATTACK_SNEAK_KILL) {
                    switch (pPlayer->eWeapon) {
                    case PLAYER_WEAPON_SHORT:
                        nOppAnim = NPCACTIONS_HIT_KO_STEALTH_BATON;
                        break;
                    case PLAYER_WEAPON_LONG:
                        nOppAnim = NPCACTIONS_HIT_KO_STEALTH_POLE;
                        break;
                    case PLAYER_WEAPON_NONE:
                    default:
                        nOppAnim = NPCACTIONS_HIT_KO_STEALTH;
                        break;
                    }
                } else {
                    switch (pPlayer->eWeapon) {
                    case PLAYER_WEAPON_SHORT:
                        nOppAnim = NPCACTIONS_HIT_KO_REAR_BATON;
                        break;
                    case PLAYER_WEAPON_LONG:
                        nOppAnim = NPCACTIONS_HIT_KO_REAR_POLE;
                        break;
                    case PLAYER_WEAPON_NONE:
                    default:
                        nOppAnim = NPCACTIONS_HIT_KO_REAR;
                        break;
                    }
                }

                if (!ObjCharacter_IsOutsideBlend(pPlayer->pobjAttackTarget)) {
                    ObjCharacter_SnapBlendCurrentTransition(pPlayer->pobjAttackTarget);
                }

                // It falls when the blow lands, which begins behind the player's change of animation
                if (ObjCharacter_QueueAnimation(pPlayer->pobjAttackTarget, pOppChar->pAnimSet->pnActions[nOppAnim],
                        pOppChar->nTime + (pChar->animCtrl.startBlendTime - pChar->nTime), TRUE)) {
                    ObjCharacter_SetAction(pPlayer->pobjAttackTarget, CHAR_ACTION_HIT);

                    pOppChar->Stamina = 0.0f;
                    pOppChar->pFnImpactResponse(pPlayer->pobjAttackTarget, 30.0f, CHARACTER_IMPACT_UNBLOCKABLE, FALSE, NULL, NULL, 60.0f);

                    Qtn_SetFromAxisAngle(&pObj->qtn, &gvWorldUp, angle);
                    Qtn_ToMat(&pObj->mat, &pObj->qtn);

                    Qtn_SetFromAxisAngle(&pPlayer->pobjAttackTarget->qtn, &gvWorldUp, angle);
                    Qtn_ToMat(&pPlayer->pobjAttackTarget->mat, &pPlayer->pobjAttackTarget->qtn);

                    Vec3_Set(&vDir, 0.0f, 0.0f, 70.0f - pDist->fDistance);
                    pFudge = ObjCharacter_InitSimplePosFudge(pPlayer->pobjAttackTarget, &vDir, pOppChar->nTime + 20, pOppChar->nTime + 120);
                    Qtn_RotPoint(&pFudge->vSpeed, &pFudge->vSpeed, &pPlayer->pobjAttackTarget->qtn);

                    pPlayer->nState &= ~PLAYER_STATE_ATTACK;

                    return TRUE;
                }
            }
        } else if (ObjCharacter_StartAttack(pObj, pPlayer->anAttackAnim[pPlayer->eWeapon][pPlayer->eAttackType], pPlayer->pobjAttackTarget,
                pPlayer->eAttackType == PLAYER_ATTACK_BACKWARDS, pPlayer->bAutoFace)) {
            pPlayer->nComboTrigger = Anim_FindTrigger(pChar->pActionAnim, -1, 0x1);
            pPlayer->bComboPremature = FALSE;

            pPlayer->nState &= ~PLAYER_STATE_ATTACK;

            if (pChar->nMoveSet == PLAYER_MOVE_CROUCH) {
                ObjCharacter_SetMoveSet(pObj, PLAYER_MOVE_COMBAT);
            }

            return TRUE;
        }
    } else if ((pChar->nState & 0x1) && !pPlayer->bComboPremature) {
        u32 nFrame = pChar->animCtrl.currFrame;

        // Have all blows of this attack hit so far?
        {
            u32 i;
            BOOL bPerfect = TRUE;

            for (i = 0; i < pChar->nImpacts; i++) {
                if (!pChar->anImpactHistory[i]) {
                    bPerfect = FALSE;
                }
            }

            if (pChar->pActionAnim->pTriggers[pPlayer->nComboTrigger].nData1 == 1 && !bPerfect) {
                pPlayer->bComboPremature = TRUE;

                return FALSE;
            }

            if (nFrame < pChar->pActionAnim->pTriggers[pPlayer->nComboTrigger].nStart) {
                pPlayer->bComboPremature = TRUE;
            } else {
                pPlayer->nComboTrigger = Anim_FindTrigger(pChar->pActionAnim, pPlayer->nComboTrigger, 0x1);

                if (pPlayer->bAutoFace) {
                    tAngle angleFacing;

                    if (pChar->nAnim == pPlayer->anAttackAnim[pPlayer->eWeapon][PLAYER_ATTACK_BACKWARDS]) {
                        angleFacing = Math_ArcTan2(-pObj->mat.Zx, -pObj->mat.Zz);
                    } else {
                        angleFacing = Math_ArcTan2(pObj->mat.Zx, pObj->mat.Zz);
                    }

                    pChar->pCombatTarget = ObjCharacter_FindOppInDirection(pObj, pChar->fAutoFaceRange, angleFacing, NULL, NULL, FALSE);
                }
            }
        }

        pPlayer->nState &= ~PLAYER_STATE_ATTACK;
    }

    return FALSE;
}

/*
================
ObjPlayer_TriggerDefensiveAction

The button for blocking, pressed at the moment when an opponent's blow can be countered: both change to the animations that the blow names for
that, and the opponent is hit. Returns TRUE if there was such a blow
================
*/
static BOOL ObjPlayer_TriggerDefensiveAction(sObjGame *pObj)
{
    sObjCharacter *pChar = ((sObjInteractive *) pObj->pInfo)->pInfo;
    sObjCharacterPlayer *pPlayer = pChar->pInfo;

    switch (pChar->nMoveSet) {
    case PLAYER_MOVE_COMBAT:
    case PLAYER_MOVE_COMBAT_BLOCK: {
        u32 i;
        s32 nFrame;
        s32 nTrigger;
        sObjGame *pOpp;
        sObjCharacter *pCharOpp;

        for (i = 0; i < pChar->nNeighbourhoodOpps; i++) {
            pOpp = pChar->apNeighbourhoodOpps[i];
            pCharOpp = ((sObjInteractive *) pOpp->pInfo)->pInfo;

            if (pCharOpp->eAction == CHAR_ACTION_NONE) {
                continue;
            }

            if (pCharOpp->bBlending) {
                nFrame = pCharOpp->animCtrlBlend.currFrame;
            } else {
                nFrame = pCharOpp->animCtrl.currFrame;
            }

            nTrigger = Anim_FindTriggerAtFrame(pCharOpp->pActionAnim, nFrame, 0x4);

            if (nTrigger != -1) {
                sVec3 vDir;
                sCharPosFudge *pFudge;

                if (!ObjCharacter_QueueAnimation(pObj, pCharOpp->pActionAnim->pTriggers[nTrigger].nData1, -1, TRUE)) {
                    return FALSE;
                }

                pChar->animCtrlBlend.startFrame = nFrame;

                pCharOpp->nAnim = pCharOpp->pActionAnim->pTriggers[nTrigger].nData2;

                if (pCharOpp->bBlending) {
                    pCharOpp->animCtrlBlend.pAnim = pCharOpp->pAnimSet->ppAnims[pCharOpp->nAnim];
                    Anim_SetRate(&pCharOpp->animCtrlBlend, 30.0f);
                    pCharOpp->animCtrlBlend.endTime += 1000;
                } else {
                    // BUG: the time that is made longer isn't the one of this animation
                    pCharOpp->animCtrl.pAnim = pCharOpp->pAnimSet->ppAnims[pCharOpp->nAnim];
                    Anim_SetRate(&pCharOpp->animCtrl, 30.0f);
                    pCharOpp->animCtrlBlend.endTime += 1000;
                }

                ObjCharacter_SetAction(pObj, CHAR_ACTION_HITTING);
                ObjCharacter_SetAction(pOpp, CHAR_ACTION_HIT);

                pPlayer->nComboTrigger = -1;
                pCharOpp->pFnImpactResponse(pOpp, 20.0f, CHARACTER_IMPACT_UNBLOCKABLE, FALSE, NULL, NULL, 60.0f);

                Vec3_Sub(&vDir, &pOpp->pos, &pObj->pos);

                Qtn_SetFromAxisAngle(&pObj->qtn, &gvWorldUp, Math_ArcTan2(vDir.x, vDir.z));
                Qtn_ToMat(&pObj->mat, &pObj->qtn);

                Qtn_SetFromAxisAngle(&pOpp->qtn, &gvWorldUp, Math_ArcTan2(-vDir.x, -vDir.z));
                Qtn_ToMat(&pOpp->mat, &pOpp->qtn);

                vDir.y = 0.0f;
                Vec3_Set(&vDir, 0.0f, 0.0f, Vec3_LenAcc(&vDir) - 100.0f);
                pFudge = ObjCharacter_InitSimplePosFudge(pOpp, &vDir, pCharOpp->nTime + 20, pCharOpp->nTime + 120);
                Qtn_RotPoint(&pFudge->vSpeed, &pFudge->vSpeed, &pOpp->qtn);

                pChar->pCombatTarget = NULL;

                return TRUE;
            }
        }

        break;
    }
    }

    return FALSE;
}

/*
================
ObjPlayer_ActionPutDown

Puts down what the player holds, unless it is a weapon, on the floor or on something of a table's height. Returns TRUE if that has started
================
*/
static BOOL ObjPlayer_ActionPutDown(sObjGame *pObj)
{
    sObjCharacter *pChar = ((sObjInteractive *) pObj->pInfo)->pInfo;

    if ((pChar->pLeftHandObj && !Obj_IsHandWeapon(pChar->pLeftHandObj))
            || (pChar->pRightHandObj && !Obj_IsHandWeapon(pChar->pRightHandObj))) {
        s32 nPutDownAnim = PLAYERACTIONS_CROUCH;
        sVec3 vProbeStart;
        sVec3 vProbeEnd;
        f32 fDist;

        // How high is it in front of the player?
        Vec3_ScaleCopy(&vProbeStart, (sVec3 *) &pObj->mat.Zx, 70.0f);
        Vec3_AddEq(&vProbeStart, &pObj->pos);
        vProbeStart.y += 150.0f;

        Vec3_Copy(&vProbeEnd, &vProbeStart);
        vProbeEnd.y -= 150.0f;

        if (Col_FindFirstObstruction(pObj->pCell, &vProbeStart, &vProbeEnd, NULL, NULL, &fDist) && fDist < 80.0f) {
            nPutDownAnim = PLAYERACTIONS_PICKUP_POLE_TABLE;
        }

        if (ObjCharacter_TriggerAction(pObj, nPutDownAnim, CHAR_ACTION_PUT_DOWN)) {
            return TRUE;
        }
    }

    return FALSE;
}

/*
================
ObjPlayer_ActionUseObject

Uses what ObjPlayer_FindUsableObject has found: a keyboard, a door, a switch, a place for explosives, something to take along or to push.
Returns TRUE if that has started
================
*/
static BOOL ObjPlayer_ActionUseObject(sObjGame *pObj)
{
    sObjCharacter *pChar = ((sObjInteractive *) pObj->pInfo)->pInfo;
    sObjCharacterPlayer *pPlayer = pChar->pInfo;
    s32 i;
    u32 k;

    if (pPlayer->pObjUsable) {
        sObjInteractive *pInteractive = pPlayer->pObjUsable->pInfo;
        u32 nAnim;
        ECharacterAction eAction;
        sObjGame *pObjTool = NULL;

        switch (pInteractive->usage) {
        case OBJ_USAGE_CONSOLE:
            nAnim = PLAYERACTIONS_USE_KEYBOARD;
            eAction = CHAR_ACTION_TRIGGER;
            break;
        case OBJ_USAGE_DOOR_HANDLE_OUT:
            switch (pChar->nMoveSet) {
            case PLAYER_MOVE_WALL_PEER_LEFT:
            case PLAYER_MOVE_WALL_PEER_RIGHT:
                nAnim = PLAYERACTIONS_STLH_USE_DOOR_PULL;
                break;
            default:
                nAnim = PLAYERACTIONS_USE_DOOR_PULL;
                break;
            }

            eAction = CHAR_ACTION_TRIGGER;
            break;
        case OBJ_USAGE_DOOR_HANDLE_IN:
            switch (pChar->nMoveSet) {
            case PLAYER_MOVE_WALL_PEER_LEFT:
            case PLAYER_MOVE_WALL_PEER_RIGHT:
                nAnim = PLAYERACTIONS_STLH_USE_DOOR_PUSH;
                break;
            default:
                nAnim = PLAYERACTIONS_USE_DOOR_PUSH;
                break;
            }

            eAction = CHAR_ACTION_TRIGGER;
            break;
        case OBJ_USAGE_SWITCH:
            nAnim = PLAYERACTIONS_PICKUP_POLE_TABLE;
            eAction = CHAR_ACTION_TRIGGER;
            break;
        case OBJ_USAGE_PLANT_EXPLOSIVE:
            // What belongs here, the messages with OBJ_SCRMSG_USE_WITH tell. Does the player have it?
            for (i = 0; i < pInteractive->numScriptMsgs && !pObjTool; i++) {
                if (pInteractive->pScriptMsg[i].type == OBJ_SCRMSG_USE_WITH) {
                    for (k = 0; k < pChar->nInventoryItems; k++) {
                        if (!strcmp(pInteractive->pScriptMsg[i].pObjGame->name, pChar->apObjInventory[k]->name)) {
                            pObjTool = pChar->apObjInventory[k];
                            break;
                        }
                    }
                }
            }

            if (!pObjTool) {
                return FALSE;
            }

            if (pPlayer->pObjUsable->pos.y - pObj->pos.y > 100.0f) {
                nAnim = PLAYERACTIONS_USE_DEVICE_1_5M;
            } else {
                nAnim = PLAYERACTIONS_USE_DEVICE_FLOOR;
            }

            eAction = CHAR_ACTION_PLACE_OBJECT;
            break;
        case OBJ_USAGE_PICK_UP:
        case OBJ_USAGE_CARRY:
            if (pPlayer->pObjUsable->pos.y - pObj->pos.y > 80.0f) {
                nAnim = PLAYERACTIONS_PICKUP_POLE_TABLE;
            } else {
                nAnim = PLAYERACTIONS_CROUCH;
            }

            eAction = CHAR_ACTION_PICK_UP;
            break;
        case OBJ_USAGE_PUSH: {
            sObjObject *pObject = ((sObjInteractive *) pPlayer->pObjUsable->pInfo)->pInfo;

            if (ObjCharacter_TriggerAction(pObj, PLAYERACTIONS_MOVEABLE_OBJECT_STAND_TO_PUSH, CHAR_ACTION_MISC)) {
                sVec3 vPlayerPos;
                sVec3 vObjPos;
                sVec3 vColPos;
                sVec3 vColNorm;

                pChar->pObjPendingAction = pPlayer->pObjUsable;

                // The player faces the side that is in front of them
                Vec3_Set(&vObjPos, pPlayer->pObjUsable->pos.x, pPlayer->pObjUsable->pos.y + pObject->pColInfo->vColOffset.y,
                        pPlayer->pObjUsable->pos.z);
                Vec3_Set(&vPlayerPos, pObj->pos.x, vObjPos.y, pObj->pos.z);

                if (Col_TestRayAgainstDynob(pPlayer->pObjUsable, &vPlayerPos, &vObjPos, &vColPos, &vColNorm)) {
                    Qtn_SetFromAxisAngle(&pObj->qtn, &gvWorldUp, Math_ArcTan2(-vColNorm.x, -vColNorm.z));
                    Qtn_ToMat(&pObj->mat, &pObj->qtn);
                }

                ObjCharacter_SetMoveSet(pObj, PLAYER_MOVE_OBJECT);
                pObject->bOutsideControl = TRUE;

                return TRUE;
            }

            return FALSE;
        }
        }

        if (ObjCharacter_TriggerAction(pObj, nAnim, eAction)) {
            s32 nTrigger;

            pChar->pObjPendingAction = pPlayer->pObjUsable;
            pChar->pObjPendingUse = pObjTool;

            // The hand has to be at the object when the animation touches it
            nTrigger = Anim_FindTrigger(pChar->pActionAnim, -1, 0x20);

            if (nTrigger != -1) {
                ObjCharacter_FudgeAnimToPosition(pObj, pChar->pActionAnim->pTriggers[nTrigger].nJoint,
                        pChar->pActionAnim->pTriggers[nTrigger].nStart, &pPlayer->pObjUsable->pos);
            }

            return TRUE;
        }
    }

    return FALSE;
}

/*
================
ObjPlayer_GetDistanceToEdge

How far the character is from an edge: pvDist->z across it, and pvDist->x along it if it stands less than fBufferDist from one of its ends
or beyond, otherwise 0. pvDist->y isn't set
================
*/
static void ObjPlayer_GetDistanceToEdge(sObjGame *pObj, sColDropEdge *pDropEdge, f32 fBufferDist, sVec3 *pvDist)
{
    sVec2 v2Pos;

    v2Pos.x = pObj->pos.x;
    v2Pos.y = pObj->pos.z;
    pvDist->z = Vec2_Dot(&pDropEdge->vN, &v2Pos) - pDropEdge->fD;

    pvDist->x = Vec3_Dot(&pDropEdge->vDirection, &pDropEdge->v1) + fBufferDist - Vec3_Dot(&pDropEdge->vDirection, &pObj->pos);

    if (pvDist->x < 0.0f) {
        pvDist->x += pDropEdge->fLength - 2.0f * fBufferDist;

        if (pvDist->x > 0.0f) {
            pvDist->x = 0.0f;
        }
    }
}

/*
================
ObjPlayer_TriggerNormalAction

The button for using things, while the player walks or fights: puts down what is in the hands, uses an object, jumps up to an edge, or else
jumps at an opponent. Returns TRUE if one of them has started
================
*/
static BOOL ObjPlayer_TriggerNormalAction(sObjGame *pObj)
{
    sObjCharacter *pChar = ((sObjInteractive *) pObj->pInfo)->pInfo;
    sObjCharacterPlayer *pPlayer = pChar->pInfo;
    tAngle angleFacing;
    sObjGame *pOpp; // our name

    if (pChar->eAction != CHAR_ACTION_NONE) {
        return FALSE;
    }

    if (ObjPlayer_ActionPutDown(pObj)) {
        return TRUE;
    }

    if (ObjPlayer_ActionUseObject(pObj)) {
        return TRUE;
    }

    if (pPlayer->nState & PLAYER_STATE_DROP_EDGE) {
        if (ObjPlayer_ActionJumpUp(pObj)) {
            return TRUE;
        }
    }

    if (pPlayer->fInputSpeed > 2.0f) {
        angleFacing = Math_ArcTan2(pPlayer->vInputDirection.x, pPlayer->vInputDirection.z);
    } else {
        angleFacing = Math_ArcTan2(pObj->mat.Zx, pObj->mat.Zz);
    }

    pChar->fAutoFaceRange = 300.0f;
    pOpp = ObjCharacter_FindOppInDirection(pObj, pChar->fAutoFaceRange, angleFacing, NULL, NULL, TRUE);

    if (ObjCharacter_StartAttack(pObj, pPlayer->anAttackAnim[pPlayer->eWeapon][PLAYER_ATTACK_JUMP], pOpp, FALSE, pPlayer->bAutoFace)) {
        pPlayer->nComboTrigger = Anim_FindTrigger(pChar->pActionAnim, -1, 0x1);
        pPlayer->bComboPremature = FALSE;
        pPlayer->eAttackType = PLAYER_ATTACK_JUMP;

        return TRUE;
    }

    return FALSE;
}

/*
================
ObjPlayer_TriggerHangingAction

Drops the hanging character to a lower edge if one lies below, or else lets go and drops to the ground. Returns TRUE when it lets go
================
*/
static BOOL ObjPlayer_TriggerHangingAction(sObjGame *pObj)
{
    sObjCharacter *pChar = ((sObjInteractive *) pObj->pInfo)->pInfo;
    sObjCharacterPlayer *pPlayer = pChar->pInfo;
    sVec3 vPos;
    sVec3 vLandPos;
    sColDropEdge *pDropEdge;

    if (pChar->eAction == CHAR_ACTION_NONE) {
        Vec3_Copy(&vPos, &pObj->pos);
        vPos.y = pPlayer->dropEdge.vCentre.y;

        pDropEdge = Col_FindDropEdgeBelow(pObj->pCell, &vPos, &vLandPos);

        if (pDropEdge) {
            if (ObjCharacter_TriggerAction(pObj, PLAYERACTIONS_LEDGE_DROP_1M, CHAR_ACTION_MISC)) {
                sCharPosFudge *pPosFudge;

                Vec3_Set(&vPos, 0.0f, vLandPos.y - pPlayer->dropEdge.vCentre.y, 0.0f);
                pPosFudge = ObjCharacter_InitPosFudgeStretch(pObj, &pChar->animCtrlBlend, &vPos);
                pPosFudge->vSpeed.x = pPosFudge->vSpeed.z = 0.0f;

                pChar->nState |= 0x4;

                memcpy(&pPlayer->dropEdge, pDropEdge, sizeof(sColDropEdge));
            }
        } else if (ObjCharacter_TriggerAction(pObj, PLAYERACTIONS_LEDGE_DROP, CHAR_ACTION_MISC)) {
            sVec3 vClimbOffset;

            Vec3_ClosestPointOnLineSeg(&vClimbOffset, &pPlayer->dropEdge.v1, &pPlayer->dropEdge.v2, &pObj->pos);

            if (pChar->bBlending) {
                sCharPosFudge *pPosFudge;
                sVec3 vProbeStart;
                sVec3 vProbeEnd;
                f32 fDist;

                Vec3_Copy(&vProbeStart, &vClimbOffset);
                vProbeStart.x += pPlayer->dropEdge.vN.x * 10.0f;
                vProbeStart.z += pPlayer->dropEdge.vN.y * 10.0f;

                Vec3_Copy(&vProbeEnd, &vProbeStart);
                vProbeEnd.y -= 10000.0f;

                Col_FindFirstObstruction(pObj->pCell, &vProbeStart, &vProbeEnd, NULL, NULL, &fDist);

                Vec3_Set(&vClimbOffset, 0.0f, vClimbOffset.y - pObj->pos.y - fDist, 0.0f);
                pPosFudge = ObjCharacter_InitPosFudgeStretch(pObj, &pChar->animCtrlBlend, &vClimbOffset);
                pPosFudge->vSpeed.x = pPosFudge->vSpeed.z = 0.0f;
            }

            pChar->nState |= 0x4;
            ObjCharacter_SetMoveSet(pObj, PLAYER_MOVE_NORMAL);

            return TRUE;
        }
    }

    return FALSE;
}

/*
================
ObjPlayer_TriggerClimbingPoleAction

The button for using things, while the player climbs a pole or a ladder: lets go and drops to its lower end. Returns TRUE if that has started
================
*/
static BOOL ObjPlayer_TriggerClimbingPoleAction(sObjGame *pObj)
{
    sObjCharacter *pChar = ((sObjInteractive *) pObj->pInfo)->pInfo;

    if (pChar->eAction == CHAR_ACTION_NONE || ObjCharacter_IsAnimFinished(pObj)) {
        if (ObjCharacter_TriggerAction(pObj, PLAYERACTIONS_DROP_OFF_POLE, CHAR_ACTION_MISC)) {
            pChar->nState |= 0x8;
            ObjCharacter_SetMoveSet(pObj, PLAYER_MOVE_NORMAL);

            if (pChar->colData.pColTriInfoFore || pChar->colData.pColQuadInfoFore) {
                s32 nPt;
                f32 fMin = FLT_MAX;
                sVec3 vPos;
                sCharPosFudge *pPosFudge;

                if (pChar->colData.pColTriInfoFore) {
                    for (nPt = 0; nPt < 3; nPt++) {
                        fMin = MIN(pChar->colData.pColTriInfoFore->colTri.v[nPt].y, fMin);
                    }
                } else if (pChar->colData.pColQuadInfoFore) {
                    for (nPt = 0; nPt < 4; nPt++) {
                        fMin = MIN(pChar->colData.pColQuadInfoFore->colQuad.v[nPt].y, fMin);
                    }
                }

                Vec3_Set(&vPos, 0.0f, fMin - (pObj->pos.y + pChar->animCtrl.pAnim->vTotalDistance.y), 0.0f);
                pPosFudge = ObjCharacter_InitPosFudgeStretch(pObj, &pChar->animCtrlBlend, &vPos);
                pPosFudge->vSpeed.x = pPosFudge->vSpeed.z = 0.0f;
            }

            return TRUE;
        }
    }

    return FALSE;
}

/*
================
ObjPlayer_TriggerAutomaticClimbAction

Climbs a pole, a ladder or stairs one step further up or down, gets off at the upper or lower end, and turns round a pole when the stick
points to a side. Returns FALSE for the way down a pole, which has no steps
================
*/
static BOOL ObjPlayer_TriggerAutomaticClimbAction(sObjGame *pObj)
{
    sObjCharacter *pChar = ((sObjInteractive *) pObj->pInfo)->pInfo;
    sObjCharacterPlayer *pPlayer = pChar->pInfo;
    ECharacterMoveDir eMoveDir = CHARACTER_MOVEDIR_TOTAL;
    f32 fMin = FLT_MAX;
    f32 fMax = -FLT_MAX;
    f32 fCharY;
    f32 fDist;
    u32 i;

    if (pPlayer->vInputDirection.z > 0.1f) {
        eMoveDir = CHARACTER_MOVEDIR_FORWARD;
    }

    if (pPlayer->vInputDirection.z < -0.1f) {
        eMoveDir = CHARACTER_MOVEDIR_BACKWARD;
    }

    if (pChar->colData.pColTriInfoFore) {
        for (i = 0; i < 3; i++) {
            fMin = MIN(pChar->colData.pColTriInfoFore->colTri.v[i].y, fMin);
            fMax = MAX(pChar->colData.pColTriInfoFore->colTri.v[i].y, fMax);
        }
    } else if (pChar->colData.pColQuadInfoFore) {
        for (i = 0; i < 4; i++) {
            fMin = MIN(pChar->colData.pColQuadInfoFore->colQuad.v[i].y, fMin);
            fMax = MAX(pChar->colData.pColQuadInfoFore->colQuad.v[i].y, fMax);
        }
    }

    fCharY = pObj->pos.y + (pChar->animCtrl.nCycles + 1) * pChar->animCtrl.pAnim->vTotalDistance.y;

    if (eMoveDir == CHARACTER_MOVEDIR_FORWARD) {
        s32 nAnim;

        switch (pChar->nMoveSet) {
        case PLAYER_MOVE_POLE_CLIMB:
            nAnim = pChar->pAnimSet->pnActions[PLAYERACTIONS_CLIMB_OFF_POLE];
            break;
        case PLAYER_MOVE_LADDER_CLIMB:
            nAnim = pChar->pAnimSet->pnActions[PLAYERACTIONS_CLIMB_UP_OFF_LADDER];
            break;
        case PLAYER_MOVE_STAIR_CLIMB_UP:
        case PLAYER_MOVE_STAIR_CLIMB_DOWN:
            if (pChar->nAnim == pChar->pMoveSet->aMoveDir[CHARACTER_MOVEDIR_FORWARD].pMoves[0].nAnim) {
                nAnim = pChar->pMoveSet->aMoveDir[CHARACTER_MOVEDIR_FORWARD].pMoves[1].nAnim;
            } else {
                nAnim = pChar->pMoveSet->aMoveDir[CHARACTER_MOVEDIR_FORWARD].pMoves[0].nAnim;
            }

            break;
        }

        fDist = pChar->pAnimSet->ppAnims[nAnim]->vTotalDistance.y;

        if (fCharY + fDist > fMax) {
            if (ObjCharacter_SetAnimation(pObj, nAnim, TRUE)) {
                sCharPosFudge *pPosFudge;
                sVec3 vPos;

                // BUG: ObjCharacter_SetAction clears the flag again
                pChar->nState |= 0x8;
                ObjCharacter_SetAction(pObj, CHAR_ACTION_MISC);
                ObjCharacter_SetMoveSet(pObj, PLAYER_MOVE_NORMAL);

                pChar->colData.pColQuadInfoFore = NULL;
                pChar->colData.pColTriInfoFore = NULL;

                Vec3_Set(&vPos, 0.0f, fMax - fCharY - fDist + 5.0f, 0.0f);
                pPosFudge = ObjCharacter_InitSimplePosFudgeStretch(pObj, &pChar->animCtrlBlend, &vPos);
                pPosFudge->vSpeed.x = pPosFudge->vSpeed.z = 0.0f;
            }

            return TRUE;
        }
    } else if (eMoveDir == CHARACTER_MOVEDIR_BACKWARD) {
        s32 nAnim;

        switch (pChar->nMoveSet) {
        case PLAYER_MOVE_POLE_CLIMB:
            nAnim = pChar->pAnimSet->pnActions[PLAYERACTIONS_DROP_OFF_POLE];
            break;
        case PLAYER_MOVE_LADDER_CLIMB:
        case PLAYER_MOVE_STAIR_CLIMB_UP:
        case PLAYER_MOVE_STAIR_CLIMB_DOWN: {
            u32 nMoveCount;

            nAnim = pChar->pMoveSet->aMoveDir[CHARACTER_MOVEDIR_BACKWARD].pMoves[0].nAnim;

            for (nMoveCount = 0; nMoveCount < pChar->pMoveSet->aMoveDir[eMoveDir].nMoves; nMoveCount++) {
                if (AnimSet_HasTransition(pChar->pAnimSet, pChar->nAnim,
                        pChar->pMoveSet->aMoveDir[CHARACTER_MOVEDIR_BACKWARD].pMoves[nMoveCount].nAnim)) {
                    nAnim = pChar->pMoveSet->aMoveDir[CHARACTER_MOVEDIR_BACKWARD].pMoves[nMoveCount].nAnim;
                    break;
                }
            }

            break;
        }
        }

        fDist = pChar->pAnimSet->ppAnims[nAnim]->vTotalDistance.y;

        if (fCharY + fDist < fMin) {
            if (ObjCharacter_SetAnimation(pObj, nAnim, TRUE)) {
                sCharPosFudge *pPosFudge;
                sVec3 vPos;

                ObjCharacter_SetAction(pObj, CHAR_ACTION_MISC);
                pChar->nState |= 0x8;
                ObjCharacter_SetMoveSet(pObj, PLAYER_MOVE_NORMAL);

                Vec3_Set(&vPos, 0.0f, fMin - fCharY - fDist, 0.0f);
                pPosFudge = ObjCharacter_InitSimplePosFudgeStretch(pObj, &pChar->animCtrlBlend, &vPos);
                pPosFudge->vSpeed.x = pPosFudge->vSpeed.z = 0.0f;

                pChar->colData.pColQuadInfoFore = NULL;
                pChar->colData.pColTriInfoFore = NULL;
            }

            return TRUE;
        }
    }

    if (pChar->nMoveSet == PLAYER_MOVE_POLE_CLIMB && eMoveDir == CHARACTER_MOVEDIR_BACKWARD) {
        return FALSE;
    }

    if (eMoveDir == CHARACTER_MOVEDIR_TOTAL || pChar->pMoveSet->aMoveDir[eMoveDir].nMoves == 0) {
        if (pChar->eAction == CHAR_ACTION_MISC) {
            ObjCharacter_CancelQueuedAnim(pObj);
        }
    } else {
        s32 nMove = 0;
        u32 nMoveCount;

        for (nMoveCount = 0; nMoveCount < pChar->pMoveSet->aMoveDir[eMoveDir].nMoves; nMoveCount++) {
            if (AnimSet_HasTransition(pChar->pAnimSet, pChar->nAnim, pChar->pMoveSet->aMoveDir[eMoveDir].pMoves[nMoveCount].nAnim)) {
                nMove = nMoveCount;
                break;
            }
        }

        if (ObjCharacter_SetAnimation(pObj, pChar->pMoveSet->aMoveDir[eMoveDir].pMoves[nMove].nAnim, TRUE)) {
            ObjCharacter_SetAction(pObj, CHAR_ACTION_MISC);

            if (pChar->nMoveSet == PLAYER_MOVE_STAIR_CLIMB_UP) {
                sCharPosFudge *pFudge;
                sVec3 vShift = { 0.0f, 5.0f, -8.0f };

                if (eMoveDir == CHARACTER_MOVEDIR_BACKWARD) {
                    vShift.y = -5.0f;
                }

                pFudge = ObjCharacter_InitSimplePosFudge(pObj, &vShift, pChar->nTime, pChar->nTime + 300);
                pFudge->vSpeed.x = 0.0f;
                Qtn_RotPoint(&pFudge->vSpeed, &pFudge->vSpeed, &pObj->qtn);
            }
        }
    }

    if (pChar->nMoveSet == PLAYER_MOVE_POLE_CLIMB && pChar->nAnim != PLAYERACTIONS_CLIMB_ON_POLE) {
        tAngle angle = pPlayer->vInputDirection.x * pPlayer->fInputSpeed * -10.0f; // our name

        ObjCharacter_RotateAroundPoint(pObj, &pPlayer->vPolePosition, angle);
    }

    return TRUE;
}

/*
================
ObjPlayer_TriggerAutomaticMoveableObjectAction

Pushes or pulls what the player has taken hold of, one step after the other, when the stick points forwards or backwards. Lets go when the
button for using things isn't held any more at the end of a step, and returns FALSE then
================
*/
static BOOL ObjPlayer_TriggerAutomaticMoveableObjectAction(sObjGame *pObj)
{
    sObjCharacter *pChar = ((sObjInteractive *) pObj->pInfo)->pInfo;
    sObjCharacterPlayer *pPlayer = pChar->pInfo;
    f32 fDot;
    BOOL bForward;

    if (ObjCharacter_IsAnimFinished(pObj) && !(pPlayer->nState & PLAYER_STATE_USE_HELD)) {
        ObjCharacter_SetMoveSet(pObj, PLAYER_MOVE_NORMAL);
        ((sObjObject *) ((sObjInteractive *) pChar->pObjPendingAction->pInfo)->pInfo)->bOutsideControl = FALSE;

        return FALSE;
    }

    fDot = Vec3_Dot(&pPlayer->vInputDirection, (sVec3 *) &pObj->mat.Zx);

    if (fDot > 0.1736482f) {
        bForward = TRUE;
    } else if (fDot < -0.1736482f) {
        bForward = FALSE;
    } else {
        return TRUE;
    }

    if (bForward) {
        if (pChar->nAnim == pChar->pAnimSet->pnActions[PLAYERACTIONS_MOVEABLE_OBJECT_PUSH1]) {
            ObjCharacter_TriggerAction(pObj, PLAYERACTIONS_MOVEABLE_OBJECT_PUSH2, CHAR_ACTION_PUSH_OBJECT);
        } else if (pChar->nAnim == pChar->pAnimSet->pnActions[PLAYERACTIONS_MOVEABLE_OBJECT_PUSH2]
                || pChar->nAnim == pChar->pAnimSet->pnActions[PLAYERACTIONS_MOVEABLE_OBJECT_PULL_TO_PUSH]
                || pChar->nAnim == pChar->pAnimSet->pnActions[PLAYERACTIONS_MOVEABLE_OBJECT_STAND_TO_PUSH]) {
            ObjCharacter_TriggerAction(pObj, PLAYERACTIONS_MOVEABLE_OBJECT_PUSH1, CHAR_ACTION_PUSH_OBJECT);
        } else {
            ObjCharacter_TriggerAction(pObj, PLAYERACTIONS_MOVEABLE_OBJECT_PULL_TO_PUSH, CHAR_ACTION_MISC);
        }
    } else {
        if (pChar->nAnim == pChar->pAnimSet->pnActions[PLAYERACTIONS_MOVEABLE_OBJECT_PULL1]) {
            ObjCharacter_TriggerAction(pObj, PLAYERACTIONS_MOVEABLE_OBJECT_PULL2, CHAR_ACTION_PULL_OBJECT);
        } else if (pChar->nAnim == pChar->pAnimSet->pnActions[PLAYERACTIONS_MOVEABLE_OBJECT_PULL2]
                || pChar->nAnim == pChar->pAnimSet->pnActions[PLAYERACTIONS_MOVEABLE_OBJECT_PUSH_TO_PULL]) {
            ObjCharacter_TriggerAction(pObj, PLAYERACTIONS_MOVEABLE_OBJECT_PULL1, CHAR_ACTION_PULL_OBJECT);
        } else {
            ObjCharacter_TriggerAction(pObj, PLAYERACTIONS_MOVEABLE_OBJECT_PUSH_TO_PULL, CHAR_ACTION_MISC);
        }
    }

    return TRUE;
}

/*
================
ObjPlayer_ActionClimbOnLadder

Turns to a ladder in front of the player and gets on it. Returns TRUE if there is one
================
*/
static BOOL ObjPlayer_ActionClimbOnLadder(sObjGame *pObj)
{
    sObjCharacter *pChar = ((sObjInteractive *) pObj->pInfo)->pInfo;

    if ((pChar->colData.pColTriInfoFore && pChar->colData.pColTriInfoFore->pMaterial->surface == COL_MTL_SURFACE_LADDER)
            || (pChar->colData.pColQuadInfoFore && pChar->colData.pColQuadInfoFore->pMaterial->surface == COL_MTL_SURFACE_LADDER)) {
        if (ObjCharacter_TriggerAction(pObj, PLAYERACTIONS_CLIMB_ON_LADDER, CHAR_ACTION_MISC)) {
            tAngle nAngle;
            f32 fDist;

            ObjCharacter_SetMoveSet(pObj, PLAYER_MOVE_LADDER_CLIMB);
            Anim_KillTranslation(&pChar->animCtrl);

            if (pChar->colData.pColTriInfoFore) {
                nAngle = Math_ArcTan2(-pChar->colData.pColTriInfoFore->colTri.n.x, -pChar->colData.pColTriInfoFore->colTri.n.z);
                fDist = Vec3_Dot(&pChar->colData.pColTriInfoFore->colTri.n, &pObj->pos) + pChar->colData.pColTriInfoFore->colTri.d;
            } else {
                nAngle = Math_ArcTan2(-pChar->colData.pColQuadInfoFore->colQuad.n.x, -pChar->colData.pColQuadInfoFore->colQuad.n.z);
                fDist = Vec3_Dot(&pChar->colData.pColQuadInfoFore->colQuad.n, &pObj->pos) + pChar->colData.pColQuadInfoFore->colQuad.d;
            }

            Qtn_SetFromAxisAngle(&pObj->qtn, &gvWorldUp, nAngle);
            Qtn_ToMat(&pObj->mat, &pObj->qtn);

            // It stands 40 units in front of the ladder while it climbs
            {
                sVec3 vPosFudge;
                sCharPosFudge *pPosFudge;

                Vec3_Set(&vPosFudge, 0.0f, 0.0f, fDist - 40.0f);
                pPosFudge = ObjCharacter_InitSimplePosFudge(pObj, &vPosFudge, pChar->nTime, pChar->nTime + 200);
                Qtn_RotPoint(&pPosFudge->vSpeed, &pPosFudge->vSpeed, &pObj->qtn);

                return TRUE;
            }
        }
    }

    return FALSE;
}

/*
================
ObjPlayer_ActionClimbOnPole

Turns to a pole in front of the player, centres on it and climbs on. Returns TRUE if there is one
================
*/
static BOOL ObjPlayer_ActionClimbOnPole(sObjGame *pObj)
{
    sObjCharacter *pChar = ((sObjInteractive *) pObj->pInfo)->pInfo;
    sObjCharacterPlayer *pPlayer = pChar->pInfo;

    if ((pChar->colData.pColTriInfoFore && pChar->colData.pColTriInfoFore->pMaterial->surface == COL_MTL_SURFACE_POLE)
            || (pChar->colData.pColQuadInfoFore && pChar->colData.pColQuadInfoFore->pMaterial->surface == COL_MTL_SURFACE_POLE)) {
        if (ObjCharacter_TriggerAction(pObj, PLAYERACTIONS_CLIMB_ON_POLE, CHAR_ACTION_MISC)) {
            sVec3 vOffset;
            sVec3 *pNormal;
            sVec3 *pVerts;
            s32 nVert;
            sCharPosFudge *pPosFudge;

            ObjCharacter_SetMoveSet(pObj, PLAYER_MOVE_POLE_CLIMB);
            Anim_KillTranslation(&pChar->animCtrl);

            if (pChar->colData.pColTriInfoFore) {
                pNormal = &pChar->colData.pColTriInfoFore->colTri.n;
                pVerts = pChar->colData.pColTriInfoFore->colTri.v;
            } else {
                pNormal = &pChar->colData.pColQuadInfoFore->colQuad.n;
                pVerts = pChar->colData.pColQuadInfoFore->colQuad.v;
            }

            // Centre of the pole: 25 units behind the middle of the face that was hit
            Vec3_ScaleCopy(&pPlayer->vPolePosition, pNormal, -25.0f);

            for (nVert = 0; nVert < 2; nVert++) {
                if (pVerts[nVert].x != pVerts[nVert + 1].x || pVerts[nVert].z != pVerts[nVert + 1].z) {
                    pPlayer->vPolePosition.x += (pVerts[nVert].x + pVerts[nVert + 1].x) * 0.5f;
                    pPlayer->vPolePosition.z += (pVerts[nVert].z + pVerts[nVert + 1].z) * 0.5f;
                    break;
                }
            }

            Vec3_Set(&vOffset, pPlayer->vPolePosition.x - pObj->pos.x, 0.0f, pPlayer->vPolePosition.z - pObj->pos.z);

            Qtn_SetFromAxisAngle(&pObj->qtn, &gvWorldUp, Math_ArcTan2(vOffset.x, vOffset.z));
            Qtn_ToMat(&pObj->mat, &pObj->qtn);

            Vec3_Set(&vOffset, 0.0f, 0.0f, Vec3_LenAcc(&vOffset) - 25.0f);

            if (pChar->bBlending) {
                pPosFudge = ObjCharacter_InitPosFudge(pObj, &pChar->animCtrlBlend, &vOffset, pChar->nTime, -1, -1);
            } else {
                pPosFudge = ObjCharacter_InitPosFudge(pObj, &pChar->animCtrl, &vOffset, pChar->nTime, -1, -1);
            }

            pPosFudge->vSpeed.x = pPosFudge->vSpeed.y = 0.0f;
            Qtn_RotPoint(&pPosFudge->vSpeed, &pPosFudge->vSpeed, &pObj->qtn);

            return TRUE;
        }
    }

    return FALSE;
}

/*
================
ObjPlayer_ActionClimbOnStairs

Turns to the stairs in front of the player and climbs on them from the bottom. Returns TRUE if there are any
================
*/
static BOOL ObjPlayer_ActionClimbOnStairs(sObjGame *pObj)
{
    sObjCharacter *pChar = ((sObjInteractive *) pObj->pInfo)->pInfo;

    if ((pChar->colData.pColTriInfoFore && pChar->colData.pColTriInfoFore->pMaterial->surface == COL_MTL_SURFACE_STAIRS)
            || (pChar->colData.pColQuadInfoFore && pChar->colData.pColQuadInfoFore->pMaterial->surface == COL_MTL_SURFACE_STAIRS)) {
        if (ObjCharacter_TriggerAction(pObj, PLAYERACTIONS_CLIMB_ON_STAIRS_FROM_BOTTOM, CHAR_ACTION_CLIMB_UP)) {
            sVec3 vOffset;
            sCharPosFudge *pPosFudge;
            sVec3 *pvNorm;
            f32 fPlaneD;

            ObjCharacter_SetMoveSet(pObj, PLAYER_MOVE_STAIR_CLIMB_UP);
            Anim_KillTranslation(&pChar->animCtrl);

            if (pChar->colData.pColTriInfoFore) {
                pvNorm = &pChar->colData.pColTriInfoFore->colTri.n;
                fPlaneD = pChar->colData.pColTriInfoFore->colTri.d;
            } else {
                pvNorm = &pChar->colData.pColQuadInfoFore->colQuad.n;
                fPlaneD = pChar->colData.pColQuadInfoFore->colQuad.d;
            }

            Qtn_SetFromAxisAngle(&pObj->qtn, &gvWorldUp, Math_ArcTan2(-pvNorm->x, -pvNorm->z));
            Qtn_ToMat(&pObj->mat, &pObj->qtn);

            // Only what is missing to the first step is made up for, not the 5 units of height
            Vec3_Set(&vOffset, 0.0f, 5.0f, Vec3_Dot(&pObj->pos, pvNorm) + fPlaneD);

            if (pChar->bBlending) {
                pPosFudge = ObjCharacter_InitPosFudge(pObj, &pChar->animCtrlBlend, &vOffset, pChar->nTime, -1, -1);
            } else {
                pPosFudge = ObjCharacter_InitPosFudge(pObj, &pChar->animCtrl, &vOffset, pChar->nTime, -1, -1);
            }

            pPosFudge->vSpeed.x = pPosFudge->vSpeed.y = 0.0f;
            Qtn_RotPoint(&pPosFudge->vSpeed, &pPosFudge->vSpeed, &pObj->qtn);

            return TRUE;
        }
    }

    return FALSE;
}

/*
================
ObjPlayer_ActionHopUp

Hops up onto a low ledge in front of the player when moving towards it. Returns FALSE if the height is out of range or the player isn't
moving into the edge
================
*/
static BOOL ObjPlayer_ActionHopUp(sObjGame *pObj)
{
    sObjCharacter *pChar = ((sObjInteractive *) pObj->pInfo)->pInfo;
    sObjCharacterPlayer *pPlayer = pChar->pInfo;
    sVec2 vMove = { pPlayer->vInputDirection.x, pPlayer->vInputDirection.z };

    if (pPlayer->fClimbHeight < 20.0f || pPlayer->fClimbHeight > 70.0f) {
        return FALSE;
    }

    if (Vec2_Dot(&vMove, &pPlayer->dropEdge.vN) < 0.0f
            && ObjCharacter_TriggerAction(pObj, PLAYERACTIONS_HOP_UP, CHAR_ACTION_CLIMB_UP)) {
        sCharPosFudge *pPosFudge;
        sVec3 vClimbOffset;

        Vec3_ClosestPointOnLineSeg(&vClimbOffset, &pPlayer->dropEdge.v1, &pPlayer->dropEdge.v2, &pObj->pos);
        Vec3_SubEq(&vClimbOffset, &pObj->pos);

        vClimbOffset.y = 0.0f;
        vClimbOffset.z = Vec3_LenAcc(&vClimbOffset) + 20.0f;
        vClimbOffset.x = 0.0f;
        vClimbOffset.y = pPlayer->fClimbHeight;

        if (pChar->bBlending) {
            pChar->animCtrl.bKillTranslation = TRUE;
            pChar->animCtrl.vLastAnimPos.x = pChar->animCtrl.vLastAnimPos.z = 0.0f;

            pPosFudge = ObjCharacter_InitPosFudgeStretch(pObj, &pChar->animCtrlBlend, &vClimbOffset);
            pPosFudge->vSpeed.x = 0.0f;
        } else {
            pPosFudge = ObjCharacter_InitPosFudgeStretch(pObj, &pChar->animCtrl, &vClimbOffset);
            pPosFudge->vSpeed.x = 0.0f;
        }

        Qtn_SetFromAxisAngle(&pObj->qtn, &gvWorldUp, Math_ArcTan2(-pPlayer->dropEdge.vN.x, -pPlayer->dropEdge.vN.y));
        Qtn_ToMat(&pObj->mat, &pObj->qtn);
        Qtn_RotPoint(&pPosFudge->vSpeed, &pPosFudge->vSpeed, &pObj->qtn);

        pChar->nState |= 0x8;

        return TRUE;
    }

    return FALSE;
}

/*
================
ObjPlayer_ActionJumpUp

Jumps up to the edge in front of the player and hangs from it. Returns FALSE if it isn't at the right height, or too far away
================
*/
static BOOL ObjPlayer_ActionJumpUp(sObjGame *pObj)
{
    sObjCharacter *pChar = ((sObjInteractive *) pObj->pInfo)->pInfo;
    sObjCharacterPlayer *pPlayer = pChar->pInfo;
    sVec3 vClimbOffset;

    if (pPlayer->fClimbHeight < 230.0f || pPlayer->fClimbHeight > 310.0f) {
        return FALSE;
    }

    ObjPlayer_GetDistanceToEdge(pObj, &pPlayer->dropEdge, 25.0f, &vClimbOffset);
    vClimbOffset.z -= DROPEDGE_DIST_HANGING;

    if (vClimbOffset.z > 80.0f) {
        return FALSE;
    }

    if (Math_Fabs(vClimbOffset.x) > 45.0f) {
        return FALSE;
    }

    if (ObjCharacter_TriggerAction(pObj, PLAYERACTIONS_LEDGE_JUMP_UP, CHAR_ACTION_CLIMB_UP)) {
        sCharPosFudge *pPosFudge;
        sVec3 vAnimPos;
        BOOL bSideShift = vClimbOffset.x != 0.0f;

        Anim_KillTranslation(&pChar->animCtrl);

        // The hands have to be at the edge when the animation ends
        Anim_FindAnimPosAtFrame(&pChar->animCtrlBlend, pChar->pActionAnim->numFrames - 1, pChar->anJoint[CHARACTER_LIMB_LHAND], &vAnimPos);
        vClimbOffset.y = pPlayer->fClimbHeight + pChar->pActionAnim->vTotalDistance.y - vAnimPos.y + DROPEDGE_HEIGHT_HANGING;

        pPosFudge = ObjCharacter_InitPosFudgeStretch(pObj, &pChar->animCtrlBlend, &vClimbOffset);

        if (!bSideShift) {
            pPosFudge->vSpeed.x = 0.0f;
        }

        // It faces the edge
        Qtn_SetFromAxisAngle(&pObj->qtn, &gvWorldUp, Math_ArcTan2(-pPlayer->dropEdge.vN.x, -pPlayer->dropEdge.vN.y));
        Qtn_ToMat(&pObj->mat, &pObj->qtn);
        Qtn_RotPoint(&pPosFudge->vSpeed, &pPosFudge->vSpeed, &pObj->qtn);

        pChar->nState |= 0x4;
        ObjCharacter_SetMoveSet(pObj, PLAYER_MOVE_HANGING);

        return TRUE;
    }

    return FALSE;
}

/*
================
ObjPlayer_ActionClimbUp2m

Climbs up to a floor that is about two metres higher, when the player has kept going against it for a fifth of a second. Returns FALSE if
there is none
================
*/
static BOOL ObjPlayer_ActionClimbUp2m(sObjGame *pObj)
{
    sObjCharacter *pChar = ((sObjInteractive *) pObj->pInfo)->pInfo;
    sObjCharacterPlayer *pPlayer = pChar->pInfo;

    if (pPlayer->fClimbHeight < 150.0f || pPlayer->fClimbHeight > 230.0f) {
        return FALSE;
    }

    if (pPlayer->dropEdge.eType == DROPEDGE_FLOOR) {
        sVec3 vClimbOffset;

        ObjPlayer_GetDistanceToEdge(pObj, &pPlayer->dropEdge, 25.0f, &vClimbOffset);

        if (vClimbOffset.z > 80.0f) {
            return FALSE;
        }

        if (Math_Fabs(vClimbOffset.x) > 45.0f) {
            return FALSE;
        }

        vClimbOffset.y = pPlayer->fClimbHeight;

        if (ObjPlayer_GetPendingActionTime(pObj, PLAYER_PENDINGACTION_CLIMB) < 200) {
            return FALSE;
        }

        if (ObjCharacter_TriggerAction(pObj, PLAYERACTIONS_CLIMB_2M, CHAR_ACTION_MISC)) {
            sCharPosFudge *pPosFudge;
            BOOL bSideShift = vClimbOffset.x != 0.0f;

            Anim_KillTranslation(&pChar->animCtrl);

            pPosFudge = ObjCharacter_InitPosFudgeStretch(pObj, &pChar->animCtrlBlend, &vClimbOffset);

            if (!bSideShift) {
                pPosFudge->vSpeed.x = 0.0f;
            }

            // It faces the edge
            Qtn_SetFromAxisAngle(&pObj->qtn, &gvWorldUp, Math_ArcTan2(-pPlayer->dropEdge.vN.x, -pPlayer->dropEdge.vN.y));
            Qtn_ToMat(&pObj->mat, &pObj->qtn);
            Qtn_RotPoint(&pPosFudge->vSpeed, &pPosFudge->vSpeed, &pObj->qtn);

            pChar->nState |= 0x4;
            ObjCharacter_SetMoveSet(pObj, PLAYER_MOVE_NORMAL);

            return TRUE;
        }
    }

    return FALSE;
}

/*
================
ObjPlayer_ActionClimbUp1m

Climbs onto a floor or over a fence that is about a metre high, once the player has kept going against it for a fifth of a second. Returns
FALSE if there is none
================
*/
static BOOL ObjPlayer_ActionClimbUp1m(sObjGame *pObj)
{
    sObjCharacter *pChar = ((sObjInteractive *) pObj->pInfo)->pInfo;
    sObjCharacterPlayer *pPlayer = pChar->pInfo;

    if (pPlayer->fClimbHeight < 50.0f || pPlayer->fClimbHeight > 150.0f) {
        return FALSE;
    }

    switch (pPlayer->dropEdge.eType) {
    case DROPEDGE_FLOOR: {
        sVec3 vClimbOffset;

        ObjPlayer_GetDistanceToEdge(pObj, &pPlayer->dropEdge, 25.0f, &vClimbOffset);

        if (vClimbOffset.z > 80.0f) {
            return FALSE;
        }

        if (Math_Fabs(vClimbOffset.x) > 45.0f) {
            return FALSE;
        }

        vClimbOffset.y = pPlayer->fClimbHeight;

        if (ObjPlayer_GetPendingActionTime(pObj, PLAYER_PENDINGACTION_CLIMB) < 200) {
            return FALSE;
        }

        if (ObjCharacter_TriggerAction(pObj, PLAYERACTIONS_CLIMB_1M, CHAR_ACTION_CLIMB_UP)) {
            sCharPosFudge *pPosFudge;
            BOOL bSideShift = vClimbOffset.x != 0.0f;

            Anim_KillTranslation(&pChar->animCtrl);

            pPosFudge = ObjCharacter_InitPosFudgeStretch(pObj, &pChar->animCtrlBlend, &vClimbOffset);

            if (!bSideShift) {
                pPosFudge->vSpeed.x = 0.0f;
            }

            // It faces the edge
            Qtn_SetFromAxisAngle(&pObj->qtn, &gvWorldUp, Math_ArcTan2(-pPlayer->dropEdge.vN.x, -pPlayer->dropEdge.vN.y));
            Qtn_ToMat(&pObj->mat, &pObj->qtn);
            Qtn_RotPoint(&pPosFudge->vSpeed, &pPosFudge->vSpeed, &pObj->qtn);

            pChar->nState |= 0x4;
            ObjCharacter_SetMoveSet(pObj, PLAYER_MOVE_NORMAL);

            return TRUE;
        }

        break;
    }
    case DROPEDGE_FENCE: {
        u32 nAnim = PLAYERACTIONS_CLIMB_OVER_1M_STAND;
        sVec3 vClimbOffset;

        ObjPlayer_GetDistanceToEdge(pObj, &pPlayer->dropEdge, 25.0f, &vClimbOffset);

        if (vClimbOffset.z > 80.0f) {
            return FALSE;
        }

        if (Math_Fabs(vClimbOffset.x) > 45.0f) {
            return FALSE;
        }

        vClimbOffset.y = pPlayer->fClimbHeight - 100.0f;

        if (ObjPlayer_GetPendingActionTime(pObj, PLAYER_PENDINGACTION_CLIMB) < 200) {
            return FALSE;
        }

        if (ObjCharacter_TriggerAction(pObj, nAnim, CHAR_ACTION_CLIMB_UP)) {
            sCharPosFudge *pPosFudge;

            Anim_KillTranslation(&pChar->animCtrl);

            pPosFudge = ObjCharacter_InitSimplePosFudgeStretch(pObj, &pChar->animCtrlBlend, &vClimbOffset);
            pPosFudge->vSpeed.x = 0.0f;

            // It faces the edge
            Qtn_SetFromAxisAngle(&pObj->qtn, &gvWorldUp, Math_ArcTan2(-pPlayer->dropEdge.vN.x, -pPlayer->dropEdge.vN.y));
            Qtn_ToMat(&pObj->mat, &pObj->qtn);
            Qtn_RotPoint(&pPosFudge->vSpeed, &pPosFudge->vSpeed, &pObj->qtn);

            pChar->nState |= 0x4;

            if (nAnim == PLAYERACTIONS_CLIMB_OVER_1M_HANG) {
                ObjCharacter_SetMoveSet(pObj, PLAYER_MOVE_HANGING);
            }

            return TRUE;
        }

        break;
    }
    }

    return FALSE;
}

/*
================
ObjPlayer_ActionDropDown

Goes down from the edge that the player walks over: onto a pole, a ladder or stairs, or to the floor, with a hop, a drop of one or two
metres, or, where it is deeper, by hanging from the edge. Apart from the hop the stick has to point that way for a fifth of a second. Returns
FALSE if nothing has started
================
*/
static BOOL ObjPlayer_ActionDropDown(sObjGame *pObj)
{
    sObjCharacter *pChar = ((sObjInteractive *) pObj->pInfo)->pInfo;
    sObjCharacterPlayer *pPlayer = pChar->pInfo;
    sVec2 vMove = { pPlayer->vInputDirection.x, pPlayer->vInputDirection.z };

    if (pPlayer->fClimbHeight > 10.0f) {
        return FALSE;
    }

    if (Vec2_Dot(&vMove, &pPlayer->dropEdge.vN) < 0.766f) {
        return FALSE;
    }

    if (pPlayer->fInputSpeed > 70.0f) {
        if (Vec2_Dot(&vMove, &pPlayer->dropEdge.vN) > 0.0f
                && pPlayer->dropEdge.vN.x * pObj->pos.x + pPlayer->dropEdge.vN.y * pObj->pos.z + pPlayer->dropEdge.fD < 0.0f
                && ObjPlayer_TriggerAutoJump(pObj)) {
            return TRUE;
        }
    }

    if (Vec2_Dot(&vMove, &pPlayer->dropEdge.vN) > 0.0f) {
        sVec3 vClimbOffset;
        sVec3 vEdgePos;

        if (Vec3_ClosestPointOnLineSeg(&vEdgePos, &pPlayer->dropEdge.v1, &pPlayer->dropEdge.v2, &pObj->pos)) {
            u32 nAnim;
            f32 fEdgeDist;
            f32 fEdgeShift = 0.0f;
            f32 fHeightBias = 0.0f;
            sVec2 vDist;
            EPlayerMoveMode eNewMoveMode = PLAYER_MOVE_NORMAL;
            f32 fDist;
            sColTriInfo *pInfoTri = NULL;
            sColQuadInfo *pInfoQuad = NULL;

            // Which face of the pole, the ladder or the stairs is below the edge?
            switch (pPlayer->dropEdge.eType) {
            case DROPEDGE_STAIRS:
            case DROPEDGE_LADDER:
            case DROPEDGE_POLE: {
                sVec3 vProbeStart;
                sVec3 vProbeEnd;

                Vec3_Copy(&vProbeStart, &pPlayer->dropEdge.vCentre);
                vProbeStart.x += pPlayer->dropEdge.vN.x * 100.0f;
                vProbeStart.z += pPlayer->dropEdge.vN.y * 100.0f;
                vProbeStart.y -= 100.0f;

                Vec3_Copy(&vProbeEnd, &vProbeStart);
                vProbeEnd.x -= pPlayer->dropEdge.vN.x * 200.0f;
                vProbeEnd.z -= pPlayer->dropEdge.vN.y * 200.0f;

                Col_FindFirstObstruction(pObj->pCell, &vProbeStart, &vProbeEnd, &pInfoTri, &pInfoQuad, NULL);
                break;
            }
            }

            switch (pPlayer->dropEdge.eType) {
            case DROPEDGE_POLE: {
                sVec3 *pNormal;
                sVec3 *pVerts;
                s32 nVert;

                // BUG: this has to be pInfoTri, what was found just now, not what the player ran into before
                if (pChar->colData.pColTriInfoFore) {
                    pNormal = &pInfoTri->colTri.n;
                    pVerts = pInfoTri->colTri.v;
                } else {
                    pNormal = &pInfoQuad->colQuad.n;
                    pVerts = pInfoQuad->colQuad.v;
                }

                // The middle of the pole is 25 units behind the middle of the face that was found
                Vec3_ScaleCopy(&pPlayer->vPolePosition, pNormal, -25.0f);

                for (nVert = 0; nVert < 2; nVert++) {
                    if (pVerts[nVert].x != pVerts[nVert + 1].x || pVerts[nVert].z != pVerts[nVert + 1].z) {
                        pPlayer->vPolePosition.x += (pVerts[nVert].x + pVerts[nVert + 1].x) * 0.5f;
                        pPlayer->vPolePosition.z += (pVerts[nVert].z + pVerts[nVert + 1].z) * 0.5f;
                        break;
                    }
                }

                nAnim = PLAYERACTIONS_CLIMB_ON_POLE_FROM_TOP;
                fEdgeDist = -10.0f;
                fEdgeShift = Vec3_Dot(&pPlayer->pDropEdge->vDirection, &vEdgePos)
                        - Vec3_Dot(&pPlayer->pDropEdge->vDirection, &pPlayer->vPolePosition);
                eNewMoveMode = PLAYER_MOVE_POLE_CLIMB;
                break;
            }
            case DROPEDGE_LADDER:
                nAnim = PLAYERACTIONS_CLIMB_ON_LADDER_FROM_TOP;
                fEdgeDist = -10.0f;
                fEdgeShift = Vec3_Dot(&pPlayer->dropEdge.vDirection, &vEdgePos)
                        - Vec3_Dot(&pPlayer->dropEdge.vDirection, &pPlayer->pDropEdge->vCentre);
                eNewMoveMode = PLAYER_MOVE_LADDER_CLIMB;
                break;
            case DROPEDGE_STAIRS:
                nAnim = PLAYERACTIONS_CLIMB_ON_STAIRS_FROM_TOP;
                fEdgeDist = -10.0f;
                fEdgeShift = Vec3_Dot(&pPlayer->pDropEdge->vDirection, &vEdgePos)
                        - Vec3_Dot(&pPlayer->pDropEdge->vDirection, &pPlayer->pDropEdge->vCentre);
                eNewMoveMode = PLAYER_MOVE_STAIR_CLIMB_UP;
                break;
            case DROPEDGE_FLOOR: {
                sVec3 vProbeStart;
                sVec3 vProbeEnd;

                // How far down is the floor?
                Vec3_Copy(&vProbeStart, &vEdgePos);
                vProbeStart.x += pPlayer->dropEdge.vN.x * 10.0f;
                vProbeStart.z += pPlayer->dropEdge.vN.y * 10.0f;

                Vec3_Copy(&vProbeEnd, &vProbeStart);
                vProbeEnd.y -= 10000.0f;

                Col_FindFirstObstruction(pObj->pCell, &vProbeStart, &vProbeEnd, NULL, NULL, &fDist);

                if (fDist > 250.0f) {
                    nAnim = PLAYERACTIONS_LEDGE_SWING_DOWN;
                    fEdgeDist = DROPEDGE_DIST_HANGING - pChar->pAnimSet->ppAnims[nAnim]->vTotalDistance.z;
                    fHeightBias = DROPEDGE_HEIGHT_HANGING;
                    eNewMoveMode = PLAYER_MOVE_HANGING;
                } else if (fDist > 140.0f) {
                    nAnim = PLAYERACTIONS_DROP_2M;
                    fEdgeDist = -50.0f;
                } else if (fDist > 70.0f) {
                    nAnim = PLAYERACTIONS_DROP_1M;
                    fEdgeDist = -50.0f;
                } else {
                    nAnim = PLAYERACTIONS_HOP_DOWN;
                    fEdgeDist = -10.0f;
                }

                break;
            }
            default:
                return FALSE;
            }

            Vec2_Set(&vDist, vEdgePos.x - pObj->pos.x, vEdgePos.z - pObj->pos.z);
            vClimbOffset.z = Vec2_LenAcc(&vDist);
            vClimbOffset.y = 0.0f;
            vClimbOffset.x = fEdgeShift;

            if (Vec2_Dot(&vDist, &pPlayer->dropEdge.vN) < 0.0f) {
                vClimbOffset.z = -vClimbOffset.z;
            }

            vClimbOffset.z += fEdgeDist;

            if (vClimbOffset.z > 100.0f) {
                return FALSE;
            }

            if (nAnim != PLAYERACTIONS_HOP_DOWN) {
                if (ObjPlayer_GetPendingActionTime(pObj, PLAYER_PENDINGACTION_DROPDOWN) < 200) {
                    return FALSE;
                }
            }

            Anim_KillTranslation(&pChar->animCtrl);

            if (ObjCharacter_TriggerAction(pObj, nAnim, CHAR_ACTION_CLIMB_DOWN)) {
                sCharPosFudge *pPosFudge;

                Qtn_SetFromAxisAngle(&pObj->qtn, &gvWorldUp, Math_ArcTan2(pPlayer->dropEdge.vN.x, pPlayer->dropEdge.vN.y));
                Qtn_ToMat(&pObj->mat, &pObj->qtn);

                if (pChar->bBlending) {
                    Anim_KillTranslation(&pChar->animCtrl);

                    pPosFudge = ObjCharacter_InitSimplePosFudge(pObj, &vClimbOffset, pChar->nTime, pChar->nTime + 200);
                    Qtn_RotPoint(&pPosFudge->vSpeed, &pPosFudge->vSpeed, &pObj->qtn);

                    if (eNewMoveMode == PLAYER_MOVE_NORMAL) {
                        Vec3_Set(&vClimbOffset, 0.0f, fHeightBias - fDist, 0.0f);
                        pPosFudge = ObjCharacter_InitPosFudgeStretch(pObj, &pChar->animCtrlBlend, &vClimbOffset);
                        pPosFudge->vSpeed.x = pPosFudge->vSpeed.z = 0.0f;
                    }
                } else {
                    pPosFudge = ObjCharacter_InitSimplePosFudge(pObj, &vClimbOffset, pChar->nTime, pChar->nTime + 200);
                    Qtn_RotPoint(&pPosFudge->vSpeed, &pPosFudge->vSpeed, &pObj->qtn);

                    if (eNewMoveMode == PLAYER_MOVE_NORMAL) {
                        Vec3_Set(&vClimbOffset, 0.0f, -fDist - fHeightBias, 0.0f);
                        pPosFudge = ObjCharacter_InitPosFudgeStretch(pObj, &pChar->animCtrl, &vClimbOffset);
                        pPosFudge->vSpeed.x = pPosFudge->vSpeed.z = 0.0f;
                    }
                }

                ObjCharacter_SetMoveSet(pObj, eNewMoveMode);

                pChar->nState |= 0x8;

                pChar->colData.pColQuadInfoFore = pInfoQuad;
                pChar->colData.pColTriInfoFore = pInfoTri;

                return TRUE;
            }
        }
    }

    return FALSE;
}

/*
================
ObjPlayer_ActionPressAgainstWall

Turns to a wall and presses against it, when the player has kept going against it for a fifth of a second outside a fight. A wall that the
player could climb doesn't count. Returns TRUE if that has started
================
*/
static BOOL ObjPlayer_ActionPressAgainstWall(sObjGame *pObj)
{
    sObjCharacter *pChar = ((sObjInteractive *) pObj->pInfo)->pInfo;
    sObjCharacterPlayer *pPlayer = pChar->pInfo;

    if (pChar->nState & 0x10) {
        return FALSE;
    }

    if (pChar->colData.pColTriInfoFore) {
        sVec2 vNorm;
        sVec3 v1;
        sVec3 v2;

        if (pChar->colData.pColTriInfoFore->pMaterial->surface != COL_MTL_SURFACE_NORMAL) {
            return FALSE;
        }

        if (Vec3_Dot(&pChar->colData.pColTriInfoFore->colTri.n, &pPlayer->vInputDirection) > -0.766f) {
            return FALSE;
        }

        if (ObjPlayer_GetPendingActionTime(pObj, PLAYER_PENDINGACTION_WALLPRESS) < 200) {
            return FALSE;
        }

        vNorm.x = -pChar->colData.pColTriInfoFore->colTri.n.x;
        vNorm.y = -pChar->colData.pColTriInfoFore->colTri.n.z;
        Vec2_Normalise(&vNorm);

        Vec3_Copy(&v1, &pObj->pos);
        v1.y += pChar->colData.vColOffset.y;
        Vec3_Copy(&v2, &v1);
        v2.x += vNorm.x * 40.0f;
        v2.z += vNorm.y * 40.0f;

        if (Col_LineOfSightBlocked(pObj->pCell, &v1, &v2) && (!(pPlayer->nState & PLAYER_STATE_DROP_EDGE) || pPlayer->fClimbHeight > 180.0f)) {
            if (ObjCharacter_TriggerAction(pObj, PLAYERACTIONS_TURN_TO_WALL, CHAR_ACTION_MISC)) {
                Qtn_SetFromAxisAngle(&pObj->qtn, &gvWorldUp,
                        Math_ArcTan2(-pChar->colData.pColTriInfoFore->colTri.n.x, -pChar->colData.pColTriInfoFore->colTri.n.z));
                Qtn_ToMat(&pObj->mat, &pObj->qtn);

                ObjCharacter_SetMoveSet(pObj, PLAYER_MOVE_WALL_PRESS);

                return TRUE;
            }
        }
    } else if (pChar->colData.pColQuadInfoFore) {
        sVec2 vNorm;
        sVec3 v1;
        sVec3 v2;

        if (pChar->colData.pColQuadInfoFore->pMaterial->surface != COL_MTL_SURFACE_NORMAL) {
            return FALSE;
        }

        if (Vec3_Dot(&pChar->colData.pColQuadInfoFore->colQuad.n, &pPlayer->vInputDirection) > -0.766f) {
            return FALSE;
        }

        if (ObjPlayer_GetPendingActionTime(pObj, PLAYER_PENDINGACTION_WALLPRESS) < 200) {
            return FALSE;
        }

        vNorm.x = -pChar->colData.pColQuadInfoFore->colQuad.n.x;
        vNorm.y = -pChar->colData.pColQuadInfoFore->colQuad.n.z;
        Vec2_Normalise(&vNorm);

        Vec3_Copy(&v1, &pObj->pos);
        v1.y += pChar->colData.vColOffset.y;
        Vec3_Copy(&v2, &v1);
        v2.x += vNorm.x * 40.0f;
        v2.z += vNorm.y * 40.0f;

        if (Col_LineOfSightBlocked(pObj->pCell, &v1, &v2) && (!(pPlayer->nState & PLAYER_STATE_DROP_EDGE) || pPlayer->fClimbHeight > 180.0f)) {
            if (ObjCharacter_TriggerAction(pObj, PLAYERACTIONS_TURN_TO_WALL, CHAR_ACTION_MISC)) {
                Qtn_SetFromAxisAngle(&pObj->qtn, &gvWorldUp,
                        Math_ArcTan2(-pChar->colData.pColQuadInfoFore->colQuad.n.x, -pChar->colData.pColQuadInfoFore->colQuad.n.z));
                Qtn_ToMat(&pObj->mat, &pObj->qtn);

                ObjCharacter_SetMoveSet(pObj, PLAYER_MOVE_WALL_PRESS);

                return TRUE;
            }
        }
    }

    return FALSE;
}

/*
================
ObjPlayer_TriggerAutomaticDefensiveAction

The player holds the button for blocking. With the stick they flip over an opponent who is near in that direction, or forwards, back or to a
side, round the opponent in front of them. Without it they block a blow that lands within the next ten frames. Returns TRUE if one of
these has started
================
*/
static BOOL ObjPlayer_TriggerAutomaticDefensiveAction(sObjGame *pObj)
{
    sObjCharacter *pChar = ((sObjInteractive *) pObj->pInfo)->pInfo;
    sObjCharacterPlayer *pPlayer = pChar->pInfo;
    u32 i;

    if (pChar->eAction != CHAR_ACTION_NONE) {
        return FALSE;
    }

    if (pPlayer->fInputSpeed > 2.0f) {
        s32 nAnim;
        tAngle angleFacing;
        tAngle angleInput;
        sObjGame *pOpp;
        PtrObjActiveObjTable pInfo;

        angleInput = Math_ArcTan2(pPlayer->vInputDirection.x, pPlayer->vInputDirection.z);

        pOpp = ObjCharacter_FindOppWithinAngles(pObj, 300.0f, angleInput - DEG2ANGLE_65535(36.0f), angleInput + DEG2ANGLE_65535(36.0f), NULL);

        if (pOpp) {
            if (ObjCharacter_TriggerAction(pObj, PLAYERACTIONS_FLIP_FORWARD_OVER_HEAD, CHAR_ACTION_MISC)) {
                s32 nObjID = ObjActive_GetTablePosition(pObj);

                pInfo = ObjActive_GetObjInfo(ObjActive_GetTablePosition(pOpp), nObjID);
                angleFacing = Math_ArcTan2(pInfo->dirVector.x, pInfo->dirVector.z);

                Qtn_SetFromAxisAngle(&pObj->qtn, &gvWorldUp, angleFacing);
                Qtn_ToMat(&pObj->mat, &pObj->qtn);

                return TRUE;
            }
        } else {
            angleFacing = Math_ArcTan2(pObj->mat.Zx, pObj->mat.Zz);
            pOpp = ObjCharacter_FindOppInDirection(pObj, 800.0f, angleFacing, NULL, NULL, FALSE);

            if (pOpp) {
                s32 nObjID = ObjActive_GetTablePosition(pObj);

                pInfo = ObjActive_GetObjInfo(ObjActive_GetTablePosition(pOpp), nObjID);
                angleFacing = Math_ArcTan2(pInfo->dirVector.x, pInfo->dirVector.z);
            }

            pChar->angleFacingToMove = angleInput - angleFacing;

            if (pChar->angleFacingToMove < DEG2ANGLE_65535(45.0f)) {
                nAnim = PLAYERACTIONS_FLIP_FORWARD;
            } else if (pChar->angleFacingToMove < DEG2ANGLE_65535(135.0f)) {
                nAnim = PLAYERACTIONS_FLIP_RIGHT;
            } else if (pChar->angleFacingToMove < DEG2ANGLE_65535(225.0f)) {
                nAnim = PLAYERACTIONS_FLIP_BACKWARD;
            } else if (pChar->angleFacingToMove < DEG2ANGLE_65535(315.0f)) {
                nAnim = PLAYERACTIONS_FLIP_LEFT;

                // guess: something was set here that nothing reads, and what it was isn't known. Perhaps the direction to face for this flip,
                // which is worked out below in another way
                angleInput -= DEG2ANGLE_65535(270.0f);
            } else {
                nAnim = PLAYERACTIONS_FLIP_FORWARD;
            }

            if (ObjCharacter_TriggerAction(pObj, nAnim, CHAR_ACTION_MISC)) {
                if (pOpp) {
                    tAngle angle; // our name

                    switch (nAnim) {
                    case PLAYERACTIONS_FLIP_LEFT:
                        angle = Math_ArcCos(-pChar->pActionAnim->vTotalDistance.x * 0.5f / pInfo->fDistance);
                        angle = MAX(angle, DEG2ANGLE_65535(45.0f));
                        angleFacing += DEG2ANGLE_65535(90.0f) - angle;
                        break;
                    case PLAYERACTIONS_FLIP_RIGHT:
                        angle = Math_ArcCos(pChar->pActionAnim->vTotalDistance.x * 0.5f / pInfo->fDistance);
                        angle = MAX(angle, DEG2ANGLE_65535(45.0f));
                        angleFacing += angle - DEG2ANGLE_65535(90.0f);
                        break;
                    }

                    Qtn_SetFromAxisAngle(&pObj->qtn, &gvWorldUp, angleFacing);
                    Qtn_ToMat(&pObj->mat, &pObj->qtn);
                }

                return TRUE;
            }
        }
    } else {
        s32 nFrame;
        s32 nTrigger;
        sObjGame *pOpp;
        sObjCharacter *pCharOpp;

        for (i = 0; i < pChar->nNeighbourhoodOpps; i++) {
            u32 k;

            pOpp = pChar->apNeighbourhoodOpps[i];
            pCharOpp = ((sObjInteractive *) pOpp->pInfo)->pInfo;

            if (pCharOpp->eAction == CHAR_ACTION_NONE) {
                continue;
            }

            if (pCharOpp->bBlending) {
                nFrame = pCharOpp->animCtrlBlend.currFrame;
            } else {
                nFrame = pCharOpp->animCtrl.currFrame;
            }

            nTrigger = -1;

            for (k = 0; k < pCharOpp->pActionAnim->nTriggers; k++) {
                if (pCharOpp->pActionAnim->pTriggers[k].nFlags & 0x2) {
                    if (pCharOpp->pActionAnim->pTriggers[k].nStart > nFrame
                            && pCharOpp->pActionAnim->pTriggers[k].nStart < nFrame + 10) {
                        nTrigger = k;
                        break;
                    }
                }
            }

            if (nTrigger != -1) {
                if (ObjCharacter_TriggerAction(pObj, PLAYERACTIONS_BLOCK_HIGH_LEFT + rand() % 3, CHAR_ACTION_BLOCK)) {
                    s32 nObjID = ObjActive_GetTablePosition(pObj);
                    PtrObjActiveObjTable pInfo = ObjActive_GetObjInfo(ObjActive_GetTablePosition(pOpp), nObjID);

                    Qtn_SetFromAxisAngle(&pObj->qtn, &gvWorldUp, Math_ArcTan2(pInfo->dirVector.x, pInfo->dirVector.z));
                    Qtn_ToMat(&pObj->mat, &pObj->qtn);

                    pChar->pObjPendingAction = pOpp;

                    return TRUE;
                }
            }
        }
    }

    return FALSE;
}

/*
================
ObjPlayer_TriggerAutomaticNormalAction

What the player does without a button while walking or fighting: gets on a pole or a ladder, climbs up to an edge or drops from it, presses
against a wall, takes a first small step, or turns round when the stick is thrown over. Returns TRUE for all but the last two
================
*/
static BOOL ObjPlayer_TriggerAutomaticNormalAction(sObjGame *pObj)
{
    sObjCharacter *pChar = ((sObjInteractive *) pObj->pInfo)->pInfo;
    sObjCharacterPlayer *pPlayer = pChar->pInfo;
    sVec2 vMove;
    s32 i;

    // nothing reads vMove
    vMove.x = pPlayer->vInputDirection.x;
    vMove.y = pPlayer->vInputDirection.z;

    if (pChar->eAction != CHAR_ACTION_NONE) {
        return FALSE;
    }

    if (!ObjCharacter_IsOutsideBlend(pObj)) {
        return FALSE;
    }

    if (ObjPlayer_ActionClimbOnPole(pObj)) {
        return TRUE;
    } else if (ObjPlayer_ActionClimbOnLadder(pObj)) {
        return TRUE;
    } else if ((pPlayer->nState & PLAYER_STATE_DROP_EDGE) && pPlayer->fClimbHeight <= 240.0f) {
        if (ObjPlayer_ActionClimbUp2m(pObj)) {
            return TRUE;
        } else if (ObjPlayer_ActionClimbUp1m(pObj)) {
            return TRUE;
        } else if (ObjPlayer_ActionHopUp(pObj)) {
            return TRUE;
        } else if (ObjPlayer_ActionDropDown(pObj)) {
            return TRUE;
        }
    } else if (pChar->colData.bBlocked) {
        if (ObjPlayer_ActionPressAgainstWall(pObj)) {
            return TRUE;
        }
    } else {
        if (pChar->nAnim == pChar->pMoveSet->nStaticAnim) {
            pChar->nLastMoveAnim = -1;
            ObjCharacter_TriggerAction(pObj, PLAYERACTIONS_SMALL_STEP, CHAR_ACTION_TURNABLE);
        } else if (Anim_IsAnimInMoveSet(pChar->pMoveSet, pChar->nAnim)) {
            for (i = 0; i < 3; i++) {
                if (Vec3_Dot(&pPlayer->vInputDirection, &pChar->avInputHistory[i]) < 0.0f) {
                    printf("*** U-TURN ALERT ***\n");

                    if (ObjCharacter_TriggerAction(pObj, PLAYERACTIONS_UTURN_JOG, CHAR_ACTION_TURN)) {
                        Qtn_Copy(&pChar->qtnActionStartRot, &pObj->qtn);
                        // BUG: an angle has 65536 steps, and this one is next to nothing where half a turn is meant. Only its value is
                        // certain, 2 or 3. guess: PI, as if angles were in radians
                        Qtn_SetFromEuler(&pChar->animCtrl.qatBlndRot, 0, PI, 0);

                        for (i = 0; i < 3; i++) {
                            Vec3_Set(&pChar->avInputHistory[i], 0.0f, 0.0f, 0.0f);
                        }

                        return FALSE;
                    }
                }
            }
        }
    }

    return FALSE;
}

/*
================
ObjPlayer_TriggerAutomaticPeerAction

The player looks round a corner: goes back to the wall when the stick points that way, or leaves the wall when it points away from it.
Returns TRUE for the second one only
================
*/
static BOOL ObjPlayer_TriggerAutomaticPeerAction(sObjGame *pObj)
{
    sObjCharacter *pChar = ((sObjInteractive *) pObj->pInfo)->pInfo;
    sObjCharacterPlayer *pPlayer = pChar->pInfo;
    sVec2 vNorm;
    f32 fDot;
    sVec2 vMove;

    vMove.x = pPlayer->vInputDirection.x;
    vMove.y = pPlayer->vInputDirection.z;

    vNorm.x = pObj->mat.Zx;
    vNorm.y = pObj->mat.Zz;
    Vec2_Normalise(&vNorm);

    fDot = Vec2_Dot(&vMove, &vNorm);

    if (pChar->eAction == CHAR_ACTION_NONE) {
        if (fDot > 0.0f) {
            vNorm.x = pObj->mat.Xx;
            vNorm.y = pObj->mat.Xz;
            Vec2_Normalise(&vNorm);

            fDot = Vec2_Dot(&vMove, &vNorm);

            if (pChar->nMoveSet == PLAYER_MOVE_WALL_PEER_RIGHT) {
                if (fDot > 0.5f) {
                    ObjCharacter_SetMoveSet(pObj, PLAYER_MOVE_WALL_PRESS);
                }
            } else if (fDot < -0.5f) {
                ObjCharacter_SetMoveSet(pObj, PLAYER_MOVE_WALL_PRESS);
            }
        } else if (ObjCharacter_TriggerAction(pObj, PLAYERACTIONS_SMALL_STEP, CHAR_ACTION_TURNABLE)) {
            ObjCharacter_SetMoveSet(pObj, PLAYER_MOVE_NORMAL);
            Qtn_SetFromAxisAngle(&pChar->animCtrl.qatBlndRot, &gvWorldUp, DEG2ANGLE_65535(180.0f));

            return TRUE;
        }
    }

    return FALSE;
}

/*
================
ObjPlayer_TriggerAutomaticWallPressAction

The player stands pressed against a wall: leaves it when the stick points away from it or the wall ends, or looks round a corner that is
near when the stick points there. Returns TRUE if one of these has started
================
*/
static BOOL ObjPlayer_TriggerAutomaticWallPressAction(sObjGame *pObj)
{
    sObjCharacter *pChar = ((sObjInteractive *) pObj->pInfo)->pInfo;
    sObjCharacterPlayer *pPlayer = pChar->pInfo;
    sVec2 vNorm;
    sVec3 v1;
    sVec3 v2;
    sVec2 vMove;

    vMove.x = pPlayer->vInputDirection.x;
    vMove.y = pPlayer->vInputDirection.z;

    vNorm.x = pObj->mat.Zx;
    vNorm.y = pObj->mat.Zz;
    Vec2_Normalise(&vNorm);

    Vec3_Copy(&v1, &pObj->pos);
    v1.y += pChar->colData.vColOffset.y;
    Vec3_Copy(&v2, &v1);
    v2.x += vNorm.x * 40.0f;
    v2.z += vNorm.y * 40.0f;

    if (!Col_LineOfSightBlocked(pObj->pCell, &v1, &v2) || Vec2_Dot(&vMove, &vNorm) <= 0.0f) {
        if (ObjCharacter_TriggerAction(pObj, PLAYERACTIONS_SMALL_STEP, CHAR_ACTION_TURNABLE)) {
            ObjCharacter_SetMoveSet(pObj, PLAYER_MOVE_NORMAL);
            Qtn_SetFromAxisAngle(&pChar->animCtrl.qatBlndRot, &gvWorldUp, DEG2ANGLE_65535(180.0f));

            return TRUE;
        }
    } else {
        sColPeerEdge *pPeerEdge;
        f32 fDist;

        Vec3_Copy(&v1, &pObj->pos);
        v1.y += pChar->colData.vColOffset.y;

        pPeerEdge = Col_FindPeerEdge(pObj->pCell, &v1, 60.0f, &fDist);

        if (pPeerEdge) {
            u32 nAnim;

            if (pPeerEdge->nFlags & 0x1) {
                nAnim = PLAYERACTIONS_PEER_RIGHT;
            } else {
                nAnim = PLAYERACTIONS_PEER_LEFT;
            }

            if (Vec2_Dot(&vMove, &pPeerEdge->vN) > 0.0f && ObjCharacter_TriggerAction(pObj, nAnim, CHAR_ACTION_MISC)) {
                sCharPosFudge *pPosFudge;
                sVec3 vOffset;
                sVec2 vPos;

                vPos.x = v1.x;
                vPos.y = v1.z;

                // The corner is to be 20 units away
                if (Vec2_Dot(&pPeerEdge->vN, &vPos) + pPeerEdge->fD > 0.0f) {
                    fDist = -fDist;
                }

                fDist -= 20.0f;

                if (pPeerEdge->nFlags & 0x1) {
                    Vec3_Set(&vOffset, -fDist, 0.0f, 0.0f);
                    ObjCharacter_SetMoveSet(pObj, PLAYER_MOVE_WALL_PEER_RIGHT);
                } else {
                    Vec3_Set(&vOffset, fDist, 0.0f, 0.0f);
                    ObjCharacter_SetMoveSet(pObj, PLAYER_MOVE_WALL_PEER_LEFT);
                }

                if (pChar->bBlending) {
                    pPosFudge = ObjCharacter_InitPosFudge(pObj, &pChar->animCtrlBlend, &vOffset, pChar->nTime, -1, -1);
                } else {
                    pPosFudge = ObjCharacter_InitPosFudge(pObj, &pChar->animCtrl, &vOffset, pChar->nTime, -1, -1);
                }

                pPosFudge->vSpeed.y = pPosFudge->vSpeed.z = 0.0f;
                Qtn_RotPoint(&pPosFudge->vSpeed, &pPosFudge->vSpeed, &pObj->qtn);

                return TRUE;
            }
        }
    }

    return FALSE;
}

/*
================
ObjPlayer_TriggerAutomaticHangingAction

Pulls a hanging character up onto the floor above when the player pushes directly into the edge. Returns TRUE if it starts climbing up
================
*/
static BOOL ObjPlayer_TriggerAutomaticHangingAction(sObjGame *pObj)
{
    sObjCharacter *pChar = ((sObjInteractive *) pObj->pInfo)->pInfo;
    sObjCharacterPlayer *pPlayer = pChar->pInfo;
    sVec2 vMove;

    vMove.x = pPlayer->vInputDirection.x;
    vMove.y = pPlayer->vInputDirection.z;

    if (pChar->eAction != CHAR_ACTION_NONE || pPlayer->dropEdge.eType != DROPEDGE_FLOOR) {
        return FALSE;
    }

    if (Vec2_Dot(&vMove, &pPlayer->dropEdge.vN) < -0.766f
            && ObjCharacter_TriggerAction(pObj, PLAYERACTIONS_LEDGE_CLIMB_UP, CHAR_ACTION_MISC)) {
        sVec3 vFudge;
        sCharPosFudge *pPosFudge;

        Vec3_Set(&vFudge, 0.0f, 5.0f, 0.0f);
        pPosFudge = ObjCharacter_InitSimplePosFudge(pObj, &vFudge, pChar->animCtrlBlend.startTime, pChar->animCtrlBlend.startTime + 100);
        Qtn_RotPoint(&pPosFudge->vSpeed, &pPosFudge->vSpeed, &pObj->qtn);

        ObjCharacter_SetMoveSet(pObj, PLAYER_MOVE_NORMAL);
        pChar->nState |= 0x8;

        return TRUE;
    }

    return FALSE;
}

/*
================
ObjPlayer_TriggerAutomaticAction

What the player does without a button. While the stick is pushed the present movements decide who goes on with it; when it isn't, the player
stops climbing, lets go of what they push, and steps away from a wall. Returns TRUE if an action has started
================
*/
static BOOL ObjPlayer_TriggerAutomaticAction(sObjGame *pObj)
{
    sObjCharacter *pChar = ((sObjInteractive *) pObj->pInfo)->pInfo;
    sObjCharacterPlayer *pPlayer = pChar->pInfo;

    if (pPlayer->fInputSpeed < 2.0f) {
        switch (pChar->nMoveSet) {
        case PLAYER_MOVE_WALL_PRESS:
        case PLAYER_MOVE_WALL_PEER_LEFT:
        case PLAYER_MOVE_WALL_PEER_RIGHT:
            ObjCharacter_SetMoveSet(pObj, PLAYER_MOVE_NORMAL);

            if (pChar->bBlending) {
                Qtn_SetFromAxisAngle(&pChar->animCtrlBlend.qatBlndRot, &gvWorldUp, DEG2ANGLE_65535(180.0f));
            } else {
                Qtn_SetFromAxisAngle(&pChar->animCtrl.qatBlndRot, &gvWorldUp, DEG2ANGLE_65535(180.0f));
            }

            break;
        case PLAYER_MOVE_COMBAT_BLOCK:
            return ObjPlayer_TriggerAutomaticDefensiveAction(pObj);
        case PLAYER_MOVE_LADDER_CLIMB:
        case PLAYER_MOVE_STAIR_CLIMB_UP:
        case PLAYER_MOVE_STAIR_CLIMB_DOWN:
            if (pChar->eAction == CHAR_ACTION_MISC) {
                ObjCharacter_CancelQueuedAnim(pObj);
            }

            break;
        case PLAYER_MOVE_OBJECT:
            if (!(pPlayer->nState & PLAYER_STATE_USE_HELD)) {
                ObjCharacter_SetMoveSet(pObj, PLAYER_MOVE_NORMAL);
                ((sObjObject *) ((sObjInteractive *) pChar->pObjPendingAction->pInfo)->pInfo)->bOutsideControl = FALSE;
            }

            if (Anim_IsAnimInMoveSet(pChar->pMoveSet, pChar->nAnim)) {
                ObjCharacter_CancelQueuedAnim(pObj);
            }

            break;
        }
    } else {
        switch (pChar->nMoveSet) {
        case PLAYER_MOVE_POLE_CLIMB:
        case PLAYER_MOVE_LADDER_CLIMB:
            return ObjPlayer_TriggerAutomaticClimbAction(pObj);
        case PLAYER_MOVE_WALL_PEER_LEFT:
        case PLAYER_MOVE_WALL_PEER_RIGHT:
            return ObjPlayer_TriggerAutomaticPeerAction(pObj);
        case PLAYER_MOVE_WALL_PRESS:
            return ObjPlayer_TriggerAutomaticWallPressAction(pObj);
        case PLAYER_MOVE_HANGING:
            return ObjPlayer_TriggerAutomaticHangingAction(pObj);
        case PLAYER_MOVE_NORMAL:
        case PLAYER_MOVE_COMBAT:
            return ObjPlayer_TriggerAutomaticNormalAction(pObj);
        case PLAYER_MOVE_COMBAT_BLOCK:
            return ObjPlayer_TriggerAutomaticDefensiveAction(pObj);
        case PLAYER_MOVE_OBJECT:
            return ObjPlayer_TriggerAutomaticMoveableObjectAction(pObj);
        }
    }

    return FALSE;
}

/*
================
ObjPlayer_TriggerAutoJump

Switched off: the player doesn't jump over a gap without being told to. Returns FALSE always
================
*/
static BOOL ObjPlayer_TriggerAutoJump(sObjGame *pObj)
{
    sObjCharacter *pChar = ((sObjInteractive *) pObj->pInfo)->pInfo; // our name
    sObjCharacterPlayer *pPlayer = pChar->pInfo; // our name

    return FALSE;

    // Never reached. The original's records name vOffset and the calls of ObjCharacter_TriggerAction, Vec3_Set, Math_ArcTan2,
    // Qtn_SetFromAxisAngle, Qtn_ToMat and Qtn_RotPoint, in this order.
    // guess: the animation, the direction, the distance, and that all of it hangs on ObjCharacter_TriggerAction. What else stood here, and what
    // became of vOffset, isn't known
    if (ObjCharacter_TriggerAction(pObj, PLAYERACTIONS_JUMP_SHORT, CHAR_ACTION_MISC)) {
        sVec3 vOffset;

        Vec3_Set(&vOffset, 0.0f, 0.0f, pPlayer->fDropEdgeDist);
        Qtn_SetFromAxisAngle(&pObj->qtn, &gvWorldUp, Math_ArcTan2(pPlayer->vInputDirection.x, pPlayer->vInputDirection.z));
        Qtn_ToMat(&pObj->mat, &pObj->qtn);
        Qtn_RotPoint(&vOffset, &vOffset, &pObj->qtn);

        return TRUE;
    }

    return FALSE;
}

/*
================
ObjPlayer_FindAttack

Chooses the blow for the opponents around the player and writes the one that it is for to *ppOpp, or NULL: against several at once, close or
at arm's length in front, where it becomes another one from behind, backwards, or with a step forward. With nobody in reach it is one of
the first two at random
================
*/
static EPlayerAttack ObjPlayer_FindAttack(sObjGame *pObj, sObjGame **ppOpp)
{
    sObjCharacter *pChar = ((sObjInteractive *) pObj->pInfo)->pInfo;
    sObjCharacterPlayer *pPlayer = pChar->pInfo;
    PtrObjActiveObjTable pDistInfo;
    s32 nID;
    tAngle angleDiff;
    sObjGame *pEnemy;
    sObjCharacter *pCharEnemy;
    tAngle angleFacing; // our name

    nID = ObjActive_GetTablePosition(pObj);
    angleFacing = Math_ArcTan2(pObj->mat.Zx, pObj->mat.Zz);

    *ppOpp = NULL;

    if (pChar->nMoveSet == PLAYER_MOVE_CROUCH) {
        return PLAYER_ATTACK_CROUCH;
    }

    if (pChar->nNeighbourhoodOpps >= 2) {
        u32 nOpp;
        u32 nOppsInRange = 0;
        f32 fAttackRange = ObjCharacter_GetAttackRange(pObj, pPlayer->anAttackAnim[pPlayer->eWeapon][PLAYER_ATTACK_MULTI], FALSE);

        for (nOpp = 0; nOpp < pChar->nNeighbourhoodOpps; nOpp++) {
            pCharEnemy = ((sObjInteractive *) pChar->apNeighbourhoodOpps[nOpp]->pInfo)->pInfo;

            if (pCharEnemy->bUnconscious) {
                continue;
            }

            pDistInfo = ObjActive_GetObjInfo(nID, ObjActive_GetTablePosition(pChar->apNeighbourhoodOpps[nOpp]));

            if (pDistInfo->fDistance > fAttackRange) {
                continue;
            }

            nOppsInRange++;

            if (nOppsInRange >= 2) {
                return PLAYER_ATTACK_MULTI;
            }
        }
    }

    pEnemy = ObjCharacter_FindOppInDirection(pObj,
            ObjCharacter_GetAttackRange(pObj, pPlayer->anAttackAnim[pPlayer->eWeapon][PLAYER_ATTACK_CLOSEUP], FALSE),
            angleFacing, NULL, &angleDiff, FALSE);

    if (pEnemy) {
        if (angleDiff < DEG2ANGLE_65535(90.0f) || angleDiff > DEG2ANGLE_65535(270.0f)) {
            pDistInfo = ObjActive_GetObjInfo(ObjActive_GetTablePosition(pEnemy), nID);

            if (ppOpp) {
                *ppOpp = pEnemy;
            }

            if (Vec3_Dot((sVec3 *) &pEnemy->mat.Zx, &pDistInfo->dirNormal) > 0.7071068f) {
                sObjCharacterNPC *pEnemyCharNPC = ((sObjCharacter *) ((sObjInteractive *) pEnemy->pInfo)->pInfo)->pInfo;

                if (pEnemyCharNPC->bOnAlert) {
                    return PLAYER_ATTACK_SNEAK_KILL;
                } else {
                    return PLAYER_ATTACK_FROM_REAR;
                }
            }

            return PLAYER_ATTACK_CLOSEUP;
        }
    }

    pEnemy = ObjCharacter_FindOppInDirection(pObj,
            ObjCharacter_GetAttackRange(pObj, pPlayer->anAttackAnim[pPlayer->eWeapon][PLAYER_ATTACK_SINGLE], FALSE),
            angleFacing, NULL, &angleDiff, FALSE);

    if (pEnemy) {
        if (angleDiff < DEG2ANGLE_65535(90.0f) || angleDiff > DEG2ANGLE_65535(270.0f)) {
            pDistInfo = ObjActive_GetObjInfo(ObjActive_GetTablePosition(pEnemy), nID);

            if (ppOpp) {
                *ppOpp = pEnemy;
            }

            if (Vec3_Dot((sVec3 *) &pEnemy->mat.Zx, &pDistInfo->dirNormal) > 0.7071068f) {
                sObjCharacterNPC *pEnemyCharNPC = ((sObjCharacter *) ((sObjInteractive *) pEnemy->pInfo)->pInfo)->pInfo;

                if (pEnemyCharNPC->bOnAlert) {
                    return PLAYER_ATTACK_SNEAK_KILL;
                } else {
                    return PLAYER_ATTACK_FROM_REAR;
                }
            }

            return PLAYER_ATTACK_SINGLE;
        }
    }

    pEnemy = ObjCharacter_FindOppInDirection(pObj,
            ObjCharacter_GetAttackRange(pObj, pPlayer->anAttackAnim[pPlayer->eWeapon][PLAYER_ATTACK_BACKWARDS], FALSE),
            angleFacing, NULL, &angleDiff, FALSE);

    if (pEnemy) {
        if (angleDiff > DEG2ANGLE_65535(135.0f) && angleDiff < DEG2ANGLE_65535(225.0f)) {
            if (ppOpp) {
                *ppOpp = pEnemy;
            }

            return PLAYER_ATTACK_BACKWARDS;
        }
    }

    pEnemy = ObjCharacter_FindOppInDirection(pObj,
            ObjCharacter_GetAttackRange(pObj, pPlayer->anAttackAnim[pPlayer->eWeapon][PLAYER_ATTACK_ADVANCE], TRUE),
            angleFacing, NULL, &angleDiff, FALSE);

    if (pEnemy) {
        if (angleDiff < DEG2ANGLE_65535(90.0f) || angleDiff > DEG2ANGLE_65535(270.0f)) {
            if (ppOpp) {
                *ppOpp = pEnemy;
            }

            return PLAYER_ATTACK_ADVANCE;
        }
    }

    return (rand() & 1) ? PLAYER_ATTACK_CLOSEUP : PLAYER_ATTACK_SINGLE;
}

/*
================
ObjPlayer_FindUsableObject

Finds what the player can use now: in front of them, less than 150 units away, not switched off and not in their hands. A place for
explosives without the thing that it needs comes behind everything else; among equals the nearest one is taken. Can be NULL
================
*/
static sObjGame *ObjPlayer_FindUsableObject(sObjGame *pObj)
{
    sObjCharacter *pChar = ((sObjInteractive *) pObj->pInfo)->pInfo;
    s32 nTotalObj = ObjActive_GetNumActiveObj();
    s32 i;
    s32 k;
    sObjGame *pTargetObj;
    sObjGame *pObjClosest = NULL;
    f32 fMinDist = 150.0f;
    f32 fDist; // our name
    sVec2 vPlayerFacing;
    f32 fMinDot = 0.7071068f;
    EObjectUsePriority eBestPriority = OBJECT_PRIORITY_TOTAL;
    EObjectUsePriority ePriority;

    Vec2_Set(&vPlayerFacing, pObj->mat.Zx, pObj->mat.Zz);
    Vec2_Normalise(&vPlayerFacing);

    for (i = 0; i < nTotalObj; i++) {
        pTargetObj = ObjActive_GetGameObj(i);

        if (pTargetObj == pChar->pLeftHandObj || pTargetObj == pChar->pRightHandObj) {
            continue;
        }

        if (Obj_IsInteractive(pTargetObj)) {
            sObjInteractive *pObjInteractive = pTargetObj->pInfo;
            sVec2 vDist;

            if (pObjInteractive->usage == OBJ_USAGE_NONE) {
                continue;
            }

            if (Obj_IsObject(pTargetObj)) {
                if (((sObjObject *) pObjInteractive->pInfo)->properties & OBJECT_IS_OFF) {
                    continue;
                }
            }

            if (pTargetObj->pos.y - pObj->pos.y < -20.0f || pTargetObj->pos.y - pObj->pos.y > 200.0f) {
                continue;
            }

            if (!pObjInteractive->bUsable) {
                continue;
            }

            if (pObjInteractive->usage == OBJ_USAGE_PLANT_EXPLOSIVE) {
                ePriority = OBJECT_PRIORITY_MISSING_OBJECT;

                for (k = 0; k < pObjInteractive->numScriptMsgs; k++) {
                    if (ObjCharacter_FindObjectInInventory(pObj, pObjInteractive->pScriptMsg[k].pObjGame->name)) {
                        ePriority = OBJECT_PRIORITY_USABLE;
                        break;
                    }
                }
            } else {
                ePriority = OBJECT_PRIORITY_USABLE;
            }

            if (ePriority > eBestPriority) {
                continue;
            }

            Vec2_Set(&vDist, pTargetObj->pos.x - pObj->pos.x, pTargetObj->pos.z - pObj->pos.z);
            fDist = Vec2_Len(&vDist);

            if (fDist > 150.0f) {
                continue;
            }

            if (Vec2_Dot(&vDist, &vPlayerFacing) < fMinDot) {
                continue;
            }

            if (ePriority < eBestPriority || fDist < fMinDist) {
                fMinDist = fDist;
                pObjClosest = pTargetObj;
                eBestPriority = ePriority;
            }
        }
    }

    return pObjClosest;
}

/*
================
ObjPlayer_IsCollisionEnabled

FALSE while the character hangs, climbs a pole or a ladder, or does something for which it has to pass through things
================
*/
static BOOL ObjPlayer_IsCollisionEnabled(sObjGame *pObj)
{
    sObjCharacter *pChar = ((sObjInteractive *) pObj->pInfo)->pInfo;

    return (pChar->nMoveSet == PLAYER_MOVE_HANGING || pChar->nMoveSet == PLAYER_MOVE_POLE_CLIMB || pChar->nMoveSet == PLAYER_MOVE_LADDER_CLIMB
            || (pChar->nState & 0x8)) == FALSE;
}

f32 gfPlayerDistanceCheck = 400.0f;

/*
================
ObjPlayer_UpdateFacingCycles

Sets the box that the player collides with, which is lower while crouching, and the kind of weapon in the right hand with its fighting stance
================
*/
static void ObjPlayer_UpdateFacingCycles(sObjGame *pObj)
{
    sObjCharacter *pChar = ((sObjInteractive *) pObj->pInfo)->pInfo;
    sObjCharacterPlayer *pPlayer = pChar->pInfo;

    if (pChar->nMoveSet == PLAYER_MOVE_CROUCH) {
        pChar->colData.vColVol.x = 35.0f;
        pChar->colData.vColVol.y = 45.0f;
        pChar->colData.vColVol.z = 35.0f;

        pChar->colData.vColOffset.x = 0.0f;
        pChar->colData.vColOffset.y = 45.0f;
        pChar->colData.vColOffset.z = 0.0f;
    } else {
        pChar->colData.vColVol.x = 30.0f;
        pChar->colData.vColVol.y = 85.0f;
        pChar->colData.vColVol.z = 30.0f;

        pChar->colData.vColOffset.x = 0.0f;
        pChar->colData.vColOffset.y = 85.0f;
        pChar->colData.vColOffset.z = 0.0f;
    }

    if (pChar->pRightHandObj && Obj_IsHandWeapon(pChar->pRightHandObj)) {
        switch (((sObjObjectHandWeapon *) ((sObjObject *) ((sObjInteractive *) pChar->pRightHandObj->pInfo)->pInfo)->pInfo)->type) {
        case OBJ_HANDWEAPON_CUDGEL:
            pPlayer->eWeapon = PLAYER_WEAPON_SHORT;
            break;
        case OBJ_HANDWEAPON_STAFF:
            pPlayer->eWeapon = PLAYER_WEAPON_LONG;
            break;
        }

        pChar->pAnimSet->pMoveSets[PLAYER_MOVE_COMBAT].nStaticAnim = pChar->pAnimSet->pnActions[PLAYERACTIONS_POSE_POLE_COMBAT_READY];
    } else {
        pPlayer->eWeapon = PLAYER_WEAPON_NONE;
        pChar->pAnimSet->pMoveSets[PLAYER_MOVE_COMBAT].nStaticAnim = pChar->pAnimSet->pnActions[PLAYERACTIONS_POSE_COMBAT_READY];
    }
}

/*
================
ObjPlayer_UpdateNeighbourhoodOpps

Lists the other characters who are alive and less than 1000 units away, and lets the player look at the most interesting thing among them
and the points and volumes of interest
================
*/
static void ObjPlayer_UpdateNeighbourhoodOpps(sObjGame *pObj)
{
    sObjCharacter *pCharOpp;
    sObjCharacter *pChar = ((sObjInteractive *) pObj->pInfo)->pInfo;
    sObjGame *pTarget;
    s32 nID = ObjActive_GetTablePosition(pObj);
    s32 i;
    sObjPointInterest *pInterest;

    pChar->nNeighbourhoodOpps = 0;

    ObjCharacter_StartInterestPoints(pObj);

    for (i = 0; i < ObjActive_GetNumActiveObj(); i++) {
        pTarget = ObjActive_GetGameObj(i);

        if (Obj_IsCharacterNPC(pTarget)) {
            pCharOpp = ((sObjInteractive *) pTarget->pInfo)->pInfo;

            if (pCharOpp->bDead) {
                continue;
            }

            if (ObjActive_GetObjInfo(nID, i)->fDistance < 1000.0f) {
                ObjCharacter_AddOppToNeighbourhood(pObj, pTarget);

                if (pTarget->pCell == pObj->pCell) {
                    if (pCharOpp->bUnconscious) {
                        ObjCharacter_AddInterestPoint(pObj, pTarget, 1.0f);
                    } else {
                        ObjCharacter_AddInterestPoint(pObj, pTarget, 10.0f);
                    }
                }
            }
        } else if (Obj_IsInterestPoint(pTarget)) {
            pInterest = ((sObjPoint *) ((sObjInteractive *) pTarget->pInfo)->pInfo)->pInfo;

            if (ObjActive_GetObjInfo(nID, i)->fDistance < 1000.0f) {
                ObjCharacter_AddInterestPoint(pObj, pTarget, pInterest->level);
            }
        } else if (Obj_IsInterestVolume(pTarget)) {
            if (ObjActive_GetObjInfo(nID, i)->fDistance < 1000.0f) {
                // BUG: this is the level of the last point, not the volume's own, and before the first point it is anything
                ObjCharacter_AddInterestPoint(pObj, pTarget, pInterest->level);
            }
        }
    }

    ObjCharacter_EndInterestPoints(pObj);

    if (pChar->pobjInterest) {
        if (Obj_IsCharacter(pChar->pobjInterest)) {
            sObjCharacter *pCharOp = ((sObjInteractive *) pChar->pobjInterest->pInfo)->pInfo;

            pChar->aLimbTurn[CHARACTER_LIMB_HEAD].pvTargetNew = pCharOp->apvJointPos[CHARACTER_LIMB_HEAD];
        } else {
            pChar->aLimbTurn[CHARACTER_LIMB_HEAD].pvTargetNew = &pChar->pobjInterest->pos;
        }
    } else {
        pChar->aLimbTurn[CHARACTER_LIMB_HEAD].pvTargetNew = NULL;
    }
}

/*
================
ObjPlayer_GetClosestVisibleWaypoint

The nearest waypoint that the player can see. Only search spaces whose first waypoint is up to 100 units above the player count. Can be NULL
================
*/
static PtrWaypoint ObjPlayer_GetClosestVisibleWaypoint(sObjGame *pObj)
{
    u32 kiNumSearchSpace = SearchSpace_GetNumber();
    PtrWaypoint pWaypoint;
    s32 i;
    s32 j;
    PtrSearchSpace pSearchSpace = SearchSpace_Get();
    f32 fHeightTest;
    f32 fDistanceTest = 0.0f;
    f32 fDistanceCheck = 360000.0f;
    PtrWaypoint pClosest = NULL;

    for (i = kiNumSearchSpace - 1; i >= 0; i--, pSearchSpace++) {
        pWaypoint = pSearchSpace->pWaypoints;
        fHeightTest = pWaypoint->pos.y - pObj->pos.y;

        if (fHeightTest >= 0.0f && fHeightTest <= 100.0f) {
            for (j = pSearchSpace->iNumWaypoints - 1; j >= 0; j--, pWaypoint++) {
                sVec3 diff;

                Vec3_Sub(&diff, &pWaypoint->pos, &pObj->pos);
                fDistanceTest = Vec3_LenSquared(&diff);

                if (fDistanceTest <= fDistanceCheck) {
                    sObjCharacter *pCharacter = ((sObjInteractive *) pObj->pInfo)->pInfo;

                    if (!Col_LineOfSightBlocked(pObj->pCell, &pWaypoint->pos, pCharacter->apvJointPos[CHARACTER_LIMB_PELVIS])) {
                        pClosest = pWaypoint;
                        fDistanceCheck = fDistanceTest;
                    }
                }
            }
        }
    }

    return pClosest;
}
