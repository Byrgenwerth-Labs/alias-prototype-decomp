// scriptmanager.c -- the compiled scripts that are in memory

#include "common.h"

static sCompiledHeader **ScriptManager_Create(s32 iSize);
static void ScriptManager_DeleteElement(sCompiledHeader *pManager);

static sCompiledHeader **gppScriptManager = NULL;
static s32 giNumScripts = 0;

/*
================
ScriptManager_LoadScriptFile

Loads a script. In the file all addresses are offsets from its start, which are changed the first time
================
*/
sCompiledHeader *ScriptManager_LoadScriptFile(char *pFilename)
{
    u32 i;
    u8 *pData;
    u32 length;
    sCompiledHeader *pHeader; // our name
    sGlobalVariable *pGlobal;
    sCompiledFunc *pFunc;
    char **ppString;

    pData = Res_Load(pFilename, (s32 *) &length, "ScriptFile");

    pHeader = (sCompiledHeader *) pData;

    if (pHeader->iFixedUp) {
        return (sCompiledHeader *) pData;
    }

    pHeader->iFixedUp = TRUE;

    pHeader->pConstants = (f32 *) (pData + (u32) pHeader->pConstants);
    pHeader->pFunctions = (sCompiledFunc *) (pData + (u32) pHeader->pFunctions);
    pHeader->pCode = (sInstruction *) (pData + (u32) pHeader->pCode);
    pHeader->ppStrings = (char **) (pData + (u32) pHeader->ppStrings);
    pHeader->pStringData = (char *) (pData + (u32) pHeader->pStringData);
    pHeader->pSymbols = (sGlobalVariable *) (pData + (u32) pHeader->pSymbols);

    for (i = 0, pFunc = pHeader->pFunctions; i < pHeader->iNumFunctions; i++, pFunc++) {
        pFunc->pName = (char *) (pData + (u32) pFunc->pName);
    }

    for (i = 0, pGlobal = pHeader->pSymbols; i < pHeader->iNumSymbols; i++, pGlobal++) {
        pGlobal->pName = (char *) (pData + (u32) pGlobal->pName);
    }

    for (i = 0, ppString = pHeader->ppStrings; i < pHeader->iNumStrings; i++, ppString++) {
        *ppString = (char *) (pData + (u32) *ppString);
    }

    return (sCompiledHeader *) pData;
}

/*
================
ScriptManager_Setup

`iNumScripts` is how many scripts there can be
================
*/
void ScriptManager_Setup(s32 iNumScripts)
{
    gppScriptManager = ScriptManager_Create(iNumScripts);
    giNumScripts = iNumScripts;
}

/*
================
ScriptManager_Delete

Frees the list. The scripts themselves stay: they belong to the files of res.c
================
*/
void ScriptManager_Delete(void)
{
    s32 i;

    for (i = 0; i < giNumScripts; i++) {
        ScriptManager_DeleteElement(gppScriptManager[i]);
    }

    Mem_Free(gppScriptManager);

    gppScriptManager = NULL;
}

/*
================
ScriptManager_Get
================
*/
sCompiledHeader **ScriptManager_Get(void)
{
    return gppScriptManager;
}

/*
================
ScriptManager_Create
================
*/
static sCompiledHeader **ScriptManager_Create(s32 iSize)
{
    sCompiledHeader **ppManager; // our name

    ppManager = Mem_Malloc(iSize * sizeof(sCompiledHeader *), "Script manager");

    return ppManager;
}

/*
================
ScriptManager_DeleteElement
================
*/
static void ScriptManager_DeleteElement(sCompiledHeader *pManager)
{
}
