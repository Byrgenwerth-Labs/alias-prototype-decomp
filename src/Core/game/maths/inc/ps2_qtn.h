// ps2_qtn.h -- quaternions

#ifndef PS2_QTN_H
#define PS2_QTN_H

#include "Core/game/maths/inc/maths.h"
#include "Core/game/maths/inc/mathtrig.h"

/*
================
Qtn_Set
================
*/
static inline void Qtn_Set(sQtn *q, f32 w, f32 x, f32 y, f32 z)
{
    q->w = w;
    q->x = x;
    q->y = y;
    q->z = z;
}

/*
================
Qtn_Copy
================
*/
static inline void Qtn_Copy(sQtn *pQ1, sQtn *pQ2) // our name
{
    pQ1->w = pQ2->w;
    pQ1->x = pQ2->x;
    pQ1->y = pQ2->y;
    pQ1->z = pQ2->z;
}

/*
================
Qtn_Mult
================
*/
static inline void Qtn_Mult(sQtn *q, sQtn *q1, sQtn *q2)
{
    q->w = q1->w * q2->w - q1->x * q2->x - q1->y * q2->y - q1->z * q2->z;
    q->x = q1->w * q2->x + q1->x * q2->w + q1->y * q2->z - q1->z * q2->y;
    q->y = q1->w * q2->y + q1->y * q2->w + q1->z * q2->x - q1->x * q2->z;
    q->z = q1->w * q2->z + q1->z * q2->w + q1->x * q2->y - q1->y * q2->x;
}

/*
================
Qtn_MultInvRight

Multiplies with the second quaternion turned round
================
*/
static inline void Qtn_MultInvRight(sQtn *q, sQtn *q1, sQtn *q2) // our name
{
    q->w = q1->w * q2->w - q1->x * -q2->x - q1->y * -q2->y - q1->z * -q2->z;
    q->x = q1->w * -q2->x + q1->x * q2->w + q1->y * -q2->z - q1->z * -q2->y;
    q->y = q1->w * -q2->y + q1->y * q2->w + q1->z * -q2->x - q1->x * -q2->z;
    q->z = q1->w * -q2->z + q1->z * q2->w + q1->x * -q2->y - q1->y * -q2->x;
}

/*
================
Qtn_MultInvLeft

Multiplies with the first quaternion turned round
================
*/
static inline void Qtn_MultInvLeft(sQtn *q, sQtn *q1, sQtn *q2) // our name
{
    q->w = q1->w * q2->w - -q1->x * q2->x - -q1->y * q2->y - -q1->z * q2->z;
    q->x = q1->w * q2->x + -q1->x * q2->w + -q1->y * q2->z - -q1->z * q2->y;
    q->y = q1->w * q2->y + -q1->y * q2->w + -q1->z * q2->x - -q1->x * q2->z;
    q->z = q1->w * q2->z + -q1->z * q2->w + -q1->x * q2->y - -q1->y * q2->x;
}

/*
================
Qtn_Dot
================
*/
static inline f32 Qtn_Dot(sQtn *q1, sQtn *q2)
{
    return q1->x * q2->x + q1->y * q2->y + q1->z * q2->z + q1->w * q2->w;
}

/*
================
Qtn_RotPoint
================
*/
static inline void Qtn_RotPoint(sVec3 *res_p, sVec3 *p, sQtn *q)
{
    sQtn q3;

    q3.w = -(q->x * p->x) - q->y * p->y - q->z * p->z;
    q3.x = q->w * p->x + q->y * p->z - q->z * p->y;
    q3.y = q->w * p->y + q->z * p->x - q->x * p->z;
    q3.z = q->w * p->z + q->x * p->y - q->y * p->x;

    res_p->x = q3.x * q->w - q3.w * q->x - q3.y * q->z + q3.z * q->y;
    res_p->y = q3.y * q->w - q3.w * q->y - q3.z * q->x + q3.x * q->z;
    res_p->z = q3.z * q->w - q3.w * q->z - q3.x * q->y + q3.y * q->x;
}

/*
================
Qtn_SetFromEuler

The turn about the three axes, one after the other
================
*/
static inline void Qtn_SetFromEuler(sQtn *q, tAngle x, tAngle y, tAngle z) // our name
{
    f32 cx, cy, cz;
    f32 sx, sy, sz;
    f32 cycz, sycz, cysz, sysz;

    x >>= 1;
    y >>= 1;
    z >>= 1;

    cx = Math_Cos(x);
    cy = Math_Cos(y);
    cz = Math_Cos(z);
    sx = Math_Sin(x);
    sy = Math_Sin(y);
    sz = Math_Sin(z);

    cycz = cy * cz;
    cysz = cy * sz;
    sycz = sy * cz;
    sysz = sy * sz;

    q->w = cx * cycz + sx * sysz;
    q->x = cycz * sx - cx * sysz;
    q->y = sycz * cx + cysz * sx;
    q->z = cysz * cx - sycz * sx;
}

/*
================
Qtn_FromMat
================
*/
static inline void Qtn_FromMat(sQtn *q, sMat33 *mat_p)
{
    f32 tr, s;
    int i, j, k;
    register f32 (*mat)[3];
    register f32 *qtn;

    mat = (f32 (*)[3]) mat_p;

    // the trace of the matrix
    tr = mat[0][0] + mat[1][1] + mat[2][2];

    if (tr > 0.0f) {
        s = Math_SqrtAcc(tr + 1.0f);
        q->w = s * 0.5f;
        s = 0.5f / s;

        q->x = (mat[1][2] - mat[2][1]) * s;
        q->y = (mat[2][0] - mat[0][2]) * s;
        q->z = (mat[0][1] - mat[1][0]) * s;
    } else {
        // start from the largest element of the diagonal
        qtn = (f32 *) q;
        i = 0;

        if (mat[1][1] > mat[0][0]) {
            i = 1;
        }
        if (mat[2][2] > mat[i][i]) {
            i = 2;
        }

        j = gaQtnNxt[i];
        k = gaQtnNxt[j];

        s = Math_SqrtAcc(mat[i][i] - (mat[j][j] + mat[k][k]) + 1.0f);

        qtn[i + 1] = s * 0.5f;
        s = 0.5f / s;

        qtn[0] = (mat[j][k] - mat[k][j]) * s;
        qtn[j + 1] = (mat[i][j] + mat[j][i]) * s;
        qtn[k + 1] = (mat[i][k] + mat[k][i]) * s;
    }
}

/*
================
Qtn_SetFromAxisAngle
================
*/
static inline void Qtn_SetFromAxisAngle(sQtn *q, sVec3 *pV, tAngle ang) // our name
{
    f32 sinAng;

    ang >>= 1;
    sinAng = Math_Sin(ang);

    q->w = Math_Cos(ang);
    q->x = pV->x * sinAng;
    q->y = pV->y * sinAng;
    q->z = pV->z * sinAng;
}

/*
================
Qtn_ToMat
================
*/
static inline void Qtn_ToMat(sMat33 *mat_p, sQtn *q)
{
    register f32 (*mat)[3];
    f32 x2, y2, z2;
    f32 xx, yy, zz;
    f32 wx, wy, wz;
    f32 xy, yz, xz;

    mat = (f32 (*)[3]) mat_p;

    x2 = q->x + q->x;
    y2 = q->y + q->y;
    z2 = q->z + q->z;

    xx = q->x * x2;
    yy = q->y * y2;
    zz = q->z * z2;
    wx = q->w * x2;
    wy = q->w * y2;
    wz = q->w * z2;
    xy = q->x * y2;
    yz = q->y * z2;
    xz = q->x * z2;

    mat[0][0] = 1.0f - (yy + zz);
    mat[1][1] = 1.0f - (xx + zz);
    mat[2][2] = 1.0f - (xx + yy);

    mat[0][1] = xy + wz;
    mat[1][0] = xy - wz;

    mat[0][2] = xz - wy;
    mat[2][0] = xz + wy;

    mat[1][2] = yz + wx;
    mat[2][1] = yz - wx;
}

/*
================
Qtn_Slerp
================
*/
static inline void Qtn_Slerp(sQtn *q, sQtn *q1, sQtn *q2, f32 t)
{
    sQtn q2near;
    f32 theta;
    f32 costheta;
    f32 sintheta;
    f32 alpha;
    f32 beta;

    costheta = Qtn_Dot(q1, q2);

    if (costheta < 0.0f) {
        costheta = -costheta;

        q2near.x = -q2->x;
        q2near.y = -q2->y;
        q2near.z = -q2->z;
        q2near.w = -q2->w;
    } else {
        q2near = *q2;
    }

    if (1.0f - costheta > 1e-05f) {
        theta = acosf(costheta);
        sintheta = 1.0f / sinf(theta);

        alpha = sintheta * sinf((1.0f - t) * theta);
        beta = sintheta * sinf(t * theta);
    } else {
        alpha = 1.0f - t;
        beta = t;
    }

    q->x = alpha * q1->x + beta * q2near.x;
    q->y = alpha * q1->y + beta * q2near.y;
    q->z = alpha * q1->z + beta * q2near.z;
    q->w = alpha * q1->w + beta * q2near.w;
}

/*
================
Qtn_Normalise
================
*/
static inline void Qtn_Normalise(sQtn *q) // our name
{
    f32 fLength = sqrtf(q->w * q->w + q->x * q->x + q->y * q->y + q->z * q->z); // our name

    q->w /= fLength;
    q->x /= fLength;
    q->y /= fLength;
    q->z /= fLength;
}

/*
================
Qtn_IsIdentity
================
*/
static inline BOOL Qtn_IsIdentity(sQtn *q) // our name
{
    return q->w == 1.0f && q->x == 0.0f && q->y == 0.0f && q->z == 0.0f;
}

#endif
