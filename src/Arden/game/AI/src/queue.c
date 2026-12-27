// queue.c -- the open list of the path search: nodes in the order of their cost, the cheapest first

#include "common.h"
#include "Core/game/maths/inc/ps2_vecmat.h"

static PtrQueueElement Queue_CreateElement(void);
static void Queue_DeleteElement(PtrSearchSpace pSearchSpace, PtrQueueElement pElement);

static u32 giNextElement = 0;
static sQueueElement gStaticMem[4096];

/*
================
Queue_Init

Makes the queue empty and gives back the elements of all queues: there can be only one at a time
================
*/
void Queue_Init(PtrQueue pQueue)
{
    pQueue->iNumElements = 0;
    pQueue->pHead = NULL;

    giNextElement = 0;
}

/*
================
Queue_Pop

Takes the first node out of the queue and returns it, or NULL if the queue is empty
================
*/
struct _sAStarNode *Queue_Pop(PtrQueue pQueue)
{
    PtrAStarNode pNode = NULL;
    PtrQueueElement pElement; // our name

    if (pQueue->pHead) {
        pElement = pQueue->pHead;
        pQueue->iNumElements--;

        pNode = pElement->pNode;
        pQueue->pHead = pElement->pNext;

        pElement->pNext = NULL;
        pElement->pNode = NULL;
    }

    return pNode;
}

/*
================
Queue_Push

Puts a node in front of the first one with the same or a higher value
================
*/
void Queue_Push(PtrAStarNode pNode, f32 fSortValue, PtrQueue pQueue)
{
    PtrQueueElement pNewNode;
    PtrQueueElement pTemp;
    PtrQueueElement pLast = NULL;

    pNewNode = Queue_CreateElement();
    pNewNode->fSortValue = fSortValue;
    pNewNode->pNode = pNode;

    pQueue->iNumElements++;

    if (pQueue->pHead) {
        pTemp = pQueue->pHead;

        while (pTemp) {
            if (fSortValue <= pTemp->fSortValue) {
                if (pLast) {
                    pLast->pNext = pNewNode;
                } else {
                    pQueue->pHead = pNewNode;
                }

                pNewNode->pNext = pTemp;
                return;
            }

            pLast = pTemp;
            pTemp = pTemp->pNext;
        }

        pLast->pNext = pNewNode;
    } else {
        pQueue->pHead = pNewNode;
    }
}

/*
================
Queue_Remove

Takes the node at the same waypoint as pNode out of the queue
================
*/
void Queue_Remove(PtrSearchSpace pSearchSpace, PtrAStarNode pNode, PtrQueue pQueue)
{
    PtrQueueElement pTemp = pQueue->pHead;
    PtrQueueElement pLast = NULL;
    PtrQueueElement pElement;
    PtrWaypoint pWaypoint = pNode->pWaypoint;

    // BUG: counts one less even if the node isn't in the queue
    pQueue->iNumElements--;

    while (pTemp) {
        if (pTemp->pNode->pWaypoint == pWaypoint) {
            pElement = pTemp;

            if (pLast) {
                pLast->pNext = pTemp->pNext;
            } else {
                pTemp = pTemp->pNext;
                pQueue->pHead = pTemp;
            }

            Queue_DeleteElement(pSearchSpace, pElement);
            return;
        }

        pLast = pTemp;
        pTemp = pTemp->pNext;
    }
}

/*
================
Queue_IsEmpty
================
*/
BOOL Queue_IsEmpty(PtrQueue pQueue)
{
    return pQueue->iNumElements == 0;
}

/*
================
Queue_InQueue

Tells whether a node at the same waypoint as pNode is in the queue
================
*/
BOOL Queue_InQueue(PtrAStarNode pNode, PtrQueue pQueue)
{
    PtrQueueElement pTemp = pQueue->pHead;
    PtrWaypoint pWaypoint = pNode->pWaypoint;

    while (pTemp) {
        if (pTemp->pNode->pWaypoint == pWaypoint) {
            return TRUE;
        }

        pTemp = pTemp->pNext;
    }

    return FALSE;
}

/*
================
Queue_Delete

Empties the queue. The nodes themselves stay
================
*/
void Queue_Delete(PtrSearchSpace pSearchSpace, PtrQueue pQueue)
{
    PtrQueueElement pStart = pQueue->pHead;
    PtrQueueElement pElement;

    while (pStart) {
        pElement = pStart;
        pStart = pStart->pNext;

        pElement->pNext = NULL;
        Queue_DeleteElement(pSearchSpace, pElement);
    }

    pQueue->iNumElements = 0;
    pQueue->pHead = NULL;
}

/*
================
Queue_ResetMemory

Gives back the elements of all queues
================
*/
void Queue_ResetMemory(void)
{
    giNextElement = 0;
}

/*
================
Queue_CreateElement

Takes the next element of the static memory. Nothing checks whether one is left
================
*/
static PtrQueueElement Queue_CreateElement(void)
{
    PtrQueueElement pElement = &gStaticMem[giNextElement++];

    pElement->fSortValue = 0.0f;
    pElement->pNext = NULL;
    pElement->pNode = NULL;

    return pElement;
}

/*
================
Queue_DeleteElement

Lets go of the node. The element's memory comes back only with Queue_Init or Queue_ResetMemory
================
*/
static void Queue_DeleteElement(PtrSearchSpace pSearchSpace, PtrQueueElement pElement)
{
    pElement->pNode = NULL;
}
