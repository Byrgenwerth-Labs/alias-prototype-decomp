// maths.h -- float functions

#ifndef MATHS_H
#define MATHS_H

/*
================
Math_FToLRound

A float as a whole number, rounded to the nearest
================
*/
static inline u32 Math_FToLRound(f32 f) // our name
{
    return (unsigned int) (f + 0.5f);
}

/*
================
Math_FToLTrunc

A float as a whole number, without its fraction
================
*/
static inline u32 Math_FToLTrunc(float f)
{
    return (unsigned int) f;
}

/*
================
Math_Fabs
================
*/
static inline f32 Math_Fabs(float param)
{
    return fabs(param);
}

/*
================
Math_Sqrt

The square root, worked out by vector unit 0
================
*/
static inline f32 Math_Sqrt(float f)
{
    f32 ret;

    __asm__ __volatile__(
        "qmtc2    %1, vf11\n"
        "vsqrt    Q, vf11x\n"
        "vwaitq\n"
        "vaddq.x  vf10, vf0, Q\n"
        "qmfc2    %0, vf10\n"
        : "=&r"(ret) : "r"(f) : "$7");

    return ret;
}

/*
================
Math_SqrtAcc

Another square root, for Qtn_FromMat. It works like Math_Sqrt, but the compiler has to leave register 7 alone
================
*/
static inline f32 Math_SqrtAcc(float f) // our name
{
    f32 ret;

    __asm__ __volatile__(
        "qmtc2    %1, vf11\n"
        "vsqrt    Q, vf11x\n"
        "vwaitq\n"
        "vaddq.x  vf10, vf0, Q\n"
        "qmfc2    %0, vf10\n"
        : "=&r"(ret) : "r"(f) : "$7");

    return ret;
}

/*
================
Math_Inv
================
*/
static inline f32 Math_Inv(f32 f)
{
    return 1.0f / f;
}

/*
================
Math_Sqr
================
*/
static inline f32 Math_Sqr(float f)
{
    return f * f;
}

#endif
