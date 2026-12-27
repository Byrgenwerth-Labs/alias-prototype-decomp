// ps2_rdr_primbuffers.h -- lines and sprites for the buffers of primitives

#ifndef PS2_RDR_PRIMBUFFERS_H
#define PS2_RDR_PRIMBUFFERS_H

/*
================
Rdr_PrimInitLinePersp

A line in the world, without a texture
================
*/
static inline void Rdr_PrimInitLinePersp(sRdrPrimBufEntry *pPrim) // our name
{
    pPrim->basicPrimType = 0;
    pPrim->prim.primShader = RDR_PRIMSHADER_LINES;
    pPrim->persp = 1;
    pPrim->prim.pTexObj[0] = NULL;
}

/*
================
Rdr_PrimInitSpritePersp

A sprite in the world
================
*/
static inline void Rdr_PrimInitSpritePersp(sRdrPrimBufEntry *pPrim) // our name
{
    pPrim->basicPrimType = 0;
    pPrim->prim.primShader = RDR_PRIMSHADER_SPRITE;
    pPrim->persp = 1;
}

/*
================
Rdr_PrimInitSpriteOrtho

A sprite on the screen
================
*/
static inline void Rdr_PrimInitSpriteOrtho(sRdrPrimBufEntry *pPrim) // our name
{
    pPrim->basicPrimType = 0;
    pPrim->prim.primShader = RDR_PRIMSHADER_SPRITE;
    pPrim->persp = 0;
}

/*
================
Rdr_PrimAddLine
================
*/
static inline void Rdr_PrimAddLine(u32 bufferIndex, sRdrPrimBufEntry *pPrim, sRdrPBVFLine *pVert) // our name
{
    Rdr_PrimBufferAdd(bufferIndex, pPrim, 2, (u8 *) pVert);
}

/*
================
Rdr_PrimAddSprite
================
*/
static inline void Rdr_PrimAddSprite(u32 bufferIndex, sRdrPrimBufEntry *pPrim, sRdrPBVFSprite *pVert) // our name
{
    Rdr_PrimBufferAdd(bufferIndex, pPrim, 4, (u8 *) pVert);
}

/*
================
Rdr_PrimSetSpritePos

The four corners of a sprite on the screen
================
*/
static inline void Rdr_PrimSetSpritePos(sRdrPBVFSprite *pVert, float x, float y, float w, float h) // our name
{
    pVert[0].x = x;
    pVert[0].y = y;
    pVert[0].z = 1.0f;

    pVert[1].x = x + w;
    pVert[1].y = y;
    pVert[1].z = 1.0f;

    pVert[2].x = x;
    pVert[2].y = y + h;
    pVert[2].z = 1.0f;

    pVert[3].x = x + w;
    pVert[3].y = y + h;
    pVert[3].z = 1.0f;
}

/*
================
Rdr_PrimSetSpriteUV

Which part of the texture the sprite shows
================
*/
static inline void Rdr_PrimSetSpriteUV(sRdrPBVFSprite *pVert, float u, float v, float w, float h) // our name
{
    pVert[0].u = u;
    pVert[0].v = v;

    pVert[1].u = u + w;
    pVert[1].v = v;

    pVert[2].u = u;
    pVert[2].v = v + h;

    pVert[3].u = u + w;
    pVert[3].v = v + h;
}

/*
================
Rdr_PrimSetLineColour

One colour for both ends of a line. The hardware takes 128 for full, hence the half
================
*/
static inline void Rdr_PrimSetLineColour(sRdrPBVFLine *pVert, u8 r, u8 g, u8 b, u8 a) // our name
{
    u32 val = (a << 24) | (b << 16) | (g << 8) | r;

    val = (val & 0xFEFEFEFE) >> 1;

    pVert[0].colDiff = val;
    pVert[1].colDiff = val;
}

/*
================
Rdr_PrimSetSpriteColour

One colour for the four corners of a sprite
================
*/
static inline void Rdr_PrimSetSpriteColour(sRdrPBVFSprite *pVert, u32 r, u32 g, u32 b, u32 a) // our name
{
    u32 val = (a << 24) | (b << 16) | (g << 8) | r;

    val = (val & 0xFEFEFEFE) >> 1;

    pVert[0].colDiff = val;
    pVert[1].colDiff = val;
    pVert[2].colDiff = val;
    pVert[3].colDiff = val;
}

#endif
