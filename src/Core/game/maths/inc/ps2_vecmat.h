// ps2_vecmat.h -- vectors of 2, 3 and 4 floats, and matrices

#ifndef PS2_VECMAT_H
#define PS2_VECMAT_H

#include "Core/game/maths/inc/maths.h"
#include "Core/game/maths/inc/mathtrig.h"

/*
================
Vec3_Zero
================
*/
static inline void Vec3_Zero(sVec3 *pV)
{
    pV->x = 0.0f;
    pV->y = 0.0f;
    pV->z = 0.0f;
}

/*
================
Vec3_Set
================
*/
static inline void Vec3_Set(sVec3 *pV, float x, float y, float z)
{
    pV->x = x;
    pV->y = y;
    pV->z = z;
}

/*
================
Vec3_Copy
================
*/
static inline void Vec3_Copy(sVec3 *pDst, sVec3 *pSrc)
{
    *pDst = *pSrc;
}

/*
================
Vec3_Dot
================
*/
static inline f32 Vec3_Dot(sVec3 *pV1, sVec3 *pV2)
{
    return pV1->x * pV2->x + pV1->y * pV2->y + pV1->z * pV2->z;
}

/*
================
Vec3_Cross
================
*/
static inline void Vec3_Cross(sVec3 *pDst, sVec3 *pV1, sVec3 *pV2)
{
    pDst->x = pV1->z * pV2->y - pV1->y * pV2->z;
    pDst->y = pV1->x * pV2->z - pV1->z * pV2->x;
    pDst->z = pV1->y * pV2->x - pV1->x * pV2->y;
}

/*
================
Vec3_Add
================
*/
static inline void Vec3_Add(sVec3 *pDst, sVec3 *pV1, sVec3 *pV2)
{
    pDst->x = pV1->x + pV2->x;
    pDst->y = pV1->y + pV2->y;
    pDst->z = pV1->z + pV2->z;
}

/*
================
Vec3_Sub
================
*/
static inline void Vec3_Sub(sVec3 *pDst, sVec3 *pV1, sVec3 *pV2)
{
    pDst->x = pV1->x - pV2->x;
    pDst->y = pV1->y - pV2->y;
    pDst->z = pV1->z - pV2->z;
}

/*
================
Vec3_AddEq
================
*/
static inline void Vec3_AddEq(sVec3 *pDst, sVec3 *pV1)
{
    pDst->x += pV1->x;
    pDst->y += pV1->y;
    pDst->z += pV1->z;
}

/*
================
Vec3_SubEq
================
*/
static inline void Vec3_SubEq(sVec3 *pDst, sVec3 *pV1)
{
    pDst->x -= pV1->x;
    pDst->y -= pV1->y;
    pDst->z -= pV1->z;
}

/*
================
Vec3_Scale
================
*/
static inline void Vec3_Scale(sVec3 *pDst, float s)
{
    pDst->x *= s;
    pDst->y *= s;
    pDst->z *= s;
}

/*
================
Vec3_ScaleCopy
================
*/
static inline void Vec3_ScaleCopy(sVec3 *pDst, sVec3 *pV1, float s)
{
    pDst->x = pV1->x * s;
    pDst->y = pV1->y * s;
    pDst->z = pV1->z * s;
}

/*
================
Vec3_Mul

Multiplies each part of a vector with the same part of another one
================
*/
static inline void Vec3_Mul(sVec3 *pDst, sVec3 *pV1, sVec3 *pV2)
{
    pDst->x = pV1->x * pV2->x;
    pDst->y = pV1->y * pV2->y;
    pDst->z = pV1->z * pV2->z;
}

/*
================
Vec3_MulEq
================
*/
static inline void Vec3_MulEq(sVec3 *pDst, sVec3 *pV1) // our name
{
    pDst->x *= pV1->x;
    pDst->y *= pV1->y;
    pDst->z *= pV1->z;
}

/*
================
Vec3_Len
================
*/
static inline f32 Vec3_Len(sVec3 *pVec)
{
    return Math_Sqrt(pVec->x * pVec->x + pVec->y * pVec->y + pVec->z * pVec->z);
}

/*
================
Vec3_LenAcc

"Acc" stands for accurate. Here it does the same as Vec3_Len
================
*/
static inline f32 Vec3_LenAcc(sVec3 *pVec)
{
    return Vec3_Len(pVec);
}

/*
================
Vec3_LenInv

One divided by the length
================
*/
static inline f32 Vec3_LenInv(sVec3 *pVec) // our name
{
    return Math_Inv(Vec3_LenAcc(pVec));
}

/*
================
Vec3_LenSquared
================
*/

static inline f32 Vec3_LenSquared(sVec3 *pVec)
{
    return pVec->x * pVec->x + pVec->y * pVec->y + pVec->z * pVec->z;
}

/*
================
Vec3_Normalise
================
*/
static inline void Vec3_Normalise(sVec3 *pV)
{
    Vec3_Scale(pV, Vec3_LenInv(pV));
}

/*
================
Vec3_NormaliseAcc

The same with a division
================
*/
static inline void Vec3_NormaliseAcc(sVec3 *pV) // our name
{
    Vec3_Scale(pV, 1.0f / Vec3_LenAcc(pV));
}

/*
================
Vec3_NormaliseCopy

pDst becomes pV1 with the length 1
================
*/
static inline void Vec3_NormaliseCopy(sVec3 *pDst, sVec3 *pV1) // our name
{
    Vec3_ScaleCopy(pDst, pV1, Vec3_LenInv(pV1));
}

/*
================
Vec3_Norm

Makes a vector 1 long and returns how long it was
================
*/
static inline f32 Vec3_Norm(sVec3 *pV)
{
    f32 len = Vec3_Len(pV);

    Vec3_Scale(pV, 1.0f / len);

    return len;
}

/*
================
Vec3_MulMat
================
*/
static inline void Vec3_MulMat(sVec3 *pDst, sVec3 *pV1, sMat33 *pMat)
{
    pDst->x = pV1->x * pMat->Xx + pV1->y * pMat->Yx + pV1->z * pMat->Zx;
    pDst->y = pV1->x * pMat->Xy + pV1->y * pMat->Yy + pV1->z * pMat->Zy;
    pDst->z = pV1->x * pMat->Xz + pV1->y * pMat->Yz + pV1->z * pMat->Zz;
}

/*
================
Vec3_MulMatTransp

Multiplies with the matrix whose rows are the columns of the one given: of a rotation, that is the way back
================
*/
static inline void Vec3_MulMatTransp(sVec3 *pDst, sVec3 *pV1, sMat33 *pMat)
{
    pDst->x = pV1->x * pMat->Xx + pV1->y * pMat->Xy + pV1->z * pMat->Xz;
    pDst->y = pV1->x * pMat->Yx + pV1->y * pMat->Yy + pV1->z * pMat->Yz;
    pDst->z = pV1->x * pMat->Zx + pV1->y * pMat->Zy + pV1->z * pMat->Zz;
}

/*
================
Vec3_Eq
================
*/
static inline BOOL Vec3_Eq(sVec3 *pVec1, sVec3 *pVec2)
{
    return pVec1->x == pVec2->x && pVec1->y == pVec2->y && pVec1->z == pVec2->z;
}

/*
================
Vec3_ClosestPointOnLineSeg

Where on the line from one point to another one a third point is nearest. FALSE if that is one of the ends
================
*/
static inline BOOL Vec3_ClosestPointOnLineSeg(sVec3 *pDst, sVec3 *pV0, sVec3 *pV1, sVec3 *pPoint) // our name
{
    sVec3 c;
    sVec3 V;
    f32 d; // our name
    f32 t;

    Vec3_Sub(&c, pPoint, pV0);
    Vec3_Sub(&V, pV1, pV0);
    d = Vec3_LenAcc(&V);
    Vec3_NormaliseAcc(&V);

    t = Vec3_Dot(&V, &c);

    if (t < 0.0f) {
        Vec3_Copy(pDst, pV0);
        return FALSE;
    } else if (t > d) {
        Vec3_Copy(pDst, pV1);
        return FALSE;
    } else {
        Vec3_Scale(&V, t);
        Vec3_Add(pDst, pV0, &V);
    }
    return TRUE;
}

/*
================
Vec2_Set
================
*/
static inline void Vec2_Set(sVec2 *pV, float x, float y)
{
    pV->x = x;
    pV->y = y;
}

/*
================
Vec2_Copy
================
*/
static inline void Vec2_Copy(sVec2 *pDst, sVec2 *pSrc)
{
    *pDst = *pSrc;
}

/*
================
Vec2_Dot
================
*/
static inline f32 Vec2_Dot(sVec2 *pV1, sVec2 *pV2)
{
    return pV1->x * pV2->x + pV1->y * pV2->y;
}

/*
================
Vec2_Sub
================
*/
static inline void Vec2_Sub(sVec2 *pDst, sVec2 *pV1, sVec2 *pV2)
{
    pDst->x = pV1->x - pV2->x;
    pDst->y = pV1->y - pV2->y;
}

/*
================
Vec2_Scale
================
*/
static inline void Vec2_Scale(sVec2 *pDst, f32 s)
{
    pDst->x *= s;
    pDst->y *= s;
}

/*
================
Vec2_Len
================
*/
static inline f32 Vec2_Len(sVec2 *pVec)
{
    return Math_Sqrt(pVec->x * pVec->x + pVec->y * pVec->y);
}

/*
================
Vec2_LenAcc

"Acc" stands for accurate. Here it does the same as Vec2_Len
================
*/
static inline f32 Vec2_LenAcc(sVec2 *pVec) // our name
{
    return Vec2_Len(pVec);
}

/*
================
Vec2_LenInv

One divided by the length
================
*/
static inline f32 Vec2_LenInv(sVec2 *pVec) // our name
{
    return Math_Inv(Vec2_LenAcc(pVec));
}

/*
================
Vec2_Normalise
================
*/
static inline void Vec2_Normalise(sVec2 *pV) // our name
{
    Vec2_Scale(pV, Vec2_LenInv(pV));
}

/*
================
Vec4_Set
================
*/
static inline void Vec4_Set(sVec4 *pV, f32 x, f32 y, f32 z, f32 w)
{
    pV->x = x;
    pV->y = y;
    pV->z = z;
    pV->w = w;
}

/*
================
Vec4_Copy
================
*/
static inline void Vec4_Copy(sVec4 *pDst, sVec4 *pSrc) // our name
{
    *pDst = *pSrc;
}

/*
================
Vec4_MulMat
================
*/
static inline void Vec4_MulMat(sVec4 *pDst, sVec4 *pV1, sMat44 *pMat)
{
    __asm__ __volatile__(
        "lqc2         vf8, 0x00(%1)\n"
        "lqc2         vf4, 0x00(%2)\n"
        "lqc2         vf5, 0x10(%2)\n"
        "lqc2         vf6, 0x20(%2)\n"
        "lqc2         vf7, 0x30(%2)\n"
        "vmulax.xyzw  ACC, vf4, vf8x\n"
        "vmadday.xyzw ACC, vf5, vf8y\n"
        "vmaddaz.xyzw ACC, vf6, vf8z\n"
        "vmaddw.xyzw  vf9, vf7, vf8w\n"
        "sqc2         vf9, 0x00(%0)\n"
        : : "r"(pDst), "r"(pV1), "r"(pMat) : "memory");
}

/*
================
Mat33_Set
================
*/
static inline void Mat33_Set(sMat33 *pMat, f32 Xx, f32 Xy, f32 Xz, f32 Yx, f32 Yy, f32 Yz, f32 Zx, f32 Zy, f32 Zz) // our name
{
    pMat->Xx = Xx; pMat->Xy = Xy; pMat->Xz = Xz;
    pMat->Yx = Yx; pMat->Yy = Yy; pMat->Yz = Yz;
    pMat->Zx = Zx; pMat->Zy = Zy; pMat->Zz = Zz;
}

/*
================
Mat33_SetIdentity
================
*/
static inline void Mat33_SetIdentity(sMat33 *pMat)
{
    pMat->Xx = 1.0f; pMat->Xy = 0.0f; pMat->Xz = 0.0f;
    pMat->Yx = 0.0f; pMat->Yy = 1.0f; pMat->Yz = 0.0f;
    pMat->Zx = 0.0f; pMat->Zy = 0.0f; pMat->Zz = 1.0f;
}

/*
================
Mat33_Copy
================
*/
static inline void Mat33_Copy(sMat33 *pDst, sMat33 *pSrc)
{
    pDst->Xx = pSrc->Xx; pDst->Xy = pSrc->Xy; pDst->Xz = pSrc->Xz;
    pDst->Yx = pSrc->Yx; pDst->Yy = pSrc->Yy; pDst->Yz = pSrc->Yz;
    pDst->Zx = pSrc->Zx; pDst->Zy = pSrc->Zy; pDst->Zz = pSrc->Zz;
}

/*
================
Mat33_Det
================
*/
static inline f32 Mat33_Det(sMat33 *pMat)
{
    return pMat->Xx * (pMat->Yy * pMat->Zz - pMat->Yz * pMat->Zy) - pMat->Xy
            * (pMat->Yx * pMat->Zz - pMat->Yz * pMat->Zx) + pMat->Xz * (pMat->Yx * pMat->Zy - pMat->Yy * pMat->Zx);
}

/*
================
Mat33_CopyInverse

The inverse of a matrix, or the identity matrix when it has none
================
*/
static inline void Mat33_CopyInverse(sMat33 *pDst, sMat33 *pSrc)
{
    float det;
    float invDet;

    det = Mat33_Det(pSrc);

    if (fabs(det) > 0.0001f) {
        invDet = 1.0f / det;

        pDst->Xx = (pSrc->Yy * pSrc->Zz - pSrc->Yz * pSrc->Zy) * invDet;
        pDst->Yx = -(pSrc->Yx * pSrc->Zz - pSrc->Yz * pSrc->Zx) * invDet;
        pDst->Zx = (pSrc->Yx * pSrc->Zy - pSrc->Yy * pSrc->Zx) * invDet;

        pDst->Xy = -(pSrc->Xy * pSrc->Zz - pSrc->Xz * pSrc->Zy) * invDet;
        pDst->Yy = (pSrc->Xx * pSrc->Zz - pSrc->Xz * pSrc->Zx) * invDet;
        pDst->Zy = -(pSrc->Xx * pSrc->Zy - pSrc->Xy * pSrc->Zx) * invDet;

        pDst->Xz = (pSrc->Xy * pSrc->Yz - pSrc->Xz * pSrc->Yy) * invDet;
        pDst->Yz = -(pSrc->Xx * pSrc->Yz - pSrc->Xz * pSrc->Yx) * invDet;
        pDst->Zz = (pSrc->Xx * pSrc->Yy - pSrc->Xy * pSrc->Yx) * invDet;
    } else {
        Mat33_Copy(pDst, &gIdentity33);
    }
}

/*
================
Mat33_Transpose

Turns rows into columns
================
*/
static inline void Mat33_Transpose(sMat33 *pDst)
{
    f32 temp;

    temp = pDst->Xy;
    pDst->Xy = pDst->Yx;
    pDst->Yx = temp;

    temp = pDst->Xz;
    pDst->Xz = pDst->Zx;
    pDst->Zx = temp;

    temp = pDst->Yz;
    pDst->Yz = pDst->Zy;
    pDst->Zy = temp;
}

/*
================
Mat33_SetRotX
================
*/
static inline void Mat33_SetRotX(sMat33 *pMat, tAngle ang)
{
    f32 cosAng = Math_Cos(ang);
    f32 sinAng = Math_Sin(ang);

    pMat->Xx = 1.0f;
    pMat->Xy = 0.0f;
    pMat->Xz = 0.0f;

    pMat->Yx = 0.0f;
    pMat->Yy = cosAng;
    pMat->Yz = sinAng;

    pMat->Zx = 0.0f;
    pMat->Zy = -sinAng;
    pMat->Zz = cosAng;
}

/*
================
Mat33_SetRotY
================
*/
static inline void Mat33_SetRotY(sMat33 *pMat, tAngle ang)
{
    f32 sinAng = Math_Sin(ang);
    f32 cosAng = Math_Cos(ang);

    pMat->Xx = cosAng;
    pMat->Xy = 0.0f;
    pMat->Xz = -sinAng;

    pMat->Yx = 0.0f;
    pMat->Yy = 1.0f;
    pMat->Yz = 0.0f;

    pMat->Zx = sinAng;
    pMat->Zy = 0.0f;
    pMat->Zz = cosAng;
}

/*
================
Mat33_SetRotZ
================
*/
static inline void Mat33_SetRotZ(sMat33 *pMat, tAngle ang)
{
    f32 cosAng = Math_Cos(ang);
    f32 sinAng = Math_Sin(ang);

    pMat->Xx = cosAng;
    pMat->Xy = sinAng;
    pMat->Xz = 0.0f;

    pMat->Yx = -sinAng;
    pMat->Yy = cosAng;
    pMat->Yz = 0.0f;

    pMat->Zx = 0.0f;
    pMat->Zy = 0.0f;
    pMat->Zz = 1.0f;
}

/*
================
Mat33_SetRotXYZ
================
*/
static inline void Mat33_SetRotXYZ(sMat33 *pMat, tAngle x, tAngle y, tAngle z)
{
    f32 cx = Math_Cos(x);
    f32 sx = Math_Sin(x);
    f32 cy = Math_Cos(y);
    f32 sy = Math_Sin(y);
    f32 cz = Math_Cos(z);
    f32 sz = Math_Sin(z);

    pMat->Xx = cy * cz;
    pMat->Xy = cy * sz;
    pMat->Xz = -sy;

    pMat->Yx = -sz * cx + sx * sy * cz;
    pMat->Yy = cx * cz + sx * sy * sz;
    pMat->Yz = sx * cy;

    pMat->Zx = sx * sz + cx * sy * cz;
    pMat->Zy = -sx * cz + cx * sy * sz;
    pMat->Zz = cx * cy;
}

/*
================
Mat33_Mul
================
*/
static inline void Mat33_Mul(sMat33 *pDst, sMat33 *pMat1, sMat33 *pMat2)
{
    pDst->Xx = pMat1->Xx * pMat2->Xx + pMat1->Xy * pMat2->Yx + pMat1->Xz * pMat2->Zx;
    pDst->Xy = pMat1->Xx * pMat2->Xy + pMat1->Xy * pMat2->Yy + pMat1->Xz * pMat2->Zy;
    pDst->Xz = pMat1->Xx * pMat2->Xz + pMat1->Xy * pMat2->Yz + pMat1->Xz * pMat2->Zz;

    pDst->Yx = pMat1->Yx * pMat2->Xx + pMat1->Yy * pMat2->Yx + pMat1->Yz * pMat2->Zx;
    pDst->Yy = pMat1->Yx * pMat2->Xy + pMat1->Yy * pMat2->Yy + pMat1->Yz * pMat2->Zy;
    pDst->Yz = pMat1->Yx * pMat2->Xz + pMat1->Yy * pMat2->Yz + pMat1->Yz * pMat2->Zz;

    pDst->Zx = pMat1->Zx * pMat2->Xx + pMat1->Zy * pMat2->Yx + pMat1->Zz * pMat2->Zx;
    pDst->Zy = pMat1->Zx * pMat2->Xy + pMat1->Zy * pMat2->Yy + pMat1->Zz * pMat2->Zy;
    pDst->Zz = pMat1->Zx * pMat2->Xz + pMat1->Zy * pMat2->Yz + pMat1->Zz * pMat2->Zz;
}

/*
================
Mat33_MulTranspRight

Multiplies with the second matrix on its side
================
*/
static inline void Mat33_MulTranspRight(sMat33 *pDst, sMat33 *pMat1, sMat33 *pMat2)
{
    pDst->Xx = pMat1->Xx * pMat2->Xx + pMat1->Xy * pMat2->Xy + pMat1->Xz * pMat2->Xz;
    pDst->Xy = pMat1->Xx * pMat2->Yx + pMat1->Xy * pMat2->Yy + pMat1->Xz * pMat2->Yz;
    pDst->Xz = pMat1->Xx * pMat2->Zx + pMat1->Xy * pMat2->Zy + pMat1->Xz * pMat2->Zz;

    pDst->Yx = pMat1->Yx * pMat2->Xx + pMat1->Yy * pMat2->Xy + pMat1->Yz * pMat2->Xz;
    pDst->Yy = pMat1->Yx * pMat2->Yx + pMat1->Yy * pMat2->Yy + pMat1->Yz * pMat2->Yz;
    pDst->Yz = pMat1->Yx * pMat2->Zx + pMat1->Yy * pMat2->Zy + pMat1->Yz * pMat2->Zz;

    pDst->Zx = pMat1->Zx * pMat2->Xx + pMat1->Zy * pMat2->Xy + pMat1->Zz * pMat2->Xz;
    pDst->Zy = pMat1->Zx * pMat2->Yx + pMat1->Zy * pMat2->Yy + pMat1->Zz * pMat2->Yz;
    pDst->Zz = pMat1->Zx * pMat2->Zx + pMat1->Zy * pMat2->Zy + pMat1->Zz * pMat2->Zz;
}

/*
================
Mat33_SetLookAtUp

A camera's axes: from pCamPos to pTargetPos, with the world's y axis upwards
================
*/
static inline void Mat33_SetLookAtUp(sMat33 *pMat, sVec3 *pCamPos, sVec3 *pTargetPos) // our name
{
    sVec3 xAxis;
    sVec3 yAxis;
    sVec3 zAxis;
    sVec3 yUpVec = { 0.0f, -1.0f, 0.0f };

    Vec3_Sub(&zAxis, pTargetPos, pCamPos);

    if (zAxis.x * zAxis.x + zAxis.y * zAxis.y + zAxis.z * zAxis.z == 0.0f) {
        Vec3_Set(&zAxis, 0.0f, 0.0f, 1.0f);
    }

    Vec3_Cross(&xAxis, &yUpVec, &zAxis);
    Vec3_Cross(&yAxis, &xAxis, &zAxis);

    Vec3_Normalise(&xAxis);
    Vec3_Normalise(&yAxis);
    Vec3_Normalise(&zAxis);

    *(sVec3 *) &pMat->Xx = xAxis;
    *(sVec3 *) &pMat->Yx = yAxis;
    *(sVec3 *) &pMat->Zx = zAxis;
}

/*
================
Mat33_SetLookAt

The same with an upward direction of the caller's
================
*/
static inline void Mat33_SetLookAt(sMat33 *pMat, sVec3 *pCamPos, sVec3 *pTargetPos, sVec3 *pUp) // our name
{
    sVec3 xAxis;
    sVec3 yAxis;
    sVec3 zAxis;

    Vec3_Sub(&zAxis, pTargetPos, pCamPos);

    if (zAxis.x * zAxis.x + zAxis.y * zAxis.y + zAxis.z * zAxis.z == 0.0f) {
        Vec3_Set(&zAxis, 0.0f, 0.0f, 1.0f);
    }

    Vec3_Cross(&xAxis, pUp, &zAxis);
    Vec3_Cross(&yAxis, &xAxis, &zAxis);

    Vec3_Normalise(&xAxis);
    Vec3_Normalise(&yAxis);
    Vec3_Normalise(&zAxis);

    *(sVec3 *) &pMat->Xx = xAxis;
    *(sVec3 *) &pMat->Yx = yAxis;
    *(sVec3 *) &pMat->Zx = zAxis;
}

/*
================
Vec3_MulMat44
================
*/
static inline void Vec3_MulMat44(sVec3 *pDst, sVec3 *pV1, sMat44 *pMat)
{
    pDst->x = pV1->x * pMat->Xx + pV1->y * pMat->Yx + pV1->z * pMat->Zx + pMat->Wx;
    pDst->y = pV1->x * pMat->Xy + pV1->y * pMat->Yy + pV1->z * pMat->Zy + pMat->Wy;
    pDst->z = pV1->x * pMat->Xz + pV1->y * pMat->Yz + pV1->z * pMat->Zz + pMat->Wz;
}

/*
================
Mat44_SetIdentity
================
*/
static inline void Mat44_SetIdentity(sMat44 *pMat)
{
    __asm__ __volatile__(
        "vsub.xyzw    vf4, vf0, vf0\n"
        "vadd.w       vf4, vf4, vf0\n"
        "vmr32.xyzw   vf5, vf4\n"
        "vmr32.xyzw   vf6, vf5\n"
        "vmr32.xyzw   vf7, vf6\n"
        "sqc2         vf4, 0x30(%0)\n"
        "sqc2         vf5, 0x20(%0)\n"
        "sqc2         vf6, 0x10(%0)\n"
        "sqc2         vf7, 0x00(%0)\n"
        : : "r"(pMat));
}

/*
================
Mat44_CopyTransp

Turns rows into columns
================
*/
static inline void Mat44_CopyTransp(sMat44 *pDst, sMat44 *pSrc) // our name
{
    __asm__ __volatile__(
        "lq           $8, 0x00(%1)\n"
        "lq           $9, 0x10(%1)\n"
        "lq           $10, 0x20(%1)\n"
        "lq           $11, 0x30(%1)\n"
        "pextlw       $12, $9, $8\n"
        "pextuw       $13, $9, $8\n"
        "pextlw       $14, $11, $10\n"
        "pextuw       $15, $11, $10\n"
        "pcpyld       $8, $14, $12\n"
        "pcpyud       $9, $12, $14\n"
        "pcpyld       $10, $15, $13\n"
        "pcpyud       $11, $13, $15\n"
        "sq           $8, 0x00(%0)\n"
        "sq           $9, 0x10(%0)\n"
        "sq           $10, 0x20(%0)\n"
        "sq           $11, 0x30(%0)\n"
        : : "r"(pDst), "r"(pSrc) : "$8", "$9", "$10", "$11", "$12", "$13", "$14", "$15", "memory");
}

/*
================
Mat44_Mul
================
*/
static inline void Mat44_Mul(sMat44 *pDst, sMat44 *pM1, sMat44 *pM2)
{
    __asm__ __volatile__(
        "lqc2         vf16, 0x00(%1)\n"
        "lqc2         vf17, 0x10(%1)\n"
        "lqc2         vf18, 0x20(%1)\n"
        "lqc2         vf19, 0x30(%1)\n"
        "lqc2         vf20, 0x00(%2)\n"
        "lqc2         vf21, 0x10(%2)\n"
        "lqc2         vf22, 0x20(%2)\n"
        "lqc2         vf23, 0x30(%2)\n"
        "vmulax.xyzw  ACC, vf20, vf16x\n"
        "vmadday.xyzw ACC, vf21, vf16y\n"
        "vmaddaz.xyzw ACC, vf22, vf16z\n"
        "vmaddw.xyzw  vf16, vf23, vf16w\n"
        "vmulax.xyzw  ACC, vf20, vf17x\n"
        "vmadday.xyzw ACC, vf21, vf17y\n"
        "vmaddaz.xyzw ACC, vf22, vf17z\n"
        "vmaddw.xyzw  vf17, vf23, vf17w\n"
        "vmulax.xyzw  ACC, vf20, vf18x\n"
        "vmadday.xyzw ACC, vf21, vf18y\n"
        "vmaddaz.xyzw ACC, vf22, vf18z\n"
        "vmaddw.xyzw  vf18, vf23, vf18w\n"
        "vmulax.xyzw  ACC, vf20, vf19x\n"
        "vmadday.xyzw ACC, vf21, vf19y\n"
        "vmaddaz.xyzw ACC, vf22, vf19z\n"
        "vmaddw.xyzw  vf19, vf23, vf19w\n"
        "sqc2         vf16, 0x00(%0)\n"
        "sqc2         vf17, 0x10(%0)\n"
        "sqc2         vf18, 0x20(%0)\n"
        "sqc2         vf19, 0x30(%0)\n"
        : : "r"(pDst), "r"(pM1), "r"(pM2) : "memory");
}

#endif
