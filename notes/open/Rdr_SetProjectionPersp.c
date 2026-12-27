// Rdr_SetProjectionPersp (Core/game/rdr2/src/ps2_rdr_Transformation.c, 920 bytes): 3 of 230 instructions differ, only by the division
//
// OPEN: only the division, in its third form: at 178720 the original has `b 17873C` with a `nop` in its slot, ours takes the `div.s f1,f1,f24`
// from there into the slot. The source is taken for right: NOTES.md, "The division".
/*
================
Rdr_SetProjectionPersp

Sets what the camera sees: fovY degrees high, aspect times as wide, from minViewZ to maxViewZ in front of it
================
*/
void Rdr_SetProjectionPersp(f32 fovY, f32 aspect, f32 minViewZ, f32 maxViewZ)
{
    sRdrProjectionParams *pProj = &gpCamera->projInfo;
    f32 ymin;
    f32 ymax;
    f32 xmin;
    f32 xmax;
    f32 fovX;
    f32 scrz;

    ymax = minViewZ * Math_Tan(DEG2ANGLE_65536(fovY * 0.5f));
    ymin = -ymax;

    xmin = ymin * aspect;
    xmax = ymax * aspect;

    fovX = (f32) Math_ArcTan(xmax / minViewZ) * (2.0f * (360.0f / 65536.0f));

    Rdr_Frustrum(&gpCamera->projMtx44_P, xmin, xmax, ymin, ymax, minViewZ, maxViewZ);

    gpCamera->dValX = (gRdr.drawWd * 0.5f) * gpCamera->projMtx44_P.Xx;
    gpCamera->dValY = -(gRdr.drawHt * 0.5f) * gpCamera->projMtx44_P.Yy;

    pProj->aspect = aspect;
    pProj->fovVert = fovY;
    pProj->fovHoriz = fovX;
    pProj->minViewZ = minViewZ;
    pProj->maxViewZ = maxViewZ;
    pProj->diff = maxViewZ - minViewZ;

    pProj->sinHalfFovV = Math_Sin(DEG2ANGLE_65536(fovY * 0.5f));
    pProj->sinHalfFovH = Math_Sin(DEG2ANGLE_65536(fovX * 0.5f));
    pProj->cosHalfFovV = Math_Cos(DEG2ANGLE_65536(fovY * 0.5f));
    pProj->cosHalfFovH = Math_Cos(DEG2ANGLE_65536(fovX * 0.5f));

    // how far away the picture would be if one pixel were 1 wide. The graphics chip can draw 2048 pixels to each side
    scrz = (gRdr.drawHt / ymax) * 0.5f * minViewZ;
    pProj->fovVertGB = (Math_ArcTan(2048.0f / scrz) * 2.0f) * (360.0f / 65536.0f);
    pProj->fovHorizGB = (Math_ArcTan(2048.0f / scrz) * 2.0f) * (360.0f / 65536.0f);

    pProj->sinHalfFovVGB = Math_Sin(DEG2ANGLE_65536(pProj->fovVertGB * 0.5f));
    pProj->sinHalfFovHGB = Math_Sin(DEG2ANGLE_65536(pProj->fovHorizGB * 0.5f));
    pProj->cosHalfFovVGB = Math_Cos(DEG2ANGLE_65536(pProj->fovVertGB * 0.5f));
    pProj->cosHalfFovHGB = Math_Cos(DEG2ANGLE_65536(pProj->fovHorizGB * 0.5f));
}
