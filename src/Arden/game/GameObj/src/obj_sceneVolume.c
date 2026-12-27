// obj_sceneVolume.c -- volumes of the scenery: boxes with fog

#include "common.h"
#include "Core/game/maths/inc/ps2_vecmat.h"

static void ObjSceneVolumeFog_Construct(sObjGame *pObj, sObjSceneVolumeFog *pObjSceneVolumeFog);
static void ObjSceneVolumeFog_Render(sObjGame *pObj);

/*
================
ObjSceneVolume_Construct

Prepares a volume after loading: the offset of its own data becomes an address
================
*/
void ObjSceneVolume_Construct(sObjGame *pObj, sObjSceneVolume *pObjSceneVolume, u8 *pGameObjData)
{
    pObjSceneVolume->pInfo = pGameObjData + (u32) pObjSceneVolume->pInfo;

    switch (pObjSceneVolume->variant) {
    case OBJ_SCENEVOLUME_VARIANT_FOG:
        ObjSceneVolumeFog_Construct(pObj, pObjSceneVolume->pInfo);
        break;
    }
}

/*
================
ObjSceneVolumeFog_Construct
================
*/
static void ObjSceneVolumeFog_Construct(sObjGame *pObj, sObjSceneVolumeFog *pObjSceneVolumeFog)
{
    pObj->pFnRender = ObjSceneVolumeFog_Render;
}

/*
================
ObjSceneVolumeFog_Render

Draws the volume's box in the colour of its fog, less transparent where the fog is denser
================
*/
static void ObjSceneVolumeFog_Render(sObjGame *pObj)
{
    sObjSceneVolume *pVolume = ((sObjScenery *) pObj->pInfo)->pInfo;
    sObjSceneVolumeFog *pVolFog = pVolume->pInfo;
    sRdrRGBA usrCol;

    usrCol.r = pVolFog->colour.r;
    usrCol.g = pVolFog->colour.g;
    usrCol.b = pVolFog->colour.b;
    usrCol.a = pVolFog->density * 255.0f;

    Dbg_DrawBox(&pObj->pos, &pObj->mat, pVolume->size.y, pVolume->size.x, pVolume->size.z, &usrCol);
}
