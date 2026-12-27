// builtin.c -- what the script machine does itself when a script calls it

#include "common.h"
#include "Core/game/maths/inc/ps2_vecmat.h"
#include "Arden/game/scriptvm/inc/stackobj.h"

/*
================
VirtualMachine_Output

Prints all arguments, for the developers
================
*/
void VirtualMachine_Output(PtrVirtualMachine pMachine)
{
    u32 i;
    PtrStackObj pFirst;
    PtrStackObj pObj; // our name

    pFirst = pMachine->TOP - pMachine->iNumArgs + 1;

    for (i = 0; i < pMachine->iNumArgs; i++) {
        pObj = StackObject_Dereference(&pFirst[i]);

        if (pObj->eType == OBJECT_TYPE_INTEGER) {
            printf("%d ", (s32) pObj->Obj.num);
        } else if (pObj->eType == OBJECT_TYPE_REAL) {
            printf("%f ", pObj->Obj.num);
        } else if (pObj->eType == OBJECT_TYPE_STRING) {
            printf("%s ", pObj->Obj.string);
        } else if (pObj->eType == OBJECT_TYPE_NATIVE) {
            printf("0x%.8x ", pObj->Obj.pFnNative);
        } else {
            printf("void ");
        }
    }

    printf("\n");
}
