// ps2_legalscr.c -- the legal text that is shown when the game starts

#include "common.h"
#include "Core/game/maths/inc/ps2_vecmat.h"
#include "Core/game/rdr2/inc/ps2_rdr_primbuffers.h"

sRdrPrimBufEntry gLegalPrimBufEntry;
sRdrPBVFSprite gLegalSpriteVert[4];
sRdrTexture *gpTexLegal[20];

/*
================
LegalScr_Init

Loads the picture of the legal text, which is cut into 20 parts. They stand in one file that is part of the program itself
================
*/
void LegalScr_Init(void)
{
    sResAll *pAll;
    char *pFileName;
    u32 lp;
    u8 *pData;
    s32 bucket;

    pAll = (sResAll *) logo_bin;

    pAll->pFiles = (sResAllFile *) (pAll + 1);

    // the files' data starts behind the list, at a multiple of 32 bytes
    pData = (u8 *) pAll + (sizeof(sResAll) + pAll->numFiles * sizeof(sResAllFile) + 31) / 32 * 32;

    for (lp = 0; lp < pAll->numFiles; lp++) {
        pFileName = pAll->pFiles[lp].fName;

        bucket = Res_GetBucket(pFileName);
        if (!Res_GetExistingFileData(pFileName, bucket, NULL)) {
            Res_StoreFileRef(pFileName, pAll->pFiles[lp].size, pData, bucket);
        }

        pData += pAll->pFiles[lp].size;
    }

    gpTexLegal[0] = Res_Load("01.tex", NULL, "sGfxTexture");
    gpTexLegal[1] = Res_Load("02.tex", NULL, "sGfxTexture");
    gpTexLegal[2] = Res_Load("03.tex", NULL, "sGfxTexture");
    gpTexLegal[3] = Res_Load("04.tex", NULL, "sGfxTexture");
    gpTexLegal[4] = Res_Load("05.tex", NULL, "sGfxTexture");
    gpTexLegal[5] = Res_Load("06.tex", NULL, "sGfxTexture");
    gpTexLegal[6] = Res_Load("07.tex", NULL, "sGfxTexture");
    gpTexLegal[7] = Res_Load("08.tex", NULL, "sGfxTexture");
    gpTexLegal[8] = Res_Load("09.tex", NULL, "sGfxTexture");
    gpTexLegal[9] = Res_Load("10.tex", NULL, "sGfxTexture");
    gpTexLegal[10] = Res_Load("11.tex", NULL, "sGfxTexture");
    gpTexLegal[11] = Res_Load("12.tex", NULL, "sGfxTexture");
    gpTexLegal[12] = Res_Load("13.tex", NULL, "sGfxTexture");
    gpTexLegal[13] = Res_Load("14.tex", NULL, "sGfxTexture");
    gpTexLegal[14] = Res_Load("15.tex", NULL, "sGfxTexture");
    gpTexLegal[15] = Res_Load("16.tex", NULL, "sGfxTexture");
    gpTexLegal[16] = Res_Load("17.tex", NULL, "sGfxTexture");
    gpTexLegal[17] = Res_Load("18.tex", NULL, "sGfxTexture");
    gpTexLegal[18] = Res_Load("19.tex", NULL, "sGfxTexture");
    gpTexLegal[19] = Res_Load("20.tex", NULL, "sGfxTexture");

    Rdr_TextureConstruct(gpTexLegal[0]);
    Rdr_TextureConstruct(gpTexLegal[1]);
    Rdr_TextureConstruct(gpTexLegal[2]);
    Rdr_TextureConstruct(gpTexLegal[3]);
    Rdr_TextureConstruct(gpTexLegal[4]);
    Rdr_TextureConstruct(gpTexLegal[5]);
    Rdr_TextureConstruct(gpTexLegal[6]);
    Rdr_TextureConstruct(gpTexLegal[7]);
    Rdr_TextureConstruct(gpTexLegal[8]);
    Rdr_TextureConstruct(gpTexLegal[9]);
    Rdr_TextureConstruct(gpTexLegal[10]);
    Rdr_TextureConstruct(gpTexLegal[11]);
    Rdr_TextureConstruct(gpTexLegal[12]);
    Rdr_TextureConstruct(gpTexLegal[13]);
    Rdr_TextureConstruct(gpTexLegal[14]);
    Rdr_TextureConstruct(gpTexLegal[15]);
    Rdr_TextureConstruct(gpTexLegal[16]);
    Rdr_TextureConstruct(gpTexLegal[17]);
    Rdr_TextureConstruct(gpTexLegal[18]);
    Rdr_TextureConstruct(gpTexLegal[19]);
}

/*
================
LegalScreen

Shows the legal text, with a request to press START if showStart is set. It is drawn twice because the screen has two pictures that take turns
================
*/
void LegalScreen(s32 showStart)
{
    u32 repeat = 0;
    u32 lp;
    u32 i;
    u32 idx;
    f32 yoffset = 30.0f;

    while (repeat < 2) {
        Rdr_StartFrame();
        idx = 0;

        for (lp = 0; lp < 4; lp++) {
            for (i = 0; i < 5; i++) {
                memset(&gLegalPrimBufEntry, 0, sizeof(sRdrPrimBufEntry));
                memset(gLegalSpriteVert, 0, sizeof(gLegalSpriteVert));

                gLegalPrimBufEntry.prim.pTexObj[0] = gpTexLegal[idx];
                Rdr_PrimSetSpriteColour(gLegalSpriteVert, 255, 255, 255, 255);
                Rdr_PrimInitSpriteOrtho(&gLegalPrimBufEntry);
                gLegalPrimBufEntry.basicPrimType = RDR_BASICPRIMSHADER_OPAQUE;
                Rdr_PrimSetSpritePos(gLegalSpriteVert, i * 128.0f, lp * 128.0f - yoffset, 128.0f, 128.0f);
                Rdr_PrimSetSpriteUV(gLegalSpriteVert, 0.0f, 0.0f, 1.0f, 1.0f);
                Rdr_PrimAddSprite(RDR_PRIMBUF_SPRITE, &gLegalPrimBufEntry, gLegalSpriteVert);

                idx++;
            }
        }

        if (showStart) {
            mFnt_Locate(364, 364);
            mFnt_Scale(1.0f, 1.5f);
            mFnt_PutString("Press START button");
            mFnt_Scale(1.0f, 1.0f);
        }

        Rdr_EndFrame();
        repeat++;
    }
}
