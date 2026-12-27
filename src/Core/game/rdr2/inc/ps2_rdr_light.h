// ps2_rdr_light.h -- sets up a light

#ifndef PS2_RDR_LIGHT_H
#define PS2_RDR_LIGHT_H

#include "Core/game/maths/inc/ps2_vecmat.h"

/*
================
Rdr_LightSetColour
================
*/
static inline void Rdr_LightSetColour(sRdrLight *pLight, sRdrRGBA *pClr) // our name
{
    pLight->clr.a = (f32) pClr->a;
    pLight->clr.r = (f32) pClr->r;
    pLight->clr.g = (f32) pClr->g;
    pLight->clr.b = (f32) pClr->b;
}

/*
================
Rdr_LightSetRange
================
*/
static inline void Rdr_LightSetRange(sRdrLight *pLight, f32 range) // our name
{
    pLight->range = range;
}

/*
================
Rdr_SetNumActiveLights

How many lights the next objects are lit by
================
*/
static inline void Rdr_SetNumActiveLights(u32 numActiveLights) // our name
{
    gpRdrLighting->numActiveLights = numActiveLights;
}

/*
================
Rdr_LightSetPos
================
*/
static inline void Rdr_LightSetPos(sRdrLight *pLight, sVec3 *pPos) // our name
{
    pLight->worldPos = *pPos;
}

#endif
