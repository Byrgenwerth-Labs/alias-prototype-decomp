// obj_game.h -- what a game object is

#ifndef OBJ_GAME_H
#define OBJ_GAME_H

/*
================
Obj_IsInteractive
================
*/
static inline BOOL Obj_IsInteractive(sObjGame *pObj) // our name
{
    return pObj->type == OBJ_TYPE_INTERACTIVE;
}

#endif
