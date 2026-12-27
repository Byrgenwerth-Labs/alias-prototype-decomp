// pathfinder.c -- the A* search for the shortest way between two waypoints

#include "common.h"
#include "Core/game/maths/inc/ps2_vecmat.h"

static f32 AStar_GoalDistanceEstimate(sVec3 *pDesiredPos, PtrAStarNode pNode);
static PtrAStarNode AStar_GetSuccessor(PtrAStarNode pNode);
static f32 AStar_NodeCost(PtrAStarNode pStart, PtrAStarNode pEnd);
static PtrAStarNode AStar_CreateNode(void);

static u32 giNextNode = 0;
static sAStarNode gStaticMem[4096];
/*
================
AStar_FindPath

Looks for the shortest way from the waypoint next to the object to the one next to pDesiredPos. *ppPath becomes the last node; pParent
leads from it back to the start
================
*/
EPathState AStar_FindPath(sObjGame *pObjGame, PtrSearchSpace pSearchSpace, sVec3 *pDesiredPos, PtrAStarNode *ppPath)
{
    PtrWaypoint pStart;
    PtrWaypoint pEnd;
    sQueue open;
    sQueue closed;
    PtrAStarNode pNode;
    PtrAStarNode pChild;
    f32 fNewCost;

    pStart = SearchSpace_GetClosestWaypoint(pSearchSpace, &pObjGame->pos);
    pEnd = SearchSpace_GetClosestWaypoint(pSearchSpace, pDesiredPos);

    if (!pStart || !pEnd) {
        return PATH_STATE_SEARCHSPACE;
    }

    if (pStart == pEnd) {
        pNode = AStar_CreateNode();
        pNode->pWaypoint = pEnd;
        pNode->pParent = NULL;

        *ppPath = pNode;
        if (pNode) {
            return PATH_STATE_SUCCEEDED;
        }
    }

    Queue_Init(&open);
    Queue_Init(&closed);

    pNode = AStar_CreateNode();
    pNode->pWaypoint = pStart;
    pNode->g = 0.0f;
    pNode->h = AStar_GoalDistanceEstimate(pDesiredPos, pNode);
    pNode->f = pNode->g + pNode->h;
    pNode->pParent = NULL;

    Queue_Push(pNode, pNode->f, &open);

    while (!Queue_IsEmpty(&open)) {
        pNode = Queue_Pop(&open);

        if (pNode->pWaypoint == pEnd) {
            *ppPath = pNode;
            return PATH_STATE_SUCCEEDED;
        }

        while ((pChild = AStar_GetSuccessor(pNode)) != NULL) {
            fNewCost = pNode->g + AStar_NodeCost(pNode, pChild);

            // BUG: compares with pNode's own cost, which is never higher, so a better way to a known waypoint isn't noticed
            if ((Queue_InQueue(pChild, &open) || Queue_InQueue(pChild, &closed)) && pNode->g <= fNewCost) {
                continue;
            }

            pChild->pParent = pNode;
            pChild->g = fNewCost;
            pChild->h = AStar_GoalDistanceEstimate(pDesiredPos, pChild);
            pChild->f = pChild->g + pChild->h;

            if (Queue_InQueue(pChild, &closed)) {
                Queue_Remove(pSearchSpace, pChild, &closed);
            }

            if (!Queue_InQueue(pChild, &open)) {
                Queue_Push(pChild, pChild->f, &open);
            }
        }

        Queue_Push(pNode, 0.0f, &closed);
    }

    return PATH_STATE_FAIL;
}

/*
================
AStar_ResetMemory

Gives back all nodes
================
*/
void AStar_ResetMemory(void)
{
    giNextNode = 0;
}

/*
================
AStar_GoalDistanceEstimate

Returns the square of the distance from the node to the goal
================
*/
static f32 AStar_GoalDistanceEstimate(sVec3 *pDesiredPos, PtrAStarNode pNode)
{
    sVec3 *pPos1 = &pNode->pWaypoint->pos;
    sVec3 diff;

    Vec3_Sub(&diff, pDesiredPos, pPos1);

    return Vec3_LenSquared(&diff);
}

/*
================
AStar_GetSuccessor

Returns a new node for the next neighbour of pNode's waypoint, one with each call, and NULL behind the last one
================
*/
static PtrAStarNode AStar_GetSuccessor(PtrAStarNode pNode)
{
    PtrAStarNode pChild = NULL;
    PtrWaypoint pWaypoint = pNode->pWaypoint;
    static s32 iCurrent = 0;

    if (iCurrent == pWaypoint->iNumConnected) {
        iCurrent = 0;
    } else {
        pChild = AStar_CreateNode();
        pChild->pWaypoint = pWaypoint->ppConnections[iCurrent];

        iCurrent++;
    }

    return pChild;
}

/*
================
AStar_NodeCost

Returns the square of the distance between two nodes
================
*/
static f32 AStar_NodeCost(PtrAStarNode pStart, PtrAStarNode pEnd)
{
    sVec3 *pWPos1 = &pStart->pWaypoint->pos;
    sVec3 *pWPos2 = &pEnd->pWaypoint->pos;
    sVec3 diff = { 0.0f, 0.0f, 0.0f };

    Vec3_Sub(&diff, pWPos1, pWPos2);

    return Vec3_LenSquared(&diff);
}

/*
================
AStar_CreateNode

Takes the next node of the static memory. Nothing checks whether one is left
================
*/
static PtrAStarNode AStar_CreateNode(void)
{
    PtrAStarNode pNode = &gStaticMem[giNextNode++];

    pNode->f = 0.0f;
    pNode->g = 0.0f;
    pNode->h = 0.0f;
    pNode->pParent = NULL;
    pNode->pWaypoint = NULL;

    return pNode;
}
