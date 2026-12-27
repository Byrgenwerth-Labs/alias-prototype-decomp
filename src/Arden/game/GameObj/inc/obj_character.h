// obj_character.h -- characters: their actions and animations

#ifndef OBJ_CHARACTER_H
#define OBJ_CHARACTER_H

#include "Arden/game/GameObj/inc/obj_game.h"

/*
================
Obj_IsCharacter
================
*/
static inline BOOL Obj_IsCharacter(sObjGame *pObj) // our name
{
    sObjInteractive *pInteractive;

    if (Obj_IsInteractive(pObj)) {
        pInteractive = pObj->pInfo;

        return pInteractive->subType == OBJ_SUBTYPE_CHARACTER;
    }

    return FALSE;
}

/*
================
ObjCharacter_SetAction

Starts an action, with the animation that the character has now as the action's own
================
*/
static inline void ObjCharacter_SetAction(sObjGame *pObj, ECharacterAction eAction) // our name
{
    sObjCharacter *pChar = ((sObjInteractive *) pObj->pInfo)->pInfo;

    pChar->eAction = eAction;
    pChar->nState &= ~0xF;

    if (eAction != CHAR_ACTION_NONE) {
        pChar->pActionAnim = pChar->pAnimSet->ppAnims[pChar->nAnim];
    }
}

/*
================
ObjCharacter_IsAnimFinished

Has the animation that is on its way in, or else the current one, shown its last frame?
================
*/
static inline BOOL ObjCharacter_IsAnimFinished(sObjGame *pObj) // our name
{
    sObjCharacter *pChar = ((sObjInteractive *) pObj->pInfo)->pInfo;

    if (pChar->bBlending == TRUE) {
        return pChar->animCtrlBlend.currFrame >= pChar->animCtrlBlend.pAnim->numFrames;
    } else {
        return pChar->animCtrl.currFrame >= pChar->animCtrl.pAnim->numFrames;
    }
}

/*
================
ObjCharacter_IsOutsideBlend

Is the character not in the middle of the change from one animation to the next?
================
*/
static inline BOOL ObjCharacter_IsOutsideBlend(sObjGame *pObj) // our name
{
    sObjCharacter *pChar = ((sObjInteractive *) pObj->pInfo)->pInfo;

    return !pChar->bBlending || pChar->nTime < pChar->animCtrl.startBlendTime || pChar->nTime > pChar->animCtrl.endBlendTime;
}

/*
================
ObjCharacter_CancelQueuedAnim

Forgets the next animation if it hasn't started yet
================
*/
static inline BOOL ObjCharacter_CancelQueuedAnim(sObjGame *pObj) // our name
{
    sObjCharacter *pChar = ((sObjInteractive *) pObj->pInfo)->pInfo;

    if (pChar->bBlending && pChar->animCtrlBlend.startTime > pChar->nTime) {
        pChar->bBlending = FALSE;
        pChar->nAnim = pChar->nLastAnim;

        return TRUE;
    }

    return FALSE;
}

/*
================
ObjCharacter_TriggerAction

Starts an animation of the character's set and the action that goes with it
================
*/
static inline BOOL ObjCharacter_TriggerAction(sObjGame *pObj, s32 nAction, ECharacterAction eAction) // our name
{
    sObjCharacter *pChar = ((sObjInteractive *) pObj->pInfo)->pInfo;

    if (ObjCharacter_SetAnimation(pObj, pChar->pAnimSet->pnActions[nAction], TRUE)) {
        ObjCharacter_SetAction(pObj, eAction);

        return TRUE;
    }

    return FALSE;
}

/*
================
ObjCharacter_Pause
================
*/
static inline void ObjCharacter_Pause(sObjGame *pObj, s32 nPause) // our name
{
    sObjCharacter *pChar = ((sObjInteractive *) pObj->pInfo)->pInfo;

    pChar->nState |= 0x80;
    pChar->nPause = nPause;
}

#endif
