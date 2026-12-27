// Dbg_draw.c -- shapes made of lines in the world, for the developers

#include "common.h"
#include "Core/game/rdr2/inc/ps2_rdr_primbuffers.h"
#include "Core/game/maths/inc/ps2_vecmat.h"
#include "Core/game/maths/inc/mathtrig.h"

/*
================
Dbg_DrawVector

A line from pPos along pVec, for this picture only
================
*/
void Dbg_DrawVector(sVec3 *pPos, sVec3 *pVec, sRdrRGBA *pCol)
{
    sRdrPBVFLine linePoint[2];
    sRdrPrimBufEntry prim;

    Rdr_PrimInitLinePersp(&prim);
    Rdr_PrimSetLineColour(linePoint, pCol->r, pCol->g, pCol->b, pCol->a);
    Vec3_Copy((sVec3 *) &linePoint[0], pPos);
    Vec3_Add((sVec3 *) &linePoint[1], pPos, pVec);
    Rdr_PrimBufferAdd(RDR_PRIMBUF_LINE, &prim, 2, (u8 *) linePoint);
}

/*
================
Dbg_DrawLine

A line in the world, for this picture only
================
*/
void Dbg_DrawLine(sVec3 *pPos1, sVec3 *pPos2, sRdrRGBA *pCol)
{
    sRdrPBVFLine linePoint[2];
    sRdrPrimBufEntry prim;

    Rdr_PrimInitLinePersp(&prim);
    Rdr_PrimSetLineColour(linePoint, pCol->r, pCol->g, pCol->b, pCol->a);
    Vec3_Copy((sVec3 *) &linePoint[0], pPos1);
    Vec3_Copy((sVec3 *) &linePoint[1], pPos2);
    Rdr_PrimBufferAdd(RDR_PRIMBUF_LINE, &prim, 2, (u8 *) linePoint);
}

/*
================
Dbg_DrawCross

Three crossing lines of length size around pPos, turned by pMat if given. If arrowFlag is 1 to 6, adds an arrowhead at one of the ends
(+X, -X, +Y, -Y, +Z, -Z)
================
*/
void Dbg_DrawCross(sVec3 *pPos, sMat33 *pMat, f32 size, sRdrRGBA *pCol, s32 arrowFlag)
{
    u32 i;
    f32 halfLength = size * 0.5f;
    sRdrPBVFLine linePoint[6] = {
        { halfLength, 0.0f, 0.0f, 0 },
        { -halfLength, 0.0f, 0.0f, 0 },
        { 0.0f, halfLength, 0.0f, 0 },
        { 0.0f, -halfLength, 0.0f, 0 },
        { 0.0f, 0.0f, halfLength, 0 },
        { 0.0f, 0.0f, -halfLength, 0 }
    };
    sVec3 firstPoint;
    sRdrPrimBufEntry prim;

    if (arrowFlag) {
        Vec3_Copy(&firstPoint, (sVec3 *) &linePoint[arrowFlag - 1]);
    }

    Rdr_PrimInitLinePersp(&prim);
    Rdr_PrimSetLineColour(&linePoint[0], pCol->r, pCol->g, pCol->b, pCol->a);
    Rdr_PrimSetLineColour(&linePoint[2], pCol->r, pCol->g, pCol->b, pCol->a);
    Rdr_PrimSetLineColour(&linePoint[4], pCol->r, pCol->g, pCol->b, pCol->a);

    for (i = 0; i < 6; i++) {
        if (pMat) {
            sVec3 tempPos;

            Vec3_MulMat(&tempPos, (sVec3 *) &linePoint[i], pMat);
            Vec3_Add((sVec3 *) &linePoint[i], &tempPos, pPos);
        } else {
            Vec3_AddEq((sVec3 *) &linePoint[i], pPos);
        }
    }

    Rdr_PrimBufferAdd(RDR_PRIMBUF_LINE, &prim, 6, (u8 *) linePoint);

    if (arrowFlag) {
        f32 arrowLength = halfLength * 0.25f;
        sVec3 firstPointTrans;
        sVec3 arrowPointType[6][2] = {
            { { -arrowLength, 0.0f, arrowLength }, { -arrowLength, 0.0f, -arrowLength } },
            { { arrowLength, 0.0f, arrowLength }, { arrowLength, 0.0f, -arrowLength } },
            { { 0.0f, -arrowLength, arrowLength }, { 0.0f, -arrowLength, -arrowLength } },
            { { 0.0f, arrowLength, arrowLength }, { 0.0f, arrowLength, -arrowLength } },
            { { arrowLength, 0.0f, -arrowLength }, { -arrowLength, 0.0f, -arrowLength } },
            { { arrowLength, 0.0f, arrowLength }, { -arrowLength, 0.0f, arrowLength } }
        };

        // BUG: dereferences pMat even when it is NULL
        Vec3_MulMat(&firstPointTrans, &firstPoint, pMat);
        Vec3_AddEq(&firstPointTrans, pPos);

        for (i = 0; i < 2; i++) {
            sVec3 arrowPoint;

            Vec3_Copy((sVec3 *) &linePoint[i * 2], &firstPointTrans);
            Vec3_Add(&arrowPoint, &arrowPointType[arrowFlag - 1][i], &firstPoint);
            if (pMat) {
                sVec3 tempPos;

                Vec3_MulMat(&tempPos, &arrowPoint, pMat);
                Vec3_Add(&arrowPoint, &tempPos, pPos);
            } else {
                Vec3_AddEq(&arrowPoint, pPos);
            }
            Vec3_Copy((sVec3 *) &linePoint[i * 2 + 1], &arrowPoint);
        }

        Rdr_PrimBufferAdd(RDR_PRIMBUF_LINE, &prim, 4, (u8 *) linePoint);
    }
}

/*
================
Dbg_DrawArrow

An arrow of length size starting at pPos and turned by pMat if given. arrowFlag chooses the axis (1 to 6: +X, -X, +Y, -Y, +Z, -Z);
other values draw nothing
================
*/
void Dbg_DrawArrow(sVec3 *pPos, sMat33 *pMat, f32 size, sRdrRGBA *pCol, s32 arrowFlag)
{
    u32 i;
    sRdrPBVFLine linePoint[4];
    sRdrPrimBufEntry prim;

    Rdr_PrimInitLinePersp(&prim);
    memset(linePoint, 0, sizeof(linePoint));

    switch (arrowFlag) {
    case 1:
        linePoint[1].x = size;
        linePoint[2].x = size * 0.75f;
        linePoint[2].z = size * 0.25f;
        linePoint[3].x = size * 0.75f;
        linePoint[3].z = -size * 0.25f;
        break;
    case 2:
        linePoint[1].x = -size;
        linePoint[2].x = -size * 0.75f;
        linePoint[2].z = size * 0.25f;
        linePoint[3].x = -size * 0.75f;
        linePoint[3].z = -size * 0.25f;
        break;
    case 3:
        linePoint[1].y = size;
        linePoint[2].y = size * 0.75f;
        linePoint[2].z = size * 0.25f;
        linePoint[3].y = size * 0.75f;
        linePoint[3].z = -size * 0.25f;
        break;
    case 4:
        linePoint[1].y = -size;
        linePoint[2].y = -size * 0.75f;
        linePoint[2].z = size * 0.25f;
        linePoint[3].y = -size * 0.75f;
        linePoint[3].z = -size * 0.25f;
        break;
    case 5:
        linePoint[1].z = size;
        linePoint[2].z = size * 0.75f;
        linePoint[2].x = size * 0.25f;
        linePoint[3].z = size * 0.75f;
        linePoint[3].x = -size * 0.25f;
        break;
    case 6:
        linePoint[1].z = -size;
        linePoint[2].z = -size * 0.75f;
        linePoint[2].x = size * 0.25f;
        linePoint[3].z = -size * 0.75f;
        linePoint[3].x = -size * 0.25f;
        break;
    default:
        return;
    }

    for (i = 0; i < 4; i++) {
        if (pMat) {
            sVec3 tempPos;

            Vec3_MulMat(&tempPos, (sVec3 *) &linePoint[i], pMat);
            Vec3_Add((sVec3 *) &linePoint[i], &tempPos, pPos);
        } else {
            Vec3_AddEq((sVec3 *) &linePoint[i], pPos);
        }
    }

    Rdr_PrimSetLineColour(&linePoint[0], pCol->r, pCol->g, pCol->b, pCol->a);
    Rdr_PrimSetLineColour(&linePoint[1], pCol->r, pCol->g, pCol->b, pCol->a);

    Rdr_PrimBufferAdd(RDR_PRIMBUF_LINE, &prim, 2, (u8 *) &linePoint[0]);
    Rdr_PrimBufferAdd(RDR_PRIMBUF_LINE, &prim, 2, (u8 *) &linePoint[1]);
    Vec3_Copy((sVec3 *) &linePoint[2], (sVec3 *) &linePoint[3]);
    Rdr_PrimBufferAdd(RDR_PRIMBUF_LINE, &prim, 2, (u8 *) &linePoint[1]);
}

/*
================
Dbg_DrawBox

A wireframe box resting on pPos, turned by pMat if given. Length runs along X, height upwards along Y, and width along Z
================
*/
void Dbg_DrawBox(sVec3 *pPos, sMat33 *pMat, f32 width, f32 length, f32 height, sRdrRGBA *pCol)
{
    u32 i;
    sRdrPrimBufEntry prim;
    f32 halfWidth = width * 0.5f;
    f32 halfLength = length * 0.5f;
    sRdrPBVFLine tPoint[2];
    sRdrPBVFLine linePoint[8] = {
        { halfLength, 0.0f, halfWidth, 0 },
        { -halfLength, 0.0f, halfWidth, 0 },
        { -halfLength, 0.0f, -halfWidth, 0 },
        { halfLength, 0.0f, -halfWidth, 0 },
        { halfLength, height, halfWidth, 0 },
        { -halfLength, height, halfWidth, 0 },
        { -halfLength, height, -halfWidth, 0 },
        { halfLength, height, -halfWidth, 0 }
    };

    Rdr_PrimInitLinePersp(&prim);

    for (i = 0; i < 8; i++) {
        if (pMat) {
            sVec3 tempPos;

            Vec3_MulMat(&tempPos, (sVec3 *) &linePoint[i], pMat);
            Vec3_Add((sVec3 *) &linePoint[i], &tempPos, pPos);
        } else {
            Vec3_AddEq((sVec3 *) &linePoint[i], pPos);
        }
    }

    Rdr_PrimSetLineColour(tPoint, pCol->r, pCol->g, pCol->b, pCol->a);
    Rdr_PrimSetLineColour(&linePoint[0], pCol->r, pCol->g, pCol->b, pCol->a);
    Rdr_PrimSetLineColour(&linePoint[2], pCol->r, pCol->g, pCol->b, pCol->a);
    Rdr_PrimSetLineColour(&linePoint[4], pCol->r, pCol->g, pCol->b, pCol->a);
    Rdr_PrimSetLineColour(&linePoint[6], pCol->r, pCol->g, pCol->b, pCol->a);

    Rdr_PrimAddLine(RDR_PRIMBUF_LINE, &prim, &linePoint[0]);
    Rdr_PrimAddLine(RDR_PRIMBUF_LINE, &prim, &linePoint[1]);
    Rdr_PrimAddLine(RDR_PRIMBUF_LINE, &prim, &linePoint[2]);
    Rdr_PrimAddLine(RDR_PRIMBUF_LINE, &prim, &linePoint[4]);
    Rdr_PrimAddLine(RDR_PRIMBUF_LINE, &prim, &linePoint[5]);
    Rdr_PrimAddLine(RDR_PRIMBUF_LINE, &prim, &linePoint[6]);

    Vec3_Copy((sVec3 *) &tPoint[0], (sVec3 *) &linePoint[3]);
    Vec3_Copy((sVec3 *) &tPoint[1], (sVec3 *) &linePoint[0]);
    Rdr_PrimAddLine(RDR_PRIMBUF_LINE, &prim, tPoint);

    Vec3_Copy((sVec3 *) &tPoint[0], (sVec3 *) &linePoint[7]);
    Vec3_Copy((sVec3 *) &tPoint[1], (sVec3 *) &linePoint[4]);
    Rdr_PrimAddLine(RDR_PRIMBUF_LINE, &prim, tPoint);

    Vec3_Copy((sVec3 *) &tPoint[0], (sVec3 *) &linePoint[0]);
    Vec3_Copy((sVec3 *) &tPoint[1], (sVec3 *) &linePoint[4]);
    Rdr_PrimAddLine(RDR_PRIMBUF_LINE, &prim, tPoint);

    Vec3_Copy((sVec3 *) &tPoint[0], (sVec3 *) &linePoint[1]);
    Vec3_Copy((sVec3 *) &tPoint[1], (sVec3 *) &linePoint[5]);
    Rdr_PrimAddLine(RDR_PRIMBUF_LINE, &prim, tPoint);

    Vec3_Copy((sVec3 *) &tPoint[0], (sVec3 *) &linePoint[2]);
    Vec3_Copy((sVec3 *) &tPoint[1], (sVec3 *) &linePoint[6]);
    Rdr_PrimAddLine(RDR_PRIMBUF_LINE, &prim, tPoint);

    Vec3_Copy((sVec3 *) &tPoint[0], (sVec3 *) &linePoint[3]);
    Vec3_Copy((sVec3 *) &tPoint[1], (sVec3 *) &linePoint[7]);
    Rdr_PrimAddLine(RDR_PRIMBUF_LINE, &prim, tPoint);
}

/*
================
Dbg_DrawBoxCentred

A wireframe box centred on pPos, turned by pMat if given. Length runs along X, height along Y, and width along Z
================
*/
void Dbg_DrawBoxCentred(sVec3 *pPos, sMat33 *pMat, f32 width, f32 length, f32 height, sRdrRGBA *pCol)
{
    u32 i;
    sRdrPrimBufEntry prim;
    f32 halfWidth = width * 0.5f;
    f32 halfLength = length * 0.5f;
    f32 halfHeight = height * 0.5f;
    sRdrPBVFLine tPoint[2];
    sRdrPBVFLine linePoint[8] = {
        { halfLength, -halfHeight, halfWidth, 0 },
        { -halfLength, -halfHeight, halfWidth, 0 },
        { -halfLength, -halfHeight, -halfWidth, 0 },
        { halfLength, -halfHeight, -halfWidth, 0 },
        { halfLength, halfHeight, halfWidth, 0 },
        { -halfLength, halfHeight, halfWidth, 0 },
        { -halfLength, halfHeight, -halfWidth, 0 },
        { halfLength, halfHeight, -halfWidth, 0 }
    };

    Rdr_PrimInitLinePersp(&prim);

    for (i = 0; i < 8; i++) {
        if (pMat) {
            sVec3 tempPos;

            Vec3_MulMat(&tempPos, (sVec3 *) &linePoint[i], pMat);
            Vec3_Add((sVec3 *) &linePoint[i], &tempPos, pPos);
        } else {
            Vec3_AddEq((sVec3 *) &linePoint[i], pPos);
        }
    }

    Rdr_PrimSetLineColour(tPoint, pCol->r, pCol->g, pCol->b, pCol->a);
    Rdr_PrimSetLineColour(&linePoint[0], pCol->r, pCol->g, pCol->b, pCol->a);
    Rdr_PrimSetLineColour(&linePoint[1], pCol->r, pCol->g, pCol->b, pCol->a);
    Rdr_PrimSetLineColour(&linePoint[2], pCol->r, pCol->g, pCol->b, pCol->a);
    Rdr_PrimSetLineColour(&linePoint[3], pCol->r, pCol->g, pCol->b, pCol->a);
    Rdr_PrimSetLineColour(&linePoint[4], pCol->r, pCol->g, pCol->b, pCol->a);
    Rdr_PrimSetLineColour(&linePoint[5], pCol->r, pCol->g, pCol->b, pCol->a);
    Rdr_PrimSetLineColour(&linePoint[6], pCol->r, pCol->g, pCol->b, pCol->a);
    // BUG: Rdr_PrimSetLineColour sets two vertices, so this writes past the end of linePoint
    Rdr_PrimSetLineColour(&linePoint[7], pCol->r, pCol->g, pCol->b, pCol->a);

    Rdr_PrimAddLine(RDR_PRIMBUF_LINE, &prim, &linePoint[0]);
    Rdr_PrimAddLine(RDR_PRIMBUF_LINE, &prim, &linePoint[1]);
    Rdr_PrimAddLine(RDR_PRIMBUF_LINE, &prim, &linePoint[2]);
    Rdr_PrimAddLine(RDR_PRIMBUF_LINE, &prim, &linePoint[4]);
    Rdr_PrimAddLine(RDR_PRIMBUF_LINE, &prim, &linePoint[5]);
    Rdr_PrimAddLine(RDR_PRIMBUF_LINE, &prim, &linePoint[6]);

    Vec3_Copy((sVec3 *) &tPoint[0], (sVec3 *) &linePoint[3]);
    Vec3_Copy((sVec3 *) &tPoint[1], (sVec3 *) &linePoint[0]);
    Rdr_PrimAddLine(RDR_PRIMBUF_LINE, &prim, tPoint);

    Vec3_Copy((sVec3 *) &tPoint[0], (sVec3 *) &linePoint[7]);
    Vec3_Copy((sVec3 *) &tPoint[1], (sVec3 *) &linePoint[4]);
    Rdr_PrimAddLine(RDR_PRIMBUF_LINE, &prim, tPoint);

    Vec3_Copy((sVec3 *) &tPoint[0], (sVec3 *) &linePoint[0]);
    Vec3_Copy((sVec3 *) &tPoint[1], (sVec3 *) &linePoint[4]);
    Rdr_PrimAddLine(RDR_PRIMBUF_LINE, &prim, tPoint);

    Vec3_Copy((sVec3 *) &tPoint[0], (sVec3 *) &linePoint[1]);
    Vec3_Copy((sVec3 *) &tPoint[1], (sVec3 *) &linePoint[5]);
    Rdr_PrimAddLine(RDR_PRIMBUF_LINE, &prim, tPoint);

    Vec3_Copy((sVec3 *) &tPoint[0], (sVec3 *) &linePoint[2]);
    Vec3_Copy((sVec3 *) &tPoint[1], (sVec3 *) &linePoint[6]);
    Rdr_PrimAddLine(RDR_PRIMBUF_LINE, &prim, tPoint);

    Vec3_Copy((sVec3 *) &tPoint[0], (sVec3 *) &linePoint[3]);
    Vec3_Copy((sVec3 *) &tPoint[1], (sVec3 *) &linePoint[7]);
    Rdr_PrimAddLine(RDR_PRIMBUF_LINE, &prim, tPoint);
}

/*
================
Dbg_DrawCircle

A twelve-sided circle of the given radius in the horizontal plane around pPos, turned by pMat if given. Draws only half of it when
isSemicircle is TRUE
================
*/
void Dbg_DrawCircle(sVec3 *pPos, sMat33 *pMat, f32 radius, sRdrRGBA *pCol, BOOL isSemicircle)
{
    sRdrPrimBufEntry prim;
    sRdrPBVFLine tPoint[2];
    u32 i;
    u32 numPoints = 12;
    sVec3 circlePoint[12] = {
        { radius, 0.0f, 0.0f },
        { radius * 0.8660254f, 0.0f, radius * 0.5f },
        { radius * 0.5f, 0.0f, radius * 0.8660254f },
        { 0.0f, 0.0f, radius },
        { -radius * 0.5f, 0.0f, radius * 0.8660254f },
        { -radius * 0.8660254f, 0.0f, radius * 0.5f },
        { -radius, 0.0f, 0.0f },
        { -radius * 0.8660254f, 0.0f, -radius * 0.5f },
        { -radius * 0.5f, 0.0f, -radius * 0.8660254f },
        { 0.0f, 0.0f, -radius },
        { radius * 0.5f, 0.0f, -radius * 0.8660254f },
        { radius * 0.8660254f, 0.0f, -radius * 0.5f }
    };
    sVec3 newPoint[12];

    if (isSemicircle) {
        numPoints = 6;
    }

    Rdr_PrimInitLinePersp(&prim);

    for (i = 0; i < numPoints; i++) {
        if (pMat) {
            sVec3 tempPos;

            Vec3_MulMat(&tempPos, &circlePoint[i], pMat);
            Vec3_Add(&newPoint[i], &tempPos, pPos);
        } else {
            Vec3_Add(&newPoint[i], &circlePoint[i], pPos);
        }
    }

    Rdr_PrimSetLineColour(tPoint, pCol->r, pCol->g, pCol->b, pCol->a);

    for (i = 0; i < numPoints; i++) {
        Vec3_Copy((sVec3 *) &tPoint[0], &newPoint[i]);
        // BUG: when isSemicircle is TRUE, the last segment reads newPoint[6], which was not filled in
        Vec3_Copy((sVec3 *) &tPoint[1], &newPoint[(i + 1) % 12]);
        Rdr_PrimAddLine(RDR_PRIMBUF_LINE, &prim, tPoint);
    }
}

/*
================
Dbg_DrawSphere

A wireframe sphere of three crossing circles around pPos, turned by pMat if given. Draws only half of the two vertical circles when
isHemisphere is TRUE
================
*/
void Dbg_DrawSphere(sVec3 *pPos, sMat33 *pMat, f32 radius, sRdrRGBA *pCol, BOOL isHemisphere)
{
    sMat33 rotX90 = {
        1.0f, 0.0f, 0.0f,
        0.0f, 0.0f, 1.0f,
        0.0f, -1.0f, 0.0f
    };
    sMat33 rotX270 = {
        1.0f, 0.0f, 0.0f,
        0.0f, 0.0f, -1.0f,
        0.0f, 1.0f, 0.0f
    };
    sMat33 rotY90 = {
        0.0f, 0.0f, 1.0f,
        0.0f, -1.0f, 0.0f,
        1.0f, 0.0f, 0.0f
    };
    sMat33 rotYX;
    sMat33 rotMat;

    Dbg_DrawCircle(pPos, pMat, radius, pCol, FALSE);

    if (pMat) {
        Mat33_Mul(&rotMat, &rotX270, pMat);
    } else {
        Mat33_Copy(&rotMat, &rotX270);
    }

    Dbg_DrawCircle(pPos, &rotMat, radius, pCol, isHemisphere);

    Mat33_Mul(&rotYX, &rotX90, &rotY90);
    if (pMat) {
        Mat33_Mul(&rotMat, &rotYX, pMat);
    } else {
        Mat33_Copy(&rotMat, &rotYX);
    }

    Dbg_DrawCircle(pPos, &rotMat, radius, pCol, isHemisphere);
}

/*
================
Dbg_DrawCylinder

A wireframe cylinder resting on pPos, turned by pMat if given, with four vertical lines between its top and bottom circles
================
*/
void Dbg_DrawCylinder(sVec3 *pPos, sMat33 *pMat, f32 radius, f32 height, sRdrRGBA *pCol)
{
    u32 i;
    sRdrPrimBufEntry prim;
    sVec3 newPos = *pPos;
    sRdrPBVFLine linePoint[8] = {
        { radius, 0.0f, 0.0f, 0 },
        { radius, height, 0.0f, 0 },
        { -radius, 0.0f, 0.0f, 0 },
        { -radius, height, 0.0f, 0 },
        { 0.0f, 0.0f, radius, 0 },
        { 0.0f, height, radius, 0 },
        { 0.0f, 0.0f, -radius, 0 },
        { 0.0f, height, -radius, 0 }
    };

    Rdr_PrimInitLinePersp(&prim);
    Dbg_DrawCircle(pPos, pMat, radius, pCol, FALSE);

    // BUG: shifts the top circle along world Y instead of pMat's Y axis
    newPos.y += height;
    Dbg_DrawCircle(&newPos, pMat, radius, pCol, FALSE);

    for (i = 0; i < 8; i++) {
        if (pMat) {
            sVec3 tempPos;

            Vec3_MulMat(&tempPos, (sVec3 *) &linePoint[i], pMat);
            Vec3_Add((sVec3 *) &linePoint[i], &tempPos, pPos);
        } else {
            Vec3_AddEq((sVec3 *) &linePoint[i], pPos);
        }
    }

    for (i = 0; i < 8; i += 2) {
        Rdr_PrimSetLineColour(&linePoint[i], pCol->r, pCol->g, pCol->b, pCol->a);
        Rdr_PrimAddLine(RDR_PRIMBUF_LINE, &prim, &linePoint[i]);
    }
}

/*
================
Dbg_DrawCylinderCentred

A wireframe cylinder centred on pPos, turned by pMat if given, with four vertical lines between its top and bottom circles
================
*/
void Dbg_DrawCylinderCentred(sVec3 *pPos, sMat33 *pMat, f32 radius, f32 height, sRdrRGBA *pCol)
{
    u32 i;
    sRdrPrimBufEntry prim;
    f32 halfHeight = height * 0.5f;
    sVec3 newPos = *pPos;
    sRdrPBVFLine linePoint[8] = {
        { radius, -halfHeight, 0.0f, 0 },
        { radius, halfHeight, 0.0f, 0 },
        { -radius, -halfHeight, 0.0f, 0 },
        { -radius, halfHeight, 0.0f, 0 },
        { 0.0f, -halfHeight, radius, 0 },
        { 0.0f, halfHeight, radius, 0 },
        { 0.0f, -halfHeight, -radius, 0 },
        { 0.0f, halfHeight, -radius, 0 }
    };

    Rdr_PrimInitLinePersp(&prim);

    // BUG: shifts both circles along world Y instead of pMat's Y axis
    newPos.y -= halfHeight;
    Dbg_DrawCircle(&newPos, pMat, radius, pCol, FALSE);

    newPos.y += height;
    Dbg_DrawCircle(&newPos, pMat, radius, pCol, FALSE);

    for (i = 0; i < 8; i++) {
        if (pMat) {
            sVec3 tempPos;

            Vec3_MulMat(&tempPos, (sVec3 *) &linePoint[i], pMat);
            Vec3_Add((sVec3 *) &linePoint[i], &tempPos, pPos);
        } else {
            Vec3_AddEq((sVec3 *) &linePoint[i], pPos);
        }
    }

    for (i = 0; i < 8; i += 2) {
        Rdr_PrimSetLineColour(&linePoint[i], pCol->r, pCol->g, pCol->b, pCol->a);
        Rdr_PrimAddLine(RDR_PRIMBUF_LINE, &prim, &linePoint[i]);
    }
}

/*
================
Dbg_DrawCone

A wireframe cone resting on pPos, turned by pMat if given, with its tip at height along Y and eight lines to its base circle
================
*/
void Dbg_DrawCone(sVec3 *pPos, sMat33 *pMat, f32 radius, f32 height, sRdrRGBA *pCol)
{
    u32 i;
    sRdrPrimBufEntry prim;
    sRdrPBVFLine tPoint[2];
    f32 radius45 = radius * 0.70710678f;
    sVec3 linePoint[9] = {
        { 0.0f, height, 0.0f },
        { radius, 0.0f, 0.0f },
        { -radius, 0.0f, 0.0f },
        { 0.0f, 0.0f, radius },
        { 0.0f, 0.0f, -radius },
        { radius45, 0.0f, radius45 },
        { radius45, 0.0f, -radius45 },
        { -radius45, 0.0f, radius45 },
        { -radius45, 0.0f, -radius45 }
    };

    Rdr_PrimInitLinePersp(&prim);
    Dbg_DrawCircle(pPos, pMat, radius, pCol, FALSE);

    for (i = 0; i < 9; i++) {
        if (pMat) {
            sVec3 tempPos;

            Vec3_MulMat(&tempPos, &linePoint[i], pMat);
            Vec3_Add(&linePoint[i], &tempPos, pPos);
        } else {
            Vec3_AddEq(&linePoint[i], pPos);
        }
    }

    Vec3_Copy((sVec3 *) &tPoint[0], &linePoint[0]);
    Rdr_PrimSetLineColour(tPoint, pCol->r, pCol->g, pCol->b, pCol->a);

    for (i = 0; i < 8; i++) {
        Vec3_Copy((sVec3 *) &tPoint[1], &linePoint[i + 1]);
        Rdr_PrimAddLine(RDR_PRIMBUF_LINE, &prim, tPoint);
    }
}

/*
================
Dbg_DrawConeAngle

A wireframe cone starting at pPos along +Z of length height, turned by pMat, with half-angle angle and eight lines to its base circle
================
*/
void Dbg_DrawConeAngle(sVec3 *pPos, sMat33 *pMat, tAngle angle, f32 height, sRdrRGBA *pCol)
{
    u32 i;
    sRdrPrimBufEntry prim;
    sRdrPBVFLine tPoint[2];
    sVec3 newPos = *pPos;
    f32 radius = height * Math_Tan(angle);
    f32 radius45 = radius * 0.70710678f;
    sMat33 rotX90 = {
        1.0f, 0.0f, 0.0f,
        0.0f, 0.0f, 1.0f,
        0.0f, -1.0f, 0.0f
    };
    sVec3 linePoint[9] = {
        { 0.0f, 0.0f, 0.0f },
        { radius, 0.0f, height },
        { -radius, 0.0f, height },
        { 0.0f, radius, height },
        { 0.0f, -radius, height },
        { radius45, radius45, height },
        { radius45, -radius45, height },
        { -radius45, radius45, height },
        { -radius45, -radius45, height }
    };
    sMat33 mat;
    sVec3 tempPos;

    Rdr_PrimInitLinePersp(&prim);

    // BUG: dereferences pMat even when it is NULL
    Mat33_Mul(&mat, &rotX90, pMat);

    newPos.x = 0.0f;
    newPos.y = 0.0f;
    newPos.z = height;
    Vec3_MulMat(&tempPos, &newPos, pMat);
    Vec3_AddEq(&tempPos, pPos);
    Dbg_DrawCircle(&tempPos, &mat, radius, pCol, FALSE);

    for (i = 0; i < 9; i++) {
        if (pMat) {
            Vec3_MulMat(&tempPos, &linePoint[i], pMat);
            Vec3_Add(&linePoint[i], &tempPos, pPos);
        } else {
            Vec3_AddEq(&linePoint[i], pPos);
        }
    }

    Vec3_Copy((sVec3 *) &tPoint[0], &linePoint[0]);
    Rdr_PrimSetLineColour(tPoint, pCol->r, pCol->g, pCol->b, pCol->a);

    for (i = 0; i < 8; i++) {
        Vec3_Copy((sVec3 *) &tPoint[1], &linePoint[i + 1]);
        Rdr_PrimAddLine(RDR_PRIMBUF_LINE, &prim, tPoint);
    }
}

/*
================
Dbg_DrawAxes

Three arrowed coordinate axes of length size at the world origin: X in red, Y in green, Z in blue
================
*/
void Dbg_DrawAxes(f32 size)
{
    u32 i;
    u32 j;
    sRdrPrimBufEntry prim;
    sRdrPBVFLine tPoint[2];
    u8 colour[3][3] = {
        { 127, 0, 0 },
        { 0, 127, 0 },
        { 0, 0, 127 }
    };
    sVec3 linePoint[12] = {
        { size, 0.0f, 0.0f },
        { -size * 0.1f, 0.0f, 0.0f },
        { size * 0.98f, size * 0.02f, 0.0f },
        { size * 0.98f, -size * 0.02f, 0.0f },
        { 0.0f, size, 0.0f },
        { 0.0f, -size * 0.1f, 0.0f },
        { size * 0.02f, size * 0.98f, 0.0f },
        { -size * 0.02f, size * 0.98f, 0.0f },
        { 0.0f, 0.0f, size },
        { 0.0f, 0.0f, -size * 0.1f },
        { size * 0.02f, 0.0f, size * 0.98f },
        { -size * 0.02f, 0.0f, size * 0.98f }
    };

    Rdr_PrimInitLinePersp(&prim);

    for (i = 0; i < 3; i++) {
        Vec3_Copy((sVec3 *) &tPoint[0], &linePoint[i * 4]);
        Rdr_PrimSetLineColour(tPoint, colour[i][0], colour[i][1], colour[i][2], 63);
        for (j = 1; j < 4; j++) {
            Vec3_Copy((sVec3 *) &tPoint[1], &linePoint[i * 4 + j]);
            Rdr_PrimAddLine(RDR_PRIMBUF_LINE, &prim, tPoint);
        }
    }
}

/*
================
Dbg_DrawAlignedAxes

Three arrowed coordinate axes of length size at pPos, turned by pMat if given: X in red, Y in green, Z in blue
================
*/
void Dbg_DrawAlignedAxes(sVec3 *pPos, sMat33 *pMat, f32 size)
{
    u32 i;
    u32 j;
    sRdrPrimBufEntry prim;
    sRdrPBVFLine tPoint[2];
    u8 colour[3][3] = {
        { 127, 0, 0 },
        { 0, 127, 0 },
        { 0, 0, 127 }
    };
    sVec3 linePoint[12] = {
        { size, 0.0f, 0.0f },
        { -size * 0.1f, 0.0f, 0.0f },
        { size * 0.98f, size * 0.02f, 0.0f },
        { size * 0.98f, -size * 0.02f, 0.0f },
        { 0.0f, size, 0.0f },
        { 0.0f, -size * 0.1f, 0.0f },
        { size * 0.02f, size * 0.98f, 0.0f },
        { -size * 0.02f, size * 0.98f, 0.0f },
        { 0.0f, 0.0f, size },
        { 0.0f, 0.0f, -size * 0.1f },
        { size * 0.02f, 0.0f, size * 0.98f },
        { -size * 0.02f, 0.0f, size * 0.98f }
    };

    for (i = 0; i < 12; i++) {
        if (pMat) {
            sVec3 tempPos;

            Vec3_MulMat(&tempPos, &linePoint[i], pMat);
            Vec3_Add(&linePoint[i], &tempPos, pPos);
        } else {
            Vec3_AddEq(&linePoint[i], pPos);
        }
    }

    Rdr_PrimInitLinePersp(&prim);

    for (i = 0; i < 3; i++) {
        Vec3_Copy((sVec3 *) &tPoint[0], &linePoint[i * 4]);
        Rdr_PrimSetLineColour(tPoint, colour[i][0], colour[i][1], colour[i][2], 63);
        for (j = 1; j < 4; j++) {
            Vec3_Copy((sVec3 *) &tPoint[1], &linePoint[i * 4 + j]);
            Rdr_PrimAddLine(RDR_PRIMBUF_LINE, &prim, tPoint);
        }
    }
}

/*
================
Dbg_DrawTimerBar

A vertical bar 6 pixels wide at (posX, posY) showing frameCount as a share of one frame (262.5 scanlines) in the screen's height, in
colour argb
================
*/
void Dbg_DrawTimerBar(f32 posX, f32 posY, u32 frameCount, u32 argb)
{
    f32 percent;
    f32 wd;
    f32 ht;
    sRdrPrimBufEntry temp_sp;
    sRdrPBVFSprite temp_spv[4];

    percent = frameCount / 262.5f;
    wd = 6.0f;
    ht = gRdr.drawHt * percent;

    Rdr_PrimInitSpritePersp(&temp_sp);

    argb = (argb & 0xFEFEFEFE) >> 1;
    temp_spv[0].colDiff = argb;
    temp_spv[1].colDiff = argb;
    temp_spv[2].colDiff = argb;
    temp_spv[3].colDiff = argb;

    temp_sp.prim.pTexObj[0] = gpWhiteTexture;
    Rdr_PrimSetSpritePos(temp_spv, posX, posY, wd, ht);
    Rdr_PrimSetSpriteUV(temp_spv, 0.0f, 0.0f, 1.0f, 1.0f);
    Rdr_PrimAddSprite(RDR_PRIMBUF_SPRITE, &temp_sp, temp_spv);
}

/*
================
Dbg_DrawLight

Draws a light as a sphere of radius 50 in pCol and a white arrow pointing along its +Z axis
================
*/
void Dbg_DrawLight(sVec3 *pPos, sMat33 *pMat, sRdrRGBA *pCol)
{
    sRdrRGBA white = { 255, 255, 255, 255 };

    Dbg_DrawSphere(pPos, pMat, 50.0f, pCol, FALSE);
    Dbg_DrawArrow(pPos, pMat, 75.0f, &white, 5);
}

/*
================
Dbg_DrawCamera

Draws a camera as a cube of side 50 in pCol and a white arrow pointing along its +Z axis
================
*/
void Dbg_DrawCamera(sVec3 *pPos, sMat33 *pMat, sRdrRGBA *pCol)
{
    sRdrRGBA white = { 255, 255, 255, 255 };

    Dbg_DrawBoxCentred(pPos, pMat, 50.0f, 50.0f, 50.0f, pCol);
    Dbg_DrawArrow(pPos, pMat, 75.0f, &white, 5);
}

/*
================
Dbg_DrawHelper

Draws one of the level's helpers, a shape that was left in it as a mark: a box, a sphere or a cylinder, and a cross for the other kinds. A
number that is too large means the last one. pHelperData may be NULL
================
*/
void Dbg_DrawHelper(u32 *pHelperData, u32 helperID)
{
    u32 numHelpers;
    sRdrRGBA colour = { 255, 255, 0, 255 };
    sObjOldHelper *pHelper;
    sObjOldHelper **ppHelper; // our name

    if (pHelperData) {
        numHelpers = pHelperData[0];

        if (helperID >= numHelpers) {
            helperID = numHelpers - 1;
        }

        ppHelper = (sObjOldHelper **) (pHelperData + 1);
        pHelper = ppHelper[helperID];

        switch (pHelper->type) {
        case 2:
            Dbg_DrawBox(&pHelper->pos, NULL, pHelper->params.box.length, pHelper->params.box.width, pHelper->params.box.height, &colour);
            break;
        case 4:
            Dbg_DrawSphere(&pHelper->pos, NULL, pHelper->params.sphere.radius, &colour, pHelper->params.sphere.isHemisphere);
            break;
        case 3:
            Dbg_DrawCylinder(&pHelper->pos, NULL, pHelper->params.cylinder.radius, pHelper->params.cylinder.height, &colour);
            break;
        default:
            Dbg_DrawCross(&pHelper->pos, NULL, 10.0f, &colour, 0);
            break;
        }
    }
}
