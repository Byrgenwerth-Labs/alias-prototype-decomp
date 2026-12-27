// agentutil.c -- small things that the enemies' files share: patrol paths, starting over, and what stands between two points

#include "common.h"
#include "Core/game/maths/inc/ps2_vecmat.h"
#include "Arden/game/GameObj/inc/obj_game.h"
#include "Arden/game/GameObj/inc/obj_object.h"
#include "Core/game/maths/inc/maths.h"

static PtrPatrolPathNode AgentUtil_GetClosestPatrolPathNode(sObjGame *pObj);

u32 gGameOverTimer = 0;
sObjGame *gpDebugAgent = NULL;
BOOL gbAllowAgentDebug = 0;
static char gMessage[10][128] = { { 0 } };

/*
================
AgentUtil_GetNextPatrolPathNode

Returns the point behind pNode on the branch that was chosen, or the point of the patrol nearest to pObj if pNode is NULL
================
*/
PtrPatrolPathNode AgentUtil_GetNextPatrolPathNode(sObjGame *pObj, PtrPatrolPathNode pNode)
{
    PtrPatrolPathNode pNextNode;

    if (pNode) {
        pNextNode = pNode->pConnections[pNode->iCurrentBranch];
    } else {
        pNextNode = AgentUtil_GetClosestPatrolPathNode(pObj);
    }

    return pNextNode;
}

/*
================
AgentUtil_AllowAgentDebug

Does nothing in this version
================
*/
void AgentUtil_AllowAgentDebug(sObjGame *pObj)
{
}

/*
================
AgentUtil_DisplayAgentStuff

For testing: writes the characters' messages on the screen. Nothing sets them in this version
================
*/
void AgentUtil_DisplayAgentStuff(void)
{
    u32 messageNum;
    u32 yPos = 0;

    for (messageNum = 0; messageNum < 10; messageNum++) {
        Rdr_FntPrintf(20, yPos + 50, gMessage[messageNum]);
        yPos += 20;
    }
}

/*
================
AgentUtil_ResetAllCharacters

Puts all enemies back to where they started, without their paths and without anything they had noticed, and gives them their first rules
================
*/
void AgentUtil_ResetAllCharacters(void)
{
    sMat33 mat;
    sObjActive *pObjActive;

    pObjActive = ObjActive_GetObjGameActiveList()->interactive.character.NPC.pHead;
    Mat33_SetIdentity(&mat);

    while (pObjActive) {
        sObjInteractive *pInteractive = pObjActive->pObj->pInfo;
        sObjCharacterNPC *pCharacter = ((sObjCharacter *) pInteractive->pInfo)->pInfo;
        s32 iMessage;
        sRuleSystem *pSys; // our name

        ObjCharacter_ResetToStartPosition(pObjActive->pObj);
        Mat33_Copy(&pObjActive->pObj->mat, &pInteractive->startMat);

        pCharacter->pCurrentPatrolNode = NULL;
        pCharacter->pSavedPatrolNode = NULL;

        PathManager_DeletePath(pCharacter->paths[0].pPath);
        PathManager_DeletePath(pCharacter->paths[1].pPath);

        pCharacter->paths[0].pPath = NULL;
        pCharacter->paths[1].pPath = NULL;
        pCharacter->paths[0].pCurrent = NULL;
        pCharacter->paths[1].pCurrent = NULL;

        pCharacter->moveTarget.bArrived = FALSE;
        pCharacter->moveTarget.eCurrentType = TARGET_TYPE_NONE;
        pCharacter->moveTarget.t.pCurrent = NULL;

        pCharacter->target.bEnemyHeard = FALSE;
        pCharacter->target.bEnemySpotted = FALSE;
        pCharacter->target.bEnemySensed = FALSE;
        pCharacter->target.fDistance = FLT_MAX;
        pCharacter->target.pLookAt = NULL;

        pCharacter->bOnAlert = FALSE;

        iMessage = ObjCharacterNPC_GetBaseAction(pObjActive->pObj);
        pSys = ObjCharacterNPC_GetBaseRuleSystem(pObjActive->pObj);

        ObjCharacterNPC_ChangeLevel(pObjActive->pObj, pSys, iMessage);

        pObjActive = pObjActive->pNext;
    }
}

/*
================
AgentUtil_CharacterSetMessage

Does nothing in this version
================
*/
void AgentUtil_CharacterSetMessage(sObjGame *pObj, char *pMessage)
{
}

/*
================
AgentUtil_DisplayAgentCollisionVolumes

For testing: draws a red box around each enemy
================
*/
void AgentUtil_DisplayAgentCollisionVolumes(void)
{
    sObjGame *pObj;
    sObjCharacter *pCharacter;
    sVec3 pos = { 0.0f, 0.0f, 0.0f };
    sRdrRGBA colour = { 255, 0, 0, 8 };
    sObjActive *pObjActive;
    sObjGameActiveList *pActiveList; // our name

    pActiveList = ObjActive_GetObjGameActiveList();
    pObjActive = pActiveList->interactive.character.NPC.pHead;

    while (pObjActive) {
        pObj = pObjActive->pObj;
        pCharacter = ((sObjInteractive *) pObj->pInfo)->pInfo;

        Vec3_Copy(&pos, &pObj->pos);
        Vec3_Add(&pos, &pObj->pos, &pCharacter->colData.vColOffset);

        Dbg_DrawBox(&pos, &pObj->mat, pCharacter->colData.vColVol.x, pCharacter->colData.vColVol.z, pCharacter->colData.vColVol.y,
                &colour);

        pObjActive = pObjActive->pNext;
    }
}

/*
================
AgentUtil_IsObjectOnVector

Tells whether an object stands between two points. *pDistance becomes its distance from pSrc
================
*/
BOOL AgentUtil_IsObjectOnVector(sObjGame *pObj, sVec3 *pSrc, sVec3 *pDst, f32 *pDistance)
{
    sObjObject *pObjObject;
    sColOBB objCol;
    sColRay ray;
    f32 fLength; // our name

    if (Obj_IsObject(pObj)) {
        pObjObject = ((sObjInteractive *) pObj->pInfo)->pInfo;

        Vec3_Add(&objCol.pos, &pObj->pos, &pObjObject->collisionVolPos);
        Vec3_Copy(&objCol.h, &pObjObject->collisionVol);
        Mat33_Copy(&objCol.axes, &pObj->mat);

        Vec3_Sub(&ray.n, pDst, pSrc);
        Vec3_Copy(&ray.o, pSrc);
        fLength = Vec3_Norm(&ray.n);

        if (Col_RayOBBIntersect(&ray, &objCol, pDistance)) {
            return *pDistance < fLength;
        }
    }

    return FALSE;
}

/*
================
AgentUtil_PickClosestObjectOnVector

Returns the simple object between two points that is nearest to pSrc, or NULL if nothing stands there
================
*/
sObjGame *AgentUtil_PickClosestObjectOnVector(sVec3 *pSrc, sVec3 *pDst)
{
    int i;
    s32 kiNumObjects = ObjActive_GetNumActiveObj();
    sObjGame *pObj;
    sObjGame *pClosest = NULL;
    f32 fDistance = 0.0f;
    f32 fMaxDistance = FLT_MAX;

    for (i = 0; i < kiNumObjects; i++) {
        pObj = ObjActive_GetGameObj(i);

        if (Obj_IsSimpleObject(pObj)) {
            if (AgentUtil_IsObjectOnVector(pObj, pSrc, pDst, &fDistance)) {
                if (fDistance < fMaxDistance) {
                    fMaxDistance = fDistance;
                    pClosest = pObj;
                }
            }
        }
    }

    return pClosest;
}

/*
================
AgentUtil_GetClosestPatrolPathNode

Returns the point of the squad's patrol that is nearest to the character's hips and that it can walk to straight, or NULL
================
*/
static PtrPatrolPathNode AgentUtil_GetClosestPatrolPathNode(sObjGame *pObj)
{
    PtrPatrolPathNode pNode = NULL;
    PtrPatrolPathNode pTemp;
    sObjCharacter *pCharacter = ((sObjInteractive *) pObj->pInfo)->pInfo;
    sObjCharacterNPC *pCharacterNPC = pCharacter->pInfo;
    PtrObjSquad pSquad = pCharacterNPC->pSquad;
    f32 distance1 = 0.0f;
    f32 distance2 = FLT_MAX;
    sVec3 *pObjPos = pCharacter->apvJointPos[CHARACTER_LIMB_PELVIS];
    sVec3 diff;
    s32 iNumNodes = pSquad->iNumNodes;
    s32 i;

    for (i = 0; i < iNumNodes; i++) {
        pTemp = &pSquad->pPatrolPath[i];

        Vec3_Sub(&diff, &pSquad->pPatrolPath[i].pos, pObjPos);
        distance1 = Vec3_LenSquared(&diff);

        if (distance1 < distance2) {
            if (ObjCharacterNPC_CanMoveToPoint(pObj, &pTemp->pos, 30.0f)) {
                distance2 = distance1;
                pNode = pTemp;
            }
        }
    }

    return pNode;
}
