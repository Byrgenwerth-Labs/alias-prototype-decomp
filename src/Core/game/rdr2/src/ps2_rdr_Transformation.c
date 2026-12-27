// ps2_rdr_Transformation.c -- the camera: its projection, the planes around what it sees, and the matrices from the world to the picture

#include "common.h"
#include "Core/game/maths/inc/ps2_vecmat.h"
#include "Core/game/maths/inc/mathtrig.h"

sRdrCamera *gpCamera;
sMat44 gMtxPalette[20];
sMat44 gSXDMtxPalette[20];
u32 gMtxPalUploadFlag;
sRdrCamera gCamera;
sRdrCamera gSXDCamera;

/*
================
Rdr_TransformsInit

Sets up both cameras, 70 degrees high and 4 to 3 wide. The second one differs only in that it begins to see a little farther away: what is drawn with
it lies a little in front of the same thing drawn with the first
================
*/
void Rdr_TransformsInit(void)
{
    gpCamera = &gCamera;

    gpCamera->pos = gNullVec3;
    gpCamera->mat = gIdentity33;

    Rdr_SetProjectionPersp(70.0f, 4.0f / 3.0f, 0.01f, 10000.0f);

    gpCamera = &gSXDCamera;
    Rdr_SetProjectionPersp(70.0f, 4.0f / 3.0f, 0.01005f, 10000.0f);
    gpCamera = &gCamera;

    Mat44_SetIdentity(&gpCamera->viewMtx);
    Mat44_SetIdentity(&gpCamera->viewMtxPrev);
}

/*
================
Rdr_Frustrum

Makes the matrix of a projection. The four limits are where the edges of the picture lie at the distance zNear
================
*/
void Rdr_Frustrum(sMat44 *pMat, f32 xmin, f32 xmax, f32 ymin, f32 ymax, f32 zNear, f32 zFar)
{
    Mat44_SetIdentity(pMat);
    pMat->Xx = 2.0f * zNear / (xmax - xmin);
    pMat->Yy = 2.0f * zNear / (ymax - ymin);
    pMat->Zz = 0.0f;
    pMat->Zw = 1.0f;
    pMat->Wz = -2.0f * zNear;
    pMat->Ww = 0.0f;
}

/*
================
Rdr_TransformsSetView

Has to be called when the camera has moved: works out the directions of the planes around what it sees, and around what the graphics chip can still
draw (GB), then the matrices from the world to the picture for both cameras
================
*/
void Rdr_TransformsSetView(void)
{
    sMat44 tempMat;
    sMat44 tempMat2;
    sVec4 vec;
    sVec4 vec2;
    sVec3 temp;
    f32 s;
    f32 c;
    sMat33 *pMat = &gpCamera->mat;
    sRdrCamera *pCam = gpCamera;    // our name

    // front and back, left and right, bottom and top
    Vec3_Copy(&pCam->aVCPlanes[0], (sVec3 *) &pMat->Zx);
    Vec3_Set(&pCam->aVCPlanes[1], -pMat->Zx, -pMat->Zy, -pMat->Zz);

    s = pCam->projInfo.sinHalfFovH;
    c = pCam->projInfo.cosHalfFovH;
    Vec3_Set(&temp, c, 0.0f, s);
    Vec3_MulMat(&pCam->aVCPlanes[2], &temp, pMat);

    Vec3_Set(&temp, -c, 0.0f, s);
    Vec3_MulMat(&pCam->aVCPlanes[3], &temp, pMat);

    s = pCam->projInfo.sinHalfFovV;
    c = pCam->projInfo.cosHalfFovV;
    Vec3_Set(&temp, 0.0f, c, s);
    Vec3_MulMat(&pCam->aVCPlanes[4], &temp, pMat);

    Vec3_Set(&temp, 0.0f, -c, s);
    Vec3_MulMat(&pCam->aVCPlanes[5], &temp, pMat);

    // the same for what can be drawn
    Vec3_Copy(&pCam->aVCPlanesGB[0], (sVec3 *) &pMat->Zx);
    Vec3_Set(&pCam->aVCPlanesGB[1], -pMat->Zx, -pMat->Zy, -pMat->Zz);

    s = pCam->projInfo.sinHalfFovHGB;
    c = pCam->projInfo.cosHalfFovHGB;
    Vec3_Set(&temp, c, 0.0f, s);
    Vec3_MulMat(&pCam->aVCPlanesGB[2], &temp, pMat);

    Vec3_Set(&temp, -c, 0.0f, s);
    Vec3_MulMat(&pCam->aVCPlanesGB[3], &temp, pMat);

    s = pCam->projInfo.sinHalfFovVGB;
    c = pCam->projInfo.cosHalfFovVGB;
    Vec3_Set(&temp, 0.0f, c, s);
    Vec3_MulMat(&pCam->aVCPlanesGB[4], &temp, pMat);

    Vec3_Set(&temp, 0.0f, -c, s);
    Vec3_MulMat(&pCam->aVCPlanesGB[5], &temp, pMat);

    // from the world to the camera: the other way round, so rows become columns
    tempMat.Xx = gCamera.mat.Xx;
    tempMat.Xy = gCamera.mat.Yx;
    tempMat.Xz = gCamera.mat.Zx;
    tempMat.Xw = 0.0f;

    tempMat.Yx = gCamera.mat.Xy;
    tempMat.Yy = gCamera.mat.Yy;
    tempMat.Yz = gCamera.mat.Zy;
    tempMat.Yw = 0.0f;

    tempMat.Zx = gCamera.mat.Xz;
    tempMat.Zy = gCamera.mat.Yz;
    tempMat.Zz = gCamera.mat.Zz;
    tempMat.Zw = 0.0f;

    tempMat.Wx = 0.0f;
    tempMat.Wy = 0.0f;
    tempMat.Wz = 0.0f;
    tempMat.Ww = 1.0f;

    Vec4_Set(&vec, -gCamera.pos.x, -gCamera.pos.y, -gCamera.pos.z, 1.0f);
    Vec4_MulMat(&vec2, &vec, &tempMat);
    Vec4_Copy((sVec4 *) &tempMat.Wx, &vec2);

    Mat44_Mul(&tempMat2, &gpCamera->projMtx44_P, &gViewMatrix);
    Mat44_Mul(&gpCamera->viewMtx, &tempMat, &tempMat2);

    Mat44_Mul(&tempMat2, &gSXDCamera.projMtx44_P, &gSXDViewMatrix);
    Mat44_Mul(&gSXDCamera.viewMtx, &tempMat, &tempMat2);
}

/*
================
Rdr_LoadWVMtxPalette

The matrices of num bones for both cameras: pMtxPalette's, which lead to the world, each multiplied by that camera's
================
*/
void Rdr_LoadWVMtxPalette(sMat44 *pMtxPalette, int num)
{
    int lp;

    for (lp = 0; lp < num; lp++) {
        Mat44_Mul(&gMtxPalette[lp], pMtxPalette, &gpCamera->viewMtx);
        Mat44_Mul(&gSXDMtxPalette[lp], pMtxPalette, &gSXDCamera.viewMtx);
        gMtxPalUploadFlag |= 1 << lp;
        pMtxPalette++;
    }
}
