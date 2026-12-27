// ObjCharacter_UpdateTriggers (Arden/game/GameObj/src/obj_character.c, 876 bytes): 10 of 219 instructions differ, only by the division
//
// OPEN: the divisions for nFrame, twice, are in the slot of the call behind them (11D16C, 11D310), the original has them in front of the
// call and a nop in the slot. Two nops in front of loops move with them. Everything else is the same.

/*
================
ObjCharacter_UpdateTriggers

Plays the sounds that the animations ask for in their frames, those of the present one and those of the one on its way in
================
*/
static void ObjCharacter_UpdateTriggers(sObjGame *pObj)
{
    sObjCharacter *pChar = ((sObjInteractive *) pObj->pInfo)->pInfo;
    s32 nFrame;

    if (pChar->pTriggerAnim != pChar->animCtrl.pAnim) {
        if (pChar->pTriggerAnim2 == pChar->animCtrl.pAnim) {
            pChar->pTriggerAnim = pChar->animCtrl.pAnim;
            pChar->nSoundTrigger = pChar->nSoundTrigger2;
        } else {
            pChar->pTriggerAnim = pChar->animCtrl.pAnim;
            pChar->nSoundTrigger = Anim_FindTrigger(pChar->pTriggerAnim, -1, 0x8);
        }
    }

    nFrame = Math_FToLTrunc((pChar->nTime - pChar->animCtrl.startTime) / pChar->animCtrl.frameLen);

    if (pChar->nSoundTrigger != -1 && (s32) pChar->pTriggerAnim->pTriggers[pChar->nSoundTrigger].nStart < nFrame) {
        ObjCharacter_PlaySound(pChar->pTriggerAnim->pTriggers[pChar->nSoundTrigger].nData1);
        pChar->nSoundTrigger = Anim_FindTrigger(pChar->pTriggerAnim, pChar->nSoundTrigger, 0x8);
    }

    // nothing uses what this finds, here and below, but the original has both loops
    Anim_FindTriggerAtFrame(pChar->animCtrl.pAnim, nFrame, 0x2);

    if (pChar->bBlending && pChar->nTime >= pChar->animCtrlBlend.startTime) {
        if (pChar->pTriggerAnim2 != pChar->animCtrlBlend.pAnim) {
            pChar->pTriggerAnim2 = pChar->animCtrlBlend.pAnim;
            pChar->nSoundTrigger2 = Anim_FindTrigger(pChar->pTriggerAnim2, -1, 0x8);
        }

        nFrame = pChar->animCtrlBlend.startFrame;
        nFrame += Math_FToLTrunc((pChar->nTime - pChar->animCtrlBlend.startTime) / pChar->animCtrlBlend.frameLen);

        if (pChar->nSoundTrigger2 != -1 && (s32) pChar->pTriggerAnim2->pTriggers[pChar->nSoundTrigger2].nStart < nFrame) {
            ObjCharacter_PlaySound(pChar->pTriggerAnim2->pTriggers[pChar->nSoundTrigger2].nData1);
            pChar->nSoundTrigger2 = Anim_FindTrigger(pChar->pTriggerAnim2, pChar->nSoundTrigger2, 0x8);
        }

        Anim_FindTriggerAtFrame(pChar->animCtrlBlend.pAnim, nFrame, 0x2);
    } else {
        pChar->pTriggerAnim2 = NULL;
    }
}
