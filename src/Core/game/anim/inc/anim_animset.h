// anim_animset.h -- the changes from one animation of a set to another one

#ifndef ANIM_ANIMSET_H
#define ANIM_ANIMSET_H

/*
================
AnimSet_GetTransitionIndex

Where the changes between two animations stand in the set's table, or -1
================
*/
static inline s32 AnimSet_GetTransitionIndex(sAnimSet *pAnimSet, s32 nAnim1, s32 nAnim2) // our name
{
    if (nAnim1 == -1 || nAnim2 == -1) {
        return -1;
    }

    return pAnimSet->nNumAnims * nAnim1 + nAnim2;
}

/*
================
AnimSet_GetTransitionSet

The changes between two animations
================
*/
static inline sTransitionSet *AnimSet_GetTransitionSet(sAnimSet *pAnimSet, s32 nAnim1, s32 nAnim2) // our name
{
    if (nAnim1 == -1 || nAnim2 == -1) {
        return NULL;
    }

    return pAnimSet->pTransitions + pAnimSet->nNumAnims * nAnim1 + nAnim2;
}

/*
================
AnimSet_HasTransition
================
*/
static inline BOOL AnimSet_HasTransition(sAnimSet *pAnimSet, s32 nAnim1, s32 nAnim2) // our name
{
    if (nAnim1 == -1 || nAnim2 == -1) {
        return FALSE;
    }

    return pAnimSet->pTransitions[pAnimSet->nNumAnims * nAnim1 + nAnim2].nTransitions != 0;
}

#endif
