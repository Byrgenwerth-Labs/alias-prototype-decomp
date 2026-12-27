// agentcollision.c -- how enemies get out of the way: who is about to run into whom, and the rules for it

#include "common.h"
#include "Core/game/maths/inc/ps2_vecmat.h"
#include "Arden/game/GameObj/inc/obj_game.h"
#include "Arden/game/GameObj/inc/obj_character.h"
#include "Arden/game/GameObj/inc/obj_characternpc.h"
#include "Arden/game/GameObj/inc/obj_characterplayer.h"
#include "Core/game/maths/inc/maths.h"

static sObjGame *AgentCollision_GetMostLikelyCollidable(sObjGame *pObj);
static void AgentCollision_SolveAgentCollision(sObjGame *pAgent1, sObjGame *pAgent2);
static void AgentCollision_SolveObjectCollision(sObjGame *pAgent, sObjGame *pObject);
static BOOL AgentCollision_CollisionAlreadyRegistered(sObjGame *pObj1, sObjGame *pObj2);
static s32 AgentCollision_ResolveCollisionEntry(sObjGame *pObj);
static s32 AgentCollision_ResolveCollisionExec(sObjGame *pObj);
static s32 AgentCollision_ResolveCollisionExit(sObjGame *pObj);
static s32 AgentCollision_AvoidCollisionEntry(sObjGame *pObj);
static s32 AgentCollision_AvoidCollisionExec(sObjGame *pObj);
static s32 AgentCollision_AvoidCollisionExit(sObjGame *pObj);
static s32 AgentCollision_BeingPushedEntry(sObjGame *pObj);
static s32 AgentCollision_BeingPushedExec(sObjGame *pObj);
static s32 AgentCollision_BeingPushedExit(sObjGame *pObj);
static s32 AgentCollision_SlowDownEntry(sObjGame *pObj);
static s32 AgentCollision_SlowDownExec(sObjGame *pObj);
static s32 AgentCollision_SlowDownExit(sObjGame *pObj);
static s32 AgentCollision_StopMovingEntry(sObjGame *pObj);
static s32 AgentCollision_StopMovingExec(sObjGame *pObj);
static s32 AgentCollision_StopMovingExit(sObjGame *pObj);
static s32 AgentCollision_AvoidObjectEntry(sObjGame *pObj);
static s32 AgentCollision_AvoidObjectExec(sObjGame *pObj);
static s32 AgentCollision_AvoidObjectExit(sObjGame *pObj);
static sAvoidanceList *AgentCollision_GetAgentAvoidanceList(sObjGame *pObj);
static void AgentCollision_IncrementAvoidanceList(sObjGame *pObj);
static BOOL AgentCollision_CheckCollisionRules(s32 iMessage, char *pMessage, BOOL bSupressMessage);

static sRuleElement gCollisionAvoidance[] = {
    {
        "resolve collision", AgentCollision_ResolveCollisionEntry, AgentCollision_ResolveCollisionExec,
        AgentCollision_ResolveCollisionExit
    },
    {
        "avoid collision", AgentCollision_AvoidCollisionEntry, AgentCollision_AvoidCollisionExec,
        AgentCollision_AvoidCollisionExit
    },
    {
        "being pushed", AgentCollision_BeingPushedEntry, AgentCollision_BeingPushedExec,
        AgentCollision_BeingPushedExit
    },
    { "slow down", AgentCollision_SlowDownEntry, AgentCollision_SlowDownExec, AgentCollision_SlowDownExit },
    {
        "collision stop moving", AgentCollision_StopMovingEntry, AgentCollision_StopMovingExec,
        AgentCollision_StopMovingExit
    },
    {
        "avoid object", AgentCollision_AvoidObjectEntry, AgentCollision_AvoidObjectExec,
        AgentCollision_AvoidObjectExit
    }
};
sRuleSystem gCollisionAvoidanceRules =
        { "collision avoidance rules", gCollisionAvoidance, 6, AgentCollision_CheckCollisionRules };
static sAvoidanceList *gpAvoidanceList[128];
static sAvoidanceList gAvoidanceList[128];

/*
================
AgentCollision_Update

Looks for each enemy that is awake whether it is about to run into something, and gives it a rule to get out of the way. Of two
characters that meet, only the first one has to move
================
*/
void AgentCollision_Update(void)
{
    s32 i;
    s32 kiNumActiveObjects = ObjActive_GetNumActiveObj();
    sObjGame *pObj;
    sObjGame *pCollidable;
    sObjCharacter *pCharacter;

    for (i = 0; i < kiNumActiveObjects; i++) {
        pObj = ObjActive_GetGameObj(i);

        if (!Obj_IsCharacter(pObj)) {
            continue;
        }

        if (!Obj_IsCharacterNPC(pObj)) {
            continue;
        }

        pCharacter = ((sObjInteractive *) pObj->pInfo)->pInfo;

        if (pCharacter->bUnconscious || pCharacter->bDead) {
            continue;
        }

        pCollidable = AgentCollision_GetMostLikelyCollidable(pObj);

        if (pCollidable) {
            if (AgentCollision_CollisionAlreadyRegistered(pObj, pCollidable)) {
                continue;
            }

            if (Obj_IsCharacter(pCollidable)) {
                AgentCollision_SolveAgentCollision(pObj, pCollidable);
            } else {
                AgentCollision_SolveObjectCollision(pObj, pCollidable);
            }
        }
    }
}

/*
================
AgentCollision_ClearAvoidanceList

Forgets what the character is about to run into
================
*/
void AgentCollision_ClearAvoidanceList(sObjGame *pObj)
{
    s32 iIndex = ObjActive_GetTablePosition(pObj); // our name

    gpAvoidanceList[iIndex] = NULL;
}

/*
================
AgentCollision_CheckRuleStack

Tells whether the rules at this place of the character's stack are those of this file
================
*/
BOOL AgentCollision_CheckRuleStack(sObjGame *pObj, s32 iPosition)
{
    sObjCharacterNPC *pCharacterNPC = ((sObjCharacter *) ((sObjInteractive *) pObj->pInfo)->pInfo)->pInfo;

    return AgentCollision_CheckCollisionRules(pCharacterNPC->ruleStack[iPosition].iSavedMessage, "check collision rule", TRUE);
}

/*
================
AgentCollision_GetMostLikelyCollidable

Returns the nearest character that is close enough to run into, or NULL. Characters on the ground don't count
================
*/
static sObjGame *AgentCollision_GetMostLikelyCollidable(sObjGame *pObj)
{
    s32 i;
    s32 kiNumActiveObjects = ObjActive_GetNumActiveObj();
    sObjCharacter *pCharacter = ((sObjInteractive *) pObj->pInfo)->pInfo;
    sObjGame *pClosest = NULL;
    sObjGame *pCollidable;
    f32 fMaxDistance = FLT_MAX;
    f32 fHardRadius = pCharacter->colData.vColVol.x * 2.5;
    f32 fTestDistance = FLT_MAX;
    s32 iTablePos = ObjActive_GetTablePosition(pObj);
    PtrObjActiveObjTable pTableInfo; // our name

    for (i = 0; i < kiNumActiveObjects; i++) {
        pCollidable = ObjActive_GetGameObj(i);

        if (pObj == pCollidable) {
            continue;
        }

        if (!Obj_IsCharacter(pCollidable)) {
            continue;
        }

        if (Obj_IsCharacter(pCollidable)) {
            sObjCharacter *pChar = ((sObjInteractive *) pCollidable->pInfo)->pInfo;

            if (pChar->bUnconscious || pChar->bDead) {
                continue;
            }

            fTestDistance = (pCharacter->colData.vColVol.x + pChar->colData.vColVol.x) * 2.0f;
        }

        pTableInfo = ObjActive_GetObjInfo(iTablePos, i);

        if (pTableInfo->fDistance >= fTestDistance) {
            continue;
        }

        if (pTableInfo->fDistance < fHardRadius && pTableInfo->fDistance < fMaxDistance) {
            fMaxDistance = pTableInfo->fDistance;
            pClosest = pCollidable;
        }
    }

    return pClosest;
}

/*
================
AgentCollision_SetAvoidanceInformation

Notes what pObj is about to run into. iMessage is the ECollisionAction that it answers with
================
*/
static void AgentCollision_SetAvoidanceInformation(sObjGame *pObj, sObjGame *pCollider, ECollisionState eState, ECollisionType eType,
        s32 iMessage)
{
    s32 iAgentIndex = ObjActive_GetTablePosition(pObj);
    s32 iColliderIndex = ObjActive_GetTablePosition(pCollider); // our name
    PtrObjActiveObjTable pTableInfo = ObjActive_GetObjInfo(iAgentIndex, iColliderIndex);

    gpAvoidanceList[iAgentIndex] = &gAvoidanceList[iAgentIndex];

    gpAvoidanceList[iAgentIndex]->eState = eState;
    gpAvoidanceList[iAgentIndex]->eType = eType;
    gpAvoidanceList[iAgentIndex]->pCollider = pCollider;
    gpAvoidanceList[iAgentIndex]->iMessage = iMessage;
    gpAvoidanceList[iAgentIndex]->pTableInfo = pTableInfo;
    gpAvoidanceList[iAgentIndex]->fDistance = pTableInfo->fDistance;
    gpAvoidanceList[iAgentIndex]->pNext = NULL;
}

/*
================
AgentCollision_SetAvoidanceRule

Makes the character follow the rules of this file. The ones that it had stay below them
================
*/
static void AgentCollision_SetAvoidanceRule(sObjGame *pObj, s32 iMessage)
{
    sObjCharacterNPC *pCharacterNPC = ((sObjCharacter *) ((sObjInteractive *) pObj->pInfo)->pInfo)->pInfo;

    if (pCharacterNPC->pCurrentLevel != &gCollisionAvoidanceRules) {
        ObjCharacterNPC_PushLevel(pObj);
    }

    ObjCharacterNPC_ChangeLevel(pObj, &gCollisionAvoidanceRules, iMessage);
}

/*
================
AgentCollision_SolveAgentCollision

Decides what pAgent1 does about pAgent2: it stops if both walk, goes round pAgent2 if only one of them walks, and makes room if both
stand. Nobody gets out of the player's way
================
*/
static void AgentCollision_SolveAgentCollision(sObjGame *pAgent1, sObjGame *pAgent2)
{
    if (!Obj_IsCharacterPlayer(pAgent2)) {
        sObjCharacterNPC *pCharacterNPC1 = ((sObjCharacter *) ((sObjInteractive *) pAgent1->pInfo)->pInfo)->pInfo;
        sObjCharacterNPC *pCharacterNPC2 = ((sObjCharacter *) ((sObjInteractive *) pAgent2->pInfo)->pInfo)->pInfo;

        if (pCharacterNPC1->bMoving && pCharacterNPC2->bMoving) {
            AgentCollision_SetAvoidanceInformation(pAgent1, pAgent2, COLLISION_STATE_ACTIVE, COLLISION_TYPE_DYNAMIC,
                    COLLISION_ACTION_STOP_MOVING);
            AgentCollision_SetAvoidanceRule(pAgent1, COLLISION_ACTION_STOP_MOVING);
        } else if (pCharacterNPC1->bMoving || pCharacterNPC2->bMoving) {
            AgentCollision_SetAvoidanceInformation(pAgent1, pAgent2, COLLISION_STATE_ACTIVE, COLLISION_TYPE_DYNAMIC,
                    COLLISION_ACTION_AVOID_COLLISION);
            AgentCollision_SetAvoidanceRule(pAgent1, COLLISION_ACTION_AVOID_COLLISION);
        } else {
            AgentCollision_SetAvoidanceInformation(pAgent1, pAgent2, COLLISION_STATE_ACTIVE, COLLISION_TYPE_DYNAMIC,
                    COLLISION_ACTION_RESOLVE_COLLISION);
            AgentCollision_SetAvoidanceRule(pAgent1, COLLISION_ACTION_RESOLVE_COLLISION);
        }
    }
}

/*
================
AgentCollision_SolveObjectCollision
================
*/
static void AgentCollision_SolveObjectCollision(sObjGame *pAgent, sObjGame *pObject)
{
    AgentCollision_SetAvoidanceInformation(pAgent, pObject, COLLISION_STATE_ACTIVE, COLLISION_TYPE_STATIC,
            COLLISION_ACTION_AVOID_OBJECT);
    AgentCollision_SetAvoidanceRule(pAgent, COLLISION_ACTION_AVOID_OBJECT);
}

/*
================
AgentCollision_CollisionAlreadyRegistered

Tells whether one of the two already gets out of the other one's way
================
*/
static BOOL AgentCollision_CollisionAlreadyRegistered(sObjGame *pObj1, sObjGame *pObj2)
{
    s32 iObj1Index = ObjActive_GetTablePosition(pObj1);
    s32 iObj2Index = ObjActive_GetTablePosition(pObj2);

    if (gpAvoidanceList[iObj1Index] && gpAvoidanceList[iObj1Index]->pCollider == pObj2) {
        return TRUE;
    }

    if (gpAvoidanceList[iObj2Index] && gpAvoidanceList[iObj2Index]->pCollider == pObj1) {
        return TRUE;
    }

    return FALSE;
}

/*
================
AgentCollision_ResolveCollisionEntry

Plans to walk away from the other one, to a distance of three and a half times the character's own width
================
*/
static s32 AgentCollision_ResolveCollisionEntry(sObjGame *pObj)
{
    sObjCharacter *pCharacter = ((sObjInteractive *) pObj->pInfo)->pInfo;
    sObjCharacterNPC *pCharacterNPC = pCharacter->pInfo;
    BOOL bResolveCollision = pCharacterNPC->iSquadMessage == COLLISION_ACTION_RESOLVE_COLLISION;
    sAvoidanceList *pList;
    f32 kCollisionRadius = pCharacter->colData.vColVol.x * 3.5f;
    sVec3 avoidancePos;

    if (bResolveCollision) {
        pList = AgentCollision_GetAgentAvoidanceList(pObj);

        if (pList) {
            PtrSearchSpace pSearchSpace = pCharacterNPC->pSearchSpace;
            PtrPathNode pPath = NULL;
            sVec3 offset = { 0.0f, 20.0f, 0.0f };
            sVec3 pos;

            pCharacterNPC->plan.iCurrentAction = 0;
            pCharacterNPC->plan.iNumActions = 0;

            Vec3_Add(&pos, &pList->pCollider->pos, &offset);

            Vec3_Copy(&avoidancePos, &pList->pTableInfo->dirNormal);
            Vec3_Scale(&avoidancePos, kCollisionRadius);
            Vec3_Add(&avoidancePos, &avoidancePos, &pos);

            if (PathManager_RequestPath(pObj, pSearchSpace, &avoidancePos, &pPath) == PATH_STATE_SUCCEEDED) {
                ObjCharacterNPC_RemovePath(pObj, pCharacterNPC->eCurrentPathType);

                pCharacterNPC->eCurrentPathType = PATH_TYPE_GEOMETRY;

                ObjCharacterNPC_SetPath(pObj, pPath, PATH_TYPE_GEOMETRY);
                ObjCharacterNPC_SetMoveTargetPosition(pObj, &avoidancePos);

                PlanAction_AddArgValue(pObj, &gMoveTo, CHARACTER_SPEED_WALKING);
            }
        }
    }

    return bResolveCollision;
}

/*
================
AgentCollision_ResolveCollisionExec

Goes back to the rules that the character had before as soon as the plan is carried out
================
*/
static s32 AgentCollision_ResolveCollisionExec(sObjGame *pObj)
{
    sObjCharacterNPC *pCharacter = ((sObjCharacter *) ((sObjInteractive *) pObj->pInfo)->pInfo)->pInfo;

    AgentUtil_CharacterSetMessage(pObj, "ResolvingCollision");

    if (pCharacter->plan.iNumActions == 0) {
        ObjCharacterNPC_PopLevel(pObj);
        ObjCharacterNPC_ChangeLevel(pObj, pCharacter->pCurrentLevel, pCharacter->iSquadMessage);
        AgentCollision_IncrementAvoidanceList(pObj);
    }

    return 0;
}

/*
================
AgentCollision_ResolveCollisionExit
================
*/
static s32 AgentCollision_ResolveCollisionExit(sObjGame *pObj)
{
    sObjCharacterNPC *pCharacter = ((sObjCharacter *) ((sObjInteractive *) pObj->pInfo)->pInfo)->pInfo;
    BOOL bResolveCollision = pCharacter->iSquadMessage == COLLISION_ACTION_RESOLVE_COLLISION; // our name

    return !bResolveCollision;
}

/*
================
AgentCollision_AvoidCollisionEntry

Plans to walk past the other one, on the side that is nearer
================
*/
static s32 AgentCollision_AvoidCollisionEntry(sObjGame *pObj)
{
    sObjCharacterNPC *pCharacterNPC = ((sObjCharacter *) ((sObjInteractive *) pObj->pInfo)->pInfo)->pInfo;
    BOOL bAvoidCollision = pCharacterNPC->iSquadMessage == COLLISION_ACTION_AVOID_COLLISION;

    if (bAvoidCollision) {
        sAvoidanceList *pList = AgentCollision_GetAgentAvoidanceList(pObj);
        sObjCharacter *pCharacter = ((sObjInteractive *) pObj->pInfo)->pInfo;
        f32 kAvoidanceRadius = pCharacter->colData.vColVol.x * 3.0f;
        sVec3 vec;
        sVec3 offsets[2];
        sVec3 offset = { 0.0f, 20.0f, 0.0f };
        sVec3 pos;

        pCharacterNPC->plan.iCurrentAction = 0;
        pCharacterNPC->plan.iNumActions = 0;

        if (pList) {
            PtrSearchSpace pSearchSpace = pCharacterNPC->pSearchSpace;
            PtrPathNode pPath = NULL;
            sVec3 *pPos;
            f32 fDistance; // our name

            Vec3_Set(&vec, pObj->mat.Xx, pObj->mat.Xy, pObj->mat.Xz);
            Vec3_Normalise(&vec);
            Vec3_Scale(&vec, kAvoidanceRadius);
            Vec3_Copy(&offsets[0], &vec);
            Vec3_Scale(&vec, -1.0f);
            Vec3_Copy(&offsets[1], &vec);

            Vec3_Add(&pos, &pList->pCollider->pos, &offset);
            Vec3_Add(&offsets[0], &offsets[0], &pos);
            Vec3_Add(&offsets[1], &offsets[1], &pos);

            Vec3_Sub(&vec, &offsets[0], &pObj->pos);
            fDistance = Vec3_LenSquared(&vec);
            Vec3_Sub(&vec, &offsets[1], &pObj->pos);

            if (fDistance < Vec3_LenSquared(&vec)) {
                pPos = &offsets[0];
            } else {
                pPos = &offsets[1];
            }

            if (PathManager_RequestPath(pObj, pSearchSpace, pPos, &pPath) == PATH_STATE_SUCCEEDED) {
                ObjCharacterNPC_RemovePath(pObj, pCharacterNPC->eCurrentPathType);

                pCharacterNPC->eCurrentPathType = PATH_TYPE_GEOMETRY;

                ObjCharacterNPC_SetPath(pObj, pPath, PATH_TYPE_GEOMETRY);
                ObjCharacterNPC_SetMoveTargetPosition(pObj, pPos);

                PlanAction_AddArgValue(pObj, &gMoveTo, CHARACTER_SPEED_WALKING);
            }
        }
    }

    return bAvoidCollision;
}

/*
================
AgentCollision_AvoidCollisionExec
================
*/
static s32 AgentCollision_AvoidCollisionExec(sObjGame *pObj)
{
    sObjCharacterNPC *pCharacter = ((sObjCharacter *) ((sObjInteractive *) pObj->pInfo)->pInfo)->pInfo;

    AgentUtil_CharacterSetMessage(pObj, "AvoidingCollision");

    if (pCharacter->plan.iNumActions == 0) {
        ObjCharacterNPC_PopLevel(pObj);
        ObjCharacterNPC_ChangeLevel(pObj, pCharacter->pCurrentLevel, pCharacter->iSquadMessage);
        AgentCollision_IncrementAvoidanceList(pObj);
    }

    return 0;
}

/*
================
AgentCollision_AvoidCollisionExit
================
*/
static s32 AgentCollision_AvoidCollisionExit(sObjGame *pObj)
{
    sObjCharacterNPC *pCharacter = ((sObjCharacter *) ((sObjInteractive *) pObj->pInfo)->pInfo)->pInfo;
    BOOL bAvoidCollision = pCharacter->iSquadMessage == COLLISION_ACTION_AVOID_COLLISION; // our name

    return !bAvoidCollision;
}

/*
================
AgentCollision_BeingPushedEntry

Plans to stand still for half a second
================
*/
static s32 AgentCollision_BeingPushedEntry(sObjGame *pObj)
{
    sObjCharacterNPC *pCharacter = ((sObjCharacter *) ((sObjInteractive *) pObj->pInfo)->pInfo)->pInfo;
    BOOL bBeingPushed = pCharacter->iSquadMessage == COLLISION_ACTION_BEING_PUSHED;

    if (bBeingPushed) {
        pCharacter->plan.iCurrentAction = 0;
        pCharacter->plan.iNumActions = 0;

        ObjCharacterNPC_StopMoving(pObj);
        PlanAction_AddArgValue(pObj, &gIdle, 500);
    }

    return bBeingPushed;
}

/*
================
AgentCollision_BeingPushedExec
================
*/
static s32 AgentCollision_BeingPushedExec(sObjGame *pObj)
{
    sObjCharacterNPC *pCharacter = ((sObjCharacter *) ((sObjInteractive *) pObj->pInfo)->pInfo)->pInfo;

    AgentUtil_CharacterSetMessage(pObj, "BeingPushed");

    if (pCharacter->plan.iNumActions == 0) {
        ObjCharacterNPC_PopLevel(pObj);
        ObjCharacterNPC_ChangeLevel(pObj, pCharacter->pCurrentLevel, pCharacter->iSquadMessage);
        AgentCollision_IncrementAvoidanceList(pObj);
    }

    return 0;
}

/*
================
AgentCollision_BeingPushedExit
================
*/
static s32 AgentCollision_BeingPushedExit(sObjGame *pObj)
{
    sObjCharacterNPC *pCharacter = ((sObjCharacter *) ((sObjInteractive *) pObj->pInfo)->pInfo)->pInfo;
    BOOL bBeingPushed = pCharacter->iSquadMessage == COLLISION_ACTION_BEING_PUSHED; // our name

    return !bBeingPushed;
}

/*
================
AgentCollision_SlowDownEntry

The same as AgentCollision_BeingPushedEntry
================
*/
static s32 AgentCollision_SlowDownEntry(sObjGame *pObj)
{
    sObjCharacterNPC *pCharacter = ((sObjCharacter *) ((sObjInteractive *) pObj->pInfo)->pInfo)->pInfo;
    BOOL bSlowDown = pCharacter->iSquadMessage == COLLISION_ACTION_SLOW_DOWN;

    if (bSlowDown) {
        pCharacter->plan.iCurrentAction = 0;
        pCharacter->plan.iNumActions = 0;

        ObjCharacterNPC_StopMoving(pObj);
        PlanAction_AddArgValue(pObj, &gIdle, 500);
    }

    return bSlowDown;
}

/*
================
AgentCollision_SlowDownExec
================
*/
static s32 AgentCollision_SlowDownExec(sObjGame *pObj)
{
    sObjCharacterNPC *pCharacter = ((sObjCharacter *) ((sObjInteractive *) pObj->pInfo)->pInfo)->pInfo;

    AgentUtil_CharacterSetMessage(pObj, "SlowingDown");

    if (pCharacter->plan.iNumActions == 0) {
        ObjCharacterNPC_PopLevel(pObj);
        ObjCharacterNPC_ChangeLevel(pObj, pCharacter->pCurrentLevel, pCharacter->iSquadMessage);
        AgentCollision_IncrementAvoidanceList(pObj);
    }

    return 0;
}

/*
================
AgentCollision_SlowDownExit
================
*/
static s32 AgentCollision_SlowDownExit(sObjGame *pObj)
{
    sObjCharacterNPC *pCharacter = ((sObjCharacter *) ((sObjInteractive *) pObj->pInfo)->pInfo)->pInfo;
    BOOL bSlowDown = pCharacter->iSquadMessage == COLLISION_ACTION_SLOW_DOWN; // our name

    return !bSlowDown;
}

/*
================
AgentCollision_StopMovingEntry

The same as AgentCollision_BeingPushedEntry
================
*/
static s32 AgentCollision_StopMovingEntry(sObjGame *pObj)
{
    sObjCharacterNPC *pCharacter = ((sObjCharacter *) ((sObjInteractive *) pObj->pInfo)->pInfo)->pInfo;
    BOOL bStopMoving = pCharacter->iSquadMessage == COLLISION_ACTION_STOP_MOVING;

    if (bStopMoving) {
        pCharacter->plan.iCurrentAction = 0;
        pCharacter->plan.iNumActions = 0;

        ObjCharacterNPC_StopMoving(pObj);
        PlanAction_AddArgValue(pObj, &gIdle, 500);
    }

    return bStopMoving;
}

/*
================
AgentCollision_StopMovingExec
================
*/
static s32 AgentCollision_StopMovingExec(sObjGame *pObj)
{
    sObjCharacterNPC *pCharacter = ((sObjCharacter *) ((sObjInteractive *) pObj->pInfo)->pInfo)->pInfo;

    AgentUtil_CharacterSetMessage(pObj, "StopMoving");

    if (pCharacter->plan.iNumActions == 0) {
        ObjCharacterNPC_PopLevel(pObj);
        ObjCharacterNPC_ChangeLevel(pObj, pCharacter->pCurrentLevel, pCharacter->iSquadMessage);
        AgentCollision_IncrementAvoidanceList(pObj);
    }

    return 0;
}

/*
================
AgentCollision_StopMovingExit
================
*/
static s32 AgentCollision_StopMovingExit(sObjGame *pObj)
{
    sObjCharacterNPC *pCharacter = ((sObjCharacter *) ((sObjInteractive *) pObj->pInfo)->pInfo)->pInfo;
    BOOL bStopMoving = pCharacter->iSquadMessage == COLLISION_ACTION_STOP_MOVING; // our name

    return !bStopMoving;
}

/*
================
AgentCollision_AvoidObjectEntry

Looks for a way round the objects of the level if the character has somewhere to go
================
*/
static s32 AgentCollision_AvoidObjectEntry(sObjGame *pObj)
{
    sObjCharacterNPC *pCharacterNPC = ((sObjCharacter *) ((sObjInteractive *) pObj->pInfo)->pInfo)->pInfo;
    BOOL bAvoidObject = pCharacterNPC->iSquadMessage == COLLISION_ACTION_AVOID_OBJECT;

    if (bAvoidObject) {
        if (pCharacterNPC->moveTarget.eCurrentType != TARGET_TYPE_NONE) {
            sVec3 *pPos = NULL;

            if (pCharacterNPC->moveTarget.eCurrentType == TARGET_TYPE_VECTOR) {
                pPos = pCharacterNPC->moveTarget.t.pVec;
            } else if (pCharacterNPC->moveTarget.eCurrentType == TARGET_TYPE_OBJECT) {
                pPos = &pCharacterNPC->moveTarget.t.pObject->pos;
            }

            if (!pCharacterNPC->paths[pCharacterNPC->eCurrentPathType].pCurrent) {
                PtrPathNode pPath = NULL;

                if (PathManager_RequestPath(pObj, &gObjectSearchSpace, pPos, &pPath) == PATH_STATE_SUCCEEDED) {
                    pCharacterNPC->eCurrentPathType = PATH_TYPE_OBJECT;

                    ObjCharacterNPC_SetPath(pObj, pPath, PATH_TYPE_OBJECT);
                    ObjCharacterNPC_SetMoveTargetPosition(pObj, pPos);

                    pCharacterNPC->plan.iCurrentAction = 0;
                    pCharacterNPC->plan.iNumActions = 0;

                    PlanAction_AddArgValue(pObj, &gMoveTo, pCharacterNPC->characterSpeed);
                }
            }
        }
    }

    return bAvoidObject;
}

/*
================
AgentCollision_AvoidObjectExec

As AgentCollision_ResolveCollisionExec, and also when nothing stands in the way any more
================
*/
static s32 AgentCollision_AvoidObjectExec(sObjGame *pObj)
{
    sObjCharacterNPC *pCharacterNPC = ((sObjCharacter *) ((sObjInteractive *) pObj->pInfo)->pInfo)->pInfo;

    AgentUtil_CharacterSetMessage(pObj, "AvoidObject");

    if (pCharacterNPC->plan.iNumActions == 0
            || !AgentUtil_PickClosestObjectOnVector(&pObj->pos, pCharacterNPC->moveTarget.t.pVec)) {
        ObjCharacterNPC_PopLevel(pObj);
        ObjCharacterNPC_ChangeLevel(pObj, pCharacterNPC->pCurrentLevel, pCharacterNPC->iSquadMessage);
        AgentCollision_IncrementAvoidanceList(pObj);
    }

    return 0;
}

/*
================
AgentCollision_AvoidObjectExit
================
*/
static s32 AgentCollision_AvoidObjectExit(sObjGame *pObj)
{
    sObjCharacterNPC *pCharacterNPC = ((sObjCharacter *) ((sObjInteractive *) pObj->pInfo)->pInfo)->pInfo;
    BOOL bAvoidObject = pCharacterNPC->iSquadMessage == COLLISION_ACTION_AVOID_OBJECT; // our name

    return !bAvoidObject;
}

/*
================
AgentCollision_GetAgentAvoidanceList

Returns what the character is about to run into, or NULL
================
*/
static sAvoidanceList *AgentCollision_GetAgentAvoidanceList(sObjGame *pObj)
{
    s32 iIndex = ObjActive_GetTablePosition(pObj); // our name
    sAvoidanceList *pList = gpAvoidanceList[iIndex]; // our name

    return pList;
}

/*
================
AgentCollision_IncrementAvoidanceList

guess: was to go on to the next thing in the way. As there is never more than one, it forgets it
================
*/
static void AgentCollision_IncrementAvoidanceList(sObjGame *pObj)
{
    s32 iIndex = ObjActive_GetTablePosition(pObj); // our name

    gpAvoidanceList[iIndex] = NULL;
}

/*
================
AgentCollision_CheckCollisionRules

Tells whether iMessage is one of this file's actions. If not, it says so on the console, with pMessage for the place that asked
================
*/
static BOOL AgentCollision_CheckCollisionRules(s32 iMessage, char *pMessage, BOOL bSupressMessage)
{
    BOOL bReturn = iMessage >= COLLISION_ACTION_RESOLVE_COLLISION && iMessage < COLLISION_ACTION_MAX_ACTIONS;

    if (!bReturn && !bSupressMessage) {
        printf("Collision Rule Check: called from %s\n", pMessage);
        printf("%d in Collision rules check\n\n", iMessage);
    }

    return bReturn;
}
