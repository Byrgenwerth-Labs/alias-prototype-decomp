// Sfx_FireUpdate (Arden/game/SFX/src/Sfx_Fire.c, 3220 bytes): 10 of 805 instructions differ, only by the division
//
// OPEN: only the division, in its third form. At 0x161C18 and 0x1620EC the original has the jump over the second half of the conversion to f32 with
// a `nop` in its slot and the `div.s` where that jump goes to; ours has the `div.s` in the slot. Behind the first one the next jump, over the
// `else`, has no slot of its own left, so a `nop` and the `divu` behind it stand elsewhere as well.
/*
================
Sfx_FireUpdate

Moves the particles of all fires and makes new ones. A fire that has moved since the last picture spreads the new ones along its way
================
*/
void Sfx_FireUpdate(void)
{
    sSfxFire *pFire;
    u32 time = Timer_GetTime();

    for (pFire = gpFireList->pNext; pFire;) {
        sSfxFireParticle *pPart;
        sSfxFireParticle *pTemp;
        u32 dt;
        u32 dtClamp;
        u32 numNewParts;
        u32 i;

        if (pFire->bFireTerminate) {
            BOOL bAllPartsDead = TRUE;

            for (i = 0; i < 2; i++) {
                if (pFire->numParts[i] != 0) {
                    bAllPartsDead = FALSE;
                    break;
                }
            }

            if (bAllPartsDead) {
                sSfxFire *pTempFire = pFire->pNext;

                Sfx_FireDelete(pFire);
                pFire = pTempFire;
                continue;
            }
        }

        // the particles don't get further than a second at once
        dt = time - pFire->prevUpdateTime;
        dtClamp = MIN(dt, 1000);
        pFire->prevUpdateTime = time;

        if (pFire->lifeTime != -1369) {
            pFire->lifeTime -= dt;
            pFire->lifeTime = MAX(pFire->lifeTime, 0);
        }

        for (i = 0; i < 2; i++) {
            for (pPart = pFire->pPartList[i]->pNext; pPart;) {
                f32 frame;
                sMat33 mat;

                if (time >= pPart->createTime + pPart->totalLifeTime) {
                    pTemp = pPart->pNext;
                    Sfx_FirePartFree(pPart);
                    pPart = pTemp;
                    pFire->numParts[i]--;
                    continue;
                }

                pPart->pos.x += pPart->v.x * dtClamp;
                pPart->pos.y += pPart->v.y * dtClamp;
                pPart->pos.z += pPart->v.z * dtClamp;

                Vec3_AddEq(&pPart->v, &pFire->cp.extAcc);

                // which two pictures it shows, and how far it is from the first to the second
                frame = pPart->frameTime * (time - pPart->createTime);
                pPart->txFrame0 = frame;
                pPart->txFrame1 = MIN(pPart->pTx->numFrames - 1, pPart->txFrame0 + 1);
                pPart->frameDelta = frame - pPart->txFrame0;

                Mat33_Mul(&mat, &pPart->mat, &pPart->rot);
                pPart->mat = mat;

                pPart = pPart->pNext;
            }
        }

        if (pFire->lifeTime > 0 || pFire->lifeTime == -1369) {
            dt = time - pFire->prevCreateTime;
            numNewParts = pFire->cp.partsPerSec * dt / 1000;

            if (numNewParts) {
                sVec3 v;
                f32 dist;
                f32 curDist;

                Vec3_Sub(&v, &pFire->pos, &pFire->prevPos);
                dist = Vec3_Norm(&v);

                if (dist > 0.0f) {
                    dist /= numNewParts;
                } else {
                    v.x = v.y = v.z = 0.0f;
                }
                curDist = dist;

                dt /= numNewParts;

                for (i = 0; i < numNewParts; i++) {
                    sQtn qtn;
                    sVec3 dir;
                    s32 angleDelta;
                    s32 theta0;
                    f32 partSpeed;
                    u32 txIndex;
                    f32 rot;
                    f32 scatterFac;
                    u32 partLifeTime;
                    u32 partCreateTime;
                    tAngle ang; // our name

                    angleDelta = pFire->cp.endAngle - pFire->cp.startAngle;
                    theta0 = pFire->cp.startAngle + rand() % angleDelta;
                    partSpeed = rand() % 100 / 100.0f * pFire->cp.partSpeed + pFire->cp.partMinSpeed;
                    txIndex = rand() % gFireTxSet[pFire->cp.txSetIndex].numTx;
                    rot = rand() % 100 / 100.0f * pFire->cp.partRot + pFire->cp.partMinRot;
                    scatterFac = pFire->cp.partMinScatter + rand() % 100 / 100.0f * pFire->cp.partScatter;
                    partLifeTime = pFire->cp.partMinLifeTime + rand() % pFire->cp.partLifeTime;
                    partCreateTime = pFire->prevCreateTime + dt * (i + 1);

                    // those that would have burnt out already are left out
                    if (time < partCreateTime + partLifeTime) {
                        pPart = Sfx_FirePartNew(pFire->pPartList[txIndex]);
                        pFire->numParts[txIndex]++;

                        pPart->createTime = time;
                        pPart->totalLifeTime = partCreateTime + partLifeTime - time;

                        // where it starts: on a circle on the ground, or on a sphere
                        if (!pFire->cp.bScatterAlongY) {
                            Sfx_FireSetFlatDir(&dir, rand() % 360);
                        } else {
                            Sfx_FireSetDir(&dir, rand() % 360, rand() % 360);
                        }

                        pPart->pos.x = dir.x * scatterFac + pFire->prevPos.x + v.x * curDist;
                        pPart->pos.y = dir.y * scatterFac + pFire->prevPos.y + v.y * curDist;
                        pPart->pos.z = dir.z * scatterFac + pFire->prevPos.z + v.z * curDist;
                        curDist += dist;

                        // where it flies to
                        Sfx_FireSetDir(&dir, theta0, rand() % 360);

                        pPart->v.x = dir.x * partSpeed;
                        pPart->v.y = dir.y * partSpeed;
                        pPart->v.z = dir.z * partSpeed;

                        pPart->txFrame0 = 0;
                        pPart->txFrame1 = 1;
                        pPart->frameDelta = 0.0f;

                        pPart->startSize = rand() % 100 / 100.0f * pFire->cp.partSize + pFire->cp.partMinSize;
                        pPart->scale = rand() % 100 / 100.0f * pFire->cp.partScale + pFire->cp.partMinScale;

                        pPart->pTx = &gFireTxSet[pFire->cp.txSetIndex].aTx[txIndex];
                        pPart->frameTime = (f32) pPart->pTx->numFrames / pPart->totalLifeTime;

                        // and how far it turns in each picture, to the left or to the right
                        rot *= 0.5f;
                        if (rand() & 0x1) {
                            rot = -rot;
                        }
                        ang = rot * (65536.0 / (2.0 * M_PI));
                        dir.x = 0.0f;
                        dir.y = 0.0f;
                        dir.z = 1.0f;
                        Vec3_Scale(&dir, Math_Sin(ang));
                        Qtn_Set(&qtn, Math_Cos(ang), dir.x, dir.y, dir.z);
                        Qtn_ToMat(&pPart->rot, &qtn);

                        Mat33_SetIdentity(&pPart->mat);

                        pPart->txRot = rand() % pFire->cp.partTxRot;
                    }
                }

                pFire->prevCreateTime = time;
                pFire->prevPos = pFire->pos;
            }
        }

        pFire = pFire->pNext;
    }
}
