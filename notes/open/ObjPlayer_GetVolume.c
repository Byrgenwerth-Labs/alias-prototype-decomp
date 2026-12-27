// ObjPlayer_GetVolume (Arden/game/GameObj/src/obj_characterplayer.c, 152 bytes): 2 of 38 instructions differ, only by the division
//
// OPEN: the compiler puts the division of gfPlayerDistanceCheck into the slot of the jump over it (bc1fl), the original has the jump with a nop
// in its slot and the division behind it (NOTES.md, "The division"). Everything else is the same.

/*
================
ObjPlayer_GetVolume

How loud the character's present movement is at a distance
================
*/
static f32 ObjPlayer_GetVolume(sObjGame *pObj, f32 fDistance)
{
    sObjCharacter *pChar = ((sObjInteractive *) pObj->pInfo)->pInfo;
    sAnimMove *pMove = Anim_MoveSetFindMoveFromID(pChar->pMoveSet, pChar->nAnim);
    f32 fDistanceScale;

    if (fDistance < gfPlayerDistanceCheck) {
        fDistanceScale = 1.0f;
    } else {
        fDistanceScale = gfPlayerDistanceCheck / fDistance;
    }

    if (pMove) {
        return fDistanceScale * pMove->nVolume;
    } else {
        return fDistanceScale * 5.0f;
    }
}
