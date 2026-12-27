// ObjCharacterNPC_GetVolume (Arden/game/GameObj/src/obj_characterNPC.c, 136 bytes): 3 of 34 instructions differ, only by the division
//
// OPEN: the compiler puts the division of fDistanceScale into the slot of the jump behind it, the original has it in front of the jump and a
// nop in the slot (NOTES.md, "The division"). Everything else is the same.

/*
================
ObjCharacterNPC_GetVolume

How loud the character's present movement is at a distance
================
*/
static f32 ObjCharacterNPC_GetVolume(sObjGame *pObj, f32 fDistance)
{
    sObjCharacter *pChar = ((sObjInteractive *) pObj->pInfo)->pInfo;
    sAnimMove *pMove = Anim_MoveSetFindMoveFromID(pChar->pMoveSet, pChar->nAnim);
    f32 fDistanceScale = 500.0f / fDistance;

    if (pMove) {
        return fDistanceScale * pMove->nVolume;
    } else {
        return fDistanceScale * 5.0f;
    }
}
