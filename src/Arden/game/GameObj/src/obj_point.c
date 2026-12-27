// obj_point.c -- points of a level: where characters start, what is of interest, where fire or smoke comes from, where something can be done

#include "common.h"
#include "Core/game/maths/inc/ps2_vecmat.h"

static void ObjPointStartPos_Construct(sObjGame *pObj, sObjPointStartPos *pObjPointStartPos);
static void ObjPointInterest_Construct(sObjGame *pObj, sObjPointInterest *pObjPointInterest);
static void ObjPointEmitter_Construct(sObjGame *pObj, sObjPointEmitter *pObjPointEmitter);
static void ObjPointAction_Construct(sObjGame *pObj, sObjPointAction *pObjPointAction);
static BOOL ObjPointStartPos_Init(sObjGame *pObj);
static BOOL ObjPointEmitter_Update(sObjGame *pObj);
static BOOL ObjPointAction_Update(sObjGame *pObj);
static BOOL ObjPointStartPos_Update(sObjGame *pObj);
static void ObjPointStartPos_Render(sObjGame *pObj);
static void ObjPointInterest_Render(sObjGame *pObj);
static void ObjPointEmitter_Render(sObjGame *pObj);
static void ObjPointAction_Render(sObjGame *pObj);

/*
================
ObjPoint_Construct

Prepares a point after loading: the offset of its own data becomes an address
================
*/
void ObjPoint_Construct(sObjGame *pObj, sObjPoint *pObjPoint, u8 *pObjGameData)
{
    pObjPoint->pInfo = pObjGameData + (u32) pObjPoint->pInfo;

    switch (pObjPoint->variant) {
    case OBJ_POINT_VARIANT_STARTPOS:
        ObjPointStartPos_Construct(pObj, pObjPoint->pInfo);
        break;
    case OBJ_POINT_VARIANT_INTEREST:
        ObjPointInterest_Construct(pObj, pObjPoint->pInfo);
        break;
    case OBJ_POINT_VARIANT_EMITTER:
        ObjPointEmitter_Construct(pObj, pObjPoint->pInfo);
        break;
    case OBJ_POINT_VARIANT_ACTION:
        ObjPointAction_Construct(pObj, pObjPoint->pInfo);
        break;
    }
}

/*
================
ObjPointInterest_Create

Makes a new point of interest. Only the types are set
================
*/
void ObjPointInterest_Create(sObjGame **ppObj)
{
    sObjGame *pObjGame = Mem_Malloc(sizeof(sObjGame), "sObjGame");
    sObjInteractive *pObjInteractive = Mem_Malloc(sizeof(sObjInteractive), "sObjInteractive");
    sObjPoint *pObjPoint = Mem_Malloc(sizeof(sObjPoint), "ObjPoint");
    sObjPointInterest *pObjPointInterest = Mem_Malloc(sizeof(sObjPointInterest), "ObjPointInterest"); // our name

    pObjGame->pInfo = pObjInteractive;
    pObjInteractive->pInfo = pObjPoint;
    pObjPoint->pInfo = pObjPointInterest;

    pObjGame->type = OBJ_TYPE_INTERACTIVE;
    pObjInteractive->subType = OBJ_SUBTYPE_POINT;
    pObjPoint->variant = OBJ_POINT_VARIANT_INTEREST;

    *ppObj = pObjGame;
}

/*
================
ObjPointStartPos_Construct
================
*/
static void ObjPointStartPos_Construct(sObjGame *pObj, sObjPointStartPos *pObjPointStartPos)
{
    sObjInteractive *pObjInteractive = pObj->pInfo;

    pObjInteractive->pFnInit = ObjPointStartPos_Init;
    pObjInteractive->pFnUpdate = ObjPointStartPos_Update;
    pObj->pFnRender = ObjPointStartPos_Render;
}

/*
================
ObjPointInterest_Construct
================
*/
static void ObjPointInterest_Construct(sObjGame *pObj, sObjPointInterest *pObjPointInterest)
{
    sObjInteractive *pObjInteractive = pObj->pInfo;

    pObjInteractive->pFnInit = NULL;
    pObjInteractive->pFnUpdate = NULL;
    pObj->pFnRender = ObjPointInterest_Render;
}

/*
================
ObjPointEmitter_Construct
================
*/
static void ObjPointEmitter_Construct(sObjGame *pObj, sObjPointEmitter *pObjPointEmitter)
{
    sObjInteractive *pObjInteractive = pObj->pInfo;

    pObjInteractive->pFnInit = NULL;
    pObjInteractive->pFnUpdate = ObjPointEmitter_Update;
    pObj->pFnRender = ObjPointEmitter_Render;
}

/*
================
ObjPointAction_Construct
================
*/
static void ObjPointAction_Construct(sObjGame *pObj, sObjPointAction *pObjPointAction)
{
    sObjInteractive *pObjInteractive = pObj->pInfo;

    pObjInteractive->pFnInit = NULL;
    pObjInteractive->pFnUpdate = ObjPointAction_Update;
    pObj->pFnRender = ObjPointAction_Render;
}

/*
================
ObjPointStartPos_Init

The start position of the player brings the player to it, and isn't needed afterwards
================
*/
static BOOL ObjPointStartPos_Init(sObjGame *pObj)
{
    sObjPointStartPos *pPointStartPos = ((sObjPoint *) ((sObjInteractive *) pObj->pInfo)->pInfo)->pInfo;
    sObjInteractive *pObjInter = gpPlayerCharacter->pInfo;

    if (pPointStartPos->type == OBJ_POINT_STARTTYPE_PLAYER) {
        ObjCharacter_SetStartPosition(gpPlayerCharacter, &pObj->pos, &pObj->mat);

        gpPlayerCharacter->pCell = pObj->pCell;
        pObjInter->pStartCell = pObj->pCell;
        Ptl_SetCurrentCell(gpPlayerCharacter->pCell);

        ObjActive_RemoveObj(pObj);
    }

    return TRUE;
}

/*
================
ObjPointEmitter_Update

Does nothing
================
*/
static BOOL ObjPointEmitter_Update(sObjGame *pObj)
{
    return TRUE;
}

/*
================
ObjPointAction_Update

Does nothing
================
*/
static BOOL ObjPointAction_Update(sObjGame *pObj)
{
    return TRUE;
}

/*
================
ObjPointStartPos_Update

A start position that is triggered sends an attack squad to its place
================
*/
static BOOL ObjPointStartPos_Update(sObjGame *pObj)
{
    if (pObj->objMsg.msg == OBJ_MSG_TRIGGER) {
        LaunchAttackSquad(&pObj->pos, pObj->pCell);

        pObj->objMsg.msg = OBJ_MSG_NONE;
    }

    return TRUE;
}

/*
================
ObjPointStartPos_Render

Does nothing
================
*/
static void ObjPointStartPos_Render(sObjGame *pObj)
{
}

/*
================
ObjPointInterest_Render

Does nothing
================
*/
static void ObjPointInterest_Render(sObjGame *pObj)
{
}

/*
================
ObjPointEmitter_Render

Does nothing
================
*/
static void ObjPointEmitter_Render(sObjGame *pObj)
{
}

/*
================
ObjPointAction_Render

Does nothing
================
*/
static void ObjPointAction_Render(sObjGame *pObj)
{
}
