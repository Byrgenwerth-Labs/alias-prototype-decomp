// ps2_menu_fnt.c -- the font of the menus: loads it and draws its letters

#include "common.h"
#include "Core/game/maths/inc/ps2_vecmat.h"
#include "Core/game/rdr2/inc/ps2_rdr_primbuffers.h"

sRdrTexture *gpTexFontA[11] = { NULL };
u16 gImp = 0;
u16 *gpMemcardTxtData;

/*
================
mFnt_Init

Loads the font of the menus and the texts for the memory card, and sets how texts are written
================
*/
void mFnt_Init(void)
{
    void *pFntData;
    s32 len;
    s32 fontHt;
    s32 topline;

    Res_LoadAll("treb12.all", NULL);
    Res_LoadAll("text.all", NULL);

    pFntData = Res_Load("treb12.dat", &len, "sMenuFnt");

    gMenuFnt.charCount = ((u32 *) pFntData)[0];
    fontHt = ((s32 *) pFntData)[2];
    topline = ((s32 *) pFntData)[3];

    // 65536 numbers say which of the font's letters stands for each letter of 16 bits
    gpCharSupported = (u16 *) ((u8 *) pFntData + 16);
    gpFntCharData = (sMenuFnt_chr *) ((u8 *) pFntData + 16 + 65536 * sizeof(u16) + 8);

    gMenuFnt.scr_xpos = 0;
    gMenuFnt.scr_ypos = 0;
    gMenuFnt.trans = 1.0f;
    gMenuFnt.x_space = 2;
    gMenuFnt.scale_x = 1.0f;
    gMenuFnt.scale_y = 1.0f;
    gMenuFnt.fnt_Ht = fontHt + topline;
    gMenuFnt.colour = 0xFFFFFFFF;
    gMenuFnt.isLastUnicodeAQuoteMark = FALSE;

    gpTexFontA[0] = Res_Load("Trebuchet_MS12-0.tex", NULL, "sGfxTexture");
    gpTexFontA[1] = Res_Load("Trebuchet_MS12-1.tex", NULL, "sGfxTexture");
    gpTexFontA[2] = Res_Load("Trebuchet_MS12-2.tex", NULL, "sGfxTexture");
    gpTexFontA[3] = Res_Load("Trebuchet_MS12-3.tex", NULL, "sGfxTexture");
    gpTexFontA[4] = Res_Load("Trebuchet_MS12-4.tex", NULL, "sGfxTexture");
    gpTexFontA[5] = Res_Load("Trebuchet_MS12-5.tex", NULL, "sGfxTexture");

    Rdr_TextureConstruct(gpTexFontA[0]);
    Rdr_TextureConstruct(gpTexFontA[1]);
    Rdr_TextureConstruct(gpTexFontA[2]);
    Rdr_TextureConstruct(gpTexFontA[3]);
    Rdr_TextureConstruct(gpTexFontA[4]);
    Rdr_TextureConstruct(gpTexFontA[5]);

    gpMemcardTxtData = Res_Load("mc.txt", NULL, "Unicode Text (u16)");
}

/*
================
mFnt_Putc

Writes one letter and moves on to the place of the next. What lies outside of the clipping rectangle is cut off above and below, and a letter that is
cut is a little paler
================
*/
void mFnt_Putc(u8 ch)
{
    sMenuFnt_chr *pFnt_chr;
    s32 calc;
    u32 alphaCol;
    f32 yO;
    f32 yS;
    f32 u0;
    f32 v0;
    f32 u1;
    f32 v1;
    sRdrPrimBufEntry prim;
    sRdrPBVFSprite vert[4];

    if (ch < ' ') {
        return;
    }

    pFnt_chr = &gpFntCharData[gpCharSupported[ch]];
    if (!pFnt_chr) {
        return;
    }

    yO = gMenuFnt.scr_ypos;
    alphaCol = gMenuFnt.trans * 255.0f;
    yS = gMenuFnt.fnt_Ht;
    u0 = (pFnt_chr->x + 1) / 128.0f;
    u1 = ((f32) pFnt_chr->x + pFnt_chr->wd) / 128.0f;

    if (!gMenuFnt.clipRect.isCliped) {
        v0 = 1.0f - (pFnt_chr->row * yS) / 128.0f;
        v1 = 1.0f - ((pFnt_chr->row + 1.0f) * yS) / 128.0f;
    } else if (yO < gMenuFnt.clipRect.y_pos) {
        calc = gMenuFnt.clipRect.y_pos - yO;
        yS -= calc;
        yO = gMenuFnt.clipRect.y_pos;
        v0 = 1.0f - ((f32) pFnt_chr->row * gMenuFnt.fnt_Ht + calc) / 128.0f;
        v1 = 1.0f - (((f32) pFnt_chr->row + 1.0f) * gMenuFnt.fnt_Ht) / 128.0f;
        alphaCol = gMenuFnt.trans * 0.75f * 255.0f;
    } else if (yO > gMenuFnt.clipRect.y_pos + gMenuFnt.clipRect.ht) {
        return;
    } else if (yO + yS > gMenuFnt.clipRect.y_pos + gMenuFnt.clipRect.ht) {
        calc = (yO + yS) - (gMenuFnt.clipRect.y_pos + gMenuFnt.clipRect.ht);
        yS = (gMenuFnt.clipRect.y_pos + gMenuFnt.clipRect.ht) - yO;
        v0 = 1.0f - ((f32) pFnt_chr->row * gMenuFnt.fnt_Ht) / 128.0f;
        v1 = 1.0f - (((f32) pFnt_chr->row + 1.0f) * gMenuFnt.fnt_Ht - calc) / 128.0f;
        alphaCol = gMenuFnt.trans * 0.75f * 255.0f;
    } else {
        v0 = 1.0f - (pFnt_chr->row * yS) / 128.0f;
        v1 = 1.0f - ((pFnt_chr->row + 1.0f) * yS) / 128.0f;
    }

    Rdr_PrimInitSpriteOrtho(&prim);
    Rdr_PrimSetSpriteColour(vert, gMenuFnt.colour >> 24, (gMenuFnt.colour >> 16) & 0xFF, (gMenuFnt.colour >> 8) & 0xFF, alphaCol & 0xFF);
    prim.prim.pTexObj[0] = gpTexFontA[pFnt_chr->page];
    prim.basicPrimType = RDR_BASICPRIMSHADER_ALPHABLEND_NOZ;
    Rdr_PrimSetSpritePos(vert, gMenuFnt.scr_xpos, yO, gMenuFnt.scale_x * pFnt_chr->wd, gMenuFnt.scale_y * yS);
    Rdr_PrimSetSpriteUV(vert, u0, 1.0f - v0, u1 - u0, v0 - v1);
    Rdr_PrimAddSprite(RDR_PRIMBUF_SPRITE, &prim, vert);

    gMenuFnt.scr_xpos += (s32) (pFnt_chr->wd * gMenuFnt.scale_x) + gMenuFnt.x_space;
}

/*
================
mFnt_PutUnicodeChar

The same for a letter of 16 bits. Two quotation marks in a row are written as one, and a question mark stands for a letter that the font doesn't have
================
*/
void mFnt_PutUnicodeChar(u16 uniChar)
{
    u8 hiChar;
    u8 loChar;
    s32 calc;
    sMenuFnt_chr *pFnt_chr;
    u32 alphaCol;
    f32 yO;
    f32 yS;
    f32 u0;
    f32 v0;
    f32 u1;
    f32 v1;
    sRdrPrimBufEntry prim;
    sRdrPBVFSprite vert[4];

    hiChar = uniChar >> 8;
    loChar = uniChar & 0xFF;

    if (hiChar == 0xFE && loChar == 0xFF) {
        return;
    }

    if (uniChar > ' ' && gpCharSupported[uniChar] == 0) {
        mFnt_Putc('?');
        return;
    }

    if (hiChar == 0) {
        if (!gMenuFnt.isLastUnicodeAQuoteMark && loChar == '"') {
            gMenuFnt.isLastUnicodeAQuoteMark = TRUE;
            return;
        }
        gMenuFnt.isLastUnicodeAQuoteMark = FALSE;
        mFnt_Putc(loChar);
        return;
    }

    pFnt_chr = &gpFntCharData[gpCharSupported[uniChar]];
    if (!pFnt_chr) {
        return;
    }

    yO = gMenuFnt.scr_ypos;
    alphaCol = gMenuFnt.trans * 255.0f;
    yS = gMenuFnt.fnt_Ht;
    u0 = (pFnt_chr->x + 1) / 128.0f;
    u1 = ((f32) pFnt_chr->x + 1.0f + pFnt_chr->wd) / 128.0f;

    if (!gMenuFnt.clipRect.isCliped) {
        v0 = 1.0f - (pFnt_chr->row * yS) / 128.0f;
        v1 = 1.0f - ((pFnt_chr->row + 1.0f) * yS) / 128.0f;
    } else if (yO < gMenuFnt.clipRect.y_pos) {
        calc = gMenuFnt.clipRect.y_pos - yO;
        yS -= calc;
        yO = gMenuFnt.clipRect.y_pos;
        v0 = 1.0f - ((f32) pFnt_chr->row * gMenuFnt.fnt_Ht + calc) / 128.0f;
        v1 = 1.0f - (((f32) pFnt_chr->row + 1.0f) * gMenuFnt.fnt_Ht) / 128.0f;
        alphaCol = gMenuFnt.trans * 0.75f * 255.0f;
    } else if (yO > gMenuFnt.clipRect.y_pos + gMenuFnt.clipRect.ht) {
        return;
    } else if (yO + yS > gMenuFnt.clipRect.y_pos + gMenuFnt.clipRect.ht) {
        calc = (yO + yS) - (gMenuFnt.clipRect.y_pos + gMenuFnt.clipRect.ht);
        yS = (gMenuFnt.clipRect.y_pos + gMenuFnt.clipRect.ht) - yO;
        v0 = 1.0f - ((f32) pFnt_chr->row * gMenuFnt.fnt_Ht) / 128.0f;
        v1 = 1.0f - (((f32) pFnt_chr->row + 1.0f) * gMenuFnt.fnt_Ht - calc) / 128.0f;
        alphaCol = gMenuFnt.trans * 0.75f * 255.0f;
    } else {
        v0 = 1.0f - (pFnt_chr->row * yS) / 128.0f;
        v1 = 1.0f - ((pFnt_chr->row + 1.0f) * yS) / 128.0f;
    }

    Rdr_PrimInitSpriteOrtho(&prim);
    Rdr_PrimSetSpriteColour(vert, gMenuFnt.colour >> 24, (gMenuFnt.colour >> 16) & 0xFF, (gMenuFnt.colour >> 8) & 0xFF, alphaCol & 0xFF);
    prim.prim.pTexObj[0] = gpTexFontA[pFnt_chr->page];
    prim.basicPrimType = RDR_BASICPRIMSHADER_ALPHABLEND_NOZ;
    Rdr_PrimSetSpritePos(vert, gMenuFnt.scr_xpos, yO, gMenuFnt.scale_x * pFnt_chr->wd, gMenuFnt.scale_y * yS);
    Rdr_PrimSetSpriteUV(vert, u0, 1.0f - v0, u1 - u0, v0 - v1);
    Rdr_PrimAddSprite(RDR_PRIMBUF_SPRITE, &prim, vert);

    gMenuFnt.scr_xpos += (s32) (pFnt_chr->wd * gMenuFnt.scale_x) + gMenuFnt.x_space;
}
