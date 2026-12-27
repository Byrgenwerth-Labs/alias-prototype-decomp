// obj_camera.c -- the cameras of a level as game objects

#include "common.h"
#include "Core/game/maths/inc/ps2_vecmat.h"

static void ObjCameraFollow_Construct(sObjGame *pObj, sObjCameraFollow *pObjCameraFollow);
static void ObjCameraSpline_Construct(sObjGame *pObj, sObjCameraSpline *pObjCameraSpline);
static void ObjCameraPoint_Construct(sObjGame *pObj, sObjCameraPoint *pObjCameraPoint);
static void ObjCameraBox_Construct(sObjGame *pObj, sObjCameraBox *pObjCameraBox);
static void ObjCameraFollow_Render(sObjGame *pObj);
static void ObjCameraSpline_Render(sObjGame *pObj);
static void ObjCameraPoint_Render(sObjGame *pObj);
static void ObjCameraBox_Render(sObjGame *pObj);
static BOOL DebugDrawCamera(sObjGame *pObj);

/*
================
ObjCamera_Construct

Prepares a camera after loading: the offset of its own data becomes an address, the y axis its z axis, and the z axis the negative y axis
================
*/
void ObjCamera_Construct(sObjGame *pObj, sObjCamera *pObjCamera, u8 *pGameObjData)
{
    pObjCamera->pInfo = pGameObjData + (u32) pObjCamera->pInfo;

    {
        sVec3 axis;

        Vec3_Copy(&axis, (sVec3 *) &pObj->mat.Yx);
        Vec3_Copy((sVec3 *) &pObj->mat.Yx, (sVec3 *) &pObj->mat.Zx);
        Vec3_ScaleCopy((sVec3 *) &pObj->mat.Zx, &axis, -1.0f);
    }

    pObjCamera->fieldOfView = pObjCamera->startFieldOfView;

    switch (pObjCamera->variant) {
    case OBJ_CAMERA_VARIANT_FOLLOW:
        ObjCameraFollow_Construct(pObj, pObjCamera->pInfo);
        break;
    case OBJ_CAMERA_VARIANT_SPLINE:
        ObjCameraSpline_Construct(pObj, pObjCamera->pInfo);
        break;
    case OBJ_CAMERA_VARIANT_POINT:
        ObjCameraPoint_Construct(pObj, pObjCamera->pInfo);
        break;
    case OBJ_CAMERA_VARIANT_BOX:
        ObjCameraBox_Construct(pObj, pObjCamera->pInfo);
        break;
    }
}

/*
================
Obj_GetNumCameras

Returns how many cameras a level has. pGameObjData is its table of objects: a number, and that many addresses
================
*/
u32 Obj_GetNumCameras(u32 *pGameObjData)
{
    u32 *pOffset;
    u32 numGameObjs = *pGameObjData;
    u32 i;
    sObjGame *pObj;
    sObjInteractive *pObjInteractive;
    u32 numOfCams = 0;

    if (numGameObjs == 0) {
        return 0;
    }

    pOffset = pGameObjData + 1;

    for (i = 0; i < numGameObjs; i++, pOffset++) {
        pObj = (sObjGame *) *pOffset;

        if (pObj->type == OBJ_TYPE_INTERACTIVE) {
            pObjInteractive = pObj->pInfo;

            if (pObjInteractive->subType == OBJ_SUBTYPE_CAMERA) {
                numOfCams++;
                pObj = NULL; // guess: something is set here that nothing reads. What it was isn't known
            }
        }
    }

    return numOfCams;
}

/*
================
ObjCameraFollow_Create

Makes a new camera of this kind. Only the types are set
================
*/
void ObjCameraFollow_Create(sObjGame **ppObj)
{
    sObjGame *pGameObj = Mem_Malloc(sizeof(sObjGame), "sObjGame");
    sObjInteractive *pInteractiveObj = Mem_Malloc(sizeof(sObjInteractive), "sObjInteractive");
    sObjCamera *pCameraObj = Mem_Malloc(sizeof(sObjCamera), "ObjCamera");
    sObjCameraFollow *pCamFollowObj = Mem_Malloc(sizeof(sObjCameraFollow), "ObjCameraFollow");

    memset(pGameObj, 0, sizeof(sObjGame));
    memset(pInteractiveObj, 0, sizeof(sObjInteractive));
    memset(pCameraObj, 0, sizeof(sObjCamera));
    memset(pCamFollowObj, 0, sizeof(sObjCameraFollow));

    pGameObj->pInfo = pInteractiveObj;
    pInteractiveObj->pInfo = pCameraObj;
    pCameraObj->pInfo = pCamFollowObj;

    pGameObj->type = OBJ_TYPE_INTERACTIVE;
    pInteractiveObj->subType = OBJ_SUBTYPE_CAMERA;
    pCameraObj->variant = OBJ_CAMERA_VARIANT_FOLLOW;

    *ppObj = pGameObj;
}

/*
================
ObjCameraSpline_Create

Makes a new camera of this kind. Only the types are set
================
*/
void ObjCameraSpline_Create(sObjGame **ppObj)
{
    sObjGame *pGameObj = Mem_Malloc(sizeof(sObjGame), "sObjGame");
    sObjInteractive *pInteractiveObj = Mem_Malloc(sizeof(sObjInteractive), "sObjInteractive");
    sObjCamera *pCameraObj = Mem_Malloc(sizeof(sObjCamera), "ObjCamera");
    sObjCameraSpline *pCamSplineObj = Mem_Malloc(sizeof(sObjCameraSpline), "ObjCameraSpline");

    memset(pGameObj, 0, sizeof(sObjGame));
    memset(pInteractiveObj, 0, sizeof(sObjInteractive));
    memset(pCameraObj, 0, sizeof(sObjCamera));
    memset(pCamSplineObj, 0, sizeof(sObjCameraSpline));

    pGameObj->pInfo = pInteractiveObj;
    pInteractiveObj->pInfo = pCameraObj;
    pCameraObj->pInfo = pCamSplineObj;

    pGameObj->type = OBJ_TYPE_INTERACTIVE;
    pInteractiveObj->subType = OBJ_SUBTYPE_CAMERA;
    pCameraObj->variant = OBJ_CAMERA_VARIANT_SPLINE;

    *ppObj = pGameObj;
}

/*
================
ObjCameraPoint_Create

Makes a new camera of this kind. Only the types are set
================
*/
void ObjCameraPoint_Create(sObjGame **ppObj)
{
    sObjGame *pGameObj = Mem_Malloc(sizeof(sObjGame), "sObjGame");
    sObjInteractive *pInteractiveObj = Mem_Malloc(sizeof(sObjInteractive), "sObjInteractive");
    sObjCamera *pCameraObj = Mem_Malloc(sizeof(sObjCamera), "ObjCamera");
    sObjCameraPoint *pCamPointObj = Mem_Malloc(sizeof(sObjCameraPoint), "ObjCameraPoint");

    memset(pGameObj, 0, sizeof(sObjGame));
    memset(pInteractiveObj, 0, sizeof(sObjInteractive));
    memset(pCameraObj, 0, sizeof(sObjCamera));
    pCamPointObj->properties = 0;

    pGameObj->pInfo = pInteractiveObj;
    pInteractiveObj->pInfo = pCameraObj;
    pCameraObj->pInfo = pCamPointObj;

    pGameObj->type = OBJ_TYPE_INTERACTIVE;
    pInteractiveObj->subType = OBJ_SUBTYPE_CAMERA;
    pCameraObj->variant = OBJ_CAMERA_VARIANT_POINT;

    *ppObj = pGameObj;
}

/*
================
ObjCameraBox_Create

Makes a new camera of this kind. Only the types are set
================
*/
void ObjCameraBox_Create(sObjGame **ppObj)
{
    sObjGame *pGameObj = Mem_Malloc(sizeof(sObjGame), "sObjGame");
    sObjInteractive *pInteractiveObj = Mem_Malloc(sizeof(sObjInteractive), "sObjInteractive");
    sObjCamera *pCameraObj = Mem_Malloc(sizeof(sObjCamera), "ObjCamera");
    sObjCameraBox *pCamBoxObj = Mem_Malloc(sizeof(sObjCameraBox), "ObjCameraBox");

    memset(pGameObj, 0, sizeof(sObjGame));
    memset(pInteractiveObj, 0, sizeof(sObjInteractive));
    memset(pCameraObj, 0, sizeof(sObjCamera));
    memset(pCamBoxObj, 0, sizeof(sObjCameraBox));

    pGameObj->pInfo = pInteractiveObj;
    pInteractiveObj->pInfo = pCameraObj;
    pCameraObj->pInfo = pCamBoxObj;

    pGameObj->type = OBJ_TYPE_INTERACTIVE;
    pInteractiveObj->subType = OBJ_SUBTYPE_CAMERA;
    pCameraObj->variant = OBJ_CAMERA_VARIANT_BOX;

    *ppObj = pGameObj;
}

/*
================
ObjCameraFollow_Construct
================
*/
static void ObjCameraFollow_Construct(sObjGame *pObj, sObjCameraFollow *pObjCameraFollow)
{
    pObj->pFnRender = ObjCameraFollow_Render;
}

/*
================
ObjCameraSpline_Construct
================
*/
static void ObjCameraSpline_Construct(sObjGame *pObj, sObjCameraSpline *pObjCameraSpline)
{
    pObj->pFnRender = ObjCameraSpline_Render;
}

/*
================
ObjCameraPoint_Construct
================
*/
static void ObjCameraPoint_Construct(sObjGame *pObj, sObjCameraPoint *pObjCameraPoint)
{
    pObj->pFnRender = ObjCameraPoint_Render;
}

/*
================
ObjCameraBox_Construct
================
*/
static void ObjCameraBox_Construct(sObjGame *pObj, sObjCameraBox *pObjCameraBox)
{
    pObj->pFnRender = ObjCameraBox_Render;
}

/*
================
ObjCameraFollow_Render

Does nothing
================
*/
static void ObjCameraFollow_Render(sObjGame *pObj)
{
}

/*
================
ObjCameraSpline_Render
================
*/
static void ObjCameraSpline_Render(sObjGame *pObj)
{
    DebugDrawCamera(pObj);
}

/*
================
ObjCameraPoint_Render
================
*/
static void ObjCameraPoint_Render(sObjGame *pObj)
{
    DebugDrawCamera(pObj);
}

/*
================
ObjCameraBox_Render
================
*/
static void ObjCameraBox_Render(sObjGame *pObj)
{
    DebugDrawCamera(pObj);
}

/*
================
DebugDrawCamera

Draws a camera for the developers: its axes, and its shape if they have switched that on in their menu
================
*/
static BOOL DebugDrawCamera(sObjGame *pObj)
{
    sRdrRGBA colour = { 0, 255, 255, 255 };

    if (gpDbgDataInfo->showCameras) {
        Dbg_DrawCamera(&pObj->pos, &pObj->mat, &colour);
    }

    Dbg_DrawAlignedAxes(&pObj->pos, &pObj->mat, 100.0f);

    return TRUE;
}
