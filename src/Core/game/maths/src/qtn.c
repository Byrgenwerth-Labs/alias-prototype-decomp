// qtn.c -- the unit quaternion, and comparing floats

#include "common.h"
#include "Core/game/maths/inc/ps2_vecmat.h"

sQtn gIdentityQtn = { 1.0f, 0.0f, 0.0f, 0.0f };
int gaQtnNxt[3] = { 1, 2, 0 };

/*
================
FEQ

Whether two floats are equal but for a small rest
================
*/
int FEQ(f32 a, f32 b)
{
    int equal = fabs(a - b) < 0.000797f;    // our name

    return equal;
}

/*
================
FNEQ
================
*/
int FNEQ(f32 a, f32 b)
{
    return !FEQ(a, b);
}
