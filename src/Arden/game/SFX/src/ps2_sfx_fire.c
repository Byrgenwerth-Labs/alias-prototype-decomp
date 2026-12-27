// ps2_sfx_fire.c -- draws the particles of the fires

#include "common.h"
#include "Core/game/timer/inc/timer.h"
#include "Core/game/rdr2/inc/ps2_rdr_dma.h"
#include "Core/game/rdr2/inc/ps2_rdr_mem.h"
#include "Core/game/maths/inc/ps2_vecmat.h"

u32 gDbgFire = 1;

/*
================
Sfx_FireInitPlatform

Loads the pictures of the fires
================
*/
void Sfx_FireInitPlatform(void)
{
    u32 i;
    u32 j;

    for (i = 0; i < 3; i++) {
        sSfxFireTxSet *pFireTxSet = &gFireTxSet[i];

        for (j = 0; j < pFireTxSet->numTx; j++) {
            sSfxFireTx *pTx = &pFireTxSet->aTx[j]; // our name

            pTx->pTex = Res_Load(pTx->name, NULL, "Fire texture");
            Rdr_TextureConstruct(pTx->pTex);
        }
    }
}

/*
================
Sfx_FireCleanupPlatform
================
*/
void Sfx_FireCleanupPlatform(void)
{
}

/*
================
Sfx_FireRender

Draws each particle as a square that faces the camera. Two of them lie over each other, with the picture that it leaves and the one that it comes to;
the first fades out as the second fades in
================
*/
void Sfx_FireRender(void)
{
    sSfxFire *pFire;
    u32 qwc;
    u8 *pDma;
    u32 time = Timer_GetTime();

    Rdr_BasicPrimShader_AlphaBlend_NoZ();

    // tested against what stands in front of it, and added to what is behind it
    Rdr_BeginRegs();
    Rdr_AddReg(SCE_GS_SET_TEST(0, 0, 0, 0, 0, 0, 1, 2), SCE_GS_TEST_1);
    Rdr_AddReg(SCE_GS_SET_ALPHA(0, 2, 0, 1, 0), SCE_GS_ALPHA_1);
    pDma = Rdr_EndRegs(&qwc);
    Rdr_AddDmaRefDirect(RDR_DMA_VIF1, pDma, qwc);

    for (pFire = gpFireList->pNext; pFire; pFire = pFire->pNext) {
        sSfxFireParticle *pPart;
        sSfxFireTx *pFireTx;
        u32 i;

        if (pFire->cp.blendType != 1) {
            continue;
        }

        for (i = 0; i < 2; i++) {
            u32 numVtx = 0;

            if (!pFire->pPartList[i]->pNext) {
                continue;
            }

            pFireTx = pFire->pPartList[i]->pNext->pTx;

            Rdr_TexUploadPath2(pFireTx->pTex);
            Rdr_SetTexture(pFireTx->pTex);

            Rdr_BeginRegs();

            for (pPart = pFire->pPartList[i]->pNext; pPart; pPart = pPart->pNext) {
                sVec3 pos;
                sVec3 pos1;
                u32 u0[4];
                u32 v0[4];
                u32 u1[4];
                u32 v1[4];
                u32 sx32[4];
                u32 sy32[4];
                float du;
                float dv;
                float su0;
                float sv0;
                float su1;
                float sv1;
                float sx;
                float sy;
                float sz;
                float ooz;
                float sdx;
                float sdy;
                u32 col;
                float scale;
                float partSize;
                u32 alpha;
                u32 *pTxCoodIndexes;
                u32 row; // our name
                u32 sz32; // our name

                scale = 1.0f + pPart->scale * (time - pPart->createTime) / pPart->totalLifeTime;
                partSize = pPart->startSize * scale;

                alpha = 127 - (u8) (pPart->frameDelta * 127.0f);

                Vec3_Sub(&pos, &pPart->pos, &gpCamera->pos);
                Vec3_MulMatTransp(&pos1, &pos, &gpCamera->mat);

                if (pos1.z <= gpCamera->projInfo.minViewZ) {
                    continue;
                }

                ooz = 1.0f / pos1.z;
                sx = pos1.x * ooz * gpCamera->dValX + 2048.0f;
                sy = pos1.y * ooz * gpCamera->dValY + 2048.0f;
                sz = gViewMatrix.Wz * ooz;
                sdx = partSize * ooz * gpCamera->dValX;
                sdy = partSize * ooz * -gpCamera->dValY;

                // outside of the picture
                if (sx + sdx < 2048 - gRdr.drawWd / 2) {
                    continue;
                }
                if (sx - sdx > 2048 + gRdr.drawWd / 2) {
                    continue;
                }
                if (sy + sdy < 2048 - gRdr.drawHt / 2) {
                    continue;
                }
                if (sy - sdy > 2048 + gRdr.drawHt / 2) {
                    continue;
                }

                // where the two pictures lie in the texture, in sixteenths of a point
                // BUG: the column goes with vDelta and the row with uDelta. It doesn't show because both are 0.25 for every fire
                row = pPart->txFrame0 / pFireTx->rowSize;
                col = pPart->txFrame0 - row * pFireTx->rowSize;
                su0 = col * pFireTx->vDelta * 16.0f * pFireTx->pTex->wd;
                sv0 = row * pFireTx->uDelta * 16.0f * pFireTx->pTex->ht;

                row = pPart->txFrame1 / pFireTx->rowSize;
                col = pPart->txFrame1 - row * pFireTx->rowSize;
                su1 = col * pFireTx->vDelta * 16.0f * pFireTx->pTex->wd;
                sv1 = row * pFireTx->uDelta * 16.0f * pFireTx->pTex->ht;

                du = pFireTx->uDelta * 16.0f * pFireTx->pTex->wd;
                dv = pFireTx->vDelta * 16.0f * pFireTx->pTex->ht;

                u0[0] = su0;
                u0[1] = su0 + du;
                v0[1] = v0[0] = sv0;
                u0[2] = u0[1];
                v0[2] = sv0 + dv;
                u0[3] = u0[0];
                v0[3] = v0[2];

                u1[0] = su1;
                u1[1] = su1 + du;
                v1[1] = v1[0] = sv1;
                u1[2] = u1[1];
                v1[2] = sv1 + dv;
                u1[3] = u1[0];
                v1[3] = v1[2];

                pTxCoodIndexes = gFireTxCoodIndexes[pPart->txRot];

                sx32[0] = (sx - sdx) * 16.0f;
                sy32[0] = (sy - sdy) * 16.0f;
                sx32[1] = (sx + sdx) * 16.0f;
                sy32[1] = (sy - sdy) * 16.0f;
                sx32[2] = (sx - sdx) * 16.0f;
                sy32[2] = (sy + sdy) * 16.0f;
                sx32[3] = (sx + sdx) * 16.0f;
                sy32[3] = (sy + sdy) * 16.0f;
                sz32 = sz * 16.0f;

                Rdr_AddReg((alpha << 24) | 0x7F7F7F, SCE_GS_SET_PRIM(4, 0, 1, 0, 1, 0, 1, 0, 0));
                Rdr_AddReg(SCE_GS_SET_UV(u0[pTxCoodIndexes[0]], v0[pTxCoodIndexes[0]]), SCE_GS_SET_XYZ(sx32[0], sy32[0], sz32));
                Rdr_AddReg(SCE_GS_SET_UV(u0[pTxCoodIndexes[1]], v0[pTxCoodIndexes[1]]), SCE_GS_SET_XYZ(sx32[1], sy32[1], sz32));
                Rdr_AddReg(SCE_GS_SET_UV(u0[pTxCoodIndexes[3]], v0[pTxCoodIndexes[3]]), SCE_GS_SET_XYZ(sx32[2], sy32[2], sz32));
                Rdr_AddReg(SCE_GS_SET_UV(u0[pTxCoodIndexes[2]], v0[pTxCoodIndexes[2]]), SCE_GS_SET_XYZ(sx32[3], sy32[3], sz32));

                alpha = 127 - alpha;
                Rdr_AddReg((alpha << 24) | 0x7F7F7F, SCE_GS_SET_PRIM(4, 0, 1, 0, 1, 0, 1, 0, 0));
                Rdr_AddReg(SCE_GS_SET_UV(u1[pTxCoodIndexes[0]], v1[pTxCoodIndexes[0]]), SCE_GS_SET_XYZ(sx32[0], sy32[0], sz32));
                Rdr_AddReg(SCE_GS_SET_UV(u1[pTxCoodIndexes[1]], v1[pTxCoodIndexes[1]]), SCE_GS_SET_XYZ(sx32[1], sy32[1], sz32));
                Rdr_AddReg(SCE_GS_SET_UV(u1[pTxCoodIndexes[3]], v1[pTxCoodIndexes[3]]), SCE_GS_SET_XYZ(sx32[2], sy32[2], sz32));
                Rdr_AddReg(SCE_GS_SET_UV(u1[pTxCoodIndexes[2]], v1[pTxCoodIndexes[2]]), SCE_GS_SET_XYZ(sx32[3], sy32[3], sz32));

                numVtx += 8;
            }

            // colour and kind, then a place in the texture and one on the screen four times
            pDma = Rdr_EndRegsCount(&qwc);
            ((u64 *) pDma)[0] = SCE_GIF_SET_TAG(numVtx / 4, 1, 0, 0, 1, 10);
            ((u64 *) pDma)[1] = 0x5353D3D301;
            Rdr_AddDmaFlushRefDirect(RDR_DMA_VIF1, pDma, qwc);
        }
    }
}
