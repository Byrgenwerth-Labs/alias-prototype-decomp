// obj_squad.c -- squads: agents that share a patrol path, security cameras and an alarm. A squad is a game object without a place of its own

#include "common.h"
#include "Core/game/maths/inc/ps2_vecmat.h"
#include "Core/game/timer/inc/timer.h"
#include "Arden/game/scriptvm/inc/builtin.h"
#include "Arden/game/scriptvm/inc/stackobj.h"

static BOOL ObjSquad_Update(sObjGame *pObj);

BOOL bAllowCameraAlarm = TRUE;
BOOL gbAgentInCombat = 0;
static u32 giNumPatrolNodes = 0;
static PtrPatrolPathNode gpPatrolNodes = NULL;
static u32 giAlarmTimer = 0;
static sObjGame *gpLastAgentInCombat = NULL;

/*
================
ObjSquad_Create
================
*/
void ObjSquad_Create(sObjGame **ppObj)
{
    sObjGame *pGameObj = Mem_Malloc(sizeof(sObjGame), "sObjGame");
    sObjInteractive *pInteractiveObj = Mem_Malloc(sizeof(sObjInteractive), "sObjInteractive");
    sObjObject *pObject = Mem_Malloc(sizeof(sObjObject), "sObjObject");
    sObjSquad *pSquad = Mem_Malloc(sizeof(sObjSquad), "sObjSquad"); // our name

    pGameObj->pInfo = pInteractiveObj;
    pInteractiveObj->pInfo = pObject;
    pObject->pInfo = pSquad;

    pGameObj->type = OBJ_TYPE_INTERACTIVE;
    pInteractiveObj->subType = OBJ_SUBTYPE_OBJECT;
    pObject->variant = OBJ_OBJECT_VARIANT_SQUAD;

    *ppObj = pGameObj;
}

/*
================
ObjSquad_Delete
================
*/
void ObjSquad_Delete(sObjGame **ppObj)
{
    sObjGame *pObj = *ppObj;
    sObjInteractive *pInteractive = pObj->pInfo;
    sObjObject *pObject = pInteractive->pInfo;

    Mem_Free(pObject->pInfo);
    Mem_Free(pObject);
    Mem_Free(pInteractive);
    Mem_Free(pObj);
}

/*
================
ObjSquad_Init
================
*/
void ObjSquad_Init(sObjGame *pObj)
{
    sObjInteractive *pInteractive = pObj->pInfo;
    PtrObjSquad pSquad = ((sObjObject *) pInteractive->pInfo)->pInfo;
    sObjObject *pObject = pInteractive->pInfo; // our name

    pSquad->eSquadControl = SQUAD_CONTROL_NORMAL;
    pSquad->iNumNodes = 0;
    pSquad->iNumSquadAgents = 0;
    pSquad->pPatrolPath = NULL;
    pSquad->bAlert = FALSE;
    pSquad->iNumSquadCameras = 0;
    pSquad->iCurrentStimuli = -1;
    pSquad->pAlarm = NULL;
    pSquad->pFnSquadRules = NULL;

    pObject->pColInfo = NULL;

    memset(pSquad->pSquadAgents, 0, sizeof(pSquad->pSquadAgents));
    memset(pSquad->pSquadCameras, 0, sizeof(pSquad->pSquadCameras));
    memset(pSquad->stimuli, 0, sizeof(pSquad->stimuli));

    pInteractive->pFnUpdate = ObjSquad_Update;
}

/*
================
ObjSquad_SetBehaviourRule

The function that decides for the squad's agents: ObjSquad_Update calls it for each of them
================
*/
void ObjSquad_SetBehaviourRule(PtrObjSquad pSquad, FnSquadRuleFunction *pRuleFunction)
{
    pSquad->pFnSquadRules = pRuleFunction;
}

/*
================
ConstructPatrolNodes

Takes over the patrol points of a level: their number, the points themselves, and then for each one the offsets of the points that it
leads to. The offsets become addresses
================
*/

void ConstructPatrolNodes(u8 *pData)
{
    u32 *pConnections;
    u32 i;
    u32 j;

    giNumPatrolNodes = *(u32 *) pData;
    gpPatrolNodes = (PtrPatrolPathNode) (pData + sizeof(u32));

    pConnections = (u32 *) (gpPatrolNodes + giNumPatrolNodes);

    for (i = 0; i < giNumPatrolNodes; i++) {
        for (j = 0; j < gpPatrolNodes[i].iNumConnections; j++) {
            gpPatrolNodes[i].pConnections[j] = (PtrPatrolPathNode) (pData + *pConnections++);
        }
    }
}

/*
================
GetPatrolPoints
================
*/
PtrPatrolPathNode GetPatrolPoints(void)
{
    return gpPatrolNodes;
}

/*
================
GetNumPatrolPoints
================
*/
u32 GetNumPatrolPoints(void)
{
    return giNumPatrolNodes;
}

/*
================
ObjSquad_AddStimuli

Notes something that the whole squad should look into. When all ten places are used it starts again with the first one
================
*/
void ObjSquad_AddStimuli(sObjSquad *pSquad, sVec3 *pPos, EStimulusType eType)
{
    if (pSquad->iCurrentStimuli == 9) {
        pSquad->iCurrentStimuli = -1;
    }

    pSquad->iCurrentStimuli++;

    pSquad->stimuli[pSquad->iCurrentStimuli].eType = eType;
    pSquad->stimuli[pSquad->iCurrentStimuli].iTimeStamp = Timer_GetTime();
    pSquad->stimuli[pSquad->iCurrentStimuli].pPos = pPos;
}

/*
================
ObjSquad_ClearStimuli
================
*/
void ObjSquad_ClearStimuli(sObjSquad *pSquad)
{
    pSquad->iCurrentStimuli = -1;
}

/*
================
ObjSquad_AddCamera

Lets a security camera alarm the squad. A squad has four of them at most, a fifth one is left out
================
*/
void ObjSquad_AddCamera(sObjSquad *pSquad, sObjGame *pObj)
{
    if (pSquad->iNumSquadCameras < 4) {
        pSquad->pSquadCameras[pSquad->iNumSquadCameras] = pObj;
        pSquad->iNumSquadCameras++;
    }
}

/*
================
ObjSquad_CameraUpdate

Alarms the squad when one of its cameras has seen somebody
================
*/
void ObjSquad_CameraUpdate(sObjSquad *pSquad)
{
    sObjGame *pObj;
    sObjScriptCamera *pScriptCamera;
    BOOL bAlert = FALSE;
    s32 i = 0;
    u32 iCurrentTime = Timer_GetTime();

    if (bAllowCameraAlarm) {
        while (i < pSquad->iNumSquadCameras) {
            pObj = pSquad->pSquadCameras[i];
            pScriptCamera = pObj->pInfo;

            if (pScriptCamera->bAlert && !pSquad->bAlert) {
                // BUG: without a stimulus the number is -1, and the time is read in front of the table
                if (pSquad->iCurrentStimuli >= 0 || iCurrentTime - pSquad->stimuli[pSquad->iCurrentStimuli].iTimeStamp > 2000) {
                    ObjSquad_AddStimuli(pSquad, pScriptCamera->pTarget, STIMULUS_TYPE_CAMERA);
                }
            }

            bAlert = bAlert || pScriptCamera->bAlert;
            i++;
        }

        if (bAlert) {
            pSquad->bAlert = bAlert;
        }
    }
}

/*
================
ObjSquad_ScriptCreateThugSquad

Makes a squad that follows the rules of thugs. The script gives its name and gets the squad back
================
*/
s32 ObjSquad_ScriptCreateThugSquad(PtrVirtualMachine pMachine)
{
    sObjGame *pSquad = NULL;
    char *pName = Script_GetStringArg(pMachine, 1); // our name

    ObjSquad_Create(&pSquad);
    ObjSquad_Init(pSquad);
    strcpy(pSquad->name, pName);

    {
        sObjSquad *pSquadObject = ((sObjObject *) ((sObjInteractive *) pSquad->pInfo)->pInfo)->pInfo;

        pSquadObject->iNumNodes = GetNumPatrolPoints();
        pSquadObject->pPatrolPath = GetPatrolPoints();
        ObjSquad_SetBehaviourRule(pSquadObject, ThugSquad_Rule);
    }

    gpSquadArray[giNumberOfSquads++] = pSquad;
    ObjActive_AddObj(pSquad);

    Script_ReturnGameObject(pMachine, pSquad);

    return 1;
}

/*
================
ObjSquad_ScriptCreateMasterSquad

The same for a squad that follows the rules of a master
================
*/
s32 ObjSquad_ScriptCreateMasterSquad(PtrVirtualMachine pMachine)
{
    sObjGame *pSquad = NULL;
    char *pName = Script_GetStringArg(pMachine, 1); // our name

    ObjSquad_Create(&pSquad);
    ObjSquad_Init(pSquad);
    strcpy(pSquad->name, pName);

    {
        sObjSquad *pSquadObject = ((sObjObject *) ((sObjInteractive *) pSquad->pInfo)->pInfo)->pInfo;

        pSquadObject->iNumNodes = GetNumPatrolPoints();
        pSquadObject->pPatrolPath = GetPatrolPoints();
        ObjSquad_SetBehaviourRule(pSquadObject, MasterSquad_Rule);
    }

    gpSquadArray[giNumberOfSquads++] = pSquad;
    ObjActive_AddObj(pSquad);

    Script_ReturnGameObject(pMachine, pSquad);

    return 1;
}

/*
================
ObjSquad_ScriptAddAgent

Puts a character, the script's second argument, into a squad, its first one
================
*/
s32 ObjSquad_ScriptAddAgent(PtrVirtualMachine pMachine)
{
    sObjGame *pObj;
    sObjGame *pAgent; // our name
    sObjSquad *pSquad;
    sObjCharacterNPC *pCharacterNPC;

    pObj = Script_GetGameObjectArg(pMachine, 1);
    pAgent = Script_GetGameObjectArg(pMachine, 2);

    pSquad = ((sObjObject *) ((sObjInteractive *) pObj->pInfo)->pInfo)->pInfo;
    pCharacterNPC = ((sObjCharacter *) ((sObjInteractive *) pAgent->pInfo)->pInfo)->pInfo;

    pSquad->pSquadAgents[pSquad->iNumSquadAgents++] = pAgent;
    pCharacterNPC->pSquad = pSquad;

    return 0;
}

/*
================
ObjSquad_Update

Decides for each agent of the squad that is awake and that no script controls, and keeps the alarm going while one of them is on
alert
================
*/
static BOOL ObjSquad_Update(sObjGame *pObj)
{
    PtrObjSquad pSquad = ((sObjObject *) ((sObjInteractive *) pObj->pInfo)->pInfo)->pInfo;
    sObjCharacter *pCharacter;
    sObjCharacterNPC *pCharacterNPC;
    u32 i;

    pSquad->bAlert = FALSE;

    for (i = 0; i < pSquad->iNumSquadAgents; i++) {
        pCharacter = ((sObjInteractive *) pSquad->pSquadAgents[i]->pInfo)->pInfo;

        if (pCharacter->bUnconscious || pCharacter->bDead) {
            continue;
        }

        pCharacterNPC = pCharacter->pInfo;

        if (pCharacterNPC->bScriptControl) {
            continue;
        }

        if (pCharacterNPC->bOnAlert) {
            pSquad->bAlert = TRUE;
        }
    }

    if (pSquad->bAlert) {
        giAlarmTimer = Timer_GetTime();
    }

    AgentCollision_Update();

    for (i = 0; i < pSquad->iNumSquadAgents; i++) {
        pCharacter = ((sObjInteractive *) pSquad->pSquadAgents[i]->pInfo)->pInfo;
        pCharacterNPC = pCharacter->pInfo;

        AgentUtil_AllowAgentDebug(pSquad->pSquadAgents[i]);

        if (!pCharacterNPC->bScriptControl) {
            pSquad->pFnSquadRules(pSquad, i);

            if (pCharacterNPC->bOnAlert && !pCharacter->bUnconscious && !pCharacter->bDead) {
                pSquad->bAlert = TRUE;
                giAlarmTimer = 0;
            }
        }
    }

    if (!pSquad->bAlert) {
        ObjSquad_ClearStimuli(pSquad);
    }

    return FALSE;
}
