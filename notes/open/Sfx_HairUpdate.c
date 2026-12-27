// Sfx_HairUpdate (Arden/game/SFX/src/Sfx_Hair.c, 2612 bytes): 3 of 653 instructions differ, only by the division
//
// OPEN: only the division, in its third form. At 0x160768 the original has the jump over the second half of the conversion of NUM_TIME_STEPS to f32
// with a `nop` in its slot and the `div.s` where that jump goes to; ours has the `div.s` in the slot.
/*
================
Sfx_HairUpdate

Moves all hair. Each particle goes on as it did and is drawn back to its place on the head; then the links are brought back to their length and the
particles out of the head, a few times over, because each correction spoils others
================
*/
void Sfx_HairUpdate(void)
{
    sSfxHair *pHair;
    u32 time = Timer_GetTime();

    for (pHair = gpHairList->pNext; pHair; pHair = pHair->pNext) {
        u32 dtSq;
        u32 k;
        sVec3 step;
        f32 dist;

        // in pictures, 60 for a second
        dtSq = (time - pHair->prevUpdateTime) / 1000.0f * 60.0f;
        dtSq /= NUM_TIME_STEPS;
        dtSq *= dtSq;

        // the head's way since the last picture is gone in steps
        Vec3_Sub(&step, &pHair->pos, &pHair->prevPos);
        dist = Vec3_Norm(&step);
        dist /= NUM_TIME_STEPS;
        if (dist == 0.0f) {
            step.x = step.y = step.z = 0.0f;
        }

        for (k = 1; k <= NUM_TIME_STEPS; k++) {
            u32 i;
            u32 j;
            f32 lenSq;
            f32 len;
            sVec3 v;
            sVec3 u;
            sVec3 spherePos;

            pHair->pos.x = pHair->prevPos.x + step.x * dist * k;
            pHair->pos.y = pHair->prevPos.y + step.y * dist * k;
            pHair->pos.z = pHair->prevPos.z + step.z * dist * k;

            Vec3_MulMat(&v, &pHair->colSphereOSPos, &pHair->mat);
            Vec3_Add(&spherePos, &v, &pHair->pos);

            for (i = 0; i < pHair->numParts; i++) {
                sSfxHairParticle *pPart;
                sVec3 prevPos;

                pPart = &pHair->pParts[i];

                if (pPart->bLocked) {
                    Vec3_MulMat(&v, &pPart->osPos, &pHair->mat);
                    Vec3_Add(&pPart->pos, &v, &pHair->pos);
                } else {
                    Vec3_Copy(&prevPos, &pPart->pos);

                    pPart->pos.x = pHair->cp.verletConst0 * pPart->pos.x - pHair->cp.verletConst1 * pPart->prevPos.x + pPart->acc.x * dtSq;
                    pPart->pos.y = pHair->cp.verletConst0 * pPart->pos.y - pHair->cp.verletConst1 * pPart->prevPos.y + pPart->acc.y * dtSq;
                    pPart->pos.z = pHair->cp.verletConst0 * pPart->pos.z - pHair->cp.verletConst1 * pPart->prevPos.z + pPart->acc.z * dtSq;

                    Vec3_MulMat(&v, &pPart->osPos, &pHair->mat);
                    Vec3_AddEq(&v, &pHair->pos);
                    Vec3_Sub(&u, &v, &pPart->pos);
                    Vec3_Scale(&u, pPart->stiffnessFac);
                    Vec3_AddEq(&pPart->pos, &u);

                    Vec3_Copy(&pPart->prevPos, &prevPos);
                    Vec3_Copy(&pPart->acc, &pHair->cp.g);
                }
            }

            for (i = 0; i < NUM_CONSTRAINT_LOOPS; i++) {
                for (j = 0; j < pHair->numLinks; j++) {
                    sSfxHairLink *pLink;

                    pLink = &pHair->pLinks[j];

                    // (a * a + b) / (2 * a) is nearly the square root of b when that is close to a
                    Vec3_Sub(&v, &pLink->pPart0->pos, &pLink->pPart1->pos);
                    lenSq = Vec3_Dot(&v, &v);
                    len = (pLink->orgLen * pLink->orgLen + lenSq) / (2.0f * pLink->orgLen);
                    Vec3_Scale(&v, (len - pLink->orgLen) / len);

                    if (pLink->pPart0->bLocked) {
                        if (!pLink->pPart1->bLocked) {
                            Vec3_AddEq(&pLink->pPart1->pos, &v);
                        }
                    } else if (pLink->pPart1->bLocked) {
                        Vec3_SubEq(&pLink->pPart0->pos, &v);
                    } else {
                        Vec3_Scale(&v, 0.5f);
                        Vec3_AddEq(&pLink->pPart1->pos, &v);
                        Vec3_SubEq(&pLink->pPart0->pos, &v);
                    }
                }

                for (j = 0; j < pHair->numParts; j++) {
                    sSfxHairParticle *pPart;
                    f32 colSphereRadSq;

                    pPart = &pHair->pParts[j];
                    colSphereRadSq = pHair->colSphereRad * pHair->colSphereRad;

                    if (pPart->bLocked) {
                        continue;
                    }

                    Vec3_Sub(&v, &pPart->pos, &spherePos);
                    lenSq = Vec3_Dot(&v, &v);
                    if (lenSq >= colSphereRadSq) {
                        continue;
                    }

                    len = (colSphereRadSq + lenSq) / (2.0f * pHair->colSphereRad);
                    Vec3_Scale(&v, (pHair->colSphereRad - len) / len);
                    Vec3_AddEq(&pPart->pos, &v);
                }
            }
        }

        pHair->prevUpdateTime = time;

        for (k = 0; k < pHair->animOut.numNodes; k++) {
            Vec3_Copy(&pHair->animOut.aPos[k], &pHair->pParts[k].pos);
            pHair->animOut.aMat[k] = pHair->mat;
        }
    }
}
