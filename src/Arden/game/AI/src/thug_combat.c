// thug_combat.c -- the rules of a fight: get at the enemy, shoot or strike, and keep out of the way of the others

#include "common.h"
#include "Core/game/maths/inc/ps2_vecmat.h"
#include "Arden/game/GameObj/inc/obj_rangedweapon.h"
#include "Arden/game/GameObj/inc/obj_object.h"
#include "Arden/game/GameObj/inc/obj_game.h"
#include "Arden/game/GameObj/inc/obj_objecthandweapon.h"
#include "Core/game/maths/inc/maths.h"

static s32 Thug_LegItEntry(sObjGame *pObj);
static s32 Thug_LegItExec(sObjGame *pObj);
static s32 Thug_LegItExit(sObjGame *pObj);
static s32 Thug_CombatEntry(sObjGame *pObj);
static s32 Thug_CombatExec(sObjGame *pObj);
static s32 Thug_CombatExit(sObjGame *pObj);
static s32 Thug_AttackEntry(sObjGame *pObj);
static s32 Thug_AttackExec(sObjGame *pObj);
static s32 Thug_AttackExit(sObjGame *pObj);
static s32 Thug_MoveToAttackEntry(sObjGame *pObj);
static s32 Thug_MoveToAttackExec(sObjGame *pObj);
static s32 Thug_MoveToAttackExit(sObjGame *pObj);
static s32 Thug_MoveToMeleePosEntry(sObjGame *pObj);
static s32 Thug_MoveToMeleePosExec(sObjGame *pObj);
static s32 Thug_MoveToMeleePosExit(sObjGame *pObj);
static s32 Thug_MoveToWeaponPosEntry(sObjGame *pObj);
static s32 Thug_MoveToWeaponPosExec(sObjGame *pObj);
static s32 Thug_MoveToWeaponPosExit(sObjGame *pObj);
static s32 Thug_MoveToFiringPosEntry(sObjGame *pObj);
static s32 Thug_MoveToFiringPosExec(sObjGame *pObj);
static s32 Thug_MoveToFiringPosExit(sObjGame *pObj);
static s32 Thug_UseRangedWeaponEntry(sObjGame *pObj);
static s32 Thug_UseRangedWeaponExec(sObjGame *pObj);
static s32 Thug_UseRangedWeaponExit(sObjGame *pObj);
static s32 Thug_AvoidFriendlyFireEntry(sObjGame *pObj);
static s32 Thug_AvoidFriendlyFireExec(sObjGame *pObj);
static s32 Thug_AvoidFriendlyFireExit(sObjGame *pObj);
static s32 Thug_JabEntry(sObjGame *pObj);
static s32 Thug_JabExec(sObjGame *pObj);
static s32 Thug_JabExit(sObjGame *pObj);
static s32 Thug_HookEntry(sObjGame *pObj);
static s32 Thug_HookExec(sObjGame *pObj);
static s32 Thug_HookExit(sObjGame *pObj);
static s32 Thug_KickEntry(sObjGame *pObj);
static s32 Thug_KickExec(sObjGame *pObj);
static s32 Thug_KickExit(sObjGame *pObj);
static s32 Thug_JumpKickEntry(sObjGame *pObj);
static s32 Thug_JumpKickExec(sObjGame *pObj);
static s32 Thug_JumpKickExit(sObjGame *pObj);
static s32 Thug_Baton2HitEntry(sObjGame *pObj);
static s32 Thug_Baton2HitExec(sObjGame *pObj);
static s32 Thug_Baton2HitExit(sObjGame *pObj);
static s32 Thug_BatonAttack1Entry(sObjGame *pObj);
static s32 Thug_BatonAttack1Exec(sObjGame *pObj);
static s32 Thug_BatonAttack1Exit(sObjGame *pObj);
static s32 Thug_BatonAttack2Entry(sObjGame *pObj);
static s32 Thug_BatonAttack2Exec(sObjGame *pObj);
static s32 Thug_BatonAttack2Exit(sObjGame *pObj);
static BOOL Thug_CombatRulesCheck(s32 iMessage, char *pMessage, BOOL bSupressMessage);
static BOOL Thug_MovementRulesCheck(s32 iMessage, char *pMessage, BOOL bSupressMessage);
static BOOL Thug_RangedWeaponRulesCheck(s32 iMessage, char *pMessage, BOOL bSupressMessage);
static BOOL Thug_CombatMoveRulesCheck(s32 iMessage, char *pMessage, BOOL bSupressMessage);

static sRuleElement gCombatRules[] = {
    { "leg it", Thug_LegItEntry, Thug_LegItExec, Thug_LegItExit },
    { "combat", Thug_CombatEntry, Thug_CombatExec, Thug_CombatExit },
    { "attack", Thug_AttackEntry, Thug_AttackExec, Thug_AttackExit }
};
static sRuleElement gMovementRules[] = {
    { "move to attack", Thug_MoveToAttackEntry, Thug_MoveToAttackExec, Thug_MoveToAttackExit },
    { "move to melee pos", Thug_MoveToMeleePosEntry, Thug_MoveToMeleePosExec, Thug_MoveToMeleePosExit },
    { "move to weapon pos", Thug_MoveToWeaponPosEntry, Thug_MoveToWeaponPosExec, Thug_MoveToWeaponPosExit },
    { "move to ranged pos", Thug_MoveToFiringPosEntry, Thug_MoveToFiringPosExec, Thug_MoveToFiringPosExit }
};
static sRuleElement gRangedWeaponRules[] = {
    { "use ranged weapon", Thug_UseRangedWeaponEntry, Thug_UseRangedWeaponExec, Thug_UseRangedWeaponExit },
    {
        "avoid friendly fire", Thug_AvoidFriendlyFireEntry, Thug_AvoidFriendlyFireExec, Thug_AvoidFriendlyFireExit
    }
};
static sRuleElement gCombatMoveRules[] = {
    { "jab", Thug_JabEntry, Thug_JabExec, Thug_JabExit },
    { "hook", Thug_HookEntry, Thug_HookExec, Thug_HookExit },
    { "kick", Thug_KickEntry, Thug_KickExec, Thug_KickExit },
    { "jump kick", Thug_JumpKickEntry, Thug_JumpKickExec, Thug_JumpKickExit },
    { "baton 2 hit", Thug_Baton2HitEntry, Thug_Baton2HitExec, Thug_Baton2HitExit },
    { "baton attack1", Thug_BatonAttack1Entry, Thug_BatonAttack1Exec, Thug_BatonAttack1Exit },
    { "baton attack2", Thug_BatonAttack2Entry, Thug_BatonAttack2Exec, Thug_BatonAttack2Exit }
};
sRuleSystem gThugCombatRules = { "thug combat rules", gCombatRules, 3, Thug_CombatRulesCheck };
sRuleSystem gThugMovementRules = { "thug movement rules", gMovementRules, 4, Thug_MovementRulesCheck };
sRuleSystem gThugRangedWeaponRules = { "thug ranged weapon rules", gRangedWeaponRules, 2, Thug_RangedWeaponRulesCheck };
sRuleSystem gThugCombatMoveRules = { "thug combat move rules", gCombatMoveRules, 7, Thug_CombatMoveRulesCheck };

/*
================
Thug_LegItEntry
================
*/
static s32 Thug_LegItEntry(sObjGame *pObj)
{
    sObjCharacterNPC *pCharacterNPC = ((sObjCharacter *) ((sObjInteractive *) pObj->pInfo)->pInfo)->pInfo;
    BOOL bLegIt = pCharacterNPC->iSquadMessage == THUG_ACTION_LEG_IT;

    if (bLegIt) {
        pCharacterNPC->plan.iCurrentAction = 0;
        pCharacterNPC->plan.iNumActions = 0;

        ObjCharacterNPC_StopMoving(pObj);
    }

    return bLegIt;
}

/*
================
Thug_LegItExec

Not written: a character that is to run away does nothing
================
*/
static s32 Thug_LegItExec(sObjGame *pObj)
{
    AgentUtil_CharacterSetMessage(pObj, "thug leg it");

    return 0;
}

/*
================
Thug_LegItExit
================
*/
static s32 Thug_LegItExit(sObjGame *pObj)
{
    sObjCharacterNPC *pCharacterNPC = ((sObjCharacter *) ((sObjInteractive *) pObj->pInfo)->pInfo)->pInfo;
    BOOL bLegIt = pCharacterNPC->iSquadMessage == THUG_ACTION_LEG_IT; // our name

    return !bLegIt;
}

/*
================
Thug_CombatEntry
================
*/
static s32 Thug_CombatEntry(sObjGame *pObj)
{
    sObjCharacterNPC *pCharacterNPC = ((sObjCharacter *) ((sObjInteractive *) pObj->pInfo)->pInfo)->pInfo;
    BOOL bCombat = pCharacterNPC->iSquadMessage == THUG_ACTION_COMBAT;

    if (bCombat) {
        pCharacterNPC->plan.iCurrentAction = 0;
        pCharacterNPC->plan.iNumActions = 0;

        ObjCharacterNPC_StopMoving(pObj);
    }

    return bCombat;
}

/*
================
Thug_CombatExec

Decides what to do next. With a gun it shoots if it sees its target within range; without one it strikes when it is near enough.
Otherwise it goes closer. It gives up a target that it can't get to
================
*/
static s32 Thug_CombatExec(sObjGame *pObj)
{
    sObjCharacter *pCharacter = ((sObjInteractive *) pObj->pInfo)->pInfo;
    sObjCharacterNPC *pCharacterNPC = pCharacter->pInfo;
    f32 kOuterRadius = pCharacter->colData.vColVol.x * 7.0f;
    f32 fWeaponRange = 0.0f;
    BOOL bIsGun; // our name
    BOOL bIsArmed = pCharacter->pLeftHandObj || pCharacter->pRightHandObj;

    AgentUtil_CharacterSetMessage(pObj, "Combat");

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
            ObjCharacterNPC_ChangeLevel(pObj, &gThugRangedWeaponRules, THUG_ACTION_USE_RANGED_WEAPON);
        } else {
            ObjCharacterNPC_ChangeLevel(pObj, &gThugMovementRules, THUG_ACTION_MOVE_TO_ATTACK);
        }
    } else {
        if (pCharacterNPC->target.fDistance > kOuterRadius) {
            ObjCharacterNPC_ChangeLevel(pObj, &gThugMovementRules, THUG_ACTION_MOVE_TO_ATTACK);
        } else {
            ObjCharacterNPC_ChangeLevel(pObj, &gThugCombatRules, THUG_ACTION_ATTACK);
        }
    }

    if (!ObjCharacterNPC_TargetInSearchSpace(pObj)) {
        ObjCharacterNPC_ChangeLevel(pObj, ObjCharacterNPC_GetBaseRuleSystem(pObj), pCharacterNPC->eBaseAction);
    }

    return 0;
}

/*
================
Thug_CombatExit
================
*/
static s32 Thug_CombatExit(sObjGame *pObj)
{
    sObjCharacterNPC *pCharacterNPC = ((sObjCharacter *) ((sObjInteractive *) pObj->pInfo)->pInfo)->pInfo;
    BOOL bCombat = pCharacterNPC->iSquadMessage == THUG_ACTION_COMBAT; // our name

    return !bCombat;
}

/*
================
Thug_AttackEntry

Plans one attack, with a baton if it holds one
================
*/
static s32 Thug_AttackEntry(sObjGame *pObj)
{
    sObjCharacter *pCharacter = ((sObjInteractive *) pObj->pInfo)->pInfo;
    sObjCharacterNPC *pCharacterNPC = pCharacter->pInfo;
    BOOL bAttack = pCharacterNPC->iSquadMessage == THUG_ACTION_ATTACK;

    if (bAttack) {
        sObjCharacter *pCombatTarget = ((sObjInteractive *) pCharacter->pCombatTarget->pInfo)->pInfo;
        BOOL bIsArmed = pCharacter->pLeftHandObj || pCharacter->pRightHandObj;
        BOOL bMeleeWeapon = FALSE;

        if (!pCombatTarget->bUnconscious && !pCombatTarget->bDead) {
            if (bIsArmed) {
                sObjGame *pWeapon = pCharacter->pLeftHandObj ? pCharacter->pLeftHandObj : pCharacter->pRightHandObj;

                bMeleeWeapon = Obj_IsHandWeapon(pWeapon);
            }

            if (!bMeleeWeapon) {
                Thug_CreateStandardCombatPlan(pObj, 1);
            } else {
                Thug_CreateBatonCombatPlan(pObj, 1);
            }
        }
    }

    return bAttack;
}

/*
================
Thug_AttackExec

Fights on when the target is down. The blow that Thug_AttackEntry chose has rules of its own, so this runs only when there was none
================
*/
static s32 Thug_AttackExec(sObjGame *pObj)
{
    sObjCharacter *pCharacter = ((sObjInteractive *) pObj->pInfo)->pInfo;
    sObjCharacter *pCombatTarget = ((sObjInteractive *) pCharacter->pCombatTarget->pInfo)->pInfo;
    sObjCharacterNPC *pCharacterNPC = pCharacter->pInfo;

    AgentUtil_CharacterSetMessage(pObj, "Combat");

    if (!ObjCharacterNPC_TargetInSearchSpace(pObj)) {
        ObjCharacterNPC_ChangeLevel(pObj, ObjCharacterNPC_GetBaseRuleSystem(pObj), pCharacterNPC->eBaseAction);
    }

    if (pCharacterNPC->plan.iNumActions == 0 && (pCombatTarget->bUnconscious || pCombatTarget->bDead)) {
        ObjCharacterNPC_ChangeLevel(pObj, &gThugCombatRules, THUG_ACTION_COMBAT);
    }

    return 0;
}

/*
================
Thug_AttackExit
================
*/
static s32 Thug_AttackExit(sObjGame *pObj)
{
    sObjCharacterNPC *pCharacterNPC = ((sObjCharacter *) ((sObjInteractive *) pObj->pInfo)->pInfo)->pInfo;
    BOOL bAttack = pCharacterNPC->iSquadMessage == THUG_ACTION_ATTACK; // our name

    return !bAttack;
}

/*
================
Thug_MoveToAttackEntry
================
*/
static s32 Thug_MoveToAttackEntry(sObjGame *pObj)
{
    sObjCharacterNPC *pCharacter = ((sObjCharacter *) ((sObjInteractive *) pObj->pInfo)->pInfo)->pInfo;
    BOOL bMoveToAttack = pCharacter->iSquadMessage == THUG_ACTION_MOVE_TO_ATTACK; // our name

    return bMoveToAttack;
}

/*
================
Thug_MoveToAttackExec

Decides where to go: into the range of its gun, or up to the target
================
*/
static s32 Thug_MoveToAttackExec(sObjGame *pObj)
{
    sObjCharacter *pCharacter = ((sObjInteractive *) pObj->pInfo)->pInfo;
    BOOL bIsArmed = pCharacter->pLeftHandObj || pCharacter->pRightHandObj;
    BOOL bIsGun; // our name

    AgentUtil_CharacterSetMessage(pObj, "MoveToAttack");

    if (bIsArmed) {
        sObjGame *pWeapon = pCharacter->pLeftHandObj ? pCharacter->pLeftHandObj : pCharacter->pRightHandObj;

        bIsGun = ObjRangedWeapon_IsRangedWeapon(pWeapon);
    }

    if (bIsArmed && bIsGun) {
        ObjCharacterNPC_ChangeLevel(pObj, &gThugMovementRules, THUG_ACTION_MOVE_TO_WEAPON_POS);
    } else {
        ObjCharacterNPC_ChangeLevel(pObj, &gThugMovementRules, THUG_ACTION_MOVE_TO_MELEE_POS);
    }

    return 0;
}

/*
================
Thug_MoveToAttackExit
================
*/
static s32 Thug_MoveToAttackExit(sObjGame *pObj)
{
    sObjCharacterNPC *pCharacter = ((sObjCharacter *) ((sObjInteractive *) pObj->pInfo)->pInfo)->pInfo;
    BOOL bMoveToAttack = pCharacter->iSquadMessage == THUG_ACTION_MOVE_TO_ATTACK; // our name

    return !bMoveToAttack;
}

/*
================
Thug_MoveToMeleePosEntry

Runs to the target
================
*/
static s32 Thug_MoveToMeleePosEntry(sObjGame *pObj)
{
    sObjCharacter *pCharacter = ((sObjInteractive *) pObj->pInfo)->pInfo;
    sObjCharacterNPC *pCharacterNPC = pCharacter->pInfo;
    BOOL bAttackPos = pCharacterNPC->iSquadMessage == THUG_ACTION_MOVE_TO_MELEE_POS;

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
Thug_MoveToMeleePosExec

Fights on when it has arrived or come close enough
================
*/
static s32 Thug_MoveToMeleePosExec(sObjGame *pObj)
{
    sObjCharacter *pCharacter = ((sObjInteractive *) pObj->pInfo)->pInfo;
    sObjCharacterNPC *pCharacterNPC = pCharacter->pInfo;
    f32 kOuterRadius = pCharacter->colData.vColVol.x * 7.0f;
    BOOL bCombat;

    AgentUtil_CharacterSetMessage(pObj, "MoveToMeleePos");

    bCombat = pCharacterNPC->plan.iNumActions == 0;
    bCombat = bCombat || pCharacterNPC->target.fDistance < kOuterRadius;

    if (bCombat) {
        ObjCharacterNPC_ChangeLevel(pObj, &gThugCombatRules, THUG_ACTION_COMBAT);
    }

    if (!ObjCharacterNPC_TargetInSearchSpace(pObj)) {
        ObjCharacterNPC_ChangeLevel(pObj, ObjCharacterNPC_GetBaseRuleSystem(pObj), pCharacterNPC->eBaseAction);
    }

    return 0;
}

/*
================
Thug_MoveToMeleePosExit
================
*/
static s32 Thug_MoveToMeleePosExit(sObjGame *pObj)
{
    sObjCharacterNPC *pCharacter = ((sObjCharacter *) ((sObjInteractive *) pObj->pInfo)->pInfo)->pInfo;
    BOOL bAttackPos = pCharacter->iSquadMessage != THUG_ACTION_MOVE_TO_MELEE_POS;

    if (bAttackPos) {
        ObjCharacterNPC_StopMoving(pObj);
    }

    return bAttackPos;
}

/*
================
Thug_MoveToWeaponPosEntry

Runs to the target, and waits there for a second
================
*/
static s32 Thug_MoveToWeaponPosEntry(sObjGame *pObj)
{
    sObjCharacter *pCharacter = ((sObjInteractive *) pObj->pInfo)->pInfo;
    sObjCharacterNPC *pCharacterNPC = pCharacter->pInfo;
    BOOL bRangedWeaponPos = pCharacterNPC->iSquadMessage == THUG_ACTION_MOVE_TO_WEAPON_POS;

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
Thug_MoveToWeaponPosExec

Looks for a good place to shoot from as soon as the target is within one and a half times the range of the gun
================
*/
static s32 Thug_MoveToWeaponPosExec(sObjGame *pObj)
{
    sObjCharacter *pCharacter = ((sObjInteractive *) pObj->pInfo)->pInfo;
    sObjCharacterNPC *pCharacterNPC = pCharacter->pInfo;
    sObjGame *pHandObject;
    sObjRangedWeapon *pRangedWeapon;
    f32 fInsideDistance; // our name

    AgentUtil_CharacterSetMessage(pObj, "MoveToWeaponPos");

    if (pCharacterNPC->plan.iNumActions == 0) {
        ObjCharacterNPC_ChangeLevel(pObj, &gThugCombatRules, THUG_ACTION_COMBAT);
    }

    pHandObject = pCharacter->pLeftHandObj ? pCharacter->pLeftHandObj : pCharacter->pRightHandObj;
    pRangedWeapon = ((sObjObject *) ((sObjInteractive *) pHandObject->pInfo)->pInfo)->pInfo;
    fInsideDistance = pRangedWeapon->fRange * 1.5;

    if (pCharacterNPC->target.fDistance < fInsideDistance) {
        ObjCharacterNPC_ChangeLevel(pObj, &gThugMovementRules, THUG_ACTION_MOVE_TO_FIRING_POS);
    }

    if (!ObjCharacterNPC_TargetInSearchSpace(pObj)) {
        ObjCharacterNPC_ChangeLevel(pObj, ObjCharacterNPC_GetBaseRuleSystem(pObj), pCharacterNPC->eBaseAction);
    }

    return 0;
}

/*
================
Thug_MoveToWeaponPosExit
================
*/
static s32 Thug_MoveToWeaponPosExit(sObjGame *pObj)
{
    sObjCharacterNPC *pCharacter = ((sObjCharacter *) ((sObjInteractive *) pObj->pInfo)->pInfo)->pInfo;
    BOOL bRangedWeaponPos = pCharacter->iSquadMessage != THUG_ACTION_MOVE_TO_WEAPON_POS;

    if (bRangedWeaponPos) {
        ObjCharacterNPC_StopMoving(pObj);
    }

    return bRangedWeaponPos;
}

/*
================
Thug_MoveToFiringPosEntry

Walks to the target if it sees it. If not, it walks to one of the places around the waypoint nearest to the target from where
the gun just reaches it, the one that is nearest to itself
================
*/
static s32 Thug_MoveToFiringPosEntry(sObjGame *pObj)
{
    sObjCharacter *pCharacter = ((sObjInteractive *) pObj->pInfo)->pInfo;
    sObjCharacterNPC *pCharacterNPC = pCharacter->pInfo;
    BOOL bUseRangedWeaponPos = pCharacterNPC->iSquadMessage == THUG_ACTION_MOVE_TO_FIRING_POS;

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
Thug_MoveToFiringPosExec

Fights on when the target runs away, when it has arrived, or when it can shoot
================
*/
static s32 Thug_MoveToFiringPosExec(sObjGame *pObj)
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
        ObjCharacterNPC_ChangeLevel(pObj, &gThugCombatRules, THUG_ACTION_COMBAT);
    }

    if (pCharacterNPC->plan.iNumActions == 0) {
        ObjCharacterNPC_ChangeLevel(pObj, &gThugCombatRules, THUG_ACTION_COMBAT);
    }

    if (pCharacterNPC->target.fDistance < pWeapon->fRange && pCharacterNPC->target.bEnemySpotted) {
        ObjCharacterNPC_ChangeLevel(pObj, &gThugCombatRules, THUG_ACTION_COMBAT);
    }

    if (!ObjCharacterNPC_TargetInSearchSpace(pObj)) {
        ObjCharacterNPC_ChangeLevel(pObj, ObjCharacterNPC_GetBaseRuleSystem(pObj), pCharacterNPC->eBaseAction);
    }

    return 0;
}

/*
================
Thug_MoveToFiringPosExit
================
*/
static s32 Thug_MoveToFiringPosExit(sObjGame *pObj)
{
    sObjCharacterNPC *pCharacterNPC = ((sObjCharacter *) ((sObjInteractive *) pObj->pInfo)->pInfo)->pInfo;
    BOOL bUseRangedWeaponPos = pCharacterNPC->iSquadMessage != THUG_ACTION_MOVE_TO_FIRING_POS;

    if (bUseRangedWeaponPos) {
        ObjCharacterNPC_StopMoving(pObj);
    }

    return bUseRangedWeaponPos;
}

/*
================
Thug_UseRangedWeaponEntry

Plans one shot with the gun in its left or right hand, and a second of rest
================
*/
static s32 Thug_UseRangedWeaponEntry(sObjGame *pObj)
{
    sObjCharacter *pCharacter = ((sObjInteractive *) pObj->pInfo)->pInfo;
    sObjCharacterNPC *pCharacterNPC = pCharacter->pInfo;
    sObjGame *pHandObj = NULL;
    BOOL bUseRangedWeapon = pCharacterNPC->iSquadMessage == THUG_ACTION_USE_RANGED_WEAPON;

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
Thug_UseRangedWeaponExec

Goes on when it has shot, when somebody else stands in the line of fire, or when it no longer sees the target
================
*/
static s32 Thug_UseRangedWeaponExec(sObjGame *pObj)
{
    sObjCharacter *pCharacter = ((sObjInteractive *) pObj->pInfo)->pInfo;
    sObjCharacterNPC *pCharacterNPC = pCharacter->pInfo;

    AgentUtil_CharacterSetMessage(pObj, "UseWeapon");

    if (pCharacterNPC->plan.iNumActions == 0) {
        ObjCharacterNPC_ChangeLevel(pObj, &gThugCombatRules, THUG_ACTION_ATTACK);
    }

    if (CombatMove_CheckLineOfFire(pObj, pCharacter->pCombatTarget)) {
        ObjCharacterNPC_ChangeLevel(pObj, &gThugRangedWeaponRules, THUG_ACTION_AVOID_FRIENDLY_FIRE);
    }

    if (!pCharacterNPC->target.bEnemySpotted) {
        ObjCharacterNPC_ChangeLevel(pObj, &gThugCombatRules, THUG_ACTION_COMBAT);
    }

    if (!ObjCharacterNPC_TargetInSearchSpace(pObj)) {
        ObjCharacterNPC_ChangeLevel(pObj, ObjCharacterNPC_GetBaseRuleSystem(pObj), pCharacterNPC->eBaseAction);
    }

    return 0;
}

/*
================
Thug_UseRangedWeaponExit
================
*/
static s32 Thug_UseRangedWeaponExit(sObjGame *pObj)
{
    sObjCharacterNPC *pCharacterNPC = ((sObjCharacter *) ((sObjInteractive *) pObj->pInfo)->pInfo)->pInfo;
    BOOL bUseRangedWeapon = pCharacterNPC->iSquadMessage == THUG_ACTION_USE_RANGED_WEAPON; // our name

    return !bUseRangedWeapon;
}

/*
================
Thug_AvoidFriendlyFireEntry

Walks to one side of the one that stands in its line of fire
================
*/
static s32 Thug_AvoidFriendlyFireEntry(sObjGame *pObj)
{
    sObjCharacter *pCharacter = ((sObjInteractive *) pObj->pInfo)->pInfo;
    sObjCharacterNPC *pCharacterNPC = pCharacter->pInfo;
    BOOL bAvoidFriendlyFire = pCharacterNPC->iSquadMessage == THUG_ACTION_AVOID_FRIENDLY_FIRE;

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
Thug_AvoidFriendlyFireExec

Fights on when it has arrived or when nobody is in the way any more
================
*/
static s32 Thug_AvoidFriendlyFireExec(sObjGame *pObj)
{
    sObjCharacter *pCharacter = ((sObjInteractive *) pObj->pInfo)->pInfo;
    sObjCharacterNPC *pCharacterNPC = pCharacter->pInfo;

    AgentUtil_CharacterSetMessage(pObj, "AvoidFreindlyFire");

    if (pCharacterNPC->plan.iNumActions == 0) {
        ObjCharacterNPC_ChangeLevel(pObj, &gThugCombatRules, THUG_ACTION_COMBAT);
    }

    if (!CombatMove_CheckLineOfFire(pObj, pCharacter->pCombatTarget) && pCharacterNPC->target.bEnemySpotted) {
        ObjCharacterNPC_ChangeLevel(pObj, &gThugCombatRules, THUG_ACTION_COMBAT);
    }

    return 0;
}

/*
================
Thug_AvoidFriendlyFireExit
================
*/
static s32 Thug_AvoidFriendlyFireExit(sObjGame *pObj)
{
    sObjCharacterNPC *pCharacterNPC = ((sObjCharacter *) ((sObjInteractive *) pObj->pInfo)->pInfo)->pInfo;
    BOOL bAvoidFriendlyFire = pCharacterNPC->iSquadMessage != THUG_ACTION_AVOID_FRIENDLY_FIRE;

    if (bAvoidFriendlyFire) {
        ObjCharacterNPC_StopMoving(pObj);
    }

    return bAvoidFriendlyFire;
}

/*
================
Thug_JabEntry

Plans the blow, with a small jump in front of it that brings the character to the right distance from the head of the target
================
*/
static s32 Thug_JabEntry(sObjGame *pObj)
{
    sObjCharacter *pCharacter = ((sObjInteractive *) pObj->pInfo)->pInfo;
    sObjCharacterNPC *pCharacterNPC = pCharacter->pInfo;
    BOOL bJab = pCharacterNPC->iSquadMessage == THUG_ACTION_JAB;

    if (bJab) {
        f32 fDistance; // our name

        {
            sObjCharacter *pTarget = ((sObjInteractive *) pCharacter->pCombatTarget->pInfo)->pInfo;
            sVec3 *pTargetHeadPos = pTarget->apvJointPos[CHARACTER_LIMB_HEAD];
            sVec3 *pHeadPos = pCharacter->apvJointPos[CHARACTER_LIMB_HEAD];
            sVec3 diff;

            Vec3_Sub(&diff, pHeadPos, pTargetHeadPos);
            fDistance = Vec3_LenAcc(&diff);
        }

        if (fDistance > 85.0f || fDistance < 75.0f) {
            s32 iAgentPos = ObjActive_GetTablePosition(pObj);
            s32 iTargetPos = ObjActive_GetTablePosition(pCharacter->pCombatTarget); // our name
            PtrObjActiveObjTable pTableInfo = ObjActive_GetObjInfo(iAgentPos, iTargetPos);
            sVec3 offset = { 0.0f, 0.0f, 0.0f };

            Vec3_Copy(&offset, &pTableInfo->dirNormal);
            Vec3_Scale(&offset, 85.0f - fDistance);
            offset.y = 0.25f;

            PlanAction_AddArgVector(pObj, &gJumpTo, &offset);
        }

        PlanAction_AddArgValue(pObj, &gAttackAnim, NPCACTIONS_ATK_BASIC1);
    }

    return bJab;
}

/*
================
Thug_JabExec

Fights on when the blow is over or the target too far away
================
*/
static s32 Thug_JabExec(sObjGame *pObj)
{
    sObjCharacter *pCharacter = ((sObjInteractive *) pObj->pInfo)->pInfo;
    sObjCharacterNPC *pCharacterNPC = pCharacter->pInfo;

    AgentUtil_CharacterSetMessage(pObj, "jab");

    if (pCharacterNPC->plan.iNumActions == 0) {
        ObjCharacterNPC_ChangeLevel(pObj, &gThugCombatRules, THUG_ACTION_COMBAT);
    }

    if (pCharacterNPC->target.fDistance > 185.0f) {
        ObjCharacterNPC_ChangeLevel(pObj, &gThugCombatRules, THUG_ACTION_COMBAT);
    }

    return 0;
}

/*
================
Thug_JabExit
================
*/
static s32 Thug_JabExit(sObjGame *pObj)
{
    sObjCharacterNPC *pCharacterNPC = ((sObjCharacter *) ((sObjInteractive *) pObj->pInfo)->pInfo)->pInfo;
    BOOL bJab = pCharacterNPC->iSquadMessage == THUG_ACTION_JAB; // our name

    return !bJab;
}

/*
================
Thug_HookEntry
================
*/
static s32 Thug_HookEntry(sObjGame *pObj)
{
    sObjCharacter *pCharacter = ((sObjInteractive *) pObj->pInfo)->pInfo;
    sObjCharacterNPC *pCharacterNPC = pCharacter->pInfo;
    BOOL bHook = pCharacterNPC->iSquadMessage == THUG_ACTION_HOOK;

    if (bHook) {
        f32 fDistance; // our name

        {
            sObjCharacter *pTarget = ((sObjInteractive *) pCharacter->pCombatTarget->pInfo)->pInfo;
            sVec3 *pTargetHeadPos = pTarget->apvJointPos[CHARACTER_LIMB_HEAD];
            sVec3 *pHeadPos = pCharacter->apvJointPos[CHARACTER_LIMB_HEAD];
            sVec3 diff;

            Vec3_Sub(&diff, pHeadPos, pTargetHeadPos);
            fDistance = Vec3_LenAcc(&diff);
        }

        if (fDistance > 90.0f || fDistance < 80.0f) {
            s32 iAgentPos = ObjActive_GetTablePosition(pObj);
            s32 iTargetPos = ObjActive_GetTablePosition(pCharacter->pCombatTarget); // our name
            PtrObjActiveObjTable pTableInfo = ObjActive_GetObjInfo(iAgentPos, iTargetPos);
            sVec3 offset = { 0.0f, 0.0f, 0.0f };

            Vec3_Copy(&offset, &pTableInfo->dirNormal);
            Vec3_Scale(&offset, 90.0f - fDistance);
            offset.y = 0.25f;

            PlanAction_AddArgVector(pObj, &gJumpTo, &offset);
        }

        PlanAction_AddArgValue(pObj, &gAttackAnim, NPCACTIONS_ATK_POWERFUL);
    }

    return bHook;
}

/*
================
Thug_HookExec
================
*/
static s32 Thug_HookExec(sObjGame *pObj)
{
    sObjCharacter *pCharacter = ((sObjInteractive *) pObj->pInfo)->pInfo;
    sObjCharacterNPC *pCharacterNPC = pCharacter->pInfo;

    AgentUtil_CharacterSetMessage(pObj, "hook");

    if (pCharacterNPC->plan.iNumActions == 0) {
        ObjCharacterNPC_ChangeLevel(pObj, &gThugCombatRules, THUG_ACTION_COMBAT);
    }

    if (pCharacterNPC->target.fDistance > 190.0f) {
        ObjCharacterNPC_ChangeLevel(pObj, &gThugCombatRules, THUG_ACTION_COMBAT);
    }

    return 0;
}

/*
================
Thug_HookExit
================
*/
static s32 Thug_HookExit(sObjGame *pObj)
{
    sObjCharacterNPC *pCharacterNPC = ((sObjCharacter *) ((sObjInteractive *) pObj->pInfo)->pInfo)->pInfo;
    BOOL bHook = pCharacterNPC->iSquadMessage == THUG_ACTION_HOOK; // our name

    return !bHook;
}

/*
================
Thug_KickEntry
================
*/
static s32 Thug_KickEntry(sObjGame *pObj)
{
    sObjCharacter *pCharacter = ((sObjInteractive *) pObj->pInfo)->pInfo;
    sObjCharacterNPC *pCharacterNPC = pCharacter->pInfo;
    BOOL bKick = pCharacterNPC->iSquadMessage == THUG_ACTION_KICK;

    if (bKick) {
        f32 fDistance; // our name

        {
            sObjCharacter *pTarget = ((sObjInteractive *) pCharacter->pCombatTarget->pInfo)->pInfo;
            sVec3 *pTargetHeadPos = pTarget->apvJointPos[CHARACTER_LIMB_HEAD];
            sVec3 *pHeadPos = pCharacter->apvJointPos[CHARACTER_LIMB_HEAD];
            sVec3 diff;

            Vec3_Sub(&diff, pHeadPos, pTargetHeadPos);
            fDistance = Vec3_LenAcc(&diff);
        }

        if (fDistance > 120.0f || fDistance < 110.0f) {
            s32 iAgentPos = ObjActive_GetTablePosition(pObj);
            s32 iTargetPos = ObjActive_GetTablePosition(pCharacter->pCombatTarget); // our name
            PtrObjActiveObjTable pTableInfo = ObjActive_GetObjInfo(iAgentPos, iTargetPos);
            sVec3 offset = { 0.0f, 0.0f, 0.0f };

            Vec3_Copy(&offset, &pTableInfo->dirNormal);
            Vec3_Scale(&offset, 120.0f - fDistance);
            offset.y = 0.25f;

            PlanAction_AddArgVector(pObj, &gJumpTo, &offset);
        }

        PlanAction_AddArgValue(pObj, &gAttackAnim, NPCACTIONS_ATK_BASIC2);
    }

    return bKick;
}

/*
================
Thug_KickExec
================
*/
static s32 Thug_KickExec(sObjGame *pObj)
{
    sObjCharacter *pCharacter = ((sObjInteractive *) pObj->pInfo)->pInfo;
    sObjCharacterNPC *pCharacterNPC = pCharacter->pInfo;

    AgentUtil_CharacterSetMessage(pObj, "kick");

    if (pCharacterNPC->plan.iNumActions == 0) {
        ObjCharacterNPC_ChangeLevel(pObj, &gThugCombatRules, THUG_ACTION_COMBAT);
    }

    if (pCharacterNPC->target.fDistance > 220.0f) {
        ObjCharacterNPC_ChangeLevel(pObj, &gThugCombatRules, THUG_ACTION_COMBAT);
    }

    return 0;
}

/*
================
Thug_KickExit
================
*/
static s32 Thug_KickExit(sObjGame *pObj)
{
    sObjCharacterNPC *pCharacterNPC = ((sObjCharacter *) ((sObjInteractive *) pObj->pInfo)->pInfo)->pInfo;
    BOOL bKick = pCharacterNPC->iSquadMessage == THUG_ACTION_KICK; // our name

    return !bKick;
}

/*
================
Thug_JumpKickEntry
================
*/
static s32 Thug_JumpKickEntry(sObjGame *pObj)
{
    sObjCharacter *pCharacter = ((sObjInteractive *) pObj->pInfo)->pInfo;
    sObjCharacterNPC *pCharacterNPC = pCharacter->pInfo;
    BOOL bJumpKick = pCharacterNPC->iSquadMessage == THUG_ACTION_JUMP_KICK;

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

        if (fDistance > 275.0f || fDistance < 265.0f) {
            s32 iAgentPos = ObjActive_GetTablePosition(pObj);
            s32 iTargetPos = ObjActive_GetTablePosition(pCharacter->pCombatTarget); // our name
            PtrObjActiveObjTable pTableInfo = ObjActive_GetObjInfo(iAgentPos, iTargetPos);
            sVec3 offset = { 0.0f, 0.0f, 0.0f };

            Vec3_Copy(&offset, &pTableInfo->dirNormal);
            Vec3_Scale(&offset, 275.0f - fDistance);
            offset.y = 0.25f;

            PlanAction_AddArgVector(pObj, &gJumpTo, &offset);
        }

        PlanAction_AddArgValue(pObj, &gAttackAnim, NPCACTIONS_ATK_FAR);
    }

    return bJumpKick;
}

/*
================
Thug_JumpKickExec
================
*/
static s32 Thug_JumpKickExec(sObjGame *pObj)
{
    sObjCharacter *pCharacter = ((sObjInteractive *) pObj->pInfo)->pInfo;
    sObjCharacterNPC *pCharacterNPC = pCharacter->pInfo;

    AgentUtil_CharacterSetMessage(pObj, "jump kick");

    if (pCharacterNPC->plan.iNumActions == 0) {
        ObjCharacterNPC_ChangeLevel(pObj, &gThugCombatRules, THUG_ACTION_COMBAT);
    }

    if (pCharacterNPC->target.fDistance > 375.0f) {
        ObjCharacterNPC_ChangeLevel(pObj, &gThugCombatRules, THUG_ACTION_COMBAT);
    }

    return 0;
}

/*
================
Thug_JumpKickExit
================
*/
static s32 Thug_JumpKickExit(sObjGame *pObj)
{
    sObjCharacterNPC *pCharacterNPC = ((sObjCharacter *) ((sObjInteractive *) pObj->pInfo)->pInfo)->pInfo;
    BOOL bJumpKick = pCharacterNPC->iSquadMessage == THUG_ACTION_JUMP_KICK; // our name

    return !bJumpKick;
}

/*
================
Thug_Baton2HitEntry
================
*/
static s32 Thug_Baton2HitEntry(sObjGame *pObj)
{
    sObjCharacter *pCharacter = ((sObjInteractive *) pObj->pInfo)->pInfo;
    sObjCharacterNPC *pCharacterNPC = pCharacter->pInfo;
    BOOL b2HitBaton = pCharacterNPC->iSquadMessage == THUG_ACTION_BATON_2HIT;

    if (b2HitBaton) {
        f32 fDistance; // our name

        {
            sObjCharacter *pTarget = ((sObjInteractive *) pCharacter->pCombatTarget->pInfo)->pInfo;
            sVec3 *pTargetHeadPos = pTarget->apvJointPos[CHARACTER_LIMB_HEAD];
            sVec3 *pHeadPos = pCharacter->apvJointPos[CHARACTER_LIMB_HEAD];
            sVec3 diff;

            Vec3_Sub(&diff, pHeadPos, pTargetHeadPos);
            fDistance = Vec3_LenAcc(&diff);
        }

        if (fDistance > 175.0f || fDistance < 155.0f) {
            s32 iAgentPos = ObjActive_GetTablePosition(pObj);
            s32 iTargetPos = ObjActive_GetTablePosition(pCharacter->pCombatTarget); // our name
            PtrObjActiveObjTable pTableInfo = ObjActive_GetObjInfo(iAgentPos, iTargetPos);
            sVec3 offset = { 0.0f, 0.0f, 0.0f };

            Vec3_Copy(&offset, &pTableInfo->dirNormal);
            Vec3_Scale(&offset, 175.0f - fDistance);
            offset.y = 0.25f;

            PlanAction_AddArgVector(pObj, &gJumpTo, &offset);
        }

        PlanAction_AddArgValue(pObj, &gAttackAnim, NPCACTIONS_ATK_MELEE_FAR);
    }

    return b2HitBaton;
}

/*
================
Thug_Baton2HitExec
================
*/
static s32 Thug_Baton2HitExec(sObjGame *pObj)
{
    sObjCharacter *pCharacter = ((sObjInteractive *) pObj->pInfo)->pInfo;
    sObjCharacterNPC *pCharacterNPC = pCharacter->pInfo;

    AgentUtil_CharacterSetMessage(pObj, "Baton 2 hit");

    if (pCharacterNPC->plan.iNumActions == 0) {
        ObjCharacterNPC_ChangeLevel(pObj, &gThugCombatRules, THUG_ACTION_COMBAT);
    }

    if (pCharacterNPC->target.fDistance > 275.0f) {
        ObjCharacterNPC_ChangeLevel(pObj, &gThugCombatRules, THUG_ACTION_COMBAT);
    }

    return 0;
}

/*
================
Thug_Baton2HitExit
================
*/
static s32 Thug_Baton2HitExit(sObjGame *pObj)
{
    sObjCharacterNPC *pCharacterNPC = ((sObjCharacter *) ((sObjInteractive *) pObj->pInfo)->pInfo)->pInfo;
    BOOL b2HitBaton = pCharacterNPC->iSquadMessage == THUG_ACTION_BATON_2HIT; // our name

    return !b2HitBaton;
}

/*
================
Thug_BatonAttack1Entry
================
*/
static s32 Thug_BatonAttack1Entry(sObjGame *pObj)
{
    sObjCharacter *pCharacter = ((sObjInteractive *) pObj->pInfo)->pInfo;
    sObjCharacterNPC *pCharacterNPC = pCharacter->pInfo;
    BOOL bBatonAttack1 = pCharacterNPC->iSquadMessage == THUG_ACTION_BATON_ATTACK1;

    if (bBatonAttack1) {
        f32 fDistance; // our name

        {
            sObjCharacter *pTarget = ((sObjInteractive *) pCharacter->pCombatTarget->pInfo)->pInfo;
            sVec3 *pTargetHeadPos = pTarget->apvJointPos[CHARACTER_LIMB_HEAD];
            sVec3 *pHeadPos = pCharacter->apvJointPos[CHARACTER_LIMB_HEAD];
            sVec3 diff;

            Vec3_Sub(&diff, pHeadPos, pTargetHeadPos);
            fDistance = Vec3_LenAcc(&diff);
        }

        if (fDistance > 100.0f || fDistance < 100.0f) {
            s32 iAgentPos = ObjActive_GetTablePosition(pObj);
            s32 iTargetPos = ObjActive_GetTablePosition(pCharacter->pCombatTarget); // our name
            PtrObjActiveObjTable pTableInfo = ObjActive_GetObjInfo(iAgentPos, iTargetPos);
            sVec3 offset = { 0.0f, 0.0f, 0.0f };

            Vec3_Copy(&offset, &pTableInfo->dirNormal);
            Vec3_Scale(&offset, 100.0f - fDistance);
            offset.y = 0.25f;

            PlanAction_AddArgVector(pObj, &gJumpTo, &offset);
        }

        PlanAction_AddArgValue(pObj, &gAttackAnim, NPCACTIONS_ATK_MELEE_BASIC1);
    }

    return bBatonAttack1;
}

/*
================
Thug_BatonAttack1Exec
================
*/
static s32 Thug_BatonAttack1Exec(sObjGame *pObj)
{
    sObjCharacter *pCharacter = ((sObjInteractive *) pObj->pInfo)->pInfo;
    sObjCharacterNPC *pCharacterNPC = pCharacter->pInfo;

    AgentUtil_CharacterSetMessage(pObj, "kick");

    if (pCharacterNPC->plan.iNumActions == 0) {
        ObjCharacterNPC_ChangeLevel(pObj, &gThugCombatRules, THUG_ACTION_COMBAT);
    }

    if (pCharacterNPC->target.fDistance > 200.0f) {
        ObjCharacterNPC_ChangeLevel(pObj, &gThugCombatRules, THUG_ACTION_COMBAT);
    }

    return 0;
}

/*
================
Thug_BatonAttack1Exit
================
*/
static s32 Thug_BatonAttack1Exit(sObjGame *pObj)
{
    sObjCharacterNPC *pCharacterNPC = ((sObjCharacter *) ((sObjInteractive *) pObj->pInfo)->pInfo)->pInfo;
    BOOL bBatonAttack1 = pCharacterNPC->iSquadMessage == THUG_ACTION_BATON_ATTACK1; // our name

    return !bBatonAttack1;
}

/*
================
Thug_BatonAttack2Entry
================
*/
static s32 Thug_BatonAttack2Entry(sObjGame *pObj)
{
    sObjCharacter *pCharacter = ((sObjInteractive *) pObj->pInfo)->pInfo;
    sObjCharacterNPC *pCharacterNPC = pCharacter->pInfo;
    BOOL bBatonAttack2 = pCharacterNPC->iSquadMessage == THUG_ACTION_BATON_ATTACK2;

    if (bBatonAttack2) {
        f32 fDistance; // our name

        {
            sObjCharacter *pTarget = ((sObjInteractive *) pCharacter->pCombatTarget->pInfo)->pInfo;
            sVec3 *pTargetHeadPos = pTarget->apvJointPos[CHARACTER_LIMB_HEAD];
            sVec3 *pHeadPos = pCharacter->apvJointPos[CHARACTER_LIMB_HEAD];
            sVec3 diff;

            Vec3_Sub(&diff, pHeadPos, pTargetHeadPos);
            fDistance = Vec3_LenAcc(&diff);
        }

        if (fDistance > 100.0f || fDistance < 100.0f) {
            s32 iAgentPos = ObjActive_GetTablePosition(pObj);
            s32 iTargetPos = ObjActive_GetTablePosition(pCharacter->pCombatTarget); // our name
            PtrObjActiveObjTable pTableInfo = ObjActive_GetObjInfo(iAgentPos, iTargetPos);
            sVec3 offset = { 0.0f, 0.0f, 0.0f };

            Vec3_Copy(&offset, &pTableInfo->dirNormal);
            Vec3_Scale(&offset, 100.0f - fDistance);
            offset.y = 0.25f;

            PlanAction_AddArgVector(pObj, &gJumpTo, &offset);
        }

        PlanAction_AddArgValue(pObj, &gAttackAnim, NPCACTIONS_ATK_MELEE_BASIC2);
    }

    return bBatonAttack2;
}

/*
================
Thug_BatonAttack2Exec
================
*/
static s32 Thug_BatonAttack2Exec(sObjGame *pObj)
{
    sObjCharacter *pCharacter = ((sObjInteractive *) pObj->pInfo)->pInfo;
    sObjCharacterNPC *pCharacterNPC = pCharacter->pInfo;

    AgentUtil_CharacterSetMessage(pObj, "kick");

    if (pCharacterNPC->plan.iNumActions == 0) {
        ObjCharacterNPC_ChangeLevel(pObj, &gThugCombatRules, THUG_ACTION_COMBAT);
    }

    if (pCharacterNPC->target.fDistance > 200.0f) {
        ObjCharacterNPC_ChangeLevel(pObj, &gThugCombatRules, THUG_ACTION_COMBAT);
    }

    return 0;
}

/*
================
Thug_BatonAttack2Exit
================
*/
static s32 Thug_BatonAttack2Exit(sObjGame *pObj)
{
    sObjCharacterNPC *pCharacterNPC = ((sObjCharacter *) ((sObjInteractive *) pObj->pInfo)->pInfo)->pInfo;
    BOOL bBatonAttack2 = pCharacterNPC->iSquadMessage == THUG_ACTION_BATON_ATTACK2; // our name

    return !bBatonAttack2;
}

/*
================
Thug_CombatRulesCheck

Tells whether iMessage is one of the actions of these rules. If not, it says so on the console, with pMessage for the place that asked
================
*/
static BOOL Thug_CombatRulesCheck(s32 iMessage, char *pMessage, BOOL bSupressMessage)
{
    BOOL bReturn = iMessage >= THUG_ACTION_LEG_IT && iMessage <= THUG_ACTION_ATTACK;

    if (!bReturn && !bSupressMessage) {
        printf("Thug Combat Rule Check: called from %s\n", pMessage);
        printf("%s in Thug Combat Rule Check\n\n", Thug_GetAction(iMessage));
    }

    return bReturn;
}

/*
================
Thug_MovementRulesCheck

Tells whether iMessage is one of the actions of these rules. If not, it says so on the console, with pMessage for the place that asked
================
*/
static BOOL Thug_MovementRulesCheck(s32 iMessage, char *pMessage, BOOL bSupressMessage)
{
    BOOL bReturn = iMessage >= THUG_ACTION_MOVE_TO_ATTACK && iMessage <= THUG_ACTION_MOVE_TO_FIRING_POS;

    if (!bReturn && !bSupressMessage) {
        printf("Thug Movement Rule Check: called from %s\n", pMessage);
        printf("%s in Thug Movement Rule Check\n\n", Thug_GetAction(iMessage));
    }

    return bReturn;
}

/*
================
Thug_RangedWeaponRulesCheck

Tells whether iMessage is one of the actions of these rules. If not, it says so on the console, with pMessage for the place that asked
================
*/
static BOOL Thug_RangedWeaponRulesCheck(s32 iMessage, char *pMessage, BOOL bSupressMessage)
{
    BOOL bReturn = iMessage >= THUG_ACTION_USE_RANGED_WEAPON && iMessage <= THUG_ACTION_AVOID_FRIENDLY_FIRE;

    if (!bReturn && !bSupressMessage) {
        printf("Thug Ranged Weapon Rule Check: called from %s\n", pMessage);
        printf("%s in Thug Ranged Weapon Rule Check\n\n", Thug_GetAction(iMessage));
    }

    return bReturn;
}

/*
================
Thug_CombatMoveRulesCheck

Tells whether iMessage is one of the actions of these rules. If not, it says so on the console, with pMessage for the place that asked
================
*/
static BOOL Thug_CombatMoveRulesCheck(s32 iMessage, char *pMessage, BOOL bSupressMessage)
{
    BOOL bReturn = iMessage >= THUG_ACTION_JAB && iMessage <= THUG_ACTION_BATON_ATTACK2;

    if (!bReturn && !bSupressMessage) {
        printf("Thug Combat Move Rule Check: called from %s\n", pMessage);
        printf("%s in Thug Combat Move Rule Check\n\n", Thug_GetAction(iMessage));
    }

    return bReturn;
}
