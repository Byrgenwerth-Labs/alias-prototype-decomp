// ps2_rdr_viewport.c -- the matrices that bring what the camera sees onto the picture

#include "common.h"
#include "Core/game/maths/inc/ps2_vecmat.h"

sMat44 gViewMatrix;
sMat44 gSXDViewMatrix;

/*
================
Rdr_ViewportInit

Sets the whole picture as the part that is drawn into
================
*/
void Rdr_ViewportInit(void)
{
    Rdr_SetViewport(2048.0f, 2048.0f, (f32) gRdr.drawWd, (f32) gRdr.drawHt, 0, 0x07FFFFFF);
}

/*
================
Rdr_SetViewport

xO and yO are the middle, zmin and zmax the depths of the farthest and the nearest point. gSXDViewMatrix is for a picture of half the size
================
*/
void Rdr_SetViewport(f32 xO, f32 yO, f32 width, f32 height, u32 zmin, u32 zmax)
{
    Mat44_SetIdentity(&gViewMatrix);

    gViewMatrix.Xx = width * 0.5f;
    gViewMatrix.Yy = -height * 0.5f;
    gViewMatrix.Zz = (f32) zmax;    // overwritten at once
    gViewMatrix.Zz = -(f32) zmax + (f32) zmin;
    gViewMatrix.Wx = xO;
    gViewMatrix.Wy = yO;
    gViewMatrix.Wz = (f32) zmax + (f32) zmin;

    Mat44_SetIdentity(&gSXDViewMatrix);

    gSXDViewMatrix.Xx = width * 0.25f;
    gSXDViewMatrix.Yy = -height * 0.25f;
    gSXDViewMatrix.Zz = -(f32) zmax + (f32) zmin;
    gSXDViewMatrix.Wx = xO;
    gSXDViewMatrix.Wy = yO;
    gSXDViewMatrix.Wz = (f32) zmax + (f32) zmin;
}
