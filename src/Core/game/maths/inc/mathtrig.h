// mathtrig.h -- sine, cosine, tangent and their inverses, for angles of 65536 units a turn

#ifndef MATHTRIG_H
#define MATHTRIG_H

// An angle has 65536 units for the full circle. All names are ours. The original has two factors for degrees: with the one of 65535 units, which is
// meant to stay below the full circle, 45 degrees are 8191, with the other one 8192
#define RAD2ANGLE(rad) ((tAngle) ((rad) * 10430.378f))
#define DEG2ANGLE_65535(deg) ((tAngle) ((deg) * (65535.0f / 360.0f)))    // our name
#define DEG2ANGLE_65536(deg) ((tAngle) ((deg) * (65536.0f / 360.0f)))    // our name

/*
================
Math_Sin
================
*/
static inline float Math_Sin(tAngle ang)
{
    return gaSinTab[ang];
}

/*
================
Math_Cos

The sine of a quarter of a turn more
================
*/
static inline float Math_Cos(tAngle ang)
{
    return gaSinTab[(tAngle) (ang + 0x4000)];
}

/*
================
Math_Tan
================
*/
static inline float Math_Tan(tAngle ang) // our name
{
    return Math_Sin(ang) / Math_Cos(ang);
}

/*
================
Math_ArcCos

The table has the angles for 0 to 1. For a negative number it is half a turn less that angle
================
*/
static inline tAngle Math_ArcCos(f32 i) // our name
{
    if (i < 0.0f) {
        return 0x8000 - gaArcCosTab[(int) (-i * 65535.0f)];
    }

    return gaArcCosTab[(int) (i * 65535.0f)];
}

/*
================
Math_ArcTan
================
*/
static inline tAngle Math_ArcTan(float i)
{
    return RAD2ANGLE(atanf(i));
}

/*
================
Math_ArcTan2
================
*/
static inline tAngle Math_ArcTan2(float y, float x) // our name
{
    return RAD2ANGLE(atan2f(y, x));
}

#endif
