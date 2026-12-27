// ps2_fadescr.c -- fading the whole screen out and in. Only the two ends work: nothing changes gScreenFade in between

#include "common.h"
#include "Core/game/maths/inc/ps2_vecmat.h"

u32 gScreenFade = 255;

/*
================
Screen_SetAlphaFadeOut

The screen goes dark at once
================
*/
void Screen_SetAlphaFadeOut(void)
{
    gScreenFade = 0;
}

/*
================
Screen_UpdateAlphaFadeOut

Does nothing yet: it was to darken the screen step by step
================
*/
void Screen_UpdateAlphaFadeOut(u8 incSpeed)
{
}

/*
================
Screen_SetAlphaFadeIn

The screen can be seen again at once
================
*/
void Screen_SetAlphaFadeIn(void)
{
    gScreenFade = 255;
}

/*
================
Screen_UpdateAlphaFadeIn

Does nothing yet, like Screen_UpdateAlphaFadeOut
================
*/
void Screen_UpdateAlphaFadeIn(u8 incSpeed)
{
}
