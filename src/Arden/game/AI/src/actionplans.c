// actionplans.c -- what enemies can plan to do: a short list of steps, each with a start, a condition for its end, and an end

#include "common.h"
#include "Core/game/maths/inc/ps2_vecmat.h"
#include "Arden/game/GameObj/inc/obj_character.h"
#include "Core/game/maths/inc/maths.h"
#include "Core/game/maths/inc/ps2_qtn.h"

static BOOL PlanAction_MoveToEntry(sObjGame *pObj, sPlanActionArg *pArg);
static BOOL PlanAction_MoveToExec(sObjGame *pObj, sPlanActionArg *pArg);
static BOOL PlanAction_MoveToExit(sObjGame *pObj, sPlanActionArg *pArg);
static BOOL PlanAction_IdleEntry(sObjGame *pObj, sPlanActionArg *pArg);
static BOOL PlanAction_IdleExec(sObjGame *pObj, sPlanActionArg *pArg);
static BOOL PlanAction_IdleExit(sObjGame *pObj, sPlanActionArg *pArg);
static BOOL PlanAction_FireWeaponEntry(sObjGame *pObj, sPlanActionArg *pArg);
static BOOL PlanAction_FireWeaponExec(sObjGame *pObj, sPlanActionArg *pArg);
static BOOL PlanAction_FireWeaponExit(sObjGame *pObj, sPlanActionArg *pArg);
static BOOL PlanAction_BlockEntry(sObjGame *pObj, sPlanActionArg *pArg);
static BOOL PlanAction_BlockExec(sObjGame *pObj, sPlanActionArg *pArg);
static BOOL PlanAction_BlockExit(sObjGame *pObj, sPlanActionArg *pArg);
static BOOL PlanAction_JumpToEntry(sObjGame *pObj, sPlanActionArg *pArg);
static BOOL PlanAction_JumpToExec(sObjGame *pObj, sPlanActionArg *pArg);
static BOOL PlanAction_JumpToExit(sObjGame *pObj, sPlanActionArg *pArg);
static BOOL PlanAction_AttackAnimEntry(sObjGame *pObj, sPlanActionArg *pArg);
static BOOL PlanAction_AttackAnimExec(sObjGame *pObj, sPlanActionArg *pArg);
static BOOL PlanAction_AttackAnimExit(sObjGame *pObj, sPlanActionArg *pArg);
static BOOL PlanAction_NormalAnimEntry(sObjGame *pObj, sPlanActionArg *pArg);
static BOOL PlanAction_NormalAnimExec(sObjGame *pObj, sPlanActionArg *pArg);
static BOOL PlanAction_NormalAnimExit(sObjGame *pObj, sPlanActionArg *pArg);

sPlanActionFuncs gMoveTo = { "move to", PlanAction_MoveToEntry, PlanAction_MoveToExec, PlanAction_MoveToExit };
sPlanActionFuncs gIdle = { "idle", PlanAction_IdleEntry, PlanAction_IdleExec, PlanAction_IdleExit };
sPlanActionFuncs gFireWeapon =
        { "fire weapon", PlanAction_FireWeaponEntry, PlanAction_FireWeaponExec, PlanAction_FireWeaponExit };
sPlanActionFuncs gBlock = { "block", PlanAction_BlockEntry, PlanAction_BlockExec, PlanAction_BlockExit };
sPlanActionFuncs gJumpTo = { "jump", PlanAction_JumpToEntry, PlanAction_JumpToExec, PlanAction_JumpToExit };
sPlanActionFuncs gAttackAnim =
        { "attack anim", PlanAction_AttackAnimEntry, PlanAction_AttackAnimExec, PlanAction_AttackAnimExit };
sPlanActionFuncs gNormalAnim =
        { "normal anim", PlanAction_NormalAnimEntry, PlanAction_NormalAnimExec, PlanAction_NormalAnimExit };

/*
================
PlanAction_AddArgVector

Adds a step with a position to the plan
================
*/
void PlanAction_AddArgVector(sObjGame *pObj, sPlanActionFuncs *pFuncs, sVec3 *pPos)
{
    sObjCharacterNPC *pCharacter = ((sObjCharacter *) ((sObjInteractive *) pObj->pInfo)->pInfo)->pInfo;
    sPlan *pCurrentPlan = &pCharacter->plan;

    pCurrentPlan->planActions[pCurrentPlan->iNumActions].bEntry = FALSE;
    pCurrentPlan->planActions[pCurrentPlan->iNumActions].arg.eArgType = PLAN_ARG_TYPE_POS;

    memcpy(&pCurrentPlan->planActions[pCurrentPlan->iNumActions].arg.arg.pos, pPos, sizeof(sVec3));
    memcpy(&pCurrentPlan->planActions[pCurrentPlan->iNumActions].plan, pFuncs, sizeof(sPlanActionFuncs));

    pCurrentPlan->iNumActions++;
}

/*
================
PlanAction_AddArgValue

Adds a step with a number to the plan. What the number means is up to the step
================
*/
void PlanAction_AddArgValue(sObjGame *pObj, sPlanActionFuncs *pFuncs, u32 iValue)
{
    sObjCharacterNPC *pCharacter = ((sObjCharacter *) ((sObjInteractive *) pObj->pInfo)->pInfo)->pInfo;
    sPlan *pCurrentPlan = &pCharacter->plan;

    pCurrentPlan->planActions[pCurrentPlan->iNumActions].bEntry = FALSE;
    pCurrentPlan->planActions[pCurrentPlan->iNumActions].arg.eArgType = PLAN_ARG_TYPE_IVAL;
    pCurrentPlan->planActions[pCurrentPlan->iNumActions].arg.arg.iValue = iValue;

    memcpy(&pCurrentPlan->planActions[pCurrentPlan->iNumActions].plan, pFuncs, sizeof(sPlanActionFuncs));

    pCurrentPlan->iNumActions++;
}

/*
================
PlanAction_AddArgObject

Adds a step with an object to the plan
================
*/
void PlanAction_AddArgObject(sObjGame *pObj, sPlanActionFuncs *pFuncs, sObjGame *pTarget)
{
    sObjCharacterNPC *pCharacter = ((sObjCharacter *) ((sObjInteractive *) pObj->pInfo)->pInfo)->pInfo;
    sPlan *pCurrentPlan = &pCharacter->plan;

    pCurrentPlan->planActions[pCurrentPlan->iNumActions].bEntry = FALSE;
    pCurrentPlan->planActions[pCurrentPlan->iNumActions].arg.eArgType = PLAN_ARG_TYPE_OBJ;
    pCurrentPlan->planActions[pCurrentPlan->iNumActions].arg.arg.pObj = pTarget;

    memcpy(&pCurrentPlan->planActions[pCurrentPlan->iNumActions].plan, pFuncs, sizeof(sPlanActionFuncs));

    pCurrentPlan->iNumActions++;
}

/*
================
PlanAction_AddArgSound

Adds a step with a sound to the plan. Nobody calls it, and no step reads it
================
*/
void PlanAction_AddArgSound(sObjGame *pObj, sPlanActionFuncs *pFuncs, s32 iSound)
{
    sObjCharacterNPC *pCharacter = ((sObjCharacter *) ((sObjInteractive *) pObj->pInfo)->pInfo)->pInfo;
    sPlan *pCurrentPlan = &pCharacter->plan;

    pCurrentPlan->planActions[pCurrentPlan->iNumActions].bEntry = FALSE;
    pCurrentPlan->planActions[pCurrentPlan->iNumActions].arg.eArgType = PLAN_ARG_TYPE_SOUND;
    pCurrentPlan->planActions[pCurrentPlan->iNumActions].arg.arg.iValue = iSound;

    memcpy(&pCurrentPlan->planActions[pCurrentPlan->iNumActions].plan, pFuncs, sizeof(sPlanActionFuncs));

    pCurrentPlan->iNumActions++;
}

/*
================
PlanAction_CallCurrentExit

Ends the present step before its time, so that another plan can begin
================
*/
void PlanAction_CallCurrentExit(sObjGame *pObj)
{
    sObjCharacterNPC *pCharacter = ((sObjCharacter *) ((sObjInteractive *) pObj->pInfo)->pInfo)->pInfo;
    sPlan *pPlans = &pCharacter->plan;
    s32 i = pPlans->iCurrentAction;
    FnPlanActionFunc *pFnExitFunc;

    if (!pPlans->iNumActions) {
        return;
    }

    pFnExitFunc = pPlans->planActions[i].plan.pExit;

    if (pFnExitFunc) {
        pFnExitFunc(pObj, &pPlans->planActions[i].arg);
    }
}

/*
================
PlanAction_Run

Runs the plan by one frame. A step is started anew each frame until that works; after the last one the plan is empty
================
*/
void PlanAction_Run(sObjGame *pObj)
{
    sObjCharacterNPC *pCharacter = ((sObjCharacter *) ((sObjInteractive *) pObj->pInfo)->pInfo)->pInfo;
    sPlan *pPlan = &pCharacter->plan;
    sPlanAction *pPlanAction;

    if (pPlan->iNumActions) {
        pPlanAction = &pPlan->planActions[pPlan->iCurrentAction];

        if (!pPlanAction->bEntry) {
            pPlanAction->bEntry = pPlanAction->plan.pEntry(pObj, &pPlanAction->arg);
        } else if (pPlanAction->plan.pExec(pObj, &pPlanAction->arg)) {
            pPlanAction->plan.pExit(pObj, &pPlanAction->arg);

            pPlan->iCurrentAction++;

            if (pPlan->iCurrentAction == pPlan->iNumActions) {
                pPlan->iNumActions = 0;
            }
        }
    }
}

/*
================
PlanAction_StopMoving

Stops at once, and forgets both paths
================
*/
static void PlanAction_StopMoving(sObjGame *pObj)
{
    ObjCharacterNPC_StopMoving(pObj);
    ObjCharacterNPC_RemovePath(pObj, PATH_TYPE_GEOMETRY);
    ObjCharacterNPC_RemovePath(pObj, PATH_TYPE_OBJECT);
}

/*
================
PlanAction_MoveToEntry

The value of this step is an ECharacterSpeed. Where to go is set with ObjCharacterNPC_SetPath or a move target before
================
*/
static BOOL PlanAction_MoveToEntry(sObjGame *pObj, sPlanActionArg *pArg)
{
    sObjCharacterNPC *pCharacter = ((sObjCharacter *) ((sObjInteractive *) pObj->pInfo)->pInfo)->pInfo;

    pCharacter->characterSpeed = pArg->arg.iValue;

    return TRUE;
}

/*
================
PlanAction_MoveToExec
================
*/
static BOOL PlanAction_MoveToExec(sObjGame *pObj, sPlanActionArg *pArg)
{
    return ObjCharacterNPC_IsAtMovePoint(pObj);
}

/*
================
PlanAction_MoveToExit
================
*/
static BOOL PlanAction_MoveToExit(sObjGame *pObj, sPlanActionArg *pArg)
{
    return FALSE;
}

/*
================
PlanAction_IdleEntry

The value of this step is a time in thousandths of a second
================
*/
static BOOL PlanAction_IdleEntry(sObjGame *pObj, sPlanActionArg *pArg)
{
    ObjCharacterNPC_SetTimer(pObj, pArg);
    PlanAction_StopMoving(pObj);

    return TRUE;
}

/*
================
PlanAction_IdleExec
================
*/
static BOOL PlanAction_IdleExec(sObjGame *pObj, sPlanActionArg *pArg)
{
    return ObjCharacterNPC_CheckTimer(pObj);
}

/*
================
PlanAction_IdleExit
================
*/
static BOOL PlanAction_IdleExit(sObjGame *pObj, sPlanActionArg *pArg)
{
    ObjCharacterNPC_ResetTimer(pObj);

    return FALSE;
}

/*
================
PlanAction_FireWeaponEntry

The object of this step is the weapon that the character holds
================
*/
static BOOL PlanAction_FireWeaponEntry(sObjGame *pObj, sPlanActionArg *pArg)
{
    sObjCharacter *pCharacter = ((sObjInteractive *) pObj->pInfo)->pInfo;
    sObjRangedWeapon *pRangedWeapon = ((sObjObject *) ((sObjInteractive *) pArg->arg.pObj->pInfo)->pInfo)->pInfo;

    if (ObjCharacter_StartAttack(pObj, NPCACTIONS_ATK_RANGED_SHOOT, pCharacter->pCombatTarget, FALSE, TRUE)) {
        PlanAction_StopMoving(pObj);

        pRangedWeapon->bFiring = TRUE;

        return TRUE;
    }

    return FALSE;
}

/*
================
PlanAction_FireWeaponExec

The step is over when the target is out of sight or out of range. It is also over while the animation of the shot hasn't come in yet: bit 0 of nState is
off until then. PlanAction_JumpToExec and PlanAction_NormalAnimExec wait for that bit
================
*/
static BOOL PlanAction_FireWeaponExec(sObjGame *pObj, sPlanActionArg *pArg)
{
    sObjRangedWeapon *pRangedWeapon = ((sObjObject *) ((sObjInteractive *) pArg->arg.pObj->pInfo)->pInfo)->pInfo;
    sObjCharacter *pCharacter = ((sObjInteractive *) pObj->pInfo)->pInfo;
    sObjCharacterNPC *pCharacterNPC = pCharacter->pInfo;
    BOOL bCanSeeTarget = pCharacterNPC->target.bEnemySpotted;
    BOOL bInRange = pRangedWeapon->fRange >= pCharacterNPC->target.fDistance;

    return !bCanSeeTarget || !bInRange || !(pCharacter->nState & 0x1);
}

/*
================
PlanAction_FireWeaponExit
================
*/
static BOOL PlanAction_FireWeaponExit(sObjGame *pObj, sPlanActionArg *pArg)
{
    sObjRangedWeapon *pRangedWeapon = ((sObjObject *) ((sObjInteractive *) pArg->arg.pObj->pInfo)->pInfo)->pInfo;

    pRangedWeapon->bFiring = FALSE;

    return FALSE;
}

/*
================
PlanAction_BlockEntry

The value of this step is a time in thousandths of a second
================
*/
static BOOL PlanAction_BlockEntry(sObjGame *pObj, sPlanActionArg *pArg)
{
    ObjCharacterNPC_SetTimer(pObj, pArg);
    PlanAction_StopMoving(pObj);

    return TRUE;
}

/*
================
PlanAction_BlockExec
================
*/
static BOOL PlanAction_BlockExec(sObjGame *pObj, sPlanActionArg *pArg)
{
    ObjCharacter_SetMoveSet(pObj, CHAR_NPC_MOVE_COMBAT_BLOCK);

    return ObjCharacterNPC_CheckTimer(pObj);
}

/*
================
PlanAction_BlockExit
================
*/
static BOOL PlanAction_BlockExit(sObjGame *pObj, sPlanActionArg *pArg)
{
    ObjCharacterNPC_ResetTimer(pObj);

    return FALSE;
}

/*
================
PlanAction_JumpToEntry

Jumps as far as the vector of this step is long: forward if it points to the side of the target, otherwise backward
================
*/
static BOOL PlanAction_JumpToEntry(sObjGame *pObj, sPlanActionArg *pArg)
{
    sObjCharacter *pCharacter = ((sObjInteractive *) pObj->pInfo)->pInfo;
    s32 iAnimAction = NPCACTIONS_COMBAT_JUMP_BACKWARD;
    BOOL bReturn = FALSE;
    sVec3 vec1;

    Vec3_Sub(&vec1, &pCharacter->pCombatTarget->pos, &pObj->pos);

    if (Vec3_Dot(&vec1, &pArg->arg.pos) >= 0.0f) {
        iAnimAction = NPCACTIONS_COMBAT_JUMP_FORWARD;
    }

    if (ObjCharacter_TriggerAction(pObj, iAnimAction, CHAR_ACTION_MISC)) {
        sVec3 vOffset;
        sCharPosFudge *pPosFudge;

        Vec3_Set(&vOffset, 0.0f, 0.0f, Vec3_LenAcc(&pArg->arg.pos));

        if (iAnimAction == NPCACTIONS_COMBAT_JUMP_BACKWARD) {
            vOffset.z = -vOffset.z;
        }

        pPosFudge = ObjCharacter_InitPosFudgeStretch(pObj, &pCharacter->animCtrlBlend, &vOffset);
        pPosFudge->vSpeed.y = pPosFudge->vSpeed.x = 0.0f;
        Qtn_RotPoint(&pPosFudge->vSpeed, &pPosFudge->vSpeed, &pObj->qtn);

        bReturn = TRUE;
    }

    return bReturn;
}

/*
================
PlanAction_JumpToExec

The step is over as soon as the animation has come in
================
*/
static BOOL PlanAction_JumpToExec(sObjGame *pObj, sPlanActionArg *pArg)
{
    sObjCharacter *pCharacter = ((sObjInteractive *) pObj->pInfo)->pInfo;

    return pCharacter->nState & 0x1;
}

/*
================
PlanAction_JumpToExit
================
*/
static BOOL PlanAction_JumpToExit(sObjGame *pObj, sPlanActionArg *pArg)
{
    return FALSE;
}

/*
================
PlanAction_AttackAnimEntry

The value of this step is the number of an attack of the character's animations
================
*/
static BOOL PlanAction_AttackAnimEntry(sObjGame *pObj, sPlanActionArg *pArg)
{
    sObjCharacter *pCharacter;
    s32 iAnimAction = pArg->arg.iValue;

    pCharacter = ((sObjInteractive *) pObj->pInfo)->pInfo;
    ObjCharacterNPC_StopMoving(pObj);

    return ObjCharacter_StartAttack(pObj, iAnimAction, pCharacter->pCombatTarget, FALSE, TRUE);
}

/*
================
PlanAction_AttackAnimExec
================
*/
static BOOL PlanAction_AttackAnimExec(sObjGame *pObj, sPlanActionArg *pArg)
{
    sObjCharacter *pCharacter = ((sObjInteractive *) pObj->pInfo)->pInfo;

    return pCharacter->eAction == CHAR_ACTION_NONE;
}

/*
================
PlanAction_AttackAnimExit
================
*/
static BOOL PlanAction_AttackAnimExit(sObjGame *pObj, sPlanActionArg *pArg)
{
    return FALSE;
}

/*
================
PlanAction_NormalAnimEntry

The value of this step is the number of an action of the character's animations
================
*/
static BOOL PlanAction_NormalAnimEntry(sObjGame *pObj, sPlanActionArg *pArg)
{
    s32 iAnimAction = pArg->arg.iValue;

    return ObjCharacter_TriggerAction(pObj, iAnimAction, CHAR_ACTION_MISC);
}

/*
================
PlanAction_NormalAnimExec

The step is over as soon as the animation has come in
================
*/
static BOOL PlanAction_NormalAnimExec(sObjGame *pObj, sPlanActionArg *pArg)
{
    sObjCharacter *pCharacter = ((sObjInteractive *) pObj->pInfo)->pInfo;

    return pCharacter->nState & 0x1;
}

/*
================
PlanAction_NormalAnimExit
================
*/
static BOOL PlanAction_NormalAnimExit(sObjGame *pObj, sPlanActionArg *pArg)
{
    return FALSE;
}
