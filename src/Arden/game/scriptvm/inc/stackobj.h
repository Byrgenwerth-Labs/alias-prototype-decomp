// stackobj.h -- the objects on the stack of the script machine

#ifndef STACKOBJ_H
#define STACKOBJ_H

/*
================
StackObject_Dereference

Follows references to global and local variables until there is a value
================
*/
static inline PtrStackObj StackObject_Dereference(PtrStackObj pObject) // our name
{
    PtrStackObj pObj = pObject;

    while (pObj->eType == OBJECT_TYPE_GLOBAL || pObj->eType == OBJECT_TYPE_LOCAL) {
        pObj = pObj->eType == OBJECT_TYPE_GLOBAL ? pObj->Obj.pGlobal : pObj->Obj.pLocal;
    }

    return pObj;
}

#endif
