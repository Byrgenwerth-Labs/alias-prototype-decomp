// scriptvm.c -- the scripts of a level: gives each object that has one a machine that runs it

#include "common.h"
#include "Core/game/maths/inc/ps2_vecmat.h"

#define SCR_MAX_SCRIPTS 32
#define SCR_FREE_STACK 20    // what the stack has room for besides the variables

static s32 VirtualMachine_GetStackSize(sCompiledHeader *pCompiledHeader);

static sCompiledHeader **gppScriptManager = NULL;
static u32 gScriptManagerID = 0;

/*
================
Scr_Init

Loads all scripts and prepares the functions of the game that they can call
================
*/
BOOL Scr_Init(void)
{
    ScriptManager_Setup(SCR_MAX_SCRIPTS);
    gppScriptManager = ScriptManager_Get();

    NativeTable_CreateHash();

    Res_LoadAll("scripts.all", NULL);

    return TRUE;
}

/*
================
Scr_Setup

Gives an object its script. Only objects of the kinds OBJ_TYPE_INTERACTIVE and OBJ_TYPE_SCRIPT can have one
================
*/
BOOL Scr_Setup(char *nameStr, sObjGame *pObj)
{
    s32 iStackSize;
    sObjInteractive *pInteractive = NULL;
    sObjScript *pScript = NULL;

    if (pObj->type == OBJ_TYPE_INTERACTIVE) {
        pInteractive = pObj->pInfo;
    } else if (pObj->type == OBJ_TYPE_SCRIPT) {
        pScript = pObj->pInfo;
    }

    gppScriptManager[gScriptManagerID] = ScriptManager_LoadScriptFile(nameStr);

    iStackSize = VirtualMachine_GetStackSize(gppScriptManager[gScriptManagerID]);

    if (pInteractive) {
        pInteractive->pMachine = VirtualMachine_Create(nameStr, gppScriptManager[gScriptManagerID], iStackSize);
        pInteractive->pFnUpdate = Scr_Update;
    } else if (pScript) {
        pScript->pMachine = VirtualMachine_Create(nameStr, gppScriptManager[gScriptManagerID], iStackSize);
        pScript->pFnUpdate = Scr_Update;
    }

    gScriptManagerID++;

    return TRUE;
}

/*
================
Scr_Update

Lets an object's script go on. Returns FALSE when it is at its end
================
*/
BOOL Scr_Update(sObjGame *pObj)
{
    EMachineStatus eStatus; // our name

    eStatus = VirtualMachine_Run(pObj);

    return eStatus != MACHINE_STATUS_FINISHED;
}

/*
================
Scr_Term
================
*/
BOOL Scr_Term(void)
{
    ScriptManager_Delete();

    NativeTable_DeleteHash();

    return TRUE;
}

/*
================
VirtualMachine_GetStackSize

Room for the variables of the script and of all its functions, and some more
================
*/
static s32 VirtualMachine_GetStackSize(sCompiledHeader *pCompiledHeader)
{
    s32 i;
    s32 iCount;

    iCount = pCompiledHeader->iNumSymbols;
    for (i = 0; i < pCompiledHeader->iNumFunctions; i++) {
        if (!pCompiledHeader->pFunctions[i].bNative) {
            iCount += pCompiledHeader->pFunctions[i].func.script.iNumLocals;
        }
    }

    return iCount + SCR_FREE_STACK;
}
