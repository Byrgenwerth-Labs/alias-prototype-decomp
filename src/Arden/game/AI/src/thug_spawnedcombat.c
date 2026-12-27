// thug_spawnedcombat.c -- the fight of an enemy that is there only to attack: as in thug_combat.c, but it gives up no target out of its reach
// target that it can't get to

#include "common.h"
#include "Core/game/maths/inc/ps2_vecmat.h"
#include "Arden/game/GameObj/inc/obj_rangedweapon.h"
#include "Arden/game/GameObj/inc/obj_object.h"
#include "Arden/game/GameObj/inc/obj_game.h"
#include "Arden/game/GameObj/inc/obj_objecthandweapon.h"
#include "Core/game/maths/inc/maths.h"

static s32 Thug_SpawnedLegItEntry(sObjGame *pObj);
static s32 Thug_SpawnedLegItExec(sObjGame *pObj);
static s32 Thug_SpawnedLegItExit(sObjGame *pObj);
static s32 Thug_SpawnedCombatEntry(sObjGame *pObj);
static s32 Thug_SpawnedCombatExec(sObjGame *pObj);
static s32 Thug_SpawnedCombatExit(sObjGame *pObj);
static s32 Thug_SpawnedAttackEntry(sObjGame *pObj);
static s32 Thug_SpawnedAttackExec(sObjGame *pObj);
static s32 Thug_SpawnedAttackExit(sObjGame *pObj);
static s32 Thug_SpawnedMoveToAttackEntry(sObjGame *pObj);
static s32 Thug_SpawnedMoveToAttackExec(sObjGame *pObj);
static s32 Thug_SpawnedMoveToAttackExit(sObjGame *pObj);
static s32 Thug_SpawnedMoveToMeleePosEntry(sObjGame *pObj);
static s32 Thug_SpawnedMoveToMeleePosExec(sObjGame *pObj);
static s32 Thug_SpawnedMoveToMeleePosExit(sObjGame *pObj);
static s32 Thug_SpawnedMoveToWeaponPosEntry(sObjGame *pObj);
static s32 Thug_SpawnedMoveToWeaponPosExec(sObjGame *pObj);
static s32 Thug_SpawnedMoveToWeaponPosExit(sObjGame *pObj);
static s32 Thug_SpawnedMoveToFiringPosEntry(sObjGame *pObj);
static s32 Thug_SpawnedMoveToFiringPosExec(sObjGame *pObj);
static s32 Thug_SpawnedMoveToFiringPosExit(sObjGame *pObj);
static s32 Thug_SpawnedUseRangedWeaponEntry(sObjGame *pObj);
static s32 Thug_SpawnedUseRangedWeaponExec(sObjGame *pObj);
static s32 Thug_SpawnedUseRangedWeaponExit(sObjGame *pObj);
static s32 Thug_SpawnedAvoidFriendlyFireEntry(sObjGame *pObj);
static s32 Thug_SpawnedAvoidFriendlyFireExec(sObjGame *pObj);
static s32 Thug_SpawnedAvoidFriendlyFireExit(sObjGame *pObj);
static s32 Thug_SpawnedJabEntry(sObjGame *pObj);
static s32 Thug_SpawnedJabExec(sObjGame *pObj);
static s32 Thug_SpawnedJabExit(sObjGame *pObj);
static s32 Thug_SpawnedHookEntry(sObjGame *pObj);
static s32 Thug_SpawnedHookExec(sObjGame *pObj);
static s32 Thug_SpawnedHookExit(sObjGame *pObj);
static s32 Thug_SpawnedKickEntry(sObjGame *pObj);
static s32 Thug_SpawnedKickExec(sObjGame *pObj);
static s32 Thug_SpawnedKickExit(sObjGame *pObj);
static s32 Thug_SpawnedJumpKickEntry(sObjGame *pObj);
static s32 Thug_SpawnedJumpKickExec(sObjGame *pObj);
static s32 Thug_SpawnedJumpKickExit(sObjGame *pObj);
static s32 Thug_SpawnedBaton2HitEntry(sObjGame *pObj);
static s32 Thug_SpawnedBaton2HitExec(sObjGame *pObj);
static s32 Thug_SpawnedBaton2HitExit(sObjGame *pObj);
static s32 Thug_SpawnedBatonAttack1Entry(sObjGame *pObj);
static s32 Thug_SpawnedBatonAttack1Exec(sObjGame *pObj);
static s32 Thug_SpawnedBatonAttack1Exit(sObjGame *pObj);
static s32 Thug_SpawnedBatonAttack2Entry(sObjGame *pObj);
static s32 Thug_SpawnedBatonAttack2Exec(sObjGame *pObj);
static s32 Thug_SpawnedBatonAttack2Exit(sObjGame *pObj);
static BOOL Thug_SpawnedCombatRulesCheck(s32 iMessage, char *pMessage, BOOL bSupressMessage);
static BOOL Thug_SpawnedMovementRulesCheck(s32 iMessage, char *pMessage, BOOL bSupressMessage);
static BOOL Thug_SpawnedRangedWeaponRulesCheck(s32 iMessage, char *pMessage, BOOL bSupressMessage);
static BOOL Thug_SpawnedCombatMoveRulesCheck(s32 iMessage, char *pMessage, BOOL bSupressMessage);

static sRuleElement gSpawnedCombatRules[] = {
    { "leg it", Thug_SpawnedLegItEntry, Thug_SpawnedLegItExec, Thug_SpawnedLegItExit },
    { "combat", Thug_SpawnedCombatEntry, Thug_SpawnedCombatExec, Thug_SpawnedCombatExit },
    { "attack", Thug_SpawnedAttackEntry, Thug_SpawnedAttackExec, Thug_SpawnedAttackExit }
};
static sRuleElement gSpawnedMovementRules[] = {
    {
        "move to attack", Thug_SpawnedMoveToAttackEntry, Thug_SpawnedMoveToAttackExec,
        Thug_SpawnedMoveToAttackExit
    },
    {
        "move to melee pos", Thug_SpawnedMoveToMeleePosEntry, Thug_SpawnedMoveToMeleePosExec,
        Thug_SpawnedMoveToMeleePosExit
    },
    {
        "move to weapon pos", Thug_SpawnedMoveToWeaponPosEntry, Thug_SpawnedMoveToWeaponPosExec,
        Thug_SpawnedMoveToWeaponPosExit
    },
    {
        "move to ranged pos", Thug_SpawnedMoveToFiringPosEntry, Thug_SpawnedMoveToFiringPosExec,
        Thug_SpawnedMoveToFiringPosExit
    }
};
static sRuleElement gSpawnedRangedWeaponRules[] = {
    {
        "use ranged weapon", Thug_SpawnedUseRangedWeaponEntry, Thug_SpawnedUseRangedWeaponExec,
        Thug_SpawnedUseRangedWeaponExit
    },
    {
        "avoid friendly fire", Thug_SpawnedAvoidFriendlyFireEntry, Thug_SpawnedAvoidFriendlyFireExec,
        Thug_SpawnedAvoidFriendlyFireExit
    }
};
static sRuleElement gSpawnedCombatMoveRules[] = {
    { "jab", Thug_SpawnedJabEntry, Thug_SpawnedJabExec, Thug_SpawnedJabExit },
    { "hook", Thug_SpawnedHookEntry, Thug_SpawnedHookExec, Thug_SpawnedHookExit },
    { "kick", Thug_SpawnedKickEntry, Thug_SpawnedKickExec, Thug_SpawnedKickExit },
    { "jump kick", Thug_SpawnedJumpKickEntry, Thug_SpawnedJumpKickExec, Thug_SpawnedJumpKickExit },
    { "baton 2 hit", Thug_SpawnedBaton2HitEntry, Thug_SpawnedBaton2HitExec, Thug_SpawnedBaton2HitExit },
    {
        "baton attack1", Thug_SpawnedBatonAttack1Entry, Thug_SpawnedBatonAttack1Exec, Thug_SpawnedBatonAttack1Exit
    },
    {
        "baton attack2", Thug_SpawnedBatonAttack2Entry, Thug_SpawnedBatonAttack2Exec, Thug_SpawnedBatonAttack2Exit
    }
};
sRuleSystem gThugSpawnedCombatRules = { "thug combat rules", gSpawnedCombatRules, 3, Thug_SpawnedCombatRulesCheck };
sRuleSystem gThugSpawnedMovementRules =
        { "thug movement rules", gSpawnedMovementRules, 4, Thug_SpawnedMovementRulesCheck };
sRuleSystem gThugSpawnedRangedWeaponRules =
        { "thug ranged weapon rules", gSpawnedRangedWeaponRules, 2, Thug_SpawnedRangedWeaponRulesCheck };
sRuleSystem gThugSpawnedCombatMoveRules =
        { "thug combat move rules", gSpawnedCombatMoveRules, 7, Thug_SpawnedCombatMoveRulesCheck };

/*
================
Thug_SpawnedLegItEntry
================
*/
static s32 Thug_SpawnedLegItEntry(sObjGame *pObj)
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
Thug_SpawnedLegItExec

Not written: a character that is to run away does nothing
================
*/
static s32 Thug_SpawnedLegItExec(sObjGame *pObj)
{
    AgentUtil_CharacterSetMessage(pObj, "thug leg it");

    return 0;
}

/*
================
Thug_SpawnedLegItExit
================
*/
static s32 Thug_SpawnedLegItExit(sObjGame *pObj)
{
    sObjCharacterNPC *pCharacterNPC = ((sObjCharacter *) ((sObjInteractive *) pObj->pInfo)->pInfo)->pInfo;
    BOOL bLegIt = pCharacterNPC->iSquadMessage == THUG_ACTION_LEG_IT; // our name

    return !bLegIt;
}

/*
================
Thug_SpawnedCombatEntry
================
*/
static s32 Thug_SpawnedCombatEntry(sObjGame *pObj)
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
Thug_SpawnedCombatExec

Decides what to do next. With a gun it shoots if it sees its target within range; without one it strikes when it is near enough.
Otherwise it goes closer
================
*/
static s32 Thug_SpawnedCombatExec(sObjGame *pObj)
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
            ObjCharacterNPC_ChangeLevel(pObj, &gThugSpawnedRangedWeaponRules, THUG_ACTION_USE_RANGED_WEAPON);
        } else {
            ObjCharacterNPC_ChangeLevel(pObj, &gThugSpawnedMovementRules, THUG_ACTION_MOVE_TO_ATTACK);
        }
    } else {
        if (pCharacterNPC->target.fDistance > kOuterRadius) {
            ObjCharacterNPC_ChangeLevel(pObj, &gThugSpawnedMovementRules, THUG_ACTION_MOVE_TO_ATTACK);
        } else {
            ObjCharacterNPC_ChangeLevel(pObj, &gThugSpawnedCombatRules, THUG_ACTION_ATTACK);
        }
    }

    return 0;
}

/*
================
Thug_SpawnedCombatExit
================
*/
static s32 Thug_SpawnedCombatExit(sObjGame *pObj)
{
    sObjCharacterNPC *pCharacterNPC = ((sObjCharacter *) ((sObjInteractive *) pObj->pInfo)->pInfo)->pInfo;
    BOOL bCombat = pCharacterNPC->iSquadMessage == THUG_ACTION_COMBAT; // our name

    return !bCombat;
}

/*
================
Thug_SpawnedAttackEntry

Plans one attack, with a baton if it holds one
================
*/
static s32 Thug_SpawnedAttackEntry(sObjGame *pObj)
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
Thug_SpawnedAttackExec

Fights on when the target is down. The blow that Thug_SpawnedAttackEntry chose has rules of its own, so this runs only when there was none
================
*/
static s32 Thug_SpawnedAttackExec(sObjGame *pObj)
{
    sObjCharacter *pCharacter = ((sObjInteractive *) pObj->pInfo)->pInfo;
    sObjCharacter *pCombatTarget = ((sObjInteractive *) pCharacter->pCombatTarget->pInfo)->pInfo;
    sObjCharacterNPC *pCharacterNPC = pCharacter->pInfo;

    AgentUtil_CharacterSetMessage(pObj, "Combat");

    if (pCharacterNPC->plan.iNumActions == 0 && (pCombatTarget->bUnconscious || pCombatTarget->bDead)) {
        ObjCharacterNPC_ChangeLevel(pObj, &gThugSpawnedCombatRules, THUG_ACTION_COMBAT);
    }

    return 0;
}

/*
================
Thug_SpawnedAttackExit
================
*/
static s32 Thug_SpawnedAttackExit(sObjGame *pObj)
{
    sObjCharacterNPC *pCharacterNPC = ((sObjCharacter *) ((sObjInteractive *) pObj->pInfo)->pInfo)->pInfo;
    BOOL bAttack = pCharacterNPC->iSquadMessage == THUG_ACTION_ATTACK; // our name

    return !bAttack;
}

/*
================
Thug_SpawnedMoveToAttackEntry
================
*/
static s32 Thug_SpawnedMoveToAttackEntry(sObjGame *pObj)
{
    sObjCharacterNPC *pCharacter = ((sObjCharacter *) ((sObjInteractive *) pObj->pInfo)->pInfo)->pInfo;
    BOOL bMoveToAttack = pCharacter->iSquadMessage == THUG_ACTION_MOVE_TO_ATTACK; // our name

    return bMoveToAttack;
}

/*
================
Thug_SpawnedMoveToAttackExec

Decides where to go: into the range of its gun, or up to the target
================
*/
static s32 Thug_SpawnedMoveToAttackExec(sObjGame *pObj)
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
        ObjCharacterNPC_ChangeLevel(pObj, &gThugSpawnedMovementRules, THUG_ACTION_MOVE_TO_WEAPON_POS);
    } else {
        ObjCharacterNPC_ChangeLevel(pObj, &gThugSpawnedMovementRules, THUG_ACTION_MOVE_TO_MELEE_POS);
    }

    return 0;
}

/*
================
Thug_SpawnedMoveToAttackExit
================
*/
static s32 Thug_SpawnedMoveToAttackExit(sObjGame *pObj)
{
    sObjCharacterNPC *pCharacter = ((sObjCharacter *) ((sObjInteractive *) pObj->pInfo)->pInfo)->pInfo;
    BOOL bMoveToAttack = pCharacter->iSquadMessage == THUG_ACTION_MOVE_TO_ATTACK; // our name

    return !bMoveToAttack;
}

/*
================
Thug_SpawnedMoveToMeleePosEntry

Runs to the target
================
*/
static s32 Thug_SpawnedMoveToMeleePosEntry(sObjGame *pObj)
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
Thug_SpawnedMoveToMeleePosExec

Fights on when it has arrived or come close enough
================
*/
static s32 Thug_SpawnedMoveToMeleePosExec(sObjGame *pObj)
{
    sObjCharacter *pCharacter = ((sObjInteractive *) pObj->pInfo)->pInfo;
    sObjCharacterNPC *pCharacterNPC = pCharacter->pInfo;
    f32 kOuterRadius = pCharacter->colData.vColVol.x * 7.0f;
    BOOL bCombat;

    AgentUtil_CharacterSetMessage(pObj, "MoveToMeleePos");

    bCombat = pCharacterNPC->plan.iNumActions == 0;
    bCombat = bCombat || pCharacterNPC->target.fDistance < kOuterRadius;

    if (bCombat) {
        ObjCharacterNPC_ChangeLevel(pObj, &gThugSpawnedCombatRules, THUG_ACTION_COMBAT);
    }

    return 0;
}

/*
================
Thug_SpawnedMoveToMeleePosExit
================
*/
static s32 Thug_SpawnedMoveToMeleePosExit(sObjGame *pObj)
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
Thug_SpawnedMoveToWeaponPosEntry

Runs to the target, and waits there for a second
================
*/
static s32 Thug_SpawnedMoveToWeaponPosEntry(sObjGame *pObj)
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
Thug_SpawnedMoveToWeaponPosExec

Looks for a good place to shoot from as soon as the target is within one and a half times the range of the gun
================
*/
static s32 Thug_SpawnedMoveToWeaponPosExec(sObjGame *pObj)
{
    sObjCharacter *pCharacter = ((sObjInteractive *) pObj->pInfo)->pInfo;
    sObjCharacterNPC *pCharacterNPC = pCharacter->pInfo;
    sObjGame *pHandObject;
    sObjRangedWeapon *pRangedWeapon;
    f32 fInsideDistance; // our name

    AgentUtil_CharacterSetMessage(pObj, "MoveToWeaponPos");

    if (pCharacterNPC->plan.iNumActions == 0) {
        ObjCharacterNPC_ChangeLevel(pObj, &gThugSpawnedCombatRules, THUG_ACTION_COMBAT);
    }

    pHandObject = pCharacter->pLeftHandObj ? pCharacter->pLeftHandObj : pCharacter->pRightHandObj;
    pRangedWeapon = ((sObjObject *) ((sObjInteractive *) pHandObject->pInfo)->pInfo)->pInfo;
    fInsideDistance = pRangedWeapon->fRange * 1.5;

    if (pCharacterNPC->target.fDistance < fInsideDistance) {
        ObjCharacterNPC_ChangeLevel(pObj, &gThugSpawnedMovementRules, THUG_ACTION_MOVE_TO_FIRING_POS);
    }

    return 0;
}

/*
================
Thug_SpawnedMoveToWeaponPosExit
================
*/
static s32 Thug_SpawnedMoveToWeaponPosExit(sObjGame *pObj)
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
Thug_SpawnedMoveToFiringPosEntry

Walks to the target if it sees it. If not, it walks to one of the places around the waypoint nearest to the target from where
the gun just reaches it, the one that is nearest to itself
================
*/
static s32 Thug_SpawnedMoveToFiringPosEntry(sObjGame *pObj)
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
Thug_SpawnedMoveToFiringPosExec

Fights on when the target runs away, when it has arrived, or when it can shoot
================
*/
static s32 Thug_SpawnedMoveToFiringPosExec(sObjGame *pObj)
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
        ObjCharacterNPC_ChangeLevel(pObj, &gThugSpawnedCombatRules, THUG_ACTION_COMBAT);
    }

    if (pCharacterNPC->plan.iNumActions == 0) {
        ObjCharacterNPC_ChangeLevel(pObj, &gThugSpawnedCombatRules, THUG_ACTION_COMBAT);
    }

    if (pCharacterNPC->target.fDistance < pWeapon->fRange && pCharacterNPC->target.bEnemySpotted) {
        ObjCharacterNPC_ChangeLevel(pObj, &gThugSpawnedCombatRules, THUG_ACTION_COMBAT);
    }

    return 0;
}

/*
================
Thug_SpawnedMoveToFiringPosExit
================
*/
static s32 Thug_SpawnedMoveToFiringPosExit(sObjGame *pObj)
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
Thug_SpawnedUseRangedWeaponEntry

Plans one shot with the gun in its left or right hand, and a second of rest
================
*/
static s32 Thug_SpawnedUseRangedWeaponEntry(sObjGame *pObj)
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
Thug_SpawnedUseRangedWeaponExec

Goes on when it has shot, when somebody else stands in the line of fire, or when it no longer sees the target
================
*/
static s32 Thug_SpawnedUseRangedWeaponExec(sObjGame *pObj)
{
    sObjCharacter *pCharacter = ((sObjInteractive *) pObj->pInfo)->pInfo;
    sObjCharacterNPC *pCharacterNPC = pCharacter->pInfo;

    AgentUtil_CharacterSetMessage(pObj, "UseWeapon");

    if (pCharacterNPC->plan.iNumActions == 0) {
        ObjCharacterNPC_ChangeLevel(pObj, &gThugSpawnedCombatRules, THUG_ACTION_ATTACK);
    }

    if (CombatMove_CheckLineOfFire(pObj, pCharacter->pCombatTarget)) {
        ObjCharacterNPC_ChangeLevel(pObj, &gThugSpawnedRangedWeaponRules, THUG_ACTION_AVOID_FRIENDLY_FIRE);
    }

    if (!pCharacterNPC->target.bEnemySpotted) {
        ObjCharacterNPC_ChangeLevel(pObj, &gThugSpawnedCombatRules, THUG_ACTION_COMBAT);
    }

    return 0;
}

/*
================
Thug_SpawnedUseRangedWeaponExit
================
*/
static s32 Thug_SpawnedUseRangedWeaponExit(sObjGame *pObj)
{
    sObjCharacterNPC *pCharacterNPC = ((sObjCharacter *) ((sObjInteractive *) pObj->pInfo)->pInfo)->pInfo;
    BOOL bUseRangedWeapon = pCharacterNPC->iSquadMessage == THUG_ACTION_USE_RANGED_WEAPON; // our name

    return !bUseRangedWeapon;
}

/*
================
Thug_SpawnedAvoidFriendlyFireEntry

Walks to one side of the one that stands in its line of fire
================
*/
static s32 Thug_SpawnedAvoidFriendlyFireEntry(sObjGame *pObj)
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
Thug_SpawnedAvoidFriendlyFireExec

Fights on when it has arrived or when nobody is in the way any more
================
*/
static s32 Thug_SpawnedAvoidFriendlyFireExec(sObjGame *pObj)
{
    sObjCharacter *pCharacter = ((sObjInteractive *) pObj->pInfo)->pInfo;
    sObjCharacterNPC *pCharacterNPC = pCharacter->pInfo;

    AgentUtil_CharacterSetMessage(pObj, "AvoidFreindlyFire");

    if (pCharacterNPC->plan.iNumActions == 0) {
        ObjCharacterNPC_ChangeLevel(pObj, &gThugSpawnedCombatRules, THUG_ACTION_COMBAT);
    }

    if (!CombatMove_CheckLineOfFire(pObj, pCharacter->pCombatTarget) && pCharacterNPC->target.bEnemySpotted) {
        ObjCharacterNPC_ChangeLevel(pObj, &gThugSpawnedCombatRules, THUG_ACTION_COMBAT);
    }

    return 0;
}

/*
================
Thug_SpawnedAvoidFriendlyFireExit
================
*/
static s32 Thug_SpawnedAvoidFriendlyFireExit(sObjGame *pObj)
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
Thug_SpawnedJabEntry

Plans the blow, with a small jump in front of it that brings the character to the right distance from the head of the target
================
*/
static s32 Thug_SpawnedJabEntry(sObjGame *pObj)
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
Thug_SpawnedJabExec

Fights on when the blow is over or the target too far away
================
*/
static s32 Thug_SpawnedJabExec(sObjGame *pObj)
{
    sObjCharacter *pCharacter = ((sObjInteractive *) pObj->pInfo)->pInfo;
    sObjCharacterNPC *pCharacterNPC = pCharacter->pInfo;

    AgentUtil_CharacterSetMessage(pObj, "jab");

    if (pCharacterNPC->plan.iNumActions == 0) {
        ObjCharacterNPC_ChangeLevel(pObj, &gThugSpawnedCombatRules, THUG_ACTION_COMBAT);
    }

    if (pCharacterNPC->target.fDistance > 185.0f) {
        ObjCharacterNPC_ChangeLevel(pObj, &gThugSpawnedCombatRules, THUG_ACTION_COMBAT);
    }

    return 0;
}

/*
================
Thug_SpawnedJabExit
================
*/
static s32 Thug_SpawnedJabExit(sObjGame *pObj)
{
    sObjCharacterNPC *pCharacterNPC = ((sObjCharacter *) ((sObjInteractive *) pObj->pInfo)->pInfo)->pInfo;
    BOOL bJab = pCharacterNPC->iSquadMessage == THUG_ACTION_JAB; // our name

    return !bJab;
}

/*
================
Thug_SpawnedHookEntry
================
*/
static s32 Thug_SpawnedHookEntry(sObjGame *pObj)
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
Thug_SpawnedHookExec
================
*/
static s32 Thug_SpawnedHookExec(sObjGame *pObj)
{
    sObjCharacter *pCharacter = ((sObjInteractive *) pObj->pInfo)->pInfo;
    sObjCharacterNPC *pCharacterNPC = pCharacter->pInfo;

    AgentUtil_CharacterSetMessage(pObj, "hook");

    if (pCharacterNPC->plan.iNumActions == 0) {
        ObjCharacterNPC_ChangeLevel(pObj, &gThugSpawnedCombatRules, THUG_ACTION_COMBAT);
    }

    if (pCharacterNPC->target.fDistance > 190.0f) {
        ObjCharacterNPC_ChangeLevel(pObj, &gThugSpawnedCombatRules, THUG_ACTION_COMBAT);
    }

    return 0;
}

/*
================
Thug_SpawnedHookExit
================
*/
static s32 Thug_SpawnedHookExit(sObjGame *pObj)
{
    sObjCharacterNPC *pCharacterNPC = ((sObjCharacter *) ((sObjInteractive *) pObj->pInfo)->pInfo)->pInfo;
    BOOL bHook = pCharacterNPC->iSquadMessage == THUG_ACTION_HOOK; // our name

    return !bHook;
}

/*
================
Thug_SpawnedKickEntry
================
*/
static s32 Thug_SpawnedKickEntry(sObjGame *pObj)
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
Thug_SpawnedKickExec
================
*/
static s32 Thug_SpawnedKickExec(sObjGame *pObj)
{
    sObjCharacter *pCharacter = ((sObjInteractive *) pObj->pInfo)->pInfo;
    sObjCharacterNPC *pCharacterNPC = pCharacter->pInfo;

    AgentUtil_CharacterSetMessage(pObj, "kick");

    if (pCharacterNPC->plan.iNumActions == 0) {
        ObjCharacterNPC_ChangeLevel(pObj, &gThugSpawnedCombatRules, THUG_ACTION_COMBAT);
    }

    if (pCharacterNPC->target.fDistance > 220.0f) {
        ObjCharacterNPC_ChangeLevel(pObj, &gThugSpawnedCombatRules, THUG_ACTION_COMBAT);
    }

    return 0;
}

/*
================
Thug_SpawnedKickExit
================
*/
static s32 Thug_SpawnedKickExit(sObjGame *pObj)
{
    sObjCharacterNPC *pCharacterNPC = ((sObjCharacter *) ((sObjInteractive *) pObj->pInfo)->pInfo)->pInfo;
    BOOL bKick = pCharacterNPC->iSquadMessage == THUG_ACTION_KICK; // our name

    return !bKick;
}

/*
================
Thug_SpawnedJumpKickEntry
================
*/
static s32 Thug_SpawnedJumpKickEntry(sObjGame *pObj)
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
Thug_SpawnedJumpKickExec
================
*/
static s32 Thug_SpawnedJumpKickExec(sObjGame *pObj)
{
    sObjCharacter *pCharacter = ((sObjInteractive *) pObj->pInfo)->pInfo;
    sObjCharacterNPC *pCharacterNPC = pCharacter->pInfo;

    AgentUtil_CharacterSetMessage(pObj, "jump kick");

    if (pCharacterNPC->plan.iNumActions == 0) {
        ObjCharacterNPC_ChangeLevel(pObj, &gThugSpawnedCombatRules, THUG_ACTION_COMBAT);
    }

    if (pCharacterNPC->target.fDistance > 375.0f) {
        ObjCharacterNPC_ChangeLevel(pObj, &gThugSpawnedCombatRules, THUG_ACTION_COMBAT);
    }

    return 0;
}

/*
================
Thug_SpawnedJumpKickExit
================
*/
static s32 Thug_SpawnedJumpKickExit(sObjGame *pObj)
{
    sObjCharacterNPC *pCharacterNPC = ((sObjCharacter *) ((sObjInteractive *) pObj->pInfo)->pInfo)->pInfo;
    BOOL bJumpKick = pCharacterNPC->iSquadMessage == THUG_ACTION_JUMP_KICK; // our name

    return !bJumpKick;
}

/*
================
Thug_SpawnedBaton2HitEntry
================
*/
static s32 Thug_SpawnedBaton2HitEntry(sObjGame *pObj)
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
Thug_SpawnedBaton2HitExec
================
*/
static s32 Thug_SpawnedBaton2HitExec(sObjGame *pObj)
{
    sObjCharacter *pCharacter = ((sObjInteractive *) pObj->pInfo)->pInfo;
    sObjCharacterNPC *pCharacterNPC = pCharacter->pInfo;

    AgentUtil_CharacterSetMessage(pObj, "Baton 2 hit");

    if (pCharacterNPC->plan.iNumActions == 0) {
        ObjCharacterNPC_ChangeLevel(pObj, &gThugSpawnedCombatRules, THUG_ACTION_COMBAT);
    }

    if (pCharacterNPC->target.fDistance > 275.0f) {
        ObjCharacterNPC_ChangeLevel(pObj, &gThugSpawnedCombatRules, THUG_ACTION_COMBAT);
    }

    return 0;
}

/*
================
Thug_SpawnedBaton2HitExit
================
*/
static s32 Thug_SpawnedBaton2HitExit(sObjGame *pObj)
{
    sObjCharacterNPC *pCharacterNPC = ((sObjCharacter *) ((sObjInteractive *) pObj->pInfo)->pInfo)->pInfo;
    BOOL b2HitBaton = pCharacterNPC->iSquadMessage == THUG_ACTION_BATON_2HIT; // our name

    return !b2HitBaton;
}

/*
================
Thug_SpawnedBatonAttack1Entry
================
*/
static s32 Thug_SpawnedBatonAttack1Entry(sObjGame *pObj)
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
Thug_SpawnedBatonAttack1Exec
================
*/
static s32 Thug_SpawnedBatonAttack1Exec(sObjGame *pObj)
{
    sObjCharacter *pCharacter = ((sObjInteractive *) pObj->pInfo)->pInfo;
    sObjCharacterNPC *pCharacterNPC = pCharacter->pInfo;

    AgentUtil_CharacterSetMessage(pObj, "kick");

    if (pCharacterNPC->plan.iNumActions == 0) {
        ObjCharacterNPC_ChangeLevel(pObj, &gThugSpawnedCombatRules, THUG_ACTION_COMBAT);
    }

    if (pCharacterNPC->target.fDistance > 200.0f) {
        ObjCharacterNPC_ChangeLevel(pObj, &gThugSpawnedCombatRules, THUG_ACTION_COMBAT);
    }

    return 0;
}

/*
================
Thug_SpawnedBatonAttack1Exit
================
*/
static s32 Thug_SpawnedBatonAttack1Exit(sObjGame *pObj)
{
    sObjCharacterNPC *pCharacterNPC = ((sObjCharacter *) ((sObjInteractive *) pObj->pInfo)->pInfo)->pInfo;
    BOOL bBatonAttack1 = pCharacterNPC->iSquadMessage == THUG_ACTION_BATON_ATTACK1; // our name

    return !bBatonAttack1;
}

/*
================
Thug_SpawnedBatonAttack2Entry
================
*/
static s32 Thug_SpawnedBatonAttack2Entry(sObjGame *pObj)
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
Thug_SpawnedBatonAttack2Exec
================
*/
static s32 Thug_SpawnedBatonAttack2Exec(sObjGame *pObj)
{
    sObjCharacter *pCharacter = ((sObjInteractive *) pObj->pInfo)->pInfo;
    sObjCharacterNPC *pCharacterNPC = pCharacter->pInfo;

    AgentUtil_CharacterSetMessage(pObj, "kick");

    if (pCharacterNPC->plan.iNumActions == 0) {
        ObjCharacterNPC_ChangeLevel(pObj, &gThugSpawnedCombatRules, THUG_ACTION_COMBAT);
    }

    if (pCharacterNPC->target.fDistance > 200.0f) {
        ObjCharacterNPC_ChangeLevel(pObj, &gThugSpawnedCombatRules, THUG_ACTION_COMBAT);
    }

    return 0;
}

/*
================
Thug_SpawnedBatonAttack2Exit
================
*/
static s32 Thug_SpawnedBatonAttack2Exit(sObjGame *pObj)
{
    sObjCharacterNPC *pCharacterNPC = ((sObjCharacter *) ((sObjInteractive *) pObj->pInfo)->pInfo)->pInfo;
    BOOL bBatonAttack2 = pCharacterNPC->iSquadMessage == THUG_ACTION_BATON_ATTACK2; // our name

    return !bBatonAttack2;
}

/*
================
Thug_SpawnedCombatRulesCheck

Tells whether iMessage is one of the actions of these rules. If not, it says so on the console, with pMessage for the place that asked
================
*/
static BOOL Thug_SpawnedCombatRulesCheck(s32 iMessage, char *pMessage, BOOL bSupressMessage)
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
Thug_SpawnedMovementRulesCheck

Tells whether iMessage is one of the actions of these rules. If not, it says so on the console, with pMessage for the place that asked
================
*/
static BOOL Thug_SpawnedMovementRulesCheck(s32 iMessage, char *pMessage, BOOL bSupressMessage)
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
Thug_SpawnedRangedWeaponRulesCheck

Tells whether iMessage is one of the actions of these rules. If not, it says so on the console, with pMessage for the place that asked
================
*/
static BOOL Thug_SpawnedRangedWeaponRulesCheck(s32 iMessage, char *pMessage, BOOL bSupressMessage)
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
Thug_SpawnedCombatMoveRulesCheck

Tells whether iMessage is one of the actions of these rules. If not, it says so on the console, with pMessage for the place that asked
================
*/
static BOOL Thug_SpawnedCombatMoveRulesCheck(s32 iMessage, char *pMessage, BOOL bSupressMessage)
{
    BOOL bReturn = iMessage >= THUG_ACTION_JAB && iMessage <= THUG_ACTION_BATON_ATTACK2;

    if (!bReturn && !bSupressMessage) {
        printf("Thug Combat Move Rule Check: called from %s\n", pMessage);
        printf("%s in Thug Combat Move Rule Check\n\n", Thug_GetAction(iMessage));
    }

    return bReturn;
}
