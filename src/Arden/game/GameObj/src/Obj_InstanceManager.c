// Obj_InstanceManager.c -- memory for the objects that scripts create while a level runs

#include "common.h"
#include "Core/game/maths/inc/ps2_vecmat.h"
#include "Arden/game/scriptvm/inc/builtin.h"
#include "Arden/game/scriptvm/inc/stackobj.h"

#define INSTANCE_CHUNK_SIZE 2048 // our name

sObjInstanceManager gInstanceManager;

/*
================
ObjInstanceManager_Init

nChunks is how many objects can exist at the same time
================
*/
void ObjInstanceManager_Init(u32 nChunks)
{
    u32 i;

    gInstanceManager.nChunks = nChunks;
    gInstanceManager.pMemBlock = Mem_Malloc(nChunks * INSTANCE_CHUNK_SIZE, "InstanceManager_MainBlock");
    gInstanceManager.pMemChunks = Mem_Malloc(nChunks * sizeof(sObjBlock), "InstanceManager_ChunkArray");

    for (i = 0, gInstanceManager.pMemChunks->pChunk = NULL; i < nChunks; i++) {
        // BUG: the pieces should lie INSTANCE_CHUNK_SIZE bytes apart. Like this they overlap
        gInstanceManager.pMemChunks[i].pChunk = (u8 *) gInstanceManager.pMemBlock + i * sizeof(sObjBlock);
    }
}

/*
================
ObjInstanceManager_Term
================
*/
void ObjInstanceManager_Term(void)
{
    gInstanceManager.nChunks = 0;
    Mem_Free(gInstanceManager.pMemBlock);
    Mem_Free(gInstanceManager.pMemChunks);
}

/*
================
ObjInstanceManager_Allocate

Returns memory for one object, or NULL if everything is in use
================
*/
void *ObjInstanceManager_Allocate(void)
{
    u32 i;

    for (i = 0; i < gInstanceManager.nChunks; i++) {
        if (!gInstanceManager.pMemChunks[i].bUsed) {
            gInstanceManager.pMemChunks[i].bUsed = TRUE;
            return gInstanceManager.pMemChunks[i].pChunk;
        }
    }

    return NULL;
}

/*
================
ObjInstanceManager_Free
================
*/
void ObjInstanceManager_Free(void *pMem)
{
    u32 i;

    for (i = 0; i < gInstanceManager.nChunks; i++) {
        if (gInstanceManager.pMemChunks[i].pChunk == pMem) {
            gInstanceManager.pMemChunks[i].bUsed = FALSE;
        }
    }
}

/*
================
ObjInstanceManager_DeleteObj

A function for scripts: removes an object and gives its memory back
Argument: the object
================
*/
s32 ObjInstanceManager_DeleteObj(struct _sVirtualMachine *pMachine)
{
    sObjGame *pObj = Script_GetGameObjectArg(pMachine, 1); // our name

    ObjActive_RemoveObj(pObj);
    ObjInstanceManager_Free(pObj);

    return 0;
}
