// thug.c -- enemies that fight with their fists, a stick or a gun: how a squad of them thinks, which blow comes next, and how scripts create them

#include "common.h"
#include "Core/game/maths/inc/ps2_vecmat.h"
#include "Arden/game/scriptvm/inc/stackobj.h"
#include "Arden/game/scriptvm/inc/builtin.h"
#include "Arden/game/BCWorld/inc/bcworld.h"

static void Thug_SetupMovesArray(void);
static void Thug_SetupBatonMovesArray(void);
static void Thug_CreateMoves(void);
static void Thug_CreateBatonMoves(void);
static BOOL Thug_SelectRandomCombatMove(sObjGame *pObj);
static BOOL Thug_SelectRandomBatonCombatMove(sObjGame *pObj);

static u32 giNumThugStandardCombatMovesAvailable = 0;
static u32 giNumThugStandardCombatMoves = 0;
static u32 giNumThugStandardSuccessfulMoves = 0;
static u32 giNumThugBatonCombatMovesAvailable = 0;
static u32 giNumThugBatonCombatMoves = 0;
static u32 giNumThugBatonSuccessfulMoves = 0;
static s32 gThugActionTable[] = {
    4, 5, 6, 7, 8, 9, 12, 13, 14, 32, 18, 19, 20, 15, 16, 10, 22, 27, 28, 29, 30, 31, -1, -1, -1, -1, -1, 33, 34,
    35, 36, 37
};
static s32 giThugMaxNumActions = 32;
static sCombatMove *gpThugStandardAvailableMoves[32];
static sCombatMove gThugStandardCombatMoves[32];
static sCombatMove *gpThugBatonAvailableMoves[32];
static sCombatMove gThugBatonCombatMoves[32];

/*
================
ThugSquad_Rule

Lets one member of the squad think. A rule that isn't one of its present level sends it back to its first rules. As long as nothing is
wrong it watches with its passive senses, otherwise with the active ones
================
*/
s32 ThugSquad_Rule(sObjSquad *pSquad, u32 iUpdateAgent)
{
    sObjGame *pObj = pSquad->pSquadAgents[iUpdateAgent];
    sObjCharacterNPC *pCharacterNPC = ((sObjCharacter *) ((sObjInteractive *) pObj->pInfo)->pInfo)->pInfo;
    sRuleSystem *pBaseRules = ObjCharacterNPC_GetBaseRuleSystem(pObj);
    sRuleSystem *pCurrentRules = pCharacterNPC->pCurrentLevel;
    BOOL bBaseRules;
    BOOL bInvestigatingRules;
    BOOL bCollisionRules;

    if (pCurrentRules && pCurrentRules->pFnCheck) {
        if (!pCurrentRules->pFnCheck(pCharacterNPC->iSquadMessage, "ThugSquadRule", TRUE)) {
            pCharacterNPC->iSquadMessage = ObjCharacterNPC_GetBaseAction(pObj);
            pCharacterNPC->pCurrentLevel = pBaseRules;
        }
    }

    bBaseRules = pBaseRules->pFnCheck(pCharacterNPC->iSquadMessage, "ThugSquadRule", TRUE);
    bInvestigatingRules = gThugInvestigateRules.pFnCheck(pCharacterNPC->iSquadMessage, "ThugSquadRule", TRUE);
    bCollisionRules = gCollisionAvoidanceRules.pFnCheck(pCharacterNPC->iSquadMessage, "ThugSquadRule", TRUE);

    ObjCharacter_SetMoveSet(pObj, CHAR_NPC_MOVE_NORMAL);

    if (bBaseRules || bInvestigatingRules || (bCollisionRules && !pSquad->bAlert)) {
        pCharacterNPC->bOnAlert = FALSE;

        if (!bInvestigatingRules) {
            pCharacterNPC->target.pUpdateSenses = ObjCharacterNPC_PassiveSenses;
        } else {
            pCharacterNPC->target.pUpdateSenses = ObjCharacterNPC_ActiveSenses;
        }
    } else {
        if (pCharacterNPC->target.fDistance <= 400.0f) {
            ObjCharacter_SetMoveSet(pObj, CHAR_NPC_MOVE_COMBAT);
        }

        pCharacterNPC->target.pUpdateSenses = ObjCharacterNPC_ActiveSenses;
    }

    if (AgentHealth_CheckHealthState(pObj)) {
        AgentHealth_SetHealthRule(pObj);
    }

    Rule_RunPlan(pBaseRules, pObj);

    return 0;
}

/*
================
Thug_SetupCombatMoves

The four blows of an unarmed thug, and which share of all blows each of them should have at most
================
*/
void Thug_SetupCombatMoves(void)
{
    u32 i;
    ECombatMoveType combatMoves[4] = {
        COMBAT_MOVE_TYPE_JAB,
        COMBAT_MOVE_TYPE_HOOK,
        COMBAT_MOVE_TYPE_KICK,
        COMBAT_MOVE_TYPE_JUMP_KICK
    };
    f32 attackRatio[4] = {
        0.5f,
        0.3f,
        0.1f,
        0.1f
    };
    char moves[4][16] = {
        "jab",
        "hook",
        "kick",
        "jump kick"
    };

    giNumThugStandardCombatMoves = 4;

    for (i = 0; i < giNumThugStandardCombatMoves; i++) {
        strcpy(gThugStandardCombatMoves[i].move, moves[i]);
        gThugStandardCombatMoves[i].bAvailable = FALSE;
        gThugStandardCombatMoves[i].eMoveType = combatMoves[i];
        gThugStandardCombatMoves[i].fAttackRatio = attackRatio[i];
        gThugStandardCombatMoves[i].iNumTimesUsed = 0;
    }
}

/*
================
Thug_DisplayStats

Empty in the release
================
*/
void Thug_DisplayStats(void)
{
}

/*
================
Thug_CreateStandardCombatPlan

Chooses up to so many blows, each time among those that haven't had their share yet
================
*/
void Thug_CreateStandardCombatPlan(sObjGame *pObj, u32 kiMaxNumMoves)
{
    u32 iNumMoves = 0;

    while (iNumMoves < kiMaxNumMoves) {
        Thug_SetupMovesArray();
        Thug_CreateMoves();

        if (Thug_SelectRandomCombatMove(pObj)) {
            giNumThugStandardSuccessfulMoves++;
        } else {
            break;
        }

        iNumMoves++;
    }
}

/*
================
Thug_CreateBatonCombatPlan

The same for a thug with a stick
================
*/
void Thug_CreateBatonCombatPlan(sObjGame *pObj, u32 kiMaxNumMoves)
{
    u32 iNumMoves = 0;

    while (iNumMoves < kiMaxNumMoves) {
        Thug_SetupBatonMovesArray();
        Thug_CreateBatonMoves();

        if (Thug_SelectRandomBatonCombatMove(pObj)) {
            giNumThugBatonSuccessfulMoves++;
        } else {
            break;
        }

        iNumMoves++;
    }
}

/*
================
Thug_GetAction

The name of an EThugAction, for messages
================
*/
char *Thug_GetAction(s32 iMessage)
{
    switch (iMessage) {
    case THUG_ACTION_IDLE:

        return "thug idle";
    case THUG_ACTION_CHECK:

        return "thug check";
    case THUG_ACTION_SENTRY:

        return "thug sentry";
    case THUG_ACTION_SUPER_SENTRY:

        return "thug super sentry";
    case THUG_ACTION_PATROL:

        return "thug patrol";
    case THUG_ACTION_INVESTIGATE:

        return "thug investigate";
    case THUG_ACTION_LOCATE_TARGET:

        return "thug locate target";
    case THUG_ACTION_LOCATE_ALLY:

        return "thug locate ally";
    case THUG_ACTION_LEG_IT:

        return "thug leg it";
    case THUG_ACTION_COMBAT:

        return "thug combat";
    case THUG_ACTION_ATTACK:

        return "thug attack";
    case THUG_ACTION_USE_RANGED_WEAPON:

        return "thug use ranged weapon";
    case THUG_ACTION_MOVE_TO_ATTACK:

        return "thug move to attack";
    case THUG_ACTION_MOVE_TO_MELEE_POS:

        return "thug move to attack pos";
    case THUG_ACTION_MOVE_TO_WEAPON_POS:

        return "thug move to weapon pos";
    case THUG_ACTION_AVOID_FRIENDLY_FIRE:

        return "thug avoid friendly fire";
    case THUG_ACTION_MOVE_TO_FIRING_POS:

        return "thug move to firing pos";
    case THUG_ACTION_JAB:

        return "jab";
    case THUG_ACTION_HOOK:

        return "hook";
    case THUG_ACTION_KICK:

        return "kick";
    case THUG_ACTION_JUMP_KICK:

        return "jump kick";
    }

    return NULL;
}

/*
================
Thug_GetAnimAction

The number of an action among the animations of thugs, or -1 if they have none for it
================
*/
s32 Thug_GetAnimAction(s32 iAnimAction)
{
    if (iAnimAction >= giThugMaxNumActions) {
        return -1;
    }

    return gThugActionTable[iAnimAction];
}

/*
================
Thug_GetSentryDefaultRule
================
*/
sRuleSystem *Thug_GetSentryDefaultRule(sObjGame *pObj)
{
    return &gThugSentryRules;
}

/*
================
Thug_GetPatrolDefaultRule
================
*/
sRuleSystem *Thug_GetPatrolDefaultRule(sObjGame *pObj)
{
    return &gThugPatrolRules;
}

/*
================
Thug_ScriptAddStandardCombatMove

Adds a blow for unarmed thugs. Arguments: its name, and its share of all blows
================
*/
s32 Thug_ScriptAddStandardCombatMove(PtrVirtualMachine pMachine)
{
    char *pCombatMove = Script_GetStringArg(pMachine, 1);
    f32 fAttackRatio = Script_GetRealArg(pMachine, 2); // our name

    gThugStandardCombatMoves[giNumThugStandardCombatMoves].bAvailable = TRUE;
    gThugStandardCombatMoves[giNumThugStandardCombatMoves].fAttackRatio = fAttackRatio;
    gThugStandardCombatMoves[giNumThugStandardCombatMoves].iNumTimesUsed = 0;
    gThugStandardCombatMoves[giNumThugStandardCombatMoves].eMoveType = CombatMove_GetMoveType(pCombatMove);

    strcpy(gThugStandardCombatMoves[giNumThugStandardCombatMoves].move, pCombatMove);

    giNumThugStandardCombatMoves++;

    return 0;
}

/*
================
Thug_ScriptAddBatonCombatMove

Adds a blow for thugs with a stick. Arguments: its name, and its share of all blows
================
*/
s32 Thug_ScriptAddBatonCombatMove(PtrVirtualMachine pMachine)
{
    char *pCombatMove = Script_GetStringArg(pMachine, 1);
    f32 fAttackRatio = Script_GetRealArg(pMachine, 2); // our name

    gThugBatonCombatMoves[giNumThugBatonCombatMoves].bAvailable = TRUE;
    gThugBatonCombatMoves[giNumThugBatonCombatMoves].fAttackRatio = fAttackRatio;
    gThugBatonCombatMoves[giNumThugBatonCombatMoves].iNumTimesUsed = 0;
    gThugBatonCombatMoves[giNumThugBatonCombatMoves].eMoveType = CombatMove_GetMoveType(pCombatMove);

    strcpy(gThugBatonCombatMoves[giNumThugBatonCombatMoves].move, pCombatMove);

    giNumThugBatonCombatMoves++;

    return 0;
}

/*
================
Thug_ScriptCreateStandardThug

Creates an unarmed thug that patrols. Arguments: its name, x, y, z, and the numbers of its skin and of its animations
================
*/
s32 Thug_ScriptCreateStandardThug(PtrVirtualMachine pMachine)
{
    sObjGame *pStandardThug = NULL;
    char *pName = Script_GetStringArg(pMachine, 1);
    f32 x = Script_GetRealArg(pMachine, 2);
    f32 y = Script_GetRealArg(pMachine, 3);
    f32 z = Script_GetRealArg(pMachine, 4);
    s32 iSkin = Script_GetIntegerArg(pMachine, 5); // our name
    s32 iAnimSet = Script_GetIntegerArg(pMachine, 6); // our name
    sVec3 pos = { x, y, z };
    sMat33 identityMat;

    Mat33_SetIdentity(&identityMat);

    ObjCharacterNPC_Create(&pStandardThug);
    ObjCharacterNPC_Init(pStandardThug, BCWorld_GetSkin(gpMaleChars, iSkin), BCWorld_GetAnimSet(gpMaleChars, iAnimSet));
    ObjCharacter_SetAnimation(pStandardThug, 0, TRUE);
    ObjCharacter_SetStartPosition(pStandardThug, &pos, &identityMat);

    strcpy(pStandardThug->name, pName);

    ObjActive_AddObj(pStandardThug);

    {
        sObjCharacterNPC *pCharacterNPC = ((sObjCharacter *) ((sObjInteractive *) pStandardThug->pInfo)->pInfo)->pInfo;

        pCharacterNPC->eBaseAction = CHARACTER_NPC_BASE_ACTION_PATROL;
        pCharacterNPC->eNPCType = CHARACTER_NPC_TYPE_STANDARD_THUG;
    }

    Script_ReturnGameObject(pMachine, pStandardThug);

    return 1;
}

/*
================
Thug_ScriptCreateGunman

Creates a thug that patrols with a pistol. Arguments as for Thug_ScriptCreateStandardThug
================
*/
s32 Thug_ScriptCreateGunman(PtrVirtualMachine pMachine)
{
    sObjGame *pGunman = NULL;
    sObjGame *pGun = NULL;
    char *pName = Script_GetStringArg(pMachine, 1);
    f32 x = Script_GetRealArg(pMachine, 2);
    f32 y = Script_GetRealArg(pMachine, 3);
    f32 z = Script_GetRealArg(pMachine, 4);
    s32 iSkin = Script_GetIntegerArg(pMachine, 5); // our name
    s32 iAnimSet = Script_GetIntegerArg(pMachine, 6); // our name
    sVec3 pos = { x, y, z };
    char gunString[32];
    sMat33 identityMat;

    Mat33_SetIdentity(&identityMat);

    ObjCharacterNPC_Create(&pGunman);
    ObjCharacterNPC_Init(pGunman, BCWorld_GetSkin(gpMaleChars, iSkin), BCWorld_GetAnimSet(gpMaleChars, iAnimSet));
    ObjCharacter_SetAnimation(pGunman, 0, TRUE);
    ObjCharacter_SetStartPosition(pGunman, &pos, &identityMat);

    strcpy(pGunman->name, pName);

    ObjActive_AddObj(pGunman);

    {
        sObjCharacterNPC *pCharacterNPC = ((sObjCharacter *) ((sObjInteractive *) pGunman->pInfo)->pInfo)->pInfo;

        pCharacterNPC->eBaseAction = CHARACTER_NPC_BASE_ACTION_PATROL;
        pCharacterNPC->eNPCType = CHARACTER_NPC_TYPE_GUNMAN;
    }

    ObjRangedWeapon_Create(&pGun);
    ObjRangedWeapon_Init(pGun, RANGED_WEAPON_TYPE_PISTOL, pGunman);
    ObjRangedWeapon_SetTarget(pGun,
            ((sObjCharacter *) ((sObjInteractive *) gpPlayerCharacter->pInfo)->pInfo)->apvJointPos[CHARACTER_LIMB_PELVIS]);
    ObjCharacter_SetRightHandObj(pGunman, pGun);

    sprintf(gunString, "gun%d", giNumberOfWeapons + 1);

    strcpy(pGun->name, gunString);

    gpWeaponArray[giNumberOfWeapons++] = pGun;

    ObjActive_AddObj(pGun);

    Script_ReturnGameObject(pMachine, pGunman);

    return 1;
}

/*
================
Thug_ScriptCreateBatonThug

Creates a thug that patrols with a stick. Arguments as for Thug_ScriptCreateStandardThug
================
*/
s32 Thug_ScriptCreateBatonThug(PtrVirtualMachine pMachine)
{
    sObjGame *pBatonThug = NULL;
    sObjGame *pMeleeWeapon = NULL;
    char *pName = Script_GetStringArg(pMachine, 1);
    f32 x = Script_GetRealArg(pMachine, 2);
    f32 y = Script_GetRealArg(pMachine, 3);
    f32 z = Script_GetRealArg(pMachine, 4);
    s32 iSkin = Script_GetIntegerArg(pMachine, 5); // our name
    s32 iAnimSet = Script_GetIntegerArg(pMachine, 6); // our name
    sVec3 pos = { x, y, z };
    char meleeString[32];

    ObjCharacterNPC_Create(&pBatonThug);
    ObjCharacterNPC_Init(pBatonThug, BCWorld_GetSkin(gpMaleChars, iSkin), BCWorld_GetAnimSet(gpMaleChars, iAnimSet));
    ObjCharacter_SetAnimation(pBatonThug, 0, TRUE);
    ObjCharacter_SetPosition(pBatonThug, &pos);

    strcpy(pBatonThug->name, pName);

    {
        sObjInteractive *pInteractive = pBatonThug->pInfo;

        Vec3_Copy(&pInteractive->startPos, &pos);
    }

    ObjActive_AddObj(pBatonThug);

    {
        sObjCharacterNPC *pCharacterNPC = ((sObjCharacter *) ((sObjInteractive *) pBatonThug->pInfo)->pInfo)->pInfo;

        pCharacterNPC->eBaseAction = CHARACTER_NPC_BASE_ACTION_PATROL;
        pCharacterNPC->eNPCType = CHARACTER_NPC_TYPE_BATON_THUG;
    }

    ObjObjectHandWeapon_Create(&pMeleeWeapon);
    ObjObjectHandWeapon_Init(pMeleeWeapon, NULL, NULL, -10.0f, 42.0f);
    ObjCharacter_SetRightHandObj(pBatonThug, pMeleeWeapon);

    sprintf(meleeString, "melee%d", giNumberOfWeapons + 1);

    strcpy(pMeleeWeapon->name, meleeString);

    gpWeaponArray[giNumberOfWeapons++] = pMeleeWeapon;

    ObjActive_AddObj(pMeleeWeapon);

    Script_ReturnGameObject(pMachine, pBatonThug);

    return 1;
}

/*
================
Thug_CreateMoves

Lists the blows that Thug_SetupMovesArray allows
================
*/
static void Thug_CreateMoves(void)
{
    u32 i = 0;

    giNumThugStandardCombatMovesAvailable = 0;

    while (i < giNumThugStandardCombatMoves) {
        if (gThugStandardCombatMoves[i].bAvailable) {
            gpThugStandardAvailableMoves[giNumThugStandardCombatMovesAvailable++] = &gThugStandardCombatMoves[i];
        }

        i++;
    }
}

/*
================
Thug_CreateBatonMoves

Lists the blows that Thug_SetupBatonMovesArray allows
================
*/
static void Thug_CreateBatonMoves(void)
{
    u32 i = 0;

    giNumThugBatonCombatMovesAvailable = 0;

    while (i < giNumThugBatonCombatMoves) {
        if (gThugBatonCombatMoves[i].bAvailable) {
            gpThugBatonAvailableMoves[giNumThugBatonCombatMovesAvailable++] = &gThugBatonCombatMoves[i];
        }

        i++;
    }
}

/*
================
Thug_SelectRandomCombatMove

Starts one of the listed blows by chance. FALSE if there is none
================
*/
static BOOL Thug_SelectRandomCombatMove(sObjGame *pObj)
{
    sObjCharacterNPC *pCharacterNPC = ((sObjCharacter *) ((sObjInteractive *) pObj->pInfo)->pInfo)->pInfo;
    u32 iMove; // our name

    if (giNumThugStandardCombatMovesAvailable > 0) {
        iMove = rand() % giNumThugStandardCombatMovesAvailable;

        switch (gpThugStandardAvailableMoves[iMove]->eMoveType) {
        case COMBAT_MOVE_TYPE_JAB:
            if (pCharacterNPC->eBaseAction != CHARACTER_NPC_BASE_ACTION_SPAWNED_ATTACK) {
                ObjCharacterNPC_ChangeLevel(pObj, &gThugCombatMoveRules, THUG_ACTION_JAB);
            } else {
                ObjCharacterNPC_ChangeLevel(pObj, &gThugSpawnedCombatMoveRules, THUG_ACTION_JAB);
            }
            break;

        case COMBAT_MOVE_TYPE_HOOK:
            if (pCharacterNPC->eBaseAction != CHARACTER_NPC_BASE_ACTION_SPAWNED_ATTACK) {
                ObjCharacterNPC_ChangeLevel(pObj, &gThugCombatMoveRules, THUG_ACTION_HOOK);
            } else {
                ObjCharacterNPC_ChangeLevel(pObj, &gThugSpawnedCombatMoveRules, THUG_ACTION_HOOK);
            }
            break;

        case COMBAT_MOVE_TYPE_KICK:
            if (pCharacterNPC->eBaseAction != CHARACTER_NPC_BASE_ACTION_SPAWNED_ATTACK) {
                ObjCharacterNPC_ChangeLevel(pObj, &gThugCombatMoveRules, THUG_ACTION_KICK);
            } else {
                ObjCharacterNPC_ChangeLevel(pObj, &gThugSpawnedCombatMoveRules, THUG_ACTION_KICK);
            }
            break;

        case COMBAT_MOVE_TYPE_JUMP_KICK:
            if (pCharacterNPC->eBaseAction != CHARACTER_NPC_BASE_ACTION_SPAWNED_ATTACK) {
                ObjCharacterNPC_ChangeLevel(pObj, &gThugCombatMoveRules, THUG_ACTION_JUMP_KICK);
            } else {
                ObjCharacterNPC_ChangeLevel(pObj, &gThugSpawnedCombatMoveRules, THUG_ACTION_JUMP_KICK);
            }
            break;
        }

        gpThugStandardAvailableMoves[iMove]->iNumTimesUsed++;

        return TRUE;
    }

    return FALSE;
}

/*
================
Thug_SelectRandomBatonCombatMove

The same for a thug with a stick
================
*/
static BOOL Thug_SelectRandomBatonCombatMove(sObjGame *pObj)
{
    sObjCharacterNPC *pCharacterNPC = ((sObjCharacter *) ((sObjInteractive *) pObj->pInfo)->pInfo)->pInfo;
    u32 iMove; // our name

    if (giNumThugBatonCombatMovesAvailable > 0) {
        iMove = rand() % giNumThugBatonCombatMovesAvailable;

        switch (gpThugBatonAvailableMoves[iMove]->eMoveType) {
        case COMBAT_MOVE_TYPE_2_HIT_BATON_COMBO:
            if (pCharacterNPC->eBaseAction != CHARACTER_NPC_BASE_ACTION_SPAWNED_ATTACK) {
                ObjCharacterNPC_ChangeLevel(pObj, &gThugCombatMoveRules, THUG_ACTION_BATON_2HIT);
            } else {
                ObjCharacterNPC_ChangeLevel(pObj, &gThugSpawnedCombatMoveRules, THUG_ACTION_BATON_2HIT);
            }
            break;

        case COMBAT_MOVE_TYPE_BATON_ATTACK1:
            if (pCharacterNPC->eBaseAction != CHARACTER_NPC_BASE_ACTION_SPAWNED_ATTACK) {
                ObjCharacterNPC_ChangeLevel(pObj, &gThugCombatMoveRules, THUG_ACTION_BATON_ATTACK1);
            } else {
                ObjCharacterNPC_ChangeLevel(pObj, &gThugSpawnedCombatMoveRules, THUG_ACTION_BATON_ATTACK1);
            }
            break;

        case COMBAT_MOVE_TYPE_BATON_ATTACK2:
            if (pCharacterNPC->eBaseAction != CHARACTER_NPC_BASE_ACTION_SPAWNED_ATTACK) {
                ObjCharacterNPC_ChangeLevel(pObj, &gThugCombatMoveRules, THUG_ACTION_BATON_ATTACK2);
            } else {
                ObjCharacterNPC_ChangeLevel(pObj, &gThugSpawnedCombatMoveRules, THUG_ACTION_BATON_ATTACK2);
            }
            break;
        }

        gpThugBatonAvailableMoves[iMove]->iNumTimesUsed++;

        return TRUE;
    }

    return FALSE;
}
