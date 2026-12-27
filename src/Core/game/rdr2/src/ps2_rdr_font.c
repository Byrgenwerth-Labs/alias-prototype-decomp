// ps2_rdr_font.c -- text for debugging: draws it into the picture and measures its width

#include "common.h"
#include "Core/game/maths/inc/ps2_vecmat.h"
#include "Core/game/rdr2/inc/ps2_rdr_primbuffers.h"

// how wide each letter is, and where it begins in its square of 16 pixels. The first letter is the space, and 128 on are the slanted ones
f32 gaPixelSize[256] = {
    16.0f, 2.0f, 7.0f, 8.0f, 7.0f, 9.0f, 9.0f, 2.0f, 6.0f, 6.0f, 6.0f, 7.0f, 3.0f, 6.0f, 3.0f, 8.0f, 7.0f, 8.0f,
    7.0f, 6.0f, 8.0f, 6.0f, 7.0f, 7.0f, 7.0f, 7.0f, 3.0f, 3.0f, 8.0f, 8.0f, 8.0f, 7.0f, 8.0f, 9.0f, 7.0f, 8.0f,
    8.0f, 7.0f, 7.0f, 8.0f, 7.0f, 7.0f, 6.0f, 8.0f, 7.0f, 8.0f, 7.0f, 8.0f, 7.0f, 10.0f, 8.0f, 7.0f, 9.0f, 7.0f,
    9.0f, 9.0f, 9.0f, 9.0f, 9.0f, 5.0f, 8.0f, 5.0f, 8.0f, 9.0f, 3.0f, 8.0f, 8.0f, 7.0f, 7.0f, 7.0f, 8.0f, 7.0f,
    7.0f, 5.0f, 6.0f, 7.0f, 5.0f, 8.0f, 7.0f, 8.0f, 7.0f, 7.0f, 6.0f, 7.0f, 7.0f, 7.0f, 8.0f, 8.0f, 8.0f, 8.0f,
    7.0f, 6.0f, 1.0f, 6.0f, 8.0f, 16.0f, 16.0f, 16.0f, 16.0f, 16.0f, 16.0f, 16.0f, 16.0f, 16.0f, 16.0f, 16.0f,
    16.0f, 16.0f, 16.0f, 16.0f, 16.0f, 16.0f, 16.0f, 16.0f, 16.0f, 16.0f, 16.0f, 16.0f, 16.0f, 16.0f, 16.0f, 16.0f,
    16.0f, 16.0f, 16.0f, 16.0f, 16.0f, 16.0f, 16.0f, 5.0f, 6.0f, 9.0f, 9.0f, 9.0f, 9.0f, 3.0f, 5.0f, 5.0f, 7.0f,
    8.0f, 6.0f, 7.0f, 4.0f, 7.0f, 7.0f, 7.0f, 9.0f, 8.0f, 7.0f, 9.0f, 8.0f, 8.0f, 8.0f, 8.0f, 5.0f, 7.0f, 8.0f,
    8.0f, 8.0f, 8.0f, 10.0f, 10.0f, 10.0f, 8.0f, 10.0f, 10.0f, 10.0f, 10.0f, 10.0f, 9.0f, 11.0f, 11.0f, 10.0f,
    11.0f, 11.0f, 9.0f, 9.0f, 8.0f, 10.0f, 9.0f, 9.0f, 11.0f, 11.0f, 11.0f, 10.0f, 10.0f, 9.0f, 6.0f, 5.0f, 6.0f,
    7.0f, 10.0f, 4.0f, 9.0f, 9.0f, 9.0f, 9.0f, 10.0f, 9.0f, 10.0f, 9.0f, 7.0f, 8.0f, 9.0f, 7.0f, 10.0f, 10.0f,
    10.0f, 10.0f, 10.0f, 9.0f, 8.0f, 7.0f, 9.0f, 11.0f, 11.0f, 11.0f, 11.0f, 9.0f, 6.0f, 5.0f, 7.0f, 9.0f, 16.0f,
    16.0f, 16.0f, 16.0f, 16.0f, 16.0f, 16.0f, 16.0f, 16.0f, 16.0f, 16.0f, 16.0f, 16.0f, 16.0f, 16.0f, 16.0f, 16.0f,
    16.0f, 16.0f, 16.0f, 16.0f, 16.0f, 16.0f, 16.0f, 16.0f, 16.0f, 16.0f, 16.0f, 16.0f, 16.0f, 16.0f, 16.0f, 16.0f
};
f32 gaPixelOffset[256] = {
    0.0f, 8.0f, 6.0f, 5.0f, 6.0f, 4.0f, 5.0f, 8.0f, 7.0f, 5.0f, 6.0f, 5.0f, 8.0f, 6.0f, 8.0f, 5.0f, 5.0f, 6.0f,
    6.0f, 6.0f, 5.0f, 6.0f, 5.0f, 6.0f, 5.0f, 5.0f, 8.0f, 8.0f, 5.0f, 5.0f, 5.0f, 6.0f, 5.0f, 4.0f, 6.0f, 5.0f,
    6.0f, 6.0f, 6.0f, 5.0f, 6.0f, 6.0f, 6.0f, 6.0f, 6.0f, 5.0f, 6.0f, 5.0f, 6.0f, 5.0f, 6.0f, 6.0f, 4.0f, 6.0f,
    4.0f, 4.0f, 4.0f, 4.0f, 5.0f, 8.0f, 5.0f, 5.0f, 5.0f, 4.0f, 7.0f, 5.0f, 5.0f, 6.0f, 5.0f, 5.0f, 5.0f, 5.0f,
    6.0f, 6.0f, 5.0f, 6.0f, 6.0f, 5.0f, 6.0f, 5.0f, 6.0f, 5.0f, 7.0f, 6.0f, 5.0f, 6.0f, 5.0f, 4.0f, 5.0f, 5.0f,
    5.0f, 6.0f, 8.0f, 6.0f, 5.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 6.0f, 6.0f, 4.0f, 4.0f, 4.0f, 3.0f, 7.0f, 7.0f, 5.0f, 5.0f, 4.0f, 3.0f, 5.0f, 5.0f, 4.0f,
    4.0f, 4.0f, 3.0f, 4.0f, 4.0f, 3.0f, 4.0f, 4.0f, 4.0f, 4.0f, 5.0f, 3.0f, 4.0f, 3.0f, 3.0f, 4.0f, 3.0f, 2.0f,
    3.0f, 4.0f, 3.0f, 3.0f, 3.0f, 3.0f, 3.0f, 4.0f, 2.0f, 2.0f, 2.0f, 2.0f, 2.0f, 3.0f, 3.0f, 4.0f, 3.0f, 4.0f,
    4.0f, 3.0f, 4.0f, 3.0f, 3.0f, 4.0f, 3.0f, 3.0f, 6.0f, 3.0f, 4.0f, 1.0f, 6.0f, 3.0f, 3.0f, 3.0f, 3.0f, 3.0f,
    4.0f, 3.0f, 3.0f, 4.0f, 3.0f, 3.0f, 3.0f, 2.0f, 2.0f, 2.0f, 2.0f, 3.0f, 3.0f, 4.0f, 4.0f, 4.0f, 3.0f, 3.0f,
    2.0f, 2.0f, 3.0f, 5.0f, 5.0f, 3.0f, 3.0f
};
sRdrTexture *gpFntTex;
sRdrPrimBufEntry gPrimBufEntry;
static char vstr[1024];
static sRdrRGBA gFntClr;

/*
================
Rdr_FntInit

Loads the letters, and sets white as the colour
================
*/
void Rdr_FntInit(void)
{
    gpFntTex = Res_Load("fontalpha2_sp.tex", NULL, "fontalpha2_sp.tex");
    Rdr_TextureConstruct(gpFntTex);

    memset(&gPrimBufEntry, 0, sizeof(sRdrPrimBufEntry));
    Rdr_PrimInitSpriteOrtho(&gPrimBufEntry);
    gPrimBufEntry.basicPrimType = RDR_BASICPRIMSHADER_ALPHABLEND;
    gPrimBufEntry.prim.pTexObj[0] = gpFntTex;

    Rdr_FntSetClr(255, 255, 255, 255);
}

/*
================
Rdr_FntTerm

Does nothing
================
*/
void Rdr_FntTerm(void)
{
}

/*
================
Rdr_FntSetClr

The colour of all text from now on. Each part goes from 0 to 255
================
*/
void Rdr_FntSetClr(u8 r, u8 g, u8 b, u8 a)
{
    gFntClr.a = a;
    gFntClr.r = r;
    gFntClr.g = g;
    gFntClr.b = b;
}

/*
================
Rdr_FntPrintf

Writes text with its top left at (sx, sy), like printf, and returns how many pixels wide its last line is. The text has room for 1,023 letters
================
*/
s32 Rdr_FntPrintf(s32 sx, s32 sy, char *fmt, ...)
{
    sRdrPBVFSprite vert[4];
    f32 scale = 1.0f;
    int italic = 0;
    f32 x = (f32) sx;
    f32 y = (f32) sy;
    f32 startX = x;
    f32 size;
    f32 ySize = 16.0f;
    f32 u;
    f32 v;
    f32 s = 1.0f / 16.0f;
    f32 t = 1.0f / 256.0f;
    f32 su;
    s32 lp;
    va_list args; // our name

    Rdr_PrimSetSpriteColour(vert, gFntClr.r, gFntClr.g, gFntClr.b, gFntClr.a);

    va_start(args, fmt);
    vsprintf(vstr, fmt, args);
    va_end(args);

    for (lp = 0; lp < (s32) strlen(vstr); lp++) {
        char chr = vstr[lp];
        int index;    // our name

        if (chr == ' ') {
            v = 0.0f;
            u = 0.0f;
            size = ySize * 0.5f;
            su = 1.0f / 16.0f;
        } else if (chr == '\n') {
            y += ySize;
            x = startX;
            continue;
        } else {
            u = (f32) (chr & 0xF) * s;
            v = (f32) ((chr - 32) >> 4) * s;
            v += t;    // the squares' first row stays out

            index = chr - 32;
            if (italic) {
                index += 128;
            }

            u += (gaPixelOffset[index] - 1.0f) * t;
            size = gaPixelSize[index] + 2.0f;
            su = size * t;
        }

        Rdr_PrimSetSpritePos(vert, x, y, size * scale, ySize);
        Rdr_PrimSetSpriteUV(vert, u, v, su, s);
        Rdr_PrimAddSprite(RDR_PRIMBUF_SPRITE, &gPrimBufEntry, vert);
        x += size * scale;
    }

    return (s32) (x - startX);
}

/*
================
Rdr_FntStrlen

Returns how many pixels wide the longest line of the text is that Rdr_FntPrintf would write
================
*/
s32 Rdr_FntStrlen(char *fmt, ...)
{
    s32 lp;
    f32 scale;
    int italic;
    f32 x;
    f32 maxX;
    f32 size;
    f32 ySize;
    int index;

    scale = 1.0f;
    italic = 0;
    maxX = 0.0f;
    x = 0.0f;
    ySize = 16.0f;

    // BUG: the other arguments don't lie behind fmt on this machine, so what the text shows of them is wrong
    vsprintf(vstr, fmt, (va_list) (&fmt + 1));

    for (lp = 0; lp < (s32) strlen(vstr); lp++) {
        char chr = vstr[lp];

        if (chr == ' ') {
            size = ySize * 0.5f;
        } else if (chr == '\n') {
            if (x > maxX) {
                maxX = x;
            }
            x = 0.0f;
            continue;
        } else {
            index = chr - 32;
            if (italic) {
                index += 128;
            }
            size = gaPixelSize[index] + 2.0f;
        }

        x += size * scale;
    }

    if (x > maxX) {
        maxX = x;
    }

    return (s32) maxX;
}
