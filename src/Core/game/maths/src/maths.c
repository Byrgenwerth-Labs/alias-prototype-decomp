// maths.c -- starting the maths, and square roots without the unit for them

#include "common.h"
#include "Core/game/maths/inc/ps2_vecmat.h"

/*
================
Math_Init
================
*/
void Math_Init(void)
{
    Trig_Init();
}

/*
================
Math_Term
================
*/
void Math_Term(void)
{
    Trig_Term();
}

/*
================
Math_InitSqrtTable
================
*/
static void Math_InitSqrtTable(void)
{
}

/*
================
Math_InitInvSqrtTable
================
*/
static void Math_InitInvSqrtTable(void)
{
}

/*
================
Math_InitInvTable
================
*/
static void Math_InitInvTable(void)
{
}

/*
================
Math_SqrtNoTable

The square root of a number, put together from its exponent and its mantissa: half of the first, the root of the second. Nothing in this game calls
it
================
*/
float Math_SqrtNoTable(float f)
{
    s32 exp;
    s32 newexp;
    s32 mant;
    s32 newmant;
    float mant_f;
    float modret_f;
    s32 i;

    i = *(s32 *) &f;

    mant = (i >> 8) & 0x7FFF;
    exp = (i >> 23) & 0xFF;

    // the mantissa without its lowest bits, from 1 up to 2
    mant_f = 1.0f + mant / 32768.0f;
    mant_f = sqrt(mant_f);

    exp -= 127;

    if (exp >= 0) {
        newexp = exp >> 1;
    } else {
        newexp = -exp;
        newexp++;
        newexp >>= 1;
        newexp = -newexp;
    }

    if (exp & 1) {
        mant_f *= (float) sqrt(2.0);
    }
    newexp += 127;

    mant_f -= 1.0f;
    mant_f *= 8388608.0f;
    newmant = mant_f;

    *(s32 *) &modret_f = newmant | (newexp << 23);

    return modret_f;
}

/*
================
Math_InvSqrtNoTable

One divided by the square root of a number, in the same way. Nothing in this game calls it
================
*/
float Math_InvSqrtNoTable(float f)
{
    s32 exp;
    s32 newexp;
    s32 mant;
    s32 newmant;
    float mant_f;
    float modret_f;
    s32 i;

    i = *(s32 *) &f;

    mant = (i >> 8) & 0x7FFF;
    exp = (i >> 23) & 0xFF;

    mant_f = 1.0f + mant / 32768.0f;
    mant_f = 1.0f / (float) sqrt(mant_f);

    exp = 127 - exp;

    if (exp >= 0) {
        newexp = exp >> 1;
    } else {
        newexp = -exp;
        newexp++;
        newexp >>= 1;
        newexp = -newexp;
    }

    if (exp & 1) {
        mant_f *= (float) sqrt(2.0);
    }

    // the mantissa of a float is 1 or more
    if (mant_f < 1.0f) {
        mant_f *= 2.0f;
        newexp--;
    }

    newexp += 127;

    mant_f -= 1.0f;
    mant_f *= 32768.0f;
    newmant = mant_f;

    *(s32 *) &modret_f = (newmant << 8) | (newexp << 23);

    return modret_f;
}
