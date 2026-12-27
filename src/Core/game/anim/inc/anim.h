// anim.h -- the triggers of an animation

#ifndef ANIM_H
#define ANIM_H

/*
================
Anim_KillTranslation

Keeps the animation from moving the character itself
================
*/
static inline void Anim_KillTranslation(sAnimCtrl *pCtrl) // our name
{
    pCtrl->bKillTranslation = TRUE;
    pCtrl->vLastAnimPos.x = pCtrl->vLastAnimPos.z = 0.0f;
}

/*
================
Anim_FindTrigger

The next trigger behind nCurrent with one of these flags, or -1. nCurrent -1 finds the first one
================
*/
static inline s32 Anim_FindTrigger(sAnim *pAnim, s32 nCurrent, u32 nFlags) // our name
{
    u32 nTrig;

    for (nTrig = nCurrent + 1; nTrig < pAnim->nTriggers; nTrig++) {
        if (pAnim->pTriggers[nTrig].nFlags & nFlags) {
            return nTrig;
        }
    }

    return -1;
}

/*
================
Anim_FindTriggerAtFrame

The same, of the triggers that are on in a frame
================
*/
static inline s32 Anim_FindTriggerAtFrame(sAnim *pAnim, u32 nFrame, u32 nFlags) // our name
{
    u32 nTrig;

    for (nTrig = 0; nTrig < pAnim->nTriggers; nTrig++) {
        if (nFrame >= pAnim->pTriggers[nTrig].nStart && nFrame <= pAnim->pTriggers[nTrig].nEnd && (pAnim->pTriggers[nTrig].nFlags & nFlags)) {
            return nTrig;
        }
    }

    return -1;
}

#endif
