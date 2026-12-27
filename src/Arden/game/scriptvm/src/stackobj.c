// stackobj.c -- the stack of a script: memory for it, and making it empty

#include "common.h"
#include "Core/game/maths/inc/ps2_vecmat.h"

/*
================
StackObject_Create

`iStackSize` is the number of objects
================
*/
PtrStackObj StackObject_Create(s32 iStackSize)
{
    PtrStackObj pStack; // our name

    pStack = Mem_Malloc(iStackSize * sizeof(sStackObj), "sStackObj");

    return pStack;
}

/*
================
StackObject_Delete
================
*/
void StackObject_Delete(PtrStackObj pStack)
{
    Mem_Free(pStack);
}

/*
================
StackObject_Clear
================
*/
void StackObject_Clear(PtrStackObj pStack, s32 iStackSize)
{
    s32 i;

    for (i = iStackSize - 1; i >= 0; i--) {
        pStack[i].eType = OBJECT_TYPE_VOID;
        pStack[i].Obj.num = 0.0f;
    }
}

/*
================
StackObject_ClearPos

Clears the objects from `iFrom` up to the one in front of `iTo`
================
*/
void StackObject_ClearPos(PtrStackObj pStack, s32 iFrom, s32 iTo)
{
    s32 i;

    for (i = iFrom; i < iTo; i++) {
        pStack[i].eType = OBJECT_TYPE_VOID;
        pStack[i].Obj.num = 0.0f;
    }
}
