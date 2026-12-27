// ObjPlayer_DrawTargetBoxes (Arden/game/GameObj/src/obj_characterplayer.c, 1072 bytes): 3 of 268 instructions differ, only by the division
//
// OPEN: the compiler puts the division for rgbaCol.a into the slot of the jump behind it (jal fptoui), the original has it in front of the
// jump and a nop in the slot (NOTES.md, "The division"). Everything else is the same.

/*
================
ObjPlayer_DrawTargetBoxes

Shows on the floor, for the developers, how far the player's blow reaches, and in a fight a circle under each opponent: red while they
strike, yellow while they face the player, otherwise green. Out of the player's reach a circle fades with the distance
================
*/
void ObjPlayer_DrawTargetBoxes(sObjGame *pObj)
{
    sObjCharacter *pChar = ((sObjInteractive *) pObj->pInfo)->pInfo;
    sObjCharacterPlayer *pPlayer = pChar->pInfo;
    u32 nOpp;
    sRdrRGBA rgbaCol;
    s32 nID = ObjActive_GetTablePosition(pObj);
    PtrObjActiveObjTable pDistInfo;
    sVec3 vPos;
    sObjCharacter *pOppChar;
    u32 k;
    s32 nFrame;
    s32 nTrigger;
    s32 nOppID; // our name

    if (pChar->eAction == CHAR_ACTION_HITTING) {
        nTrigger = -1;

        if (pChar->bBlending) {
            nFrame = pChar->animCtrlBlend.currFrame;
        } else {
            nFrame = pChar->animCtrl.currFrame;
        }

        for (k = 0; k < pChar->pActionAnim->nTriggers; k++) {
            if (pChar->pActionAnim->pTriggers[k].nFlags & 0x2) {
                if (nFrame < pChar->pActionAnim->pTriggers[k].nEnd) {
                    nTrigger = k;
                    break;
                }
            }
        }

        if (nTrigger != -1) {
            rgbaCol.r = 255;
            rgbaCol.g = 255;
            rgbaCol.b = 255;
            rgbaCol.a = 0;
            Dbg_DrawCircle(&pObj->pos, NULL, pChar->pActionAnim->pTriggers[nTrigger].nData2, &rgbaCol, 0);

            rgbaCol.r = 0;
            rgbaCol.g = 0;
            rgbaCol.b = 0;
            rgbaCol.a = 0;
            Dbg_DrawCircle(&pObj->pos, NULL, pChar->pActionAnim->pTriggers[nTrigger].nData3, &rgbaCol, 0);
        }
    }

    if (pChar->nState & 0x10) {
        for (nOpp = 0; nOpp < pChar->nNeighbourhoodOpps; nOpp++) {
            pOppChar = ((sObjInteractive *) pChar->apNeighbourhoodOpps[nOpp]->pInfo)->pInfo;
            nOppID = ObjActive_GetTablePosition(pChar->apNeighbourhoodOpps[nOpp]);
            pDistInfo = ObjActive_GetObjInfo(nOppID, nID);
            nTrigger = -1;

            // Nothing reads vPos: the circles are drawn at the opponent's own position
            Vec3_Copy(&vPos, &pChar->apNeighbourhoodOpps[nOpp]->pos);
            vPos.y += 2.0f;

            if (pOppChar->eAction == CHAR_ACTION_HITTING) {
                if (pOppChar->bBlending) {
                    nFrame = pOppChar->animCtrlBlend.currFrame;
                } else {
                    nFrame = pOppChar->animCtrl.currFrame;
                }

                for (k = 0; k < pOppChar->pActionAnim->nTriggers; k++) {
                    if (pOppChar->pActionAnim->pTriggers[k].nFlags & 0x4) {
                        if (nFrame < pOppChar->pActionAnim->pTriggers[k].nEnd) {
                            nTrigger = k;
                            break;
                        }
                    }
                }
            }

            if (nTrigger != -1) {
                rgbaCol.r = 255;
                rgbaCol.g = 0;
                rgbaCol.b = 0;
            } else if (Vec3_Dot(&pDistInfo->dirNormal, (sVec3 *) &pObj->mat.Zx) < -0.7071068f) {
                rgbaCol.r = 255;
                rgbaCol.g = 255;
                rgbaCol.b = 0;
            } else {
                rgbaCol.r = 0;
                rgbaCol.g = 255;
                rgbaCol.b = 0;
            }

            if (pDistInfo->fDistance < pPlayer->fAttackRange) {
                rgbaCol.a = 255;
            } else {
                rgbaCol.a = 255 - Math_FToLTrunc((pDistInfo->fDistance - pPlayer->fAttackRange) * 255.0f / (600.0f - pPlayer->fAttackRange));
            }

            Dbg_DrawCircle(&pChar->apNeighbourhoodOpps[nOpp]->pos, NULL, 50.0f, &rgbaCol, 0);

            if (pDistInfo->fDistance < pPlayer->fAttackRange) {
                rgbaCol.r >>= 1;
                rgbaCol.g >>= 1;
                rgbaCol.b >>= 1;
                Dbg_DrawCircle(&pChar->apNeighbourhoodOpps[nOpp]->pos, NULL, 52.0f, &rgbaCol, 0);
            }
        }
    }
}
