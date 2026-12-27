// builtin.h -- how a function of the game reads its arguments from a script and answers it

#ifndef BUILTIN_H
#define BUILTIN_H

#include "Arden/game/scriptvm/inc/stackobj.h"

/*
================
Script_GetIntegerArg

The arguments are the last objects on the stack. The first one has the number 1
================
*/
static inline s32 Script_GetIntegerArg(PtrVirtualMachine pMachine, s32 iArg) // our name
{
    PtrStackObj pTop = pMachine->TOP;
    s32 iBase = pMachine->iNumArgs - 1;
    PtrStackObj pObj = StackObject_Dereference(pTop - (iBase - (iArg - 1)));

    return pObj->Obj.num;
}

/*
================
Script_GetRealArg
================
*/
static inline f32 Script_GetRealArg(PtrVirtualMachine pMachine, s32 iArg) // our name
{
    PtrStackObj pTop = pMachine->TOP;
    s32 iBase = pMachine->iNumArgs - 1;
    PtrStackObj pObj = StackObject_Dereference(pTop - (iBase - (iArg - 1)));

    return pObj->Obj.num;
}

/*
================
Script_GetStringArg
================
*/
static inline char *Script_GetStringArg(PtrVirtualMachine pMachine, s32 iArg) // our name
{
    PtrStackObj pTop = pMachine->TOP;
    s32 iBase = pMachine->iNumArgs - 1;
    PtrStackObj pObj = StackObject_Dereference(pTop - (iBase - (iArg - 1)));

    return pObj->Obj.string;
}

/*
================
Script_GetGameObjectArg
================
*/
static inline sObjGame *Script_GetGameObjectArg(PtrVirtualMachine pMachine, s32 iArg) // our name
{
    PtrStackObj pTop = pMachine->TOP;
    s32 iBase = pMachine->iNumArgs - 1;
    PtrStackObj pObj = StackObject_Dereference(pTop - (iBase - (iArg - 1)));

    return pObj->Obj.pGameObject;
}

/*
================
Script_ReturnInteger
================
*/
static inline void Script_ReturnInteger(PtrVirtualMachine pMachine, s32 iVal) // our name
{
    PtrStackObj pRet = &pMachine->ret;

    pRet->eType = OBJECT_TYPE_INTEGER;
    pRet->Obj.num = iVal;
}

/*
================
Script_ReturnReal
================
*/
static inline void Script_ReturnReal(PtrVirtualMachine pMachine, f32 fVal) // our name
{
    PtrStackObj pRet = &pMachine->ret;

    pRet->eType = OBJECT_TYPE_REAL;
    pRet->Obj.num = fVal;
}

/*
================
Script_ReturnGameObject
================
*/
static inline void Script_ReturnGameObject(PtrVirtualMachine pMachine, sObjGame *pObject) // our name
{
    PtrStackObj pRet = &pMachine->ret;

    pRet->eType = OBJECT_TYPE_GAME_OBJECT;
    pRet->Obj.pGameObject = pObject;
}

#endif
