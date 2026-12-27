// master.c -- masters of martial arts: how a squad of them thinks, which blow comes next, and how scripts create them

#include "common.h"
#include "Core/game/maths/inc/ps2_vecmat.h"
#include "Arden/game/scriptvm/inc/stackobj.h"
#include "Arden/game/scriptvm/inc/builtin.h"
#include "Arden/game/BCWorld/inc/bcworld.h"

static void Master_SetupMovesArray(void);
static void Master_CreateMoves(void);
static BOOL Master_SelectRandomCombatMove(sObjGame *pObj);

static u32 giNumMasterCombatMovesAvailable = 0;
static u32 giNumMasterCombatMoves = 0;
static u32 giNumMasterSuccessfulMoves = 0;
static s32 gMasterActionTable[] =
        { 12, -1, -1, 13, -1, -1, 14, -1, -1, -1, 15, -1, -1, -1, -1, -1, 16, -1, -1, -1, 7, 1, 5, 6 };
static s32 giMasterMaxNumActions = 24;
static sCombatMove *gpMasterAvailableMoves[32];
static sCombatMove gMasterCombatMoves[32];

/*
================
MasterSquad_Rule

Lets one member of the squad think. A rule that isn't one of its present level sends it back to its first rules. As long as nothing is
wrong it watches with its passive senses, otherwise with the active ones
================
*/
s32 MasterSquad_Rule(sObjSquad *pSquad, u32 iUpdateAgent)
{
    sObjGame *pObj = pSquad->pSquadAgents[iUpdateAgent];
    sObjCharacterNPC *pCharacterNPC = ((sObjCharacter *) ((sObjInteractive *) pObj->pInfo)->pInfo)->pInfo;
    sRuleSystem *pBaseRules = ObjCharacterNPC_GetBaseRuleSystem(pObj);
    sRuleSystem *pCurrentRules = pCharacterNPC->pCurrentLevel;
    BOOL bPatrolingRules;
    BOOL bInvestigatingRules;
    BOOL bCollisionRules;

    if (pCurrentRules && pCurrentRules->pFnCheck) {
        if (!pCurrentRules->pFnCheck(pCharacterNPC->iSquadMessage, "MasterSquadRule", TRUE)) {
            pCharacterNPC->iSquadMessage = ObjCharacterNPC_GetBaseAction(pObj);
            pCharacterNPC->pCurrentLevel = pBaseRules;
        }
    }

    bPatrolingRules = gMasterPatrolRules.pFnCheck(pCharacterNPC->iSquadMessage, "MasterSquadRule", TRUE);
    bInvestigatingRules = gMasterPursuitRules.pFnCheck(pCharacterNPC->iSquadMessage, "MasterSquadRule", TRUE);
    bCollisionRules = gCollisionAvoidanceRules.pFnCheck(pCharacterNPC->iSquadMessage, "MasterSquadRule", TRUE);

    if (bPatrolingRules || bInvestigatingRules || (bCollisionRules && !pSquad->bAlert)) {
        ObjCharacter_SetMoveSet(pObj, CHAR_NPC_MOVE_NORMAL);

        pCharacterNPC->bOnAlert = FALSE;

        if (!bInvestigatingRules) {
            pCharacterNPC->target.pUpdateSenses = ObjCharacterNPC_PassiveSenses;
        } else {
            pCharacterNPC->target.pUpdateSenses = ObjCharacterNPC_ActiveSenses;
        }
    } else {
        ObjCharacter_SetMoveSet(pObj, CHAR_NPC_MOVE_COMBAT);

        pCharacterNPC->bOnAlert = TRUE;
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
Master_SetupCombatMoves

The three blows of a master, and which share of all blows each of them should have at most
================
*/
void Master_SetupCombatMoves(void)
{
    u32 i;
    ECombatMoveType combatMoves[3] = {
        COMBAT_MOVE_TYPE_POWER_MOVE,
        COMBAT_MOVE_TYPE_3_HIT_COMBO,
        COMBAT_MOVE_TYPE_JUMP_KICK
    };
    f32 attackRatio[3] = {
        0.3f,
        0.6f,
        0.1f
    };
    char moves[3][16] = {
        "power move",
        "3 hit combo",
        "jump kick"
    };

    giNumMasterCombatMoves = 3;

    for (i = 0; i < giNumMasterCombatMoves; i++) {
        strcpy(gMasterCombatMoves[i].move, moves[i]);
        gMasterCombatMoves[i].bAvailable = FALSE;
        gMasterCombatMoves[i].eMoveType = combatMoves[i];
        gMasterCombatMoves[i].fAttackRatio = attackRatio[i];
        gMasterCombatMoves[i].iNumTimesUsed = 0;
    }
}

/*
================
Master_CreateCombatPlan

Chooses up to so many blows, each time among those that haven't had their share yet
================
*/
void Master_CreateCombatPlan(sObjGame *pObj, u32 kiMaxNumMoves)
{
    u32 iNumMoves = 0;

    while (iNumMoves < kiMaxNumMoves) {
        Master_SetupMovesArray();
        Master_CreateMoves();

        if (Master_SelectRandomCombatMove(pObj)) {
            giNumMasterSuccessfulMoves++;
        } else {
            break;
        }

        iNumMoves++;
    }
}

/*
================
Master_GetAction

The name of an EMasterAction, for messages
================
*/
char *Master_GetAction(s32 iMessage)
{
    switch (iMessage) {
    case MASTER_ACTION_IDLE:

        return "master idle";
    case MASTER_ACTION_PATROL:

        return "master patrol";
    case MASTER_ACTION_HUNTING:

        return "master hunting";
    case MASTER_ACTION_PURSUIT:

        return "master pursuit";
    case MASTER_ACTION_RETREAT:

        return "master retreat";
    case MASTER_ACTION_LURK:

        return "master lurk";
    case MASTER_ACTION_COMBAT:

        return "combat";
    case MASTER_ACTION_ATTACK:

        return "attack";
    case MASTER_ACTION_USE_RANGED_WEAPON:

        return "use ranged weapon";
    case MASTER_ACTION_MOVE_TO_ATTACK:

        return "move to attack";
    case MASTER_ACTION_MOVE_TO_MELEE_POS:

        return "move to melee pos";
    case MASTER_ACTION_MOVE_TO_WEAPON_POS:

        return "move to weapon pos";
    case MASTER_ACTION_AVOID_FRIENDLY_FIRE:

        return "avoid friendly fire";
    case MASTER_ACTION_MOVE_TO_FIRING_POS:

        return "move to firing pos";
    case MASTER_ACTION_3HIT_COMBO:

        return "3 hit combo";
    case MASTER_ACTION_POWERMOVE:

        return "powermove";
    case MASTER_ACTION_JUMP_KICK:

        return "jump kick";
    }

    return NULL;
}

/*
================
Master_GetAnimAction

The number of an action among the animations of masters, or -1 if they have none for it
================
*/
s32 Master_GetAnimAction(s32 iAnimAction)
{
    if (iAnimAction >= giMasterMaxNumActions) {
        return -1;
    }

    return gMasterActionTable[iAnimAction];
}

/*
================
Master_ScriptAddCombatMove

Adds a blow for masters. Arguments: its name, and its share of all blows
================
*/
s32 Master_ScriptAddCombatMove(PtrVirtualMachine pMachine)
{
    char *pCombatMove = Script_GetStringArg(pMachine, 1);
    f32 fAttackRatio = Script_GetRealArg(pMachine, 2); // our name

    gMasterCombatMoves[giNumMasterCombatMoves].bAvailable = TRUE;
    gMasterCombatMoves[giNumMasterCombatMoves].fAttackRatio = fAttackRatio;
    gMasterCombatMoves[giNumMasterCombatMoves].iNumTimesUsed = 0;
    gMasterCombatMoves[giNumMasterCombatMoves].eMoveType = CombatMove_GetMoveType(pCombatMove);

    strcpy(gMasterCombatMoves[giNumMasterCombatMoves].move, pCombatMove);

    giNumMasterCombatMoves++;

    return 0;
}

/*
================
Master_ScriptCreateMaster

Creates a master that patrols, a woman. Arguments: her name, x, y, z, and the numbers of her skin and of her animations
================
*/
s32 Master_ScriptCreateMaster(PtrVirtualMachine pMachine)
{
    sObjGame *pMaster = NULL;
    char *pName = Script_GetStringArg(pMachine, 1);
    f32 x = Script_GetRealArg(pMachine, 2);
    f32 y = Script_GetRealArg(pMachine, 3);
    f32 z = Script_GetRealArg(pMachine, 4);
    s32 iSkin = Script_GetIntegerArg(pMachine, 5); // our name
    s32 iAnimSet = Script_GetIntegerArg(pMachine, 6); // our name
    sVec3 pos = { x, y, z };
    sMat33 identityMat;

    Mat33_SetIdentity(&identityMat);

    ObjCharacterNPC_Create(&pMaster);
    ObjCharacterNPC_Init(pMaster, BCWorld_GetSkin(gpFemaleChars, iSkin), BCWorld_GetAnimSet(gpFemaleChars, iAnimSet));
    ObjCharacter_SetAnimation(pMaster, 0, TRUE);
    ObjCharacter_SetStartPosition(pMaster, &pos, &identityMat);

    strcpy(pMaster->name, pName);

    ObjActive_AddObj(pMaster);

    {
        sObjCharacterNPC *pCharacterNPC = ((sObjCharacter *) ((sObjInteractive *) pMaster->pInfo)->pInfo)->pInfo;

        pCharacterNPC->eBaseAction = CHARACTER_NPC_BASE_ACTION_PATROL;
        pCharacterNPC->eNPCType = CHARACTER_NPC_TYPE_MARTIAL_ARTS_MASTER;
    }

    Script_ReturnGameObject(pMachine, pMaster);

    return 1;
}

/*
================
Master_CreateMoves

Lists the blows that Master_SetupMovesArray allows
================
*/
static void Master_CreateMoves(void)
{
    u32 i = 0;

    giNumMasterCombatMovesAvailable = 0;

    while (i < giNumMasterCombatMoves) {
        if (gMasterCombatMoves[i].bAvailable) {
            gpMasterAvailableMoves[giNumMasterCombatMovesAvailable++] = &gMasterCombatMoves[i];
        }

        i++;
    }
}

/*
================
Master_SelectRandomCombatMove

Starts one of the listed blows by chance. FALSE if there is none
================
*/
static BOOL Master_SelectRandomCombatMove(sObjGame *pObj)
{
    u32 iMove; // our name

    if (giNumMasterCombatMovesAvailable > 0) {
        iMove = rand() % giNumMasterCombatMovesAvailable;

        switch (gpMasterAvailableMoves[iMove]->eMoveType) {
        case COMBAT_MOVE_TYPE_POWER_MOVE:
            ObjCharacterNPC_ChangeLevel(pObj, &gMasterCombatMoveRules, MASTER_ACTION_POWERMOVE);
            break;

        case COMBAT_MOVE_TYPE_3_HIT_COMBO:
            ObjCharacterNPC_ChangeLevel(pObj, &gMasterCombatMoveRules, MASTER_ACTION_3HIT_COMBO);
            break;

        case COMBAT_MOVE_TYPE_JUMP_KICK:
            ObjCharacterNPC_ChangeLevel(pObj, &gMasterCombatMoveRules, MASTER_ACTION_JUMP_KICK);
            break;
        }

        gpMasterAvailableMoves[iMove]->iNumTimesUsed++;

        return TRUE;
    }

    return FALSE;
}
