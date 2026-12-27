// menu_draw.c -- draws the parts of the menus: frames, bars, sliders, buttons and the marked option

#include "common.h"
#include "Core/game/maths/inc/ps2_vecmat.h"
#include "Core/game/rdr2/inc/ps2_rdr_primbuffers.h"

s32 gDrawBk = 1;
sRdrPrimBufEntry gPrim;
sRdrPBVFSprite gaSpriteVert[4];

/*
================
Menu_DrawLine

A filled rectangle in one colour. rgb has red in its highest byte, then green and blue; the lowest one is not used. trnsl is 0 for invisible and 1 for
solid
================
*/
void Menu_DrawLine(s32 sx, s32 sy, s32 wd, s32 ht, u32 rgb, f32 trnsl)
{
    if (wd > 0 && ht > 0) {
        Rdr_PrimInitSpriteOrtho(&gPrim);
        Rdr_PrimSetSpriteColour(gaSpriteVert, rgb >> 24, (rgb >> 16) & 0xFF, (rgb >> 8) & 0xFF, trnsl * 255.0f);
        gPrim.prim.pTexObj[0] = gpWhiteTexture;
        gPrim.basicPrimType = RDR_BASICPRIMSHADER_ALPHABLEND_NOZ;
        Rdr_PrimSetSpritePos(gaSpriteVert, sx, sy, wd, ht);
        Rdr_PrimSetSpriteUV(gaSpriteVert, 0.0f, 0.0f, 1.0f, 1.0f);
        Rdr_PrimAddSprite(RDR_PRIMBUF_SPRITE, &gPrim, gaSpriteVert);
    }
}

/*
================
Menu_DrawBar

A bar with a black edge that is filled up to percent, with a black line where it ends. What is empty has a dark shade of the same colour
================
*/
void Menu_DrawBar(s32 sx, s32 sy, s32 wd, s32 ht, u32 rgb, s32 percent, f32 trnsl)
{
    float len = percent / 100.0f * (wd - 1.0f);

    Menu_DrawLine(sx, sy, wd, 1, 255, 1.0f);
    Menu_DrawLine(sx + wd, sy, 1, ht, 255, 1.0f);
    Menu_DrawLine(sx, sy + ht, wd, 1, 255, 1.0f);
    Menu_DrawLine(sx, sy, 1, ht, 255, 1.0f);

    Menu_DrawLine(sx + 1, sy + 1, wd - 2, ht - 2, rgb & 0x333333FF, trnsl);
    Menu_DrawLine(sx + 1, sy + 1, len, ht - 2, rgb, trnsl);
    Menu_DrawLine(sx + 1 + (s32) len, sy, 1, ht, 255, 1.0f);
}

/*
================
Menu_DrawFrame

The box that a page of the menu stands in, with its shadow. Each call also takes the menu one step further in fading in
================
*/
void Menu_DrawFrame(s32 sx, s32 sy, s32 ht, s32 wd)
{
    Rdr_PrimInitSpriteOrtho(&gPrim);
    Rdr_PrimSetSpriteColour(gaSpriteVert, 255, 255, 255, 63);
    Rdr_PrimSetSpriteUV(gaSpriteVert, 0.0f, 0.0f, 1.0f, 1.0f);
    gPrim.basicPrimType = RDR_BASICPRIMSHADER_ALPHABLEND_NOZ;

    // the shadow around the box
    gPrim.prim.pTexObj[0] = gMenuFrame.pShadTL;
    Rdr_PrimSetSpritePos(gaSpriteVert, sx - 16, sy - 16, gMenuFrame.pShadTL->wd, gMenuFrame.pShadTL->ht);
    Rdr_PrimAddSprite(RDR_PRIMBUF_SPRITE, &gPrim, gaSpriteVert);

    gPrim.prim.pTexObj[0] = gMenuFrame.pShadT;
    Rdr_PrimSetSpritePos(gaSpriteVert, sx, sy - 16, wd, gMenuFrame.pShadT->ht);
    Rdr_PrimAddSprite(RDR_PRIMBUF_SPRITE, &gPrim, gaSpriteVert);

    gPrim.prim.pTexObj[0] = gMenuFrame.pShadTR;
    Rdr_PrimSetSpritePos(gaSpriteVert, sx + wd, sy - 16, gMenuFrame.pShadTR->wd, gMenuFrame.pShadTR->ht);
    Rdr_PrimAddSprite(RDR_PRIMBUF_SPRITE, &gPrim, gaSpriteVert);

    gPrim.prim.pTexObj[0] = gMenuFrame.pShadR;
    Rdr_PrimSetSpritePos(gaSpriteVert, sx + wd, sy, gMenuFrame.pShadR->wd, ht);
    Rdr_PrimAddSprite(RDR_PRIMBUF_SPRITE, &gPrim, gaSpriteVert);

    gPrim.prim.pTexObj[0] = gMenuFrame.pShadBR;
    Rdr_PrimSetSpritePos(gaSpriteVert, sx + wd, sy + ht, gMenuFrame.pShadBR->wd, gMenuFrame.pShadBR->ht);
    Rdr_PrimAddSprite(RDR_PRIMBUF_SPRITE, &gPrim, gaSpriteVert);

    gPrim.prim.pTexObj[0] = gMenuFrame.pShadB;
    Rdr_PrimSetSpritePos(gaSpriteVert, sx, sy + ht, wd, gMenuFrame.pShadB->ht);
    Rdr_PrimAddSprite(RDR_PRIMBUF_SPRITE, &gPrim, gaSpriteVert);

    gPrim.prim.pTexObj[0] = gMenuFrame.pShadBL;
    Rdr_PrimSetSpritePos(gaSpriteVert, sx - 16, sy + ht, gMenuFrame.pShadBL->wd, gMenuFrame.pShadBL->ht);
    Rdr_PrimAddSprite(RDR_PRIMBUF_SPRITE, &gPrim, gaSpriteVert);

    gPrim.prim.pTexObj[0] = gMenuFrame.pShadL;
    Rdr_PrimSetSpritePos(gaSpriteVert, sx - 16, sy, gMenuFrame.pShadL->wd, ht);
    Rdr_PrimAddSprite(RDR_PRIMBUF_SPRITE, &gPrim, gaSpriteVert);

    // what fills it
    Rdr_PrimSetSpriteColour(gaSpriteVert, 255, 255, 255, gDrawBk == 1 ? gMenu.fadeState : 178);
    gPrim.prim.pTexObj[0] = gMenuFrame.pBlackFill;
    Rdr_PrimSetSpritePos(gaSpriteVert, sx, sy + ht - 48, wd, gMenuFrame.pBlackFill->ht * 2);
    Rdr_PrimAddSprite(RDR_PRIMBUF_SPRITE, &gPrim, gaSpriteVert);

    gPrim.prim.pTexObj[0] = gDrawBk == 1 ? gMenuFrame.pMainFill : gMenuFrame.pBlackFill;
    Rdr_PrimSetSpritePos(gaSpriteVert, sx, sy + 48, wd, ht - 96);
    Rdr_PrimAddSprite(RDR_PRIMBUF_SPRITE, &gPrim, gaSpriteVert);

    // and its edge
    gPrim.prim.pTexObj[0] = gMenuFrame.pTL;
    Rdr_PrimSetSpritePos(gaSpriteVert, sx, sy, gMenuFrame.pTL->wd, gMenuFrame.pTL->ht);
    Rdr_PrimAddSprite(RDR_PRIMBUF_SPRITE, &gPrim, gaSpriteVert);

    gPrim.prim.pTexObj[0] = gMenuFrame.pT;
    Rdr_PrimSetSpritePos(gaSpriteVert, sx + 16, sy, wd - 32, gMenuFrame.pT->ht);
    Rdr_PrimAddSprite(RDR_PRIMBUF_SPRITE, &gPrim, gaSpriteVert);

    gPrim.prim.pTexObj[0] = gMenuFrame.pTRow2;
    Rdr_PrimSetSpritePos(gaSpriteVert, sx, sy + 16, wd, gMenuFrame.pTRow2->ht);
    Rdr_PrimAddSprite(RDR_PRIMBUF_SPRITE, &gPrim, gaSpriteVert);

    gPrim.prim.pTexObj[0] = gMenuFrame.pTRow3;
    Rdr_PrimSetSpritePos(gaSpriteVert, sx, sy + 32, wd, gMenuFrame.pTRow3->ht);
    Rdr_PrimAddSprite(RDR_PRIMBUF_SPRITE, &gPrim, gaSpriteVert);

    gPrim.prim.pTexObj[0] = gMenuFrame.pTR;
    Rdr_PrimSetSpritePos(gaSpriteVert, sx + wd - 16, sy, gMenuFrame.pTR->wd, gMenuFrame.pTR->ht);
    Rdr_PrimAddSprite(RDR_PRIMBUF_SPRITE, &gPrim, gaSpriteVert);

    gPrim.prim.pTexObj[0] = gMenuFrame.pR;
    Rdr_PrimSetSpritePos(gaSpriteVert, sx + wd - 16, sy + 48, gMenuFrame.pR->wd, ht - 64);
    Rdr_PrimAddSprite(RDR_PRIMBUF_SPRITE, &gPrim, gaSpriteVert);

    gPrim.prim.pTexObj[0] = gMenuFrame.pBR;
    Rdr_PrimSetSpritePos(gaSpriteVert, sx + wd - 16, sy + ht - 16, gMenuFrame.pBR->wd, gMenuFrame.pBR->ht);
    Rdr_PrimAddSprite(RDR_PRIMBUF_SPRITE, &gPrim, gaSpriteVert);

    gPrim.prim.pTexObj[0] = gMenuFrame.pB;
    Rdr_PrimSetSpritePos(gaSpriteVert, sx + 16, sy + ht - 16, wd - 32, gMenuFrame.pB->ht);
    Rdr_PrimAddSprite(RDR_PRIMBUF_SPRITE, &gPrim, gaSpriteVert);

    gPrim.prim.pTexObj[0] = gMenuFrame.pBL;
    Rdr_PrimSetSpritePos(gaSpriteVert, sx, sy + ht - 16, gMenuFrame.pBL->wd, gMenuFrame.pBL->ht);
    Rdr_PrimAddSprite(RDR_PRIMBUF_SPRITE, &gPrim, gaSpriteVert);

    gPrim.prim.pTexObj[0] = gMenuFrame.pL;
    Rdr_PrimSetSpritePos(gaSpriteVert, sx, sy + 48, gMenuFrame.pL->wd, ht - 64);
    Rdr_PrimAddSprite(RDR_PRIMBUF_SPRITE, &gPrim, gaSpriteVert);

    if (gMenu.fadeState < 255) {
        if (gMenu.fadeState < 239) {
            gMenu.fadeState += 16;
        } else {
            gMenu.fadeState = 255;
        }
    }
}

/*
================
Menu_DrawHighlighter

The dark red bar behind the option that is chosen
================
*/
void Menu_DrawHighlighter(s32 sx, s32 sy, s32 width)
{
    Rdr_PrimInitSpriteOrtho(&gPrim);
    Rdr_PrimSetSpriteColour(gaSpriteVert, 78, 0, 0, gDrawBk == 1 ? gMenu.fadeState : 178);
    gPrim.prim.pTexObj[0] = gpWhiteTexture;
    gPrim.basicPrimType = RDR_BASICPRIMSHADER_ALPHABLEND_NOZ;
    Rdr_PrimSetSpritePos(gaSpriteVert, sx, sy, width, gMenuFnt.fnt_Ht);
    Rdr_PrimSetSpriteUV(gaSpriteVert, 0.0f, 0.0f, 1.0f, 1.0f);
    Rdr_PrimAddSprite(RDR_PRIMBUF_SPRITE, &gPrim, gaSpriteVert);
}

/*
================
Menu_DrawAcclaimLogo

Acclaim's logo in the lower right corner of the screen
================
*/
void Menu_DrawAcclaimLogo(void)
{
    Rdr_PrimInitSpritePersp(&gPrim);
    Rdr_PrimSetSpriteColour(gaSpriteVert, 255, 255, 255, 255);
    gPrim.prim.pTexObj[0] = gMenuFrame.pAcclaimLogo;
    gPrim.basicPrimType = RDR_BASICPRIMSHADER_ALPHABLEND_NOZ;
    Rdr_PrimSetSpritePos(gaSpriteVert, 500.0f, 390.0f, gMenuFrame.pAcclaimLogo->wd, gMenuFrame.pAcclaimLogo->ht);
    Rdr_PrimSetSpriteUV(gaSpriteVert, 0.0f, 0.0f, 1.0f, 1.0f);
    Rdr_PrimAddSprite(RDR_PRIMBUF_SPRITE, &gPrim, gaSpriteVert);
}

/*
================
Menu_DrawDocumentSlider

The black bar that the marker of a document stands on. It lies on its side if xDirection is TRUE
================
*/
void Menu_DrawDocumentSlider(s32 sx, s32 sy, s32 len, s32 xDirection)
{
    Rdr_PrimInitSpriteOrtho(&gPrim);
    Rdr_PrimSetSpriteColour(gaSpriteVert, 0, 0, 0, 255);
    gPrim.prim.pTexObj[0] = gpWhiteTexture;
    gPrim.basicPrimType = RDR_BASICPRIMSHADER_ALPHABLEND_NOZ;

    if (xDirection) {
        Rdr_PrimSetSpritePos(gaSpriteVert, sx, sy, len, 8.0f);
    } else {
        Rdr_PrimSetSpritePos(gaSpriteVert, sx, sy, 8.0f, len);
    }

    Rdr_PrimSetSpriteUV(gaSpriteVert, 0.0f, 0.0f, 1.0f, 1.0f);
    Rdr_PrimAddSprite(RDR_PRIMBUF_SPRITE, &gPrim, gaSpriteVert);
}

/*
================
Menu_DrawButton

The picture of a button of the controller, for the line that says what each one does
================
*/
void Menu_DrawButton(s32 sx, s32 sy, eHowToButtons button, s32 isGhost)
{
    Rdr_PrimInitSpriteOrtho(&gPrim);
    Rdr_PrimSetSpriteColour(gaSpriteVert, 255, 255, 255, isGhost == TRUE ? gMenu.fadeState : 178);
    gPrim.basicPrimType = RDR_BASICPRIMSHADER_ALPHABLEND_NOZ;
    Rdr_PrimSetSpriteUV(gaSpriteVert, 0.0f, 0.0f, 1.0f, 1.0f);

    switch (button) {
    case UP_BUTTON:
        gPrim.prim.pTexObj[0] = gMenuFrame.arrowUp;
        break;
    case DN_BUTTON:
        gPrim.prim.pTexObj[0] = gMenuFrame.arrowDown;
        break;
    case L_BUTTON:
        gPrim.prim.pTexObj[0] = gMenuFrame.arrowLeft;
        break;
    case R_BUTTON:
        gPrim.prim.pTexObj[0] = gMenuFrame.arrowRight;
        break;
    case A_BUTTON:
        gPrim.prim.pTexObj[0] = gMenuFrame.buttonA;
        break;
    case B_BUTTON:
        gPrim.prim.pTexObj[0] = gMenuFrame.buttonB;
        break;
    case C_BUTTON:
        gPrim.prim.pTexObj[0] = gMenuFrame.buttonC;
        break;
    case D_BUTTON:
        gPrim.prim.pTexObj[0] = gMenuFrame.buttonD;
        break;
    case SCROLL_UP:
        gPrim.prim.pTexObj[0] = gMenuFrame.pScrollUp;
        break;
    case SCROLL_DOWN:
        gPrim.prim.pTexObj[0] = gMenuFrame.pScrollDown;
        break;
    }

    Rdr_PrimSetSpritePos(gaSpriteVert, sx, sy, gPrim.prim.pTexObj[0]->wd, gPrim.prim.pTexObj[0]->ht);
    Rdr_PrimAddSprite(RDR_PRIMBUF_SPRITE, &gPrim, gaSpriteVert);
}

/*
================
Menu_DrawMessageArea
================
*/
void Menu_DrawMessageArea(s32 xpos, s32 ypos, s32 ht, s32 wd)
{
    Rdr_PrimInitSpriteOrtho(&gPrim);
    Rdr_PrimSetSpriteColour(gaSpriteVert, 255, 255, 255, 255);
    gPrim.prim.pTexObj[0] = gMenuFrame.pMessageFill;
    gPrim.basicPrimType = RDR_BASICPRIMSHADER_ALPHABLEND_NOZ;
    Rdr_PrimSetSpritePos(gaSpriteVert, xpos, ypos, wd, ht);
    Rdr_PrimSetSpriteUV(gaSpriteVert, 0.0f, 0.0f, 1.0f, 1.0f);
    Rdr_PrimAddSprite(RDR_PRIMBUF_SPRITE, &gPrim, gaSpriteVert);
}

/*
================
Menu_DrawBorder

A thin frame without anything in it. The picture of one corner serves for all four, turned over
================
*/
void Menu_DrawBorder(s32 sx, s32 sy, s32 ht, s32 wd, f32 trans)
{
    Rdr_PrimInitSpriteOrtho(&gPrim);
    Rdr_PrimSetSpriteColour(gaSpriteVert, 255, 255, 255, trans * 255.0f);
    gPrim.prim.pTexObj[0] = gMenuFrame.pBL;
    gPrim.basicPrimType = RDR_BASICPRIMSHADER_ALPHABLEND_NOZ;
    Rdr_PrimSetSpriteUV(gaSpriteVert, 0.0f, 1.0f, 1.0f, -1.0f);
    Rdr_PrimSetSpritePos(gaSpriteVert, sx, sy, gMenuFrame.pBL->wd, gMenuFrame.pBL->ht);
    Rdr_PrimAddSprite(RDR_PRIMBUF_SPRITE, &gPrim, gaSpriteVert);

    Rdr_PrimSetSpritePos(gaSpriteVert, sx + wd - 16, sy, gMenuFrame.pBL->wd, gMenuFrame.pBL->ht);
    Rdr_PrimSetSpriteUV(gaSpriteVert, 1.0f, 1.0f, -1.0f, -1.0f);
    Rdr_PrimAddSprite(RDR_PRIMBUF_SPRITE, &gPrim, gaSpriteVert);

    Rdr_PrimSetSpritePos(gaSpriteVert, sx, sy + ht - 16, gMenuFrame.pBL->wd, gMenuFrame.pBL->ht);
    Rdr_PrimSetSpriteUV(gaSpriteVert, 0.0f, 1.0f, 1.0f, -1.0f);
    Rdr_PrimAddSprite(RDR_PRIMBUF_SPRITE, &gPrim, gaSpriteVert);

    Rdr_PrimSetSpritePos(gaSpriteVert, sx + wd - 16, sy + ht - 16, gMenuFrame.pBL->wd, gMenuFrame.pBL->ht);
    Rdr_PrimSetSpriteUV(gaSpriteVert, 1.0f, 0.0f, -1.0f, 1.0f);
    Rdr_PrimAddSprite(RDR_PRIMBUF_SPRITE, &gPrim, gaSpriteVert);

    gPrim.prim.pTexObj[0] = gMenuFrame.pB;
    Rdr_PrimSetSpritePos(gaSpriteVert, sx + 16, sy + ht - 16, wd - 32, gMenuFrame.pB->ht);
    Rdr_PrimSetSpriteUV(gaSpriteVert, 0.0f, 0.0f, 1.0f, 1.0f);
    Rdr_PrimAddSprite(RDR_PRIMBUF_SPRITE, &gPrim, gaSpriteVert);

    Rdr_PrimSetSpritePos(gaSpriteVert, sx + 16, sy, wd - 32, gMenuFrame.pB->ht);
    Rdr_PrimSetSpriteUV(gaSpriteVert, 0.0f, 1.0f, 1.0f, 0.0f);
    Rdr_PrimAddSprite(RDR_PRIMBUF_SPRITE, &gPrim, gaSpriteVert);

    gPrim.prim.pTexObj[0] = gMenuFrame.pR;
    Rdr_PrimSetSpritePos(gaSpriteVert, sx + wd - 16, sy + 16, gMenuFrame.pR->wd, ht - 32);
    Rdr_PrimSetSpriteUV(gaSpriteVert, 0.0f, 0.0f, 1.0f, 1.0f);
    Rdr_PrimAddSprite(RDR_PRIMBUF_SPRITE, &gPrim, gaSpriteVert);

    gPrim.prim.pTexObj[0] = gMenuFrame.pL;
    Rdr_PrimSetSpritePos(gaSpriteVert, sx, sy + 16, gMenuFrame.pL->wd, ht - 32);
    Rdr_PrimSetSpriteUV(gaSpriteVert, 0.0f, 0.0f, 1.0f, 1.0f);
    Rdr_PrimAddSprite(RDR_PRIMBUF_SPRITE, &gPrim, gaSpriteVert);
}

/*
================
Menu_DrawFrameBk

Whether Menu_DrawFrame fills its box with the picture of the menu and lets it fade in, or with black that is half seen through
================
*/
void Menu_DrawFrameBk(u8 val)
{
    gDrawBk = val != 0;
}
