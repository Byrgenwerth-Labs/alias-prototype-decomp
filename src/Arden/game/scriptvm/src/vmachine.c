// vmachine.c -- the machine that runs the compiled scripts of the game's objects. Its instructions work on a stack

#include "common.h"
#include "Core/game/maths/inc/ps2_vecmat.h"
#include "Arden/game/scriptvm/inc/stackobj.h"

// The value of an object on the stack as a number: 0 if it has none
#define OBJECT_NUMBER(p) ((p)->eType == OBJECT_TYPE_INTEGER ? (f32) (s32) (p)->Obj.num \
        : (p)->eType == OBJECT_TYPE_REAL ? (p)->Obj.num \
        : (p)->eType == OBJECT_TYPE_STRING ? (f32) (s32) (p)->Obj.string \
        : (p)->eType == OBJECT_TYPE_GAME_OBJECT ? (f32) (s32) (p)->Obj.pGameObject \
        : 0.0f)

// Whether the value is something else than 0
#define OBJECT_BOOL(p) ((p)->eType == OBJECT_TYPE_INTEGER ? (s32) (p)->Obj.num != 0 \
        : (p)->eType == OBJECT_TYPE_REAL ? (p)->Obj.num != 0.0f \
        : (p)->eType == OBJECT_TYPE_STRING ? (p)->Obj.string != NULL \
        : (p)->eType == OBJECT_TYPE_GAME_OBJECT ? (p)->Obj.pGameObject != NULL \
        : FALSE)

#define OBJECT_IS_NUMERIC(p) ((p)->eType == OBJECT_TYPE_INTEGER || (p)->eType == OBJECT_TYPE_REAL)

static void VirtualMachine_RunExec(PtrVirtualMachine pMachine, sObjGame *pCaller);

/*
================
VirtualMachine_Push

Makes room for objects on the stack
================
*/
static inline void VirtualMachine_Push(PtrVirtualMachine pMachine, u32 iInc) // our name
{
    PtrStackObj pIter = pMachine->TOP;
    u32 i;

    for (i = 0; i < iInc; i++) {
        pIter++;
        pIter->eType = OBJECT_TYPE_VOID;
        pIter->Obj.num = 0.0f;
    }

    pMachine->TOP = pIter;
}

/*
================
VirtualMachine_Pop

Takes objects from the stack
================
*/
static inline void VirtualMachine_Pop(PtrVirtualMachine pMachine, u32 iDec) // our name
{
    PtrStackObj pIter = pMachine->TOP;
    u32 i;

    for (i = 0; i < iDec; i++) {
        pIter->eType = OBJECT_TYPE_VOID;
        pIter->Obj.num = 0.0f;
        pIter--;
    }

    pMachine->TOP = pIter;
}

/*
================
VirtualMachine_CopyParams

The parameters of a function become values of its own, no references to the caller's variables
================
*/
static inline void VirtualMachine_CopyParams(PtrVirtualMachine pMachine) // our name
{
    PtrStackObj pIter = pMachine->scope.AR[pMachine->scope.iDepth];
    PtrStackObj pObj = pIter;
    u16 i;
    u16 iNumParams = pMachine->IR->arg2;

    for (i = 0; i < iNumParams; i++, pIter++) {
        pObj = StackObject_Dereference(pIter);

        pIter->eType = pObj->eType;
        pIter->Obj = pObj->Obj;
    }
}

/*
================
VirtualMachine_Create

Makes a machine for a script. The first objects on its stack are the global variables
================
*/
PtrVirtualMachine VirtualMachine_Create(char *pScriptName, sCompiledHeader *pScriptManagerElement, u32 iStackSize)
{
    PtrVirtualMachine pVirtualMachine;

    pVirtualMachine = Mem_Malloc(sizeof(sVirtualMachine), "sVirtualMachine");

    strcpy(pVirtualMachine->scrName, pScriptName);

    pVirtualMachine->state.eStatus = MACHINE_STATUS_ACTIVE;
    pVirtualMachine->state.iSuspendTime = 0;

    pVirtualMachine->timer.bActive = FALSE;
    pVirtualMachine->timer.iCurrentTime = 0;
    pVirtualMachine->timer.iStartTime = 0;

    pVirtualMachine->pMachine = pScriptManagerElement;
    pVirtualMachine->iStackSize = iStackSize;
    pVirtualMachine->pStack = StackObject_Create(iStackSize);
    pVirtualMachine->TOP = pVirtualMachine->pStack + pScriptManagerElement->iNumSymbols;
    pVirtualMachine->PC = 0;

    pVirtualMachine->scope.RET[0] = 0;
    pVirtualMachine->scope.iDepth = -1;    // in no function
    pVirtualMachine->scope.AR[0] = pVirtualMachine->pStack;

    StackObject_Clear(pVirtualMachine->pStack, iStackSize);

    return pVirtualMachine;
}

/*
================
VirtualMachine_Clone

Makes another machine for the same script in the memory at `*ppMemPtr`, which then points behind it
================
*/
PtrVirtualMachine VirtualMachine_Clone(PtrVirtualMachine pMachine, u8 **ppMemPtr)
{
    PtrVirtualMachine pVirtualMachine;

    pVirtualMachine = (PtrVirtualMachine) *ppMemPtr;
    *ppMemPtr += sizeof(sVirtualMachine);

    strcpy(pVirtualMachine->scrName, pMachine->scrName);

    pVirtualMachine->state.eStatus = MACHINE_STATUS_ACTIVE;
    pVirtualMachine->state.iSuspendTime = 0;

    pVirtualMachine->timer.bActive = FALSE;
    pVirtualMachine->timer.iCurrentTime = 0;
    pVirtualMachine->timer.iStartTime = 0;

    pVirtualMachine->pMachine = pMachine->pMachine;
    pVirtualMachine->iStackSize = pMachine->iStackSize;
    pVirtualMachine->pStack = (PtrStackObj) *ppMemPtr;
    *ppMemPtr += pVirtualMachine->iStackSize * sizeof(sStackObj);
    pVirtualMachine->TOP = pVirtualMachine->pStack + pMachine->pMachine->iNumSymbols;
    pVirtualMachine->PC = 0;

    pVirtualMachine->scope.RET[0] = 0;
    pVirtualMachine->scope.iDepth = -1;    // in no function
    pVirtualMachine->scope.AR[0] = pVirtualMachine->pStack;

    StackObject_Clear(pVirtualMachine->pStack, pVirtualMachine->iStackSize);

    return pVirtualMachine;
}

/*
================
VirtualMachine_Delete
================
*/
void VirtualMachine_Delete(PtrVirtualMachine pMachine)
{
    pMachine->state.eStatus = MACHINE_STATUS_INACTIVE;
    pMachine->state.iSuspendTime = 0;

    pMachine->timer.bActive = FALSE;
    pMachine->timer.iCurrentTime = 0;
    pMachine->timer.iStartTime = 0;

    pMachine->pMachine = NULL;
    pMachine->iStackSize = 0;
    pMachine->TOP = NULL;
    pMachine->IR = NULL;
    pMachine->PC = 0;
    pMachine->scope.AR[0] = NULL;

    Mem_Free(pMachine->pStack);
    Mem_Free(pMachine);
}

/*
================
VirtualMachine_Run

Lets an object's script go on until it ends or waits. A script that waits goes on when its time has passed
================
*/
EMachineStatus VirtualMachine_Run(sObjGame *pObj)
{
    PtrVirtualMachine pMachine = NULL;
    sObjInteractive *pInteractive;

    if (pObj->type == OBJ_TYPE_INTERACTIVE) {
        pInteractive = pObj->pInfo;

        pMachine = pInteractive->pMachine;
    } else if (pObj->type == OBJ_TYPE_SCRIPT) {
        sObjScript *pObjScript = pObj->pInfo;

        pMachine = pObjScript->pMachine;
    }

    switch (pMachine->state.eStatus) {
    case MACHINE_STATUS_ACTIVE:
        if (pMachine->timer.bActive) {
            pMachine->timer.iCurrentTime = VirtualMachine_GetCurrentTime();
        }

        VirtualMachine_RunExec(pMachine, pObj);
        break;

    case MACHINE_STATUS_SUSPENDED:
        {
            u32 iTime;

            iTime = VirtualMachine_GetCurrentTime();

            if (pMachine->timer.bActive) {
                pMachine->timer.iCurrentTime = iTime;
            }

            if (iTime >= pMachine->state.iTimeSuspended + pMachine->state.iSuspendTime) {
                pMachine->state.eStatus = MACHINE_STATUS_ACTIVE;
                pMachine->state.iSuspendTime = 0;
                pMachine->state.iTimeSuspended = 0;

                VirtualMachine_RunExec(pMachine, pObj);
            }
        }
        break;

    case MACHINE_STATUS_INACTIVE:
    case MACHINE_STATUS_ERROR:
    case MACHINE_STATUS_FINISHED:
        break;
    }

    return pMachine->state.eStatus;
}

/*
================
VirtualMachine_RunExec

Runs the instructions of a script until it ends, waits or makes an error. `pCaller` is the object whose script it is
================
*/
static void VirtualMachine_RunExec(PtrVirtualMachine pMachine, sObjGame *pCaller)
{
    PtrInstruction pCode = pMachine->pMachine->pCode;

    do {
        pMachine->IR = &pCode[pMachine->PC++];

        switch (pMachine->IR->eCode) {
        case OP_PUSH_INTEGER:
            VirtualMachine_Push(pMachine, 1);
            pMachine->TOP->eType = OBJECT_TYPE_INTEGER;
            pMachine->TOP->Obj.num = pMachine->IR->arg1;
            break;

        case OP_PUSH_REAL:
            VirtualMachine_Push(pMachine, 1);
            pMachine->TOP->eType = OBJECT_TYPE_REAL;
            pMachine->TOP->Obj.num = pMachine->pMachine->pConstants[pMachine->IR->arg1];
            break;

        case OP_PUSH_STRING:
            VirtualMachine_Push(pMachine, 1);
            pMachine->TOP->eType = OBJECT_TYPE_STRING;
            pMachine->TOP->Obj.string = pMachine->pMachine->ppStrings[pMachine->IR->arg1];
            break;

        case OP_PUSH_OBJECT:
            VirtualMachine_Push(pMachine, 1);
            pMachine->TOP->eType = OBJECT_TYPE_GAME_OBJECT;
            if (pMachine->IR->arg1 == 0) {
                pMachine->TOP->Obj.pGameObject = pCaller;
            } else {
                pMachine->TOP->Obj.pGameObject = pMachine->pStack[pMachine->IR->arg1].Obj.pGameObject;
            }
            break;

        case OP_PUSH_NULL:
            VirtualMachine_Push(pMachine, 1);
            pMachine->TOP->eType = OBJECT_TYPE_GAME_OBJECT;
            pMachine->TOP->Obj.pGameObject = NULL;
            break;

        case OP_PUSH_LOCAL:
            VirtualMachine_Push(pMachine, 1);
            pMachine->TOP->eType = OBJECT_TYPE_LOCAL;
            pMachine->TOP->Obj.pLocal = pMachine->scope.AR[pMachine->scope.iDepth] + pMachine->IR->arg1;
            break;

        case OP_PUSH_GLOBAL:
            VirtualMachine_Push(pMachine, 1);
            pMachine->TOP->eType = OBJECT_TYPE_GLOBAL;
            pMachine->TOP->Obj.pGlobal = pMachine->pStack + pMachine->IR->arg1;
            break;

        case OP_SET_NATIVE:
            {
                PtrCompiledFunc pNative = &pMachine->pMachine->pFunctions[pMachine->IR->arg1];

                pNative->func.pFnNative = NativeTable_Get(pNative->pName);

                pMachine->pMachine->pFunctions[pMachine->IR->arg1].func.pFnNative = pNative->func.pFnNative;
            }
            break;

        case OP_SET_TOP:
            {
                PtrStackObj pObj1; // our name
                PtrStackObj pObj2; // our name

                pObj1 = StackObject_Dereference(pMachine->TOP - 1);
                pObj2 = StackObject_Dereference(pMachine->TOP);

                if (pObj1->eType == OBJECT_TYPE_VOID) {
                    pObj1->eType = pObj2->eType;
                    pObj1->Obj = pObj2->Obj;
                } else if (pObj1->eType == pObj2->eType) {
                    pObj1->Obj = pObj2->Obj;
                } else if (OBJECT_IS_NUMERIC(pObj1) && OBJECT_IS_NUMERIC(pObj2)) {
                    pObj1->eType = OBJECT_TYPE_REAL;
                    pObj1->Obj.num = pMachine->TOP->Obj.num;    // BUG: not pObj2, which may be another one
                } else {
                    pMachine->state.eStatus = MACHINE_STATUS_ERROR;
                    strcpy(pMachine->state.message, "OP_SET_TOP: type error\n");
                    return;
                }
            }
            VirtualMachine_Pop(pMachine, 2);
            break;

        case OP_LT:
            {
                PtrStackObj pObj1; // our name
                PtrStackObj pObj2; // our name

                pObj1 = StackObject_Dereference(pMachine->TOP - 1);
                pObj2 = StackObject_Dereference(pMachine->TOP);

                (pMachine->TOP - 1)->Obj.num = OBJECT_NUMBER(pObj1) < OBJECT_NUMBER(pObj2);
                (pMachine->TOP - 1)->eType = OBJECT_TYPE_INTEGER;
            }
            VirtualMachine_Pop(pMachine, 1);
            break;

        case OP_LTE:
            {
                PtrStackObj pObj1; // our name
                PtrStackObj pObj2; // our name

                pObj1 = StackObject_Dereference(pMachine->TOP - 1);
                pObj2 = StackObject_Dereference(pMachine->TOP);

                (pMachine->TOP - 1)->Obj.num = OBJECT_NUMBER(pObj1) <= OBJECT_NUMBER(pObj2);
                (pMachine->TOP - 1)->eType = OBJECT_TYPE_INTEGER;
            }
            VirtualMachine_Pop(pMachine, 1);
            break;

        case OP_GT:
            {
                PtrStackObj pObj1; // our name
                PtrStackObj pObj2; // our name

                pObj1 = StackObject_Dereference(pMachine->TOP - 1);
                pObj2 = StackObject_Dereference(pMachine->TOP);

                (pMachine->TOP - 1)->Obj.num = OBJECT_NUMBER(pObj1) > OBJECT_NUMBER(pObj2);
                (pMachine->TOP - 1)->eType = OBJECT_TYPE_INTEGER;
            }
            VirtualMachine_Pop(pMachine, 1);
            break;

        case OP_GTE:
            {
                PtrStackObj pObj1; // our name
                PtrStackObj pObj2; // our name

                pObj1 = StackObject_Dereference(pMachine->TOP - 1);
                pObj2 = StackObject_Dereference(pMachine->TOP);

                (pMachine->TOP - 1)->Obj.num = OBJECT_NUMBER(pObj1) >= OBJECT_NUMBER(pObj2);
                (pMachine->TOP - 1)->eType = OBJECT_TYPE_INTEGER;
            }
            VirtualMachine_Pop(pMachine, 1);
            break;

        case OP_EQU:
            {
                PtrStackObj pObj1; // our name
                PtrStackObj pObj2; // our name

                pObj1 = StackObject_Dereference(pMachine->TOP - 1);
                pObj2 = StackObject_Dereference(pMachine->TOP);

                if (pObj1->eType == OBJECT_TYPE_STRING && pObj2->eType == OBJECT_TYPE_STRING) {
                    (pMachine->TOP - 1)->Obj.num = strcmp(pObj1->Obj.string, pObj2->Obj.string) == 0;
                } else {
                    (pMachine->TOP - 1)->Obj.num = OBJECT_NUMBER(pObj1) == OBJECT_NUMBER(pObj2);
                }
                (pMachine->TOP - 1)->eType = OBJECT_TYPE_INTEGER;
            }
            VirtualMachine_Pop(pMachine, 1);
            break;

        case OP_ADD:
            {
                PtrStackObj pObj1; // our name
                PtrStackObj pObj2; // our name

                pObj1 = StackObject_Dereference(pMachine->TOP - 1);
                pObj2 = StackObject_Dereference(pMachine->TOP);

                (pMachine->TOP - 1)->Obj.num = OBJECT_NUMBER(pObj1) + OBJECT_NUMBER(pObj2);
                (pMachine->TOP - 1)->eType = pObj1->eType == OBJECT_TYPE_REAL || pObj2->eType == OBJECT_TYPE_REAL
                        ? OBJECT_TYPE_REAL : OBJECT_TYPE_INTEGER;
            }
            VirtualMachine_Pop(pMachine, 1);
            break;

        case OP_SUB:
            {
                PtrStackObj pObj1; // our name
                PtrStackObj pObj2; // our name

                pObj1 = StackObject_Dereference(pMachine->TOP - 1);
                pObj2 = StackObject_Dereference(pMachine->TOP);

                (pMachine->TOP - 1)->Obj.num = OBJECT_NUMBER(pObj1) - OBJECT_NUMBER(pObj2);
                (pMachine->TOP - 1)->eType = pObj1->eType == OBJECT_TYPE_REAL || pObj2->eType == OBJECT_TYPE_REAL
                        ? OBJECT_TYPE_REAL : OBJECT_TYPE_INTEGER;
            }
            VirtualMachine_Pop(pMachine, 1);
            break;

        case OP_MUL:
            {
                PtrStackObj pObj1; // our name
                PtrStackObj pObj2; // our name

                pObj1 = StackObject_Dereference(pMachine->TOP - 1);
                pObj2 = StackObject_Dereference(pMachine->TOP);

                (pMachine->TOP - 1)->Obj.num = OBJECT_NUMBER(pObj1) * OBJECT_NUMBER(pObj2);
                (pMachine->TOP - 1)->eType = pObj1->eType == OBJECT_TYPE_REAL || pObj2->eType == OBJECT_TYPE_REAL
                        ? OBJECT_TYPE_REAL : OBJECT_TYPE_INTEGER;
            }
            VirtualMachine_Pop(pMachine, 1);
            break;

        case OP_DIV:
            {
                f32 fNum1;
                f32 fNum2;
                PtrStackObj pObj1; // our name
                PtrStackObj pObj2; // our name

                pObj1 = StackObject_Dereference(pMachine->TOP - 1);
                pObj2 = StackObject_Dereference(pMachine->TOP);

                fNum1 = OBJECT_NUMBER(pObj1);
                fNum2 = OBJECT_NUMBER(pObj2);

                if (fNum2 != 0.0f) {
                    (pMachine->TOP - 1)->Obj.num = fNum1 / fNum2;
                } else {
                    (pMachine->TOP - 1)->Obj.num = 0.0f;
                }
                (pMachine->TOP - 1)->eType = pObj1->eType == OBJECT_TYPE_REAL || pObj2->eType == OBJECT_TYPE_REAL
                        ? OBJECT_TYPE_REAL : OBJECT_TYPE_INTEGER;
            }
            VirtualMachine_Pop(pMachine, 1);
            break;

        case OP_AND:
            {
                PtrStackObj pObj1; // our name
                PtrStackObj pObj2; // our name

                pObj1 = StackObject_Dereference(pMachine->TOP - 1);
                pObj2 = StackObject_Dereference(pMachine->TOP);

                (pMachine->TOP - 1)->Obj.num = OBJECT_BOOL(pObj1) && OBJECT_BOOL(pObj2);
                (pMachine->TOP - 1)->eType = OBJECT_TYPE_INTEGER;
            }
            VirtualMachine_Pop(pMachine, 1);
            break;

        case OP_OR:
            {
                PtrStackObj pObj1; // our name
                PtrStackObj pObj2; // our name

                pObj1 = StackObject_Dereference(pMachine->TOP - 1);
                pObj2 = StackObject_Dereference(pMachine->TOP);

                (pMachine->TOP - 1)->Obj.num = OBJECT_BOOL(pObj1) || OBJECT_BOOL(pObj2);
                (pMachine->TOP - 1)->eType = OBJECT_TYPE_INTEGER;
            }
            VirtualMachine_Pop(pMachine, 1);
            break;

        case OP_NEG:
            {
                PtrStackObj pObj; // our name

                pObj = StackObject_Dereference(pMachine->TOP);

                pMachine->TOP->Obj.num = -pObj->Obj.num;
                pMachine->TOP->eType = pObj->eType;
            }
            break;

        case OP_NOT:
            {
                PtrStackObj pObj; // our name

                pObj = StackObject_Dereference(pMachine->TOP);

                pObj->Obj.num = pObj->Obj.num == 0.0f;    // BUG: if it is a variable, that changes
                pObj->eType = OBJECT_TYPE_INTEGER;
            }
            break;

        case OP_CALL_NATIVE:
            {
                s32 iNumReturned = 0;
                PtrCompiledFunc pFunc;

                pFunc = &pMachine->pMachine->pFunctions[pMachine->IR->arg1];

                pMachine->iNumArgs = pMachine->IR->arg2;

                if (pFunc->func.pFnNative) {
                    iNumReturned = pFunc->func.pFnNative(pMachine);
                } else {
                    pMachine->state.eStatus = MACHINE_STATUS_ERROR;
                    strcpy(pMachine->state.message, "OP_CALL_NATIVE: null native function\n");
                }

                VirtualMachine_Pop(pMachine, pMachine->iNumArgs);
                pMachine->iNumArgs = 0;

                if (iNumReturned) {
                    VirtualMachine_Push(pMachine, 1);
                    pMachine->TOP->eType = pMachine->ret.eType;
                    pMachine->TOP->Obj = pMachine->ret.Obj;
                }
            }
            break;

        case OP_CALL:
            pMachine->scope.iDepth++;
            pMachine->scope.RET[pMachine->scope.iDepth] = pMachine->PC;
            pMachine->PC = pMachine->pMachine->pFunctions[pMachine->IR->arg1].func.script.iOffset;
            pMachine->scope.AR[pMachine->scope.iDepth] = pMachine->TOP - pMachine->IR->arg2 + 1;
            pMachine->TOP = pMachine->scope.AR[pMachine->scope.iDepth] + pMachine->pMachine->pFunctions[pMachine->IR->arg1].func.script.iNumLocals;

            if (pMachine->IR->arg2) {
                VirtualMachine_CopyParams(pMachine);
            }
            break;

        case OP_OUTPUT:
            pMachine->iNumArgs = pMachine->IR->arg2;

            VirtualMachine_Output(pMachine);

            VirtualMachine_Pop(pMachine, pMachine->iNumArgs);
            pMachine->iNumArgs = 0;
            break;

        case OP_INC:
            {
                PtrStackObj pObj1; // our name
                PtrStackObj pObj2; // our name

                pObj1 = StackObject_Dereference(pMachine->TOP - 1);
                pObj2 = StackObject_Dereference(pMachine->TOP);

                if (!OBJECT_IS_NUMERIC(pObj1) && !OBJECT_IS_NUMERIC(pObj2)) {    // BUG: one of the two is enough, and the script goes on
                    pMachine->state.eStatus = MACHINE_STATUS_ERROR;
                    strcpy(pMachine->state.message, "OP_INC: incrementing non-numeric\n");
                }

                pMachine->iNumArgs = pMachine->IR->arg2;
                pObj1->Obj.num += pObj2->Obj.num;

                VirtualMachine_Pop(pMachine, pMachine->iNumArgs);
                pMachine->iNumArgs = 0;
            }
            break;

        case OP_DEC:
            {
                PtrStackObj pObj1; // our name
                PtrStackObj pObj2; // our name

                pObj1 = StackObject_Dereference(pMachine->TOP - 1);
                pObj2 = StackObject_Dereference(pMachine->TOP);

                if (!OBJECT_IS_NUMERIC(pObj1) && !OBJECT_IS_NUMERIC(pObj2)) {    // BUG: one of the two is enough, and the script goes on
                    pMachine->state.eStatus = MACHINE_STATUS_ERROR;
                    strcpy(pMachine->state.message, "OP_DEC: decrementing non-numeric\n");
                }

                pMachine->iNumArgs = pMachine->IR->arg2;
                pObj1->Obj.num -= pObj2->Obj.num;

                VirtualMachine_Pop(pMachine, pMachine->iNumArgs);
                pMachine->iNumArgs = 0;
            }
            break;

        case OP_THREAD:
            pMachine->state.eStatus = MACHINE_STATUS_SUSPENDED;
            pMachine->state.iSuspendTime = pMachine->IR->arg1;
            pMachine->state.iTimeSuspended = VirtualMachine_GetCurrentTime();
            strcpy(pMachine->state.message, "OP_THREAD: suspending virtual machine");
            return;

        case OP_JMP:
            pMachine->PC = pMachine->IR->arg1;
            break;

        case OP_JMPF:
            {
                PtrStackObj pObj; // our name

                pObj = StackObject_Dereference(pMachine->TOP);

                if ((s32) pObj->Obj.num == 0) {
                    pMachine->PC = pMachine->IR->arg1;
                }
            }
            VirtualMachine_Pop(pMachine, 1);
            break;

        case OP_JMPT:
            {
                PtrStackObj pObj; // our name

                pObj = StackObject_Dereference(pMachine->TOP);

                if ((s32) pObj->Obj.num != 0) {
                    pMachine->PC = pMachine->IR->arg1;
                }
            }
            VirtualMachine_Pop(pMachine, 1);
            break;

        case OP_HALT:
            pMachine->state.eStatus = MACHINE_STATUS_FINISHED;
            strcpy(pMachine->state.message, "OP_HALT: machine succeeded\n");
            break;

        case OP_RETURN:
            {
                sStackObj Obj;
                PtrStackObj pObj; // our name
                PtrStackObj pStack; // our name

                pObj = StackObject_Dereference(pMachine->TOP);
                pStack = pMachine->pStack;

                Obj.Obj = pObj->Obj;
                Obj.eType = pObj->eType;

                pMachine->PC = pMachine->scope.RET[pMachine->scope.iDepth];
                pMachine->scope.RET[pMachine->scope.iDepth] = 0;
                pMachine->TOP = pMachine->scope.AR[pMachine->scope.iDepth] - 1;
                pMachine->scope.AR[pMachine->scope.iDepth] = pStack;
                pMachine->scope.iDepth--;

                if (pMachine->IR->arg1) {
                    VirtualMachine_Push(pMachine, 1);
                    pMachine->TOP->Obj = Obj.Obj;
                    pMachine->TOP->eType = Obj.eType;
                }
            }
            break;

        case OP_SET_FUNCTION:
        case OP_LABEL:
        case OP_NOP:
            break;

        default:
            pMachine->state.eStatus = MACHINE_STATUS_ERROR;
            strcpy(pMachine->state.message, "NO OP DEFINED: opcode not supported!\n");
            break;
        }
    } while (pMachine->IR->eCode != OP_HALT);
}
