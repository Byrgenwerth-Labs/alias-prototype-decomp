// mathtrig.c -- the tables behind the sines and arc cosines of mathtrig.h

#include "common.h"
#include "Core/game/maths/inc/ps2_vecmat.h"

f32 gaSinTab[65536];
tAngle gaArcCosTab[65536];

/*
================
Trig_Init

Works out both tables: the sine of each angle, and the angles whose cosines are 0 to 1
================
*/
void Trig_Init(void)
{
    s32 lp;

    for (lp = 0; lp < 65536; lp++) {
        gaSinTab[lp] = sin(lp * (2.0 * M_PI / 65536.0));

        gaArcCosTab[lp] = acos(lp / 65535.0) * (65536.0 / (2.0 * M_PI));
    }
}

/*
================
Trig_Term
================
*/
void Trig_Term(void)
{
}
