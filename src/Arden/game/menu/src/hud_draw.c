// hud_draw.c -- draws the parts of the display during the game: the bars for health and stamina, what the player carries, and the logo at the start

#include "common.h"
#include "Core/game/maths/inc/ps2_vecmat.h"
#include "Core/game/rdr2/inc/ps2_rdr_primbuffers.h"

sHud_Graphics gHudGraphics;

/*
================
HudDraw_Init

Loads all pictures of the display
================
*/
void HudDraw_Init(void)
{
    gHudGraphics.pRadar = Res_Load("radar.tex", NULL, "sRdrTexture");
    Rdr_TextureConstruct(gHudGraphics.pRadar);
    gHudGraphics.pRadarBlip = Res_Load("enemie.tex", NULL, "sRdrTexture");
    Rdr_TextureConstruct(gHudGraphics.pRadarBlip);
    gHudGraphics.pWarning = Res_Load("icons.tex", NULL, "sRdrTexture");
    Rdr_TextureConstruct(gHudGraphics.pWarning);
    gHudGraphics.pMessageBar = Res_Load("scriptbar.tex", NULL, "sRdrTexture");
    Rdr_TextureConstruct(gHudGraphics.pMessageBar);
    gHudGraphics.pPowerBar = Res_Load("powerbar1.tex", NULL, "sRdrTexture");
    Rdr_TextureConstruct(gHudGraphics.pPowerBar);
    gHudGraphics.pHealthBar = Res_Load("powerbar_health.tex", NULL, "sRdrTexture");
    Rdr_TextureConstruct(gHudGraphics.pHealthBar);
    gHudGraphics.pStaminaBar = Res_Load("powerbar_stamina.tex", NULL, "sRdrTexture");
    Rdr_TextureConstruct(gHudGraphics.pStaminaBar);
    gHudGraphics.pInvBar = Res_Load("invbar.tex", NULL, "sRdrTexture");
    Rdr_TextureConstruct(gHudGraphics.pInvBar);
    gHudGraphics.pInv_Explosive = Res_Load("inv_explosives.tex", NULL, "sRdrTexture");
    Rdr_TextureConstruct(gHudGraphics.pInv_Explosive);
    gHudGraphics.pInv_Key = Res_Load("inv_key.tex", NULL, "sRdrTexture");
    Rdr_TextureConstruct(gHudGraphics.pInv_Key);
    gHudGraphics.pFadeInLogo = Res_Load("FadeInAliasLogo.tex", NULL, "sRdrTexture");
    Rdr_TextureConstruct(gHudGraphics.pFadeInLogo);
    gHudGraphics.pFadeInLogoS = Res_Load("FadeInSLogo.tex", NULL, "sRdrTexture");
    Rdr_TextureConstruct(gHudGraphics.pFadeInLogoS);
}

/*
================
Hud_DrawRadarFrame

Draws nothing in this version
================
*/
void Hud_DrawRadarFrame(s32 sx, s32 sy)
{
}

/*
================
Hud_DrawRadarBlip

Draws nothing in this version
================
*/
void Hud_DrawRadarBlip(s32 sx, s32 sy)
{
}

/*
================
Hud_DrawWarningIcons

Draws nothing in this version
================
*/
void Hud_DrawWarningIcons(s32 sx, s32 sy)
{
}

/*
================
Hud_DrawLine

A filled rectangle in one colour. rgb has red in its highest byte, then green and blue; the lowest one is not used. trnsl is 0 for invisible and 1 for
solid
================
*/
void Hud_DrawLine(s32 sx, s32 sy, s32 wd, s32 ht, u32 rgb, f32 trnsl)
{
    if (wd > 0 && ht > 0) {
        Rdr_PrimInitSpriteOrtho(&gPrim);
        Rdr_PrimSetSpriteColour(gaSpriteVert, rgb >> 24, (rgb >> 16) & 0xFF, (rgb >> 8) & 0xFF, trnsl * 255.0f);
        gPrim.prim.pTexObj[0] = gpWhiteTexture;
        gPrim.basicPrimType = RDR_BASICPRIMSHADER_OPAQUE;

        Rdr_PrimSetSpritePos(gaSpriteVert, sx, sy, wd, ht);
        Rdr_PrimSetSpriteUV(gaSpriteVert, 0.0f, 0.0f, 1.0f, 1.0f);
        Rdr_PrimAddSprite(RDR_PRIMBUF_SPRITE, &gPrim, gaSpriteVert);
    }
}

/*
================
Hud_DrawInvKey

The key among the things that the player carries
================
*/
void Hud_DrawInvKey(s32 sx, s32 sy)
{
    Rdr_PrimInitSpriteOrtho(&gPrim);
    Rdr_PrimSetSpriteColour(gaSpriteVert, 255, 255, 255, 207);
    gPrim.prim.pTexObj[0] = gHudGraphics.pInv_Key;
    gPrim.basicPrimType = RDR_BASICPRIMSHADER_ALPHABLEND_NOZ;

    Rdr_PrimSetSpritePos(gaSpriteVert, sx, sy, gHudGraphics.pInv_Key->wd, gHudGraphics.pInv_Key->ht);
    Rdr_PrimSetSpriteUV(gaSpriteVert, 0.0f, 0.0f, 1.0f, 1.0f);
    Rdr_PrimAddSprite(RDR_PRIMBUF_SPRITE, &gPrim, gaSpriteVert);
}

/*
================
Hud_DrawInvExplosive

The explosives among the things that the player carries
================
*/
void Hud_DrawInvExplosive(s32 sx, s32 sy)
{
    Rdr_PrimInitSpriteOrtho(&gPrim);
    Rdr_PrimSetSpriteColour(gaSpriteVert, 255, 255, 255, 207);
    gPrim.prim.pTexObj[0] = gHudGraphics.pInv_Explosive;
    gPrim.basicPrimType = RDR_BASICPRIMSHADER_ALPHABLEND_NOZ;

    Rdr_PrimSetSpritePos(gaSpriteVert, sx, sy, gHudGraphics.pInv_Explosive->wd, gHudGraphics.pInv_Explosive->ht);
    Rdr_PrimSetSpriteUV(gaSpriteVert, 0.0f, 0.0f, 1.0f, 1.0f);
    Rdr_PrimAddSprite(RDR_PRIMBUF_SPRITE, &gPrim, gaSpriteVert);
}

/*
================
Hud_DrawInvBar

The bar that the things the player carries lie on
================
*/
void Hud_DrawInvBar(s32 sx, s32 sy)
{
    Rdr_PrimInitSpriteOrtho(&gPrim);
    Rdr_PrimSetSpriteColour(gaSpriteVert, 255, 255, 255, 127);
    gPrim.prim.pTexObj[0] = gHudGraphics.pInvBar;
    gPrim.basicPrimType = RDR_BASICPRIMSHADER_ALPHABLEND_NOZ;

    Rdr_PrimSetSpritePos(gaSpriteVert, sx, sy, gHudGraphics.pInvBar->wd, gHudGraphics.pInvBar->ht);
    Rdr_PrimSetSpriteUV(gaSpriteVert, 0.0f, 0.0f, 1.0f, 1.0f);
    Rdr_PrimAddSprite(RDR_PRIMBUF_SPRITE, &gPrim, gaSpriteVert);
}

/*
================
Hud_DrawFadeInAliasLogo

The game's logo at the start, enlarged zoom times
================
*/
void Hud_DrawFadeInAliasLogo(s32 sx, s32 sy, f32 zoom)
{
    Rdr_PrimInitSpriteOrtho(&gPrim);
    Rdr_PrimSetSpriteColour(gaSpriteVert, 255, 255, 255, 255);
    gPrim.prim.pTexObj[0] = gHudGraphics.pFadeInLogo;
    gPrim.basicPrimType = RDR_BASICPRIMSHADER_ALPHABLEND_NOZ;

    Rdr_PrimSetSpritePos(gaSpriteVert, sx, sy, gHudGraphics.pFadeInLogo->wd * zoom, gHudGraphics.pFadeInLogo->ht * zoom);
    Rdr_PrimSetSpriteUV(gaSpriteVert, 0.0f, 0.0f, 1.0f, 1.0f);
    Rdr_PrimAddSprite(RDR_PRIMBUF_SPRITE, &gPrim, gaSpriteVert);
}

/*
================
Hud_DrawFadeInSLogo

The letter S of the logo, which fades out by itself while the rest flies past
================
*/
void Hud_DrawFadeInSLogo(s32 sx, s32 sy, f32 zoom, u8 alpha)
{
    Rdr_PrimInitSpriteOrtho(&gPrim);
    Rdr_PrimSetSpriteColour(gaSpriteVert, 255, 255, 255, alpha);
    gPrim.prim.pTexObj[0] = gHudGraphics.pFadeInLogoS;
    gPrim.basicPrimType = RDR_BASICPRIMSHADER_ALPHABLEND_NOZ;

    Rdr_PrimSetSpritePos(gaSpriteVert, sx, sy, gHudGraphics.pFadeInLogoS->wd * zoom, gHudGraphics.pFadeInLogoS->ht * zoom);
    Rdr_PrimSetSpriteUV(gaSpriteVert, 0.0f, 0.0f, 1.0f, 1.0f);
    Rdr_PrimAddSprite(RDR_PRIMBUF_SPRITE, &gPrim, gaSpriteVert);
}

/*
================
Hud_DrawPowerBar

The frame around the bars for health and stamina
================
*/
void Hud_DrawPowerBar(s32 sx, s32 sy)
{
    Rdr_PrimInitSpriteOrtho(&gPrim);
    Rdr_PrimSetSpriteColour(gaSpriteVert, 255, 255, 255, 127);
    gPrim.prim.pTexObj[0] = gHudGraphics.pPowerBar;
    gPrim.basicPrimType = RDR_BASICPRIMSHADER_ALPHABLEND_NOZ;

    Rdr_PrimSetSpritePos(gaSpriteVert, sx, sy, gHudGraphics.pPowerBar->wd, gHudGraphics.pPowerBar->ht);
    Rdr_PrimSetSpriteUV(gaSpriteVert, 0.0f, 0.0f, 1.0f, 1.0f);
    Rdr_PrimAddSprite(RDR_PRIMBUF_SPRITE, &gPrim, gaSpriteVert);
}

/*
================
Hud_DrawHealthBar

The whole bar in grey, and over it as much of it as is left. val is 0 for nothing and 1 for full health
================
*/
void Hud_DrawHealthBar(s32 sx, s32 sy, f32 val)
{
    Rdr_PrimInitSpriteOrtho(&gPrim);
    Rdr_PrimSetSpriteColour(gaSpriteVert, 127, 127, 127, 127);
    gPrim.prim.pTexObj[0] = gHudGraphics.pHealthBar;
    gPrim.basicPrimType = RDR_BASICPRIMSHADER_ALPHABLEND_NOZ;

    Rdr_PrimSetSpritePos(gaSpriteVert, sx, sy, gHudGraphics.pHealthBar->wd, gHudGraphics.pHealthBar->ht);
    Rdr_PrimSetSpriteUV(gaSpriteVert, 0.0f, 0.0f, 1.0f, 1.0f);
    Rdr_PrimAddSprite(RDR_PRIMBUF_SPRITE, &gPrim, gaSpriteVert);

    Rdr_PrimSetSpriteColour(gaSpriteVert, 255, 255, 255, 143);
    gPrim.prim.pTexObj[0] = gHudGraphics.pHealthBar;
    Rdr_PrimSetSpritePos(gaSpriteVert, sx, sy, (s32) (val * 136.0f) + 28, gHudGraphics.pHealthBar->ht);
    Rdr_PrimSetSpriteUV(gaSpriteVert, 0.0f, 0.0f, val * (136.0f / 256.0f) + 28.0f / 256.0f, 1.0f);
    Rdr_PrimAddSprite(RDR_PRIMBUF_SPRITE, &gPrim, gaSpriteVert);
}

/*
================
Hud_DrawStaminaBar

The same for stamina
================
*/
void Hud_DrawStaminaBar(s32 sx, s32 sy, f32 val)
{
    Rdr_PrimInitSpriteOrtho(&gPrim);
    Rdr_PrimSetSpriteColour(gaSpriteVert, 127, 127, 127, 127);
    gPrim.prim.pTexObj[0] = gHudGraphics.pStaminaBar;
    gPrim.basicPrimType = RDR_BASICPRIMSHADER_ALPHABLEND_NOZ;

    Rdr_PrimSetSpritePos(gaSpriteVert, sx, sy, gHudGraphics.pStaminaBar->wd, gHudGraphics.pStaminaBar->ht);
    Rdr_PrimSetSpriteUV(gaSpriteVert, 0.0f, 0.0f, 1.0f, 1.0f);
    Rdr_PrimAddSprite(RDR_PRIMBUF_SPRITE, &gPrim, gaSpriteVert);

    Rdr_PrimSetSpriteColour(gaSpriteVert, 255, 255, 255, 143);
    gPrim.prim.pTexObj[0] = gHudGraphics.pStaminaBar;
    Rdr_PrimSetSpritePos(gaSpriteVert, sx, sy, (s32) (val * 136.0f) + 28, gHudGraphics.pStaminaBar->ht);
    Rdr_PrimSetSpriteUV(gaSpriteVert, 0.0f, 0.0f, val * (136.0f / 256.0f) + 28.0f / 256.0f, 1.0f);
    Rdr_PrimAddSprite(RDR_PRIMBUF_SPRITE, &gPrim, gaSpriteVert);
}

/*
================
Hud_DrawMessageBar

Draws nothing in this version
================
*/
void Hud_DrawMessageBar(s32 sx, s32 sy, f32 trans)
{
}
