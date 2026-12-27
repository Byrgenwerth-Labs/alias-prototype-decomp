// sfx.c -- starts, moves and draws all special effects: coronas, hair, fire and debris

#include "common.h"
#include "Core/game/maths/inc/ps2_vecmat.h"

/*
================
Sfx_Init
================
*/
void Sfx_Init(void)
{
    Sfx_CoronasInit();
    Sfx_HairInit();
    Sfx_FireInit(600);
    Sfx_DebrisInit();
}

/*
================
Sfx_Cleanup
================
*/
void Sfx_Cleanup(void)
{
    Sfx_HairCleanup();
    Sfx_FireCleanup();
    Sfx_CoronasCleanup();
    Sfx_DebrisCleanup();
}

/*
================
Sfx_Update

Once for every picture
================
*/
void Sfx_Update(void)
{
    Sfx_HairUpdate();
    Sfx_FireUpdate();
    Sfx_DebrisUpdate();
    Sfx_CoronasUpdate();
}

/*
================
Sfx_Render
================
*/
void Sfx_Render(void)
{
    Sfx_HairRender();
    Sfx_FireRender();
    Sfx_DebrisRender();
    Sfx_CoronasRender();
}
