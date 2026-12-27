// master_combat.c -- the rules of a fight for a master of martial arts: like those of thug_combat.c, with other blows

#include "common.h"
#include "Core/game/maths/inc/ps2_vecmat.h"
#include "Arden/game/GameObj/inc/obj_rangedweapon.h"
#include "Arden/game/GameObj/inc/obj_object.h"
#include "Arden/game/GameObj/inc/obj_game.h"
#include "Core/game/maths/inc/maths.h"

static s32 Master_CombatEntry(sObjGame *pObj);
static s32 Master_CombatExec(sObjGame *pObj);
static s32 Master_CombatExit(sObjGame *pObj);
static s32 Master_AttackEntry(sObjGame *pObj);
static s32 Master_AttackExec(sObjGame *pObj);
static s32 Master_AttackExit(sObjGame *pObj);
static s32 Master_MoveToAttackEntry(sObjGame *pObj);
static s32 Master_MoveToAttackExec(sObjGame *pObj);
static s32 Master_MoveToAttackExit(sObjGame *pObj);
static s32 Master_MoveToMeleePosEntry(sObjGame *pObj);
static s32 Master_MoveToMeleePosExec(sObjGame *pObj);
static s32 Master_MoveToMeleePosExit(sObjGame *pObj);
static s32 Master_MoveToWeaponPosEntry(sObjGame *pObj);
static s32 Master_MoveToWeaponPosExec(sObjGame *pObj);
static s32 Master_MoveToWeaponPosExit(sObjGame *pObj);
static s32 Master_MoveToFiringPosEntry(sObjGame *pObj);
static s32 Master_MoveToFiringPosExec(sObjGame *pObj);
static s32 Master_MoveToFiringPosExit(sObjGame *pObj);
static s32 Master_UseRangedWeaponEntry(sObjGame *pObj);
static s32 Master_UseRangedWeaponExec(sObjGame *pObj);
static s32 Master_UseRangedWeaponExit(sObjGame *pObj);
static s32 Master_AvoidFriendlyFireEntry(sObjGame *pObj);
static s32 Master_AvoidFriendlyFireExec(sObjGame *pObj);
static s32 Master_AvoidFriendlyFireExit(sObjGame *pObj);
static s32 Master_3HitComboEntry(sObjGame *pObj);
static s32 Master_3HitComboExec(sObjGame *pObj);
static s32 Master_3HitComboExit(sObjGame *pObj);
static s32 Master_PowerMoveEntry(sObjGame *pObj);
static s32 Master_PowerMoveExec(sObjGame *pObj);
static s32 Master_PowerMoveExit(sObjGame *pObj);
static s32 Master_JumpKickEntry(sObjGame *pObj);
static s32 Master_JumpKickExec(sObjGame *pObj);
static s32 Master_JumpKickExit(sObjGame *pObj);
static BOOL Master_CombatRulesCheck(s32 iMessage, char *pMessage, BOOL bSupressMessage);
static BOOL Master_MovementRulesCheck(s32 iMessage, char *pMessage, BOOL bSupressMessage);
static BOOL Master_RangedWeaponRulesCheck(s32 iMessage, char *pMessage, BOOL bSupressMessage);
static BOOL Master_CombatMoveRulesCheck(s32 iMessage, char *pMessage, BOOL bSupressMessage);

static sRuleElement gCombatRules[] = {
    { "combat", Master_CombatEntry, Master_CombatExec, Master_CombatExit },
    { "attack", Master_AttackEntry, Master_AttackExec, Master_AttackExit }
};
static sRuleElement gMovementRules[] = {
    { "move to attack", Master_MoveToAttackEntry, Master_MoveToAttackExec, Master_MoveToAttackExit },
    { "move to melee pos", Master_MoveToMeleePosEntry, Master_MoveToMeleePosExec, Master_MoveToMeleePosExit },
    {
        "move to weapon pos", Master_MoveToWeaponPosEntry, Master_MoveToWeaponPosExec, Master_MoveToWeaponPosExit
    },
    {
        "move to firing pos", Master_MoveToFiringPosEntry, Master_MoveToFiringPosExec, Master_MoveToFiringPosExit
    }
};
static sRuleElement gRangedWeaponRules[] = {
    {
        "use ranged weapon", Master_UseRangedWeaponEntry, Master_UseRangedWeaponExec, Master_UseRangedWeaponExit
    },
    {
        "avoid friendly fire", Master_AvoidFriendlyFireEntry, Master_AvoidFriendlyFireExec,
        Master_AvoidFriendlyFireExit
    }
};
static sRuleElement gCombatMoveRules[] = {
    { "3 hit combo", Master_3HitComboEntry, Master_3HitComboExec, Master_3HitComboExit },
    { "power move", Master_PowerMoveEntry, Master_PowerMoveExec, Master_PowerMoveExit },
    { "jump kick", Master_JumpKickEntry, Master_JumpKickExec, Master_JumpKickExit }
};
sRuleSystem gMasterCombatRules = { "master combat rules", gCombatRules, 2, Master_CombatRulesCheck };
sRuleSystem gMasterMovementRules = { "master movement rules", gMovementRules, 4, Master_MovementRulesCheck };
sRuleSystem gMasterRangedWeaponRules =
        { "master ranged weapon rules", gRangedWeaponRules, 2, Master_RangedWeaponRulesCheck };
sRuleSystem gMasterCombatMoveRules = { "master combat move rules", gCombatMoveRules, 3, Master_CombatMoveRulesCheck };

/*
================
Master_CombatEntry
================
*/
static s32 Master_CombatEntry(sObjGame *pObj)
{
    sObjCharacterNPC *pCharacterNPC = ((sObjCharacter *) ((sObjInteractive *) pObj->pInfo)->pInfo)->pInfo;
    BOOL bCombat = pCharacterNPC->iSquadMessage == MASTER_ACTION_COMBAT;

    if (bCombat) {
        pCharacterNPC->plan.iCurrentAction = 0;
        pCharacterNPC->plan.iNumActions = 0;

        ObjCharacterNPC_StopMoving(pObj);
    }

    return bCombat;
}

/*
================
Master_CombatExec

Decides what to do next. With a gun it shoots if it sees its target within range; without one it strikes when it is near enough.
Otherwise it goes closer. It gives up a target that it can't get to
================
*/
static s32 Master_CombatExec(sObjGame *pObj)
{
    sObjCharacter *pCharacter = ((sObjInteractive *) pObj->pInfo)->pInfo;
    sObjCharacterNPC *pCharacterNPC = pCharacter->pInfo;
    f32 kOuterRadius = pCharacter->colData.vColVol.x * 7.0f;
    f32 fWeaponRange = 0.0f;
    BOOL bIsGun; // our name
    BOOL bIsArmed = pCharacter->pLeftHandObj || pCharacter->pRightHandObj;

    AgentUtil_CharacterSetMessage(pObj, "Attack");

    if (bIsArmed) {
        sObjGame *pWeapon = pCharacter->pLeftHandObj ? pCharacter->pLeftHandObj : pCharacter->pRightHandObj;

        bIsGun = ObjRangedWeapon_IsRangedWeapon(pWeapon);

        if (bIsGun) {
            sObjRangedWeapon *pRangedWeapon = ((sObjObject *) ((sObjInteractive *) pWeapon->pInfo)->pInfo)->pInfo;

            fWeaponRange = pRangedWeapon->fRange;
        }
    }

    if (bIsArmed && bIsGun) {
        if (pCharacterNPC->target.fDistance < fWeaponRange && pCharacterNPC->target.bEnemySpotted) {
            ObjCharacterNPC_ChangeLevel(pObj, &gMasterRangedWeaponRules, MASTER_ACTION_USE_RANGED_WEAPON);
        } else {
            ObjCharacterNPC_ChangeLevel(pObj, &gMasterMovementRules, MASTER_ACTION_MOVE_TO_ATTACK);
        }
    } else {
        if (pCharacterNPC->target.fDistance > kOuterRadius) {
            ObjCharacterNPC_ChangeLevel(pObj, &gMasterMovementRules, MASTER_ACTION_MOVE_TO_ATTACK);
        } else {
            ObjCharacterNPC_ChangeLevel(pObj, &gMasterCombatRules, MASTER_ACTION_ATTACK);
        }
    }

    if (!ObjCharacterNPC_TargetInSearchSpace(pObj)) {
        ObjCharacterNPC_ChangeLevel(pObj, ObjCharacterNPC_GetBaseRuleSystem(pObj), pCharacterNPC->eBaseAction);
    }

    return 0;
}

/*
================
Master_CombatExit
================
*/
static s32 Master_CombatExit(sObjGame *pObj)
{
    sObjCharacterNPC *pCharacterNPC = ((sObjCharacter *) ((sObjInteractive *) pObj->pInfo)->pInfo)->pInfo;
    BOOL bCombat = pCharacterNPC->iSquadMessage == MASTER_ACTION_COMBAT; // our name

    return !bCombat;
}

/*
================
Master_AttackEntry

Plans one attack, unless the target is down
================
*/
static s32 Master_AttackEntry(sObjGame *pObj)
{
    sObjCharacterNPC *pCharacterNPC = ((sObjCharacter *) ((sObjInteractive *) pObj->pInfo)->pInfo)->pInfo;
    BOOL bAttack = pCharacterNPC->iSquadMessage == MASTER_ACTION_ATTACK;

    if (bAttack) {
        sObjCharacter *pCharacter = ((sObjInteractive *) pObj->pInfo)->pInfo; // our name
        sObjCharacter *pCombatTarget = ((sObjInteractive *) pCharacter->pCombatTarget->pInfo)->pInfo;

        if (!pCombatTarget->bUnconscious && !pCombatTarget->bDead) {
            Master_CreateCombatPlan(pObj, 1);
        }
    }

    return bAttack;
}

/*
================
Master_AttackExec

Fights on when the target is down. The blow that Master_AttackEntry chose has rules of its own, so this runs only when there was none
================
*/
static s32 Master_AttackExec(sObjGame *pObj)
{
    sObjCharacter *pCharacter = ((sObjInteractive *) pObj->pInfo)->pInfo;
    sObjCharacter *pCombatTarget = ((sObjInteractive *) pCharacter->pCombatTarget->pInfo)->pInfo;
    sObjCharacterNPC *pCharacterNPC = pCharacter->pInfo;

    AgentUtil_CharacterSetMessage(pObj, "Combat");

    if (!ObjCharacterNPC_TargetInSearchSpace(pObj)) {
        ObjCharacterNPC_ChangeLevel(pObj, ObjCharacterNPC_GetBaseRuleSystem(pObj), pCharacterNPC->eBaseAction);
    }

    if (pCharacterNPC->plan.iNumActions == 0 && (pCombatTarget->bUnconscious || pCombatTarget->bDead)) {
        ObjCharacterNPC_ChangeLevel(pObj, &gMasterCombatRules, MASTER_ACTION_COMBAT);
    }

    return 0;
}

/*
================
Master_AttackExit
================
*/
static s32 Master_AttackExit(sObjGame *pObj)
{
    sObjCharacterNPC *pCharacterNPC = ((sObjCharacter *) ((sObjInteractive *) pObj->pInfo)->pInfo)->pInfo;
    BOOL bAttack = pCharacterNPC->iSquadMessage == MASTER_ACTION_ATTACK; // our name

    return !bAttack;
}

/*
================
Master_MoveToAttackEntry
================
*/
static s32 Master_MoveToAttackEntry(sObjGame *pObj)
{
    sObjCharacterNPC *pCharacter = ((sObjCharacter *) ((sObjInteractive *) pObj->pInfo)->pInfo)->pInfo;
    BOOL bMoveToAttack = pCharacter->iSquadMessage == MASTER_ACTION_MOVE_TO_ATTACK; // our name

    return bMoveToAttack;
}

/*
================
Master_MoveToAttackExec

Decides where to go: into the range of its weapon if it holds one, or up to the target
================
*/
static s32 Master_MoveToAttackExec(sObjGame *pObj)
{
    sObjCharacter *pCharacter = ((sObjInteractive *) pObj->pInfo)->pInfo;
    BOOL bIsArmed = pCharacter->pLeftHandObj || pCharacter->pRightHandObj;

    AgentUtil_CharacterSetMessage(pObj, "MoveToAttack");

    if (bIsArmed) {
        ObjCharacterNPC_ChangeLevel(pObj, &gMasterMovementRules, MASTER_ACTION_MOVE_TO_WEAPON_POS);
    } else {
        ObjCharacterNPC_ChangeLevel(pObj, &gMasterMovementRules, MASTER_ACTION_MOVE_TO_MELEE_POS);
    }

    return 0;
}

/*
================
Master_MoveToAttackExit
================
*/
static s32 Master_MoveToAttackExit(sObjGame *pObj)
{
    sObjCharacterNPC *pCharacter = ((sObjCharacter *) ((sObjInteractive *) pObj->pInfo)->pInfo)->pInfo;
    BOOL bMoveToAttack = pCharacter->iSquadMessage == MASTER_ACTION_MOVE_TO_ATTACK; // our name

    return !bMoveToAttack;
}

/*
================
Master_MoveToMeleePosEntry

Runs to the target
================
*/
static s32 Master_MoveToMeleePosEntry(sObjGame *pObj)
{
    sObjCharacter *pCharacter = ((sObjInteractive *) pObj->pInfo)->pInfo;
    sObjCharacterNPC *pCharacterNPC = pCharacter->pInfo;
    BOOL bAttackPos = pCharacterNPC->iSquadMessage == MASTER_ACTION_MOVE_TO_MELEE_POS;

    if (bAttackPos) {
        PtrSearchSpace pSearchSpace = pCharacterNPC->pSearchSpace;
        PtrPathNode pPath = NULL;
        sVec3 pos;

        pCharacterNPC->plan.iCurrentAction = 0;
        pCharacterNPC->plan.iNumActions = 0;

        Vec3_Copy(&pos, &pCharacter->pCombatTarget->pos);
        pos.y += 20.0f;

        if (PathManager_RequestPath(pObj, pSearchSpace, &pos, &pPath) == PATH_STATE_SUCCEEDED) {
            ObjCharacterNPC_RemovePath(pObj, pCharacterNPC->eCurrentPathType);

            pCharacterNPC->eCurrentPathType = PATH_TYPE_GEOMETRY;

            ObjCharacterNPC_SetPath(pObj, pPath, PATH_TYPE_GEOMETRY);
            ObjCharacterNPC_SetMoveTargetObject(pObj, pCharacter->pCombatTarget);

            PlanAction_AddArgValue(pObj, &gMoveTo, CHARACTER_SPEED_RUNNING);
        }
    }

    return bAttackPos;
}

/*
================
Master_MoveToMeleePosExec

Fights on when it has arrived or come close enough
================
*/
static s32 Master_MoveToMeleePosExec(sObjGame *pObj)
{
    sObjCharacter *pCharacter = ((sObjInteractive *) pObj->pInfo)->pInfo;
    sObjCharacterNPC *pCharacterNPC = pCharacter->pInfo;
    f32 kOuterRadius = pCharacter->colData.vColVol.x * 7.0f;
    BOOL bCombat;

    AgentUtil_CharacterSetMessage(pObj, "MoveToMeleePos");

    bCombat = pCharacterNPC->plan.iNumActions == 0;
    bCombat = bCombat || pCharacterNPC->target.fDistance < kOuterRadius;

    if (bCombat) {
        ObjCharacterNPC_ChangeLevel(pObj, &gMasterCombatRules, MASTER_ACTION_COMBAT);
    }

    if (!ObjCharacterNPC_TargetInSearchSpace(pObj)) {
        ObjCharacterNPC_ChangeLevel(pObj, ObjCharacterNPC_GetBaseRuleSystem(pObj), pCharacterNPC->eBaseAction);
    }

    return 0;
}

/*
================
Master_MoveToMeleePosExit
================
*/
static s32 Master_MoveToMeleePosExit(sObjGame *pObj)
{
    sObjCharacterNPC *pCharacter = ((sObjCharacter *) ((sObjInteractive *) pObj->pInfo)->pInfo)->pInfo;
    BOOL bAttackPos = pCharacter->iSquadMessage != MASTER_ACTION_MOVE_TO_MELEE_POS;

    if (bAttackPos) {
        ObjCharacterNPC_StopMoving(pObj);
    }

    return bAttackPos;
}

/*
================
Master_MoveToWeaponPosEntry

Runs to the target, and waits there for a second
================
*/
static s32 Master_MoveToWeaponPosEntry(sObjGame *pObj)
{
    sObjCharacter *pCharacter = ((sObjInteractive *) pObj->pInfo)->pInfo;
    sObjCharacterNPC *pCharacterNPC = pCharacter->pInfo;
    BOOL bRangedWeaponPos = pCharacterNPC->iSquadMessage == MASTER_ACTION_MOVE_TO_WEAPON_POS;

    if (bRangedWeaponPos) {
        PtrSearchSpace pSearchSpace = pCharacterNPC->pSearchSpace;
        PtrPathNode pPath = NULL;
        sVec3 pos;

        pCharacterNPC->plan.iCurrentAction = 0;
        pCharacterNPC->plan.iNumActions = 0;

        Vec3_Copy(&pos, &pCharacter->pCombatTarget->pos);
        pos.y += 20.0f;

        if (PathManager_RequestPath(pObj, pSearchSpace, &pos, &pPath) == PATH_STATE_SUCCEEDED) {
            ObjCharacterNPC_RemovePath(pObj, pCharacterNPC->eCurrentPathType);

            pCharacterNPC->eCurrentPathType = PATH_TYPE_GEOMETRY;

            ObjCharacterNPC_SetPath(pObj, pPath, PATH_TYPE_GEOMETRY);
            ObjCharacterNPC_SetMoveTargetObject(pObj, pCharacter->pCombatTarget);

            PlanAction_AddArgValue(pObj, &gMoveTo, CHARACTER_SPEED_RUNNING);
        }

        PlanAction_AddArgValue(pObj, &gIdle, 1000);
    }

    return bRangedWeaponPos;
}

/*
================
Master_MoveToWeaponPosExec

Looks for a good place to shoot from as soon as the target is within one and a half times the range of the gun
================
*/
static s32 Master_MoveToWeaponPosExec(sObjGame *pObj)
{
    sObjCharacter *pCharacter = ((sObjInteractive *) pObj->pInfo)->pInfo;
    sObjCharacterNPC *pCharacterNPC = pCharacter->pInfo;
    sObjGame *pHandObject;
    sObjRangedWeapon *pRangedWeapon;
    f32 fInsideDistance; // our name

    AgentUtil_CharacterSetMessage(pObj, "MoveToWeaponPos");

    if (pCharacterNPC->plan.iNumActions == 0) {
        ObjCharacterNPC_ChangeLevel(pObj, &gMasterCombatRules, MASTER_ACTION_COMBAT);
    }

    pHandObject = pCharacter->pLeftHandObj ? pCharacter->pLeftHandObj : pCharacter->pRightHandObj;
    pRangedWeapon = ((sObjObject *) ((sObjInteractive *) pHandObject->pInfo)->pInfo)->pInfo;
    fInsideDistance = pRangedWeapon->fRange * 1.5;

    if (pCharacterNPC->target.fDistance < fInsideDistance) {
        ObjCharacterNPC_ChangeLevel(pObj, &gMasterMovementRules, MASTER_ACTION_MOVE_TO_FIRING_POS);
    }

    if (!ObjCharacterNPC_TargetInSearchSpace(pObj)) {
        ObjCharacterNPC_ChangeLevel(pObj, ObjCharacterNPC_GetBaseRuleSystem(pObj), pCharacterNPC->eBaseAction);
    }

    return 0;
}

/*
================
Master_MoveToWeaponPosExit
================
*/
static s32 Master_MoveToWeaponPosExit(sObjGame *pObj)
{
    sObjCharacterNPC *pCharacter = ((sObjCharacter *) ((sObjInteractive *) pObj->pInfo)->pInfo)->pInfo;
    BOOL bRangedWeaponPos = pCharacter->iSquadMessage != MASTER_ACTION_MOVE_TO_WEAPON_POS;

    if (bRangedWeaponPos) {
        ObjCharacterNPC_StopMoving(pObj);
    }

    return bRangedWeaponPos;
}

/*
================
Master_MoveToFiringPosEntry

Walks to the target if it sees it. If not, it walks to one of the places around the waypoint nearest to the target from where
the gun just reaches it, the one that is nearest to itself
================
*/
static s32 Master_MoveToFiringPosEntry(sObjGame *pObj)
{
    sObjCharacter *pCharacter = ((sObjInteractive *) pObj->pInfo)->pInfo;
    sObjCharacterNPC *pCharacterNPC = pCharacter->pInfo;
    BOOL bUseRangedWeaponPos = pCharacterNPC->iSquadMessage == MASTER_ACTION_MOVE_TO_FIRING_POS;

    if (bUseRangedWeaponPos) {
        PtrSearchSpace pSearchSpace = pCharacterNPC->pSearchSpace;
        PtrPathNode pPath = NULL;
        sVec3 pos;

        pCharacterNPC->plan.iCurrentAction = 0;
        pCharacterNPC->plan.iNumActions = 0;

        if (!pCharacterNPC->target.bEnemySpotted) {
            PtrWaypoint pClosest;
            sObjGame *pHandObj;
            sObjRangedWeapon *pWeapon;
            sVec3 *pPos = &pCharacter->pCombatTarget->pos;

            pHandObj = pCharacter->pRightHandObj ? pCharacter->pRightHandObj : pCharacter->pLeftHandObj;
            pWeapon = ((sObjObject *) ((sObjInteractive *) pHandObj->pInfo)->pInfo)->pInfo;

            pClosest = SearchSpace_GetClosestWaypoint(pSearchSpace, pPos);

            if (pClosest) {
                s32 i;
                s32 kNumWaypoints = pClosest->iNumConnected;
                PtrWaypoint *pWaypoints = pClosest->ppConnections;
                f32 fDistance = 0.0f; // guess: the 0. The debug info shows only that it has a start value
                f32 fMaxDistance = FLT_MAX;
                sVec3 combatPos = { pPos->x, pPos->y, pPos->z };
                sVec3 agentDiff;
                sVec3 tempPos;
                sVec3 tempVec;

                for (i = 0; i < kNumWaypoints; i++) {
                    Vec3_Sub(&tempVec, &pClosest->pos, &pWaypoints[i]->pos);
                    Vec3_Normalise(&tempVec);
                    Vec3_Scale(&tempVec, pWeapon->fRange);
                    Vec3_Add(&tempPos, &pClosest->pos, &tempVec);

                    Vec3_Sub(&agentDiff, &tempPos, &pObj->pos);
                    fDistance = Vec3_LenSquared(&agentDiff);

                    if (fDistance < fMaxDistance) {
                        Vec3_Copy(&combatPos, &tempPos);
                        fMaxDistance = fDistance;
                    }
                }

                if (PathManager_RequestPath(pObj, pSearchSpace, &combatPos, &pPath) == PATH_STATE_SUCCEEDED) {
                    ObjCharacterNPC_RemovePath(pObj, pCharacterNPC->eCurrentPathType);

                    pCharacterNPC->eCurrentPathType = PATH_TYPE_GEOMETRY;

                    ObjCharacterNPC_SetPath(pObj, pPath, PATH_TYPE_GEOMETRY);
                    ObjCharacterNPC_SetMoveTargetPosition(pObj, &combatPos);

                    PlanAction_AddArgValue(pObj, &gMoveTo, CHARACTER_SPEED_WALKING);
                }
            }
        } else {
            Vec3_Copy(&pos, &pCharacter->pCombatTarget->pos);
            pos.y += 20.0f;

            if (PathManager_RequestPath(pObj, pSearchSpace, &pos, &pPath) == PATH_STATE_SUCCEEDED) {
                ObjCharacterNPC_RemovePath(pObj, pCharacterNPC->eCurrentPathType);

                pCharacterNPC->eCurrentPathType = PATH_TYPE_GEOMETRY;

                ObjCharacterNPC_SetPath(pObj, pPath, PATH_TYPE_GEOMETRY);
                ObjCharacterNPC_SetMoveTargetObject(pObj, pCharacter->pCombatTarget);

                PlanAction_AddArgValue(pObj, &gMoveTo, CHARACTER_SPEED_WALKING);
            }
        }
    }

    return bUseRangedWeaponPos;
}

/*
================
Master_MoveToFiringPosExec

Fights on when the target runs away, when it has arrived, or when it can shoot
================
*/
static s32 Master_MoveToFiringPosExec(sObjGame *pObj)
{
    sObjCharacter *pCharacter = ((sObjInteractive *) pObj->pInfo)->pInfo;
    sObjCharacterNPC *pCharacterNPC = pCharacter->pInfo;
    sObjGame *pHandObj;
    sObjRangedWeapon *pWeapon;
    f32 fInsideDistance;

    AgentUtil_CharacterSetMessage(pObj, "MoveToFiringPos");

    pHandObj = pCharacter->pLeftHandObj ? pCharacter->pLeftHandObj : pCharacter->pRightHandObj;
    pWeapon = ((sObjObject *) ((sObjInteractive *) pHandObj->pInfo)->pInfo)->pInfo;
    fInsideDistance = pWeapon->fRange * 2.0f;

    if (pCharacterNPC->target.fDistance >= fInsideDistance) {
        ObjCharacterNPC_ChangeLevel(pObj, &gMasterCombatRules, MASTER_ACTION_COMBAT);
    }

    if (pCharacterNPC->plan.iNumActions == 0) {
        ObjCharacterNPC_ChangeLevel(pObj, &gMasterCombatRules, MASTER_ACTION_COMBAT);
    }

    if (pCharacterNPC->target.fDistance < pWeapon->fRange && pCharacterNPC->target.bEnemySpotted) {
        ObjCharacterNPC_ChangeLevel(pObj, &gMasterCombatRules, MASTER_ACTION_COMBAT);
    }

    if (!ObjCharacterNPC_TargetInSearchSpace(pObj)) {
        ObjCharacterNPC_ChangeLevel(pObj, ObjCharacterNPC_GetBaseRuleSystem(pObj), pCharacterNPC->eBaseAction);
    }

    return 0;
}

/*
================
Master_MoveToFiringPosExit
================
*/
static s32 Master_MoveToFiringPosExit(sObjGame *pObj)
{
    sObjCharacterNPC *pCharacterNPC = ((sObjCharacter *) ((sObjInteractive *) pObj->pInfo)->pInfo)->pInfo;
    BOOL bUseRangedWeaponPos = pCharacterNPC->iSquadMessage != MASTER_ACTION_MOVE_TO_FIRING_POS;

    if (bUseRangedWeaponPos) {
        ObjCharacterNPC_StopMoving(pObj);
    }

    return bUseRangedWeaponPos;
}

/*
================
Master_UseRangedWeaponEntry

Plans one shot with the gun in its left or right hand, and a second of rest
================
*/
static s32 Master_UseRangedWeaponEntry(sObjGame *pObj)
{
    sObjCharacter *pCharacter = ((sObjInteractive *) pObj->pInfo)->pInfo;
    sObjCharacterNPC *pCharacterNPC = pCharacter->pInfo;
    sObjGame *pHandObj = NULL;
    BOOL bUseRangedWeapon = pCharacterNPC->iSquadMessage == MASTER_ACTION_USE_RANGED_WEAPON;

    if (bUseRangedWeapon) {
        pCharacterNPC->plan.iCurrentAction = 0;
        pCharacterNPC->plan.iNumActions = 0;

        if (pCharacter->pLeftHandObj && ObjRangedWeapon_IsRangedWeapon(pCharacter->pLeftHandObj)) {
            pHandObj = pCharacter->pLeftHandObj;
        } else if (pCharacter->pRightHandObj && ObjRangedWeapon_IsRangedWeapon(pCharacter->pRightHandObj)) {
            pHandObj = pCharacter->pRightHandObj;
        }

        PlanAction_AddArgObject(pObj, &gFireWeapon, pHandObj);
        PlanAction_AddArgValue(pObj, &gIdle, 1000);
    }

    return bUseRangedWeapon;
}

/*
================
Master_UseRangedWeaponExec

Goes on when it has shot, when somebody else stands in the line of fire, or when it no longer sees the target
================
*/
static s32 Master_UseRangedWeaponExec(sObjGame *pObj)
{
    sObjCharacter *pCharacter = ((sObjInteractive *) pObj->pInfo)->pInfo;
    sObjCharacterNPC *pCharacterNPC = pCharacter->pInfo;

    AgentUtil_CharacterSetMessage(pObj, "UseWeapon");

    if (pCharacterNPC->plan.iNumActions == 0) {
        ObjCharacterNPC_ChangeLevel(pObj, &gMasterCombatRules, MASTER_ACTION_ATTACK);
    }

    if (CombatMove_CheckLineOfFire(pObj, pCharacter->pCombatTarget)) {
        ObjCharacterNPC_ChangeLevel(pObj, &gMasterRangedWeaponRules, MASTER_ACTION_AVOID_FRIENDLY_FIRE);
    }

    if (!pCharacterNPC->target.bEnemySpotted) {
        ObjCharacterNPC_ChangeLevel(pObj, &gMasterCombatRules, MASTER_ACTION_COMBAT);
    }

    if (!ObjCharacterNPC_TargetInSearchSpace(pObj)) {
        ObjCharacterNPC_ChangeLevel(pObj, ObjCharacterNPC_GetBaseRuleSystem(pObj), pCharacterNPC->eBaseAction);
    }

    return 0;
}

/*
================
Master_UseRangedWeaponExit
================
*/
static s32 Master_UseRangedWeaponExit(sObjGame *pObj)
{
    sObjCharacterNPC *pCharacterNPC = ((sObjCharacter *) ((sObjInteractive *) pObj->pInfo)->pInfo)->pInfo;
    BOOL bUseRangedWeapon = pCharacterNPC->iSquadMessage == MASTER_ACTION_USE_RANGED_WEAPON; // our name

    return !bUseRangedWeapon;
}

/*
================
Master_AvoidFriendlyFireEntry

Walks to one side of the one that stands in its line of fire
================
*/
static s32 Master_AvoidFriendlyFireEntry(sObjGame *pObj)
{
    sObjCharacter *pCharacter = ((sObjInteractive *) pObj->pInfo)->pInfo;
    sObjCharacterNPC *pCharacterNPC = pCharacter->pInfo;
    BOOL bAvoidFriendlyFire = pCharacterNPC->iSquadMessage == MASTER_ACTION_AVOID_FRIENDLY_FIRE;

    if (bAvoidFriendlyFire) {
        sObjGame *pObstruction;

        pCharacterNPC->plan.iCurrentAction = 0;
        pCharacterNPC->plan.iNumActions = 0;

        pObstruction = CombatMove_GetLineOfFireObject(pObj, pCharacter->pCombatTarget);

        if (pObstruction) {
            PtrSearchSpace pSearchSpace = pCharacterNPC->pSearchSpace;
            PtrPathNode pPath = NULL;
            sVec3 vec;
            sVec3 up = { 0.0f, 1.0f, 0.0f };
            sVec3 diff;
            sVec3 offsets[2];
            sVec3 *pPos;
            f32 kOffsetRadius = pCharacter->colData.vColVol.x * 3.0f;
            f32 fDistance; // our name

            Vec3_Sub(&diff, &pCharacter->pCombatTarget->pos, &pObj->pos);
            Vec3_Cross(&vec, &diff, &up);
            Vec3_Normalise(&vec);
            Vec3_Scale(&vec, kOffsetRadius);
            Vec3_Copy(&offsets[0], &vec);
            Vec3_Scale(&vec, -1.0f);
            Vec3_Copy(&offsets[1], &vec);

            Vec3_Add(&offsets[0], &offsets[0], &pObstruction->pos);
            Vec3_Add(&offsets[1], &offsets[1], &pObstruction->pos);

            Vec3_Sub(&vec, &offsets[0], &pObj->pos);
            fDistance = Vec3_LenSquared(&vec);
            Vec3_Sub(&vec, &offsets[1], &pObj->pos);

            // BUG: CombatMove_CheckLineOfFirePosition is TRUE when somebody is in the way, so the nearer place is taken only if it is no use
            if (fDistance < Vec3_LenSquared(&vec)) {
                if (CombatMove_CheckLineOfFirePosition(pObj, &offsets[0], pCharacter->pCombatTarget)) {
                    pPos = &offsets[0];
                } else {
                    pPos = &offsets[1];
                }
            } else {
                if (CombatMove_CheckLineOfFirePosition(pObj, &offsets[1], pCharacter->pCombatTarget)) {
                    pPos = &offsets[1];
                } else {
                    pPos = &offsets[0];
                }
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

    return bAvoidFriendlyFire;
}

/*
================
Master_AvoidFriendlyFireExec

Fights on when it has arrived or when nobody is in the way any more
================
*/
static s32 Master_AvoidFriendlyFireExec(sObjGame *pObj)
{
    sObjCharacter *pCharacter = ((sObjInteractive *) pObj->pInfo)->pInfo;
    sObjCharacterNPC *pCharacterNPC = pCharacter->pInfo;

    AgentUtil_CharacterSetMessage(pObj, "AvoidFreindlyFire");

    if (pCharacterNPC->plan.iNumActions == 0) {
        ObjCharacterNPC_ChangeLevel(pObj, &gMasterCombatRules, MASTER_ACTION_COMBAT);
    }

    if (!CombatMove_CheckLineOfFire(pObj, pCharacter->pCombatTarget) && pCharacterNPC->target.bEnemySpotted) {
        ObjCharacterNPC_ChangeLevel(pObj, &gMasterCombatRules, MASTER_ACTION_COMBAT);
    }

    return 0;
}

/*
================
Master_AvoidFriendlyFireExit
================
*/
static s32 Master_AvoidFriendlyFireExit(sObjGame *pObj)
{
    sObjCharacterNPC *pCharacterNPC = ((sObjCharacter *) ((sObjInteractive *) pObj->pInfo)->pInfo)->pInfo;
    BOOL bAvoidFriendlyFire = pCharacterNPC->iSquadMessage != MASTER_ACTION_AVOID_FRIENDLY_FIRE;

    if (bAvoidFriendlyFire) {
        ObjCharacterNPC_StopMoving(pObj);
    }

    return bAvoidFriendlyFire;
}

/*
================
Master_3HitComboEntry

Plans the blow, with a small jump in front of it that brings the character to the right distance from the head of the target
================
*/
static s32 Master_3HitComboEntry(sObjGame *pObj)
{
    sObjCharacter *pCharacter = ((sObjInteractive *) pObj->pInfo)->pInfo;
    sObjCharacterNPC *pCharacterNPC = pCharacter->pInfo;
    BOOL b3HitCombo = pCharacterNPC->iSquadMessage == MASTER_ACTION_3HIT_COMBO;

    if (b3HitCombo) {
        f32 fDistance; // our name

        {
            sObjCharacter *pTarget = ((sObjInteractive *) pCharacter->pCombatTarget->pInfo)->pInfo;
            sVec3 *pTargetHeadPos = pTarget->apvJointPos[CHARACTER_LIMB_HEAD];
            sVec3 *pHeadPos = pCharacter->apvJointPos[CHARACTER_LIMB_HEAD];
            sVec3 diff;

            Vec3_Sub(&diff, pHeadPos, pTargetHeadPos);
            fDistance = Vec3_LenAcc(&diff);
        }

        if (fDistance > 140.0f || fDistance < 120.0f) {
            s32 iAgentPos = ObjActive_GetTablePosition(pObj);
            s32 iTargetPos = ObjActive_GetTablePosition(pCharacter->pCombatTarget); // our name
            PtrObjActiveObjTable pTableInfo = ObjActive_GetObjInfo(iAgentPos, iTargetPos);
            sVec3 offset = { 0.0f, 0.0f, 0.0f };

            Vec3_Copy(&offset, &pTableInfo->dirNormal);
            Vec3_Scale(&offset, 140.0f - fDistance);
            offset.y = 0.25f;

            PlanAction_AddArgVector(pObj, &gJumpTo, &offset);
        }

        PlanAction_AddArgValue(pObj, &gAttackAnim, NPCACTIONS_ATK_BASIC1);
    }

    return b3HitCombo;
}

/*
================
Master_3HitComboExec

Fights on when the blow is over or the target too far away
================
*/
static s32 Master_3HitComboExec(sObjGame *pObj)
{
    sObjCharacter *pCharacter = ((sObjInteractive *) pObj->pInfo)->pInfo;
    sObjCharacterNPC *pCharacterNPC = pCharacter->pInfo;

    AgentUtil_CharacterSetMessage(pObj, "3 hit combo");

    if (pCharacterNPC->plan.iNumActions == 0) {
        ObjCharacterNPC_ChangeLevel(pObj, &gMasterCombatRules, MASTER_ACTION_COMBAT);
    }

    if (pCharacterNPC->target.fDistance > 340.0f) {
        ObjCharacterNPC_ChangeLevel(pObj, &gMasterCombatRules, MASTER_ACTION_COMBAT);
    }

    return 0;
}

/*
================
Master_3HitComboExit
================
*/
static s32 Master_3HitComboExit(sObjGame *pObj)
{
    sObjCharacterNPC *pCharacterNPC = ((sObjCharacter *) ((sObjInteractive *) pObj->pInfo)->pInfo)->pInfo;
    BOOL b3HitCombo = pCharacterNPC->iSquadMessage == MASTER_ACTION_3HIT_COMBO; // our name

    return !b3HitCombo;
}

/*
================
Master_PowerMoveEntry
================
*/
static s32 Master_PowerMoveEntry(sObjGame *pObj)
{
    sObjCharacter *pCharacter = ((sObjInteractive *) pObj->pInfo)->pInfo;
    sObjCharacterNPC *pCharacterNPC = pCharacter->pInfo;
    BOOL bPowerMove = pCharacterNPC->iSquadMessage == MASTER_ACTION_POWERMOVE;

    if (bPowerMove) {
        f32 fDistance; // our name

        {
            sObjCharacter *pTarget = ((sObjInteractive *) pCharacter->pCombatTarget->pInfo)->pInfo;
            sVec3 *pTargetHeadPos = pTarget->apvJointPos[CHARACTER_LIMB_HEAD];
            sVec3 *pHeadPos = pCharacter->apvJointPos[CHARACTER_LIMB_HEAD];
            sVec3 diff;

            Vec3_Sub(&diff, pHeadPos, pTargetHeadPos);
            fDistance = Vec3_LenAcc(&diff);
        }

        if (fDistance > 140.0f || fDistance < 120.0f) {
            s32 iAgentPos = ObjActive_GetTablePosition(pObj);
            s32 iTargetPos = ObjActive_GetTablePosition(pCharacter->pCombatTarget); // our name
            PtrObjActiveObjTable pTableInfo = ObjActive_GetObjInfo(iAgentPos, iTargetPos);
            sVec3 offset = { 0.0f, 0.0f, 0.0f };

            Vec3_Copy(&offset, &pTableInfo->dirNormal);
            Vec3_Scale(&offset, 140.0f - fDistance);
            offset.y = 0.25f;

            PlanAction_AddArgVector(pObj, &gJumpTo, &offset);
        }

        PlanAction_AddArgValue(pObj, &gAttackAnim, NPCACTIONS_ATK_POWERFUL);
    }

    return bPowerMove;
}

/*
================
Master_PowerMoveExec
================
*/
static s32 Master_PowerMoveExec(sObjGame *pObj)
{
    sObjCharacter *pCharacter = ((sObjInteractive *) pObj->pInfo)->pInfo;
    sObjCharacterNPC *pCharacterNPC = pCharacter->pInfo;

    AgentUtil_CharacterSetMessage(pObj, "powermove");

    if (pCharacterNPC->plan.iNumActions == 0) {
        ObjCharacterNPC_ChangeLevel(pObj, &gMasterCombatRules, MASTER_ACTION_COMBAT);
    }

    if (pCharacterNPC->target.fDistance > 340.0f) {
        ObjCharacterNPC_ChangeLevel(pObj, &gMasterCombatRules, MASTER_ACTION_COMBAT);
    }

    return 0;
}

/*
================
Master_PowerMoveExit
================
*/
static s32 Master_PowerMoveExit(sObjGame *pObj)
{
    sObjCharacterNPC *pCharacterNPC = ((sObjCharacter *) ((sObjInteractive *) pObj->pInfo)->pInfo)->pInfo;
    BOOL bPowerMove = pCharacterNPC->iSquadMessage == MASTER_ACTION_POWERMOVE; // our name

    return !bPowerMove;
}

/*
================
Master_JumpKickEntry
================
*/
static s32 Master_JumpKickEntry(sObjGame *pObj)
{
    sObjCharacter *pCharacter = ((sObjInteractive *) pObj->pInfo)->pInfo;
    sObjCharacterNPC *pCharacterNPC = pCharacter->pInfo;
    BOOL bJumpKick = pCharacterNPC->iSquadMessage == MASTER_ACTION_JUMP_KICK;

    if (bJumpKick) {
        f32 fDistance; // our name

        {
            sObjCharacter *pTarget = ((sObjInteractive *) pCharacter->pCombatTarget->pInfo)->pInfo;
            sVec3 *pTargetHeadPos = pTarget->apvJointPos[CHARACTER_LIMB_HEAD];
            sVec3 *pHeadPos = pCharacter->apvJointPos[CHARACTER_LIMB_HEAD];
            sVec3 diff;

            Vec3_Sub(&diff, pHeadPos, pTargetHeadPos);
            fDistance = Vec3_LenAcc(&diff);
        }

        if (fDistance > 200.0f || fDistance < 180.0f) {
            s32 iAgentPos = ObjActive_GetTablePosition(pObj);
            s32 iTargetPos = ObjActive_GetTablePosition(pCharacter->pCombatTarget); // our name
            PtrObjActiveObjTable pTableInfo = ObjActive_GetObjInfo(iAgentPos, iTargetPos);
            sVec3 offset = { 0.0f, 0.0f, 0.0f };

            Vec3_Copy(&offset, &pTableInfo->dirNormal);
            Vec3_Scale(&offset, 200.0f - fDistance);
            offset.y = 0.25f;

            PlanAction_AddArgVector(pObj, &gJumpTo, &offset);
        }

        PlanAction_AddArgValue(pObj, &gAttackAnim, NPCACTIONS_ATK_FAR);
    }

    return bJumpKick;
}

/*
================
Master_JumpKickExec
================
*/
static s32 Master_JumpKickExec(sObjGame *pObj)
{
    sObjCharacter *pCharacter = ((sObjInteractive *) pObj->pInfo)->pInfo;
    sObjCharacterNPC *pCharacterNPC = pCharacter->pInfo;

    AgentUtil_CharacterSetMessage(pObj, "jump kick");

    if (pCharacterNPC->plan.iNumActions == 0) {
        ObjCharacterNPC_ChangeLevel(pObj, &gMasterCombatRules, MASTER_ACTION_COMBAT);
    }

    if (pCharacterNPC->target.fDistance > 400.0f) {
        ObjCharacterNPC_ChangeLevel(pObj, &gMasterCombatRules, MASTER_ACTION_COMBAT);
    }

    return 0;
}

/*
================
Master_JumpKickExit
================
*/
static s32 Master_JumpKickExit(sObjGame *pObj)
{
    sObjCharacterNPC *pCharacterNPC = ((sObjCharacter *) ((sObjInteractive *) pObj->pInfo)->pInfo)->pInfo;
    BOOL bJumpKick = pCharacterNPC->iSquadMessage == MASTER_ACTION_JUMP_KICK; // our name

    return !bJumpKick;
}

/*
================
Master_CombatRulesCheck

Tells whether iMessage is one of the actions of these rules. If not, it says so on the console, with pMessage for the place that asked
================
*/
static BOOL Master_CombatRulesCheck(s32 iMessage, char *pMessage, BOOL bSupressMessage)
{
    BOOL bReturn = iMessage >= MASTER_ACTION_COMBAT && iMessage <= MASTER_ACTION_ATTACK;

    if (!bReturn && !bSupressMessage) {
        printf("Master Combat Rule Check: called from %s\n", pMessage);
        printf("%s in Master Combat Rule Check\n\n", Master_GetAction(iMessage));
    }

    return bReturn;
}

/*
================
Master_MovementRulesCheck

Tells whether iMessage is one of the actions of these rules. If not, it says so on the console, with pMessage for the place that asked
================
*/
static BOOL Master_MovementRulesCheck(s32 iMessage, char *pMessage, BOOL bSupressMessage)
{
    BOOL bReturn = iMessage >= MASTER_ACTION_MOVE_TO_ATTACK && iMessage <= MASTER_ACTION_MOVE_TO_FIRING_POS;

    if (!bReturn && !bSupressMessage) {
        printf("Master Movement Rule Check: called from %s\n", pMessage);
        printf("%s in Master Movement Rule Check\n\n", Master_GetAction(iMessage));
    }

    return bReturn;
}

/*
================
Master_RangedWeaponRulesCheck

Tells whether iMessage is one of the actions of these rules. If not, it says so on the console, with pMessage for the place that asked
================
*/
static BOOL Master_RangedWeaponRulesCheck(s32 iMessage, char *pMessage, BOOL bSupressMessage)
{
    BOOL bReturn = iMessage >= MASTER_ACTION_USE_RANGED_WEAPON && iMessage <= MASTER_ACTION_AVOID_FRIENDLY_FIRE;

    if (!bReturn && !bSupressMessage) {
        printf("Master Ranged Weapon Rule Check: called from %s\n", pMessage);
        printf("%s in Master Ranged Weapon Rule Check\n\n", Master_GetAction(iMessage));
    }

    return bReturn;
}

/*
================
Master_CombatMoveRulesCheck

Tells whether iMessage is one of the actions of these rules. If not, it says so on the console, with pMessage for the place that asked
================
*/
static BOOL Master_CombatMoveRulesCheck(s32 iMessage, char *pMessage, BOOL bSupressMessage)
{
    BOOL bReturn = iMessage >= MASTER_ACTION_3HIT_COMBO && iMessage <= MASTER_ACTION_JUMP_KICK;

    if (!bReturn && !bSupressMessage) {
        printf("Master Combat Move Rule Check: called from %s\n", pMessage);
        printf("%s in Master Combat Move Rule Check\n\n", Master_GetAction(iMessage));
    }

    return bReturn;
}
