// hud.c -- the display during the game: health, stamina and what the player carries, and the logo that flies towards the player at the start

#include "common.h"
#include "Core/game/maths/inc/ps2_vecmat.h"

f32 gFadeBorder = 0.0f;
sHud gHud;

/*
================
Hud_Init
================
*/
void Hud_Init(void)
{
    memset(&gHud, 0, sizeof(gHud));
    HudDraw_Init();
    Hud_FadeInLogoInit();
}

/*
================
Hud_FadeInLogoInit

The logo stands still for 30 pictures before it starts to grow
================
*/
void Hud_FadeInLogoInit(void)
{
    gHud.bIsFadeIn = TRUE;
    gHud.fadeZoom = 1.0f;
    gHud.xpos = 285;
    gHud.ypos = 151;
    gHud.fadeSpeed = 0.0f;
    gHud.pause = 30;
    gHud.alpha = 255;
}

/*
================
Hud_FadeInUpdate

Draws the logo with black on all four sides of it, and lets it grow faster and faster. When its last letter, the S, has reached the left edge of the
screen, the rest is no longer drawn and the S fades out
================
*/
void Hud_FadeInUpdate(void)
{
    f32 logo_width = 256.0f;
    s32 xPos;
    s32 yPos;

    xPos = gHud.xpos + ((s32) logo_width - (s32) (gHud.fadeZoom * logo_width));
    yPos = gHud.ypos + (50 - (s32) (gHud.fadeZoom * 50.0f));
    xPos += (s32) (gHud.fadeZoom * 15.0f);

    if (xPos > -(s32) (gHud.fadeZoom * 191.0f)) {
        Hud_DrawFadeInAliasLogo(xPos, yPos, gHud.fadeZoom);
    } else if (gHud.alpha > 13) {
        gHud.alpha -= 13;
    } else {
        gHud.alpha = 0;
    }

    Hud_DrawFadeInSLogo(xPos + (s32) (gHud.fadeZoom * 191.0f), yPos, gHud.fadeZoom, gHud.alpha);

    if (yPos > 0) {
        Hud_DrawLine(0, 0, 640, yPos, 255, 1.0f);
    }
    if (448 - (yPos + (s32) (gHud.fadeZoom * 128.0f)) > 0) {
        Hud_DrawLine(0, yPos + (s32) (gHud.fadeZoom * 128.0f), 640, 448 - (yPos + (s32) (gHud.fadeZoom * 128.0f)), 255, 1.0f);
    }
    if (xPos > 0) {
        Hud_DrawLine(0, yPos, xPos, (s32) (gHud.fadeZoom * 128.0f), 255, 1.0f);
    }
    if (640 - (xPos + (s32) (gHud.fadeZoom * 256.0f)) > 0) {
        Hud_DrawLine(xPos + (s32) (gHud.fadeZoom * 256.0f), yPos, 640 - (xPos + (s32) (gHud.fadeZoom * 256.0f)),
                (s32) (gHud.fadeZoom * 128.0f), 255, 1.0f);
    }

    if (gHud.pause == 0) {
        gHud.fadeZoom += gHud.fadeSpeed;
        gHud.fadeSpeed += 0.009f;
    } else {
        gHud.pause--;
    }

    if (gHud.fadeZoom >= 28.0f) {
        gHud.bIsFadeIn = FALSE;
    }
}
