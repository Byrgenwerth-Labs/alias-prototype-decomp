// obj_sceneObject.c -- objects of the scenery: they are only drawn

#include "common.h"
#include "Core/game/maths/inc/ps2_vecmat.h"

static void ObjSceneObject_Render(sObjGame *pObj);

/*
================
ObjSceneObject_Construct
================
*/
void ObjSceneObject_Construct(sObjGame *pObj, sObjSceneObject *pObjSceneObject, u8 *pGameObjData)
{
    pObj->pFnRender = ObjSceneObject_Render;
}

/*
================
ObjSceneObject_Render
================
*/
static void ObjSceneObject_Render(sObjGame *pObj)
{
    sObjSceneObject *pSceneObj = ((sObjScenery *) pObj->pInfo)->pInfo;

    // guess: -1 stands for a shape that wasn't found
    if (pSceneObj->pShape && (s32) pSceneObj->pShape != -1) {
        Rdr_ShapeRender(pSceneObj->pShape, &pObj->mat, &pObj->pos);
    }
}
