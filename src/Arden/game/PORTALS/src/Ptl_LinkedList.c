// Ptl_LinkedList.c -- doubly linked lists, for the lights that shine on an object. The first node of a list is only its head

#include "common.h"

/*
================
LLUnlinkNode

Takes a node out of its list and returns it. The node isn't freed
================
*/
void *LLUnlinkNode(void *pLLNode)
{
    sLLNode *pNode = pLLNode;

    pNode->prev->next = pNode->next;
    if (pNode->next) {
        pNode->next->prev = pNode->prev;
    }
    pNode->next = pNode->prev = NULL;
    return pNode;
}

/*
================
LLLinkNode

Puts a node into a list, right behind pLListNode, and returns it
================
*/
void *LLLinkNode(void *pLListNode, void *pLLNode)
{
    sLLNode *pListNode = pLListNode; // our name
    sLLNode *pNode = pLLNode; // our name

    if (pListNode->next) {
        pNode->next = pListNode->next;
        pListNode->next->prev = pNode;
    } else {
        pNode->next = NULL;
    }
    pListNode->next = pNode;
    pNode->prev = pListNode;
    return pNode;
}

/*
================
LLGetNewLinkedNode

Allocates a node of size bytes, all of them 0, and puts it at the start of a list
================
*/
void *LLGetNewLinkedNode(void *pLList, u32 size)
{
    sLLNode *pNode = memset(Mem_Malloc(size, "LinkedList Node"), 0, size);

    {
        static u32 numNodesAlloc = 0;

        printf("Allocated linked list node %u\n", numNodesAlloc++);
    }

    return LLLinkNode(pLList, pNode);
}

/*
================
LLFreeList

Frees a list and all of its nodes
================
*/
void LLFreeList(void *pLList)
{
    sLLNode *pList = pLList;
    sLLNode *pNode; // our name

    if (pList) {
        while (pList->next) {
            pNode = LLUnlinkNode(pList->next);
            Mem_Free(pNode);
        }
        Mem_Free(pList);
    }
}

/*
================
LLLinkLists

Links the first node of pList1 into pList0 and frees the head of pList1
================
*/
void *LLLinkLists(void *pList0, void *pList1)
{
    if (((sLLNode *) pList1)->next) {
        // BUG: this moves only the first node. Those behind it are lost, and not freed
        LLLinkNode(pList0, ((sLLNode *) pList1)->next);
    }
    Mem_Free(pList1);
    return pList0;
}

/*
================
LLCreateList

Returns a new, empty list
================
*/
void *LLCreateList(void)
{
    return memset(Mem_Malloc(sizeof(sLLNode), "LinkedList Node"), 0, sizeof(sLLNode));
}

/*
================
LLDuplicateList

Returns a copy of a list whose nodes have size bytes
================
*/
void *LLDuplicateList(void *list, u32 size)
{
    sLLNode *pOutList = LLCreateList();
    sLLNode *pRover0;
    sLLNode *pRover1;

    for (pRover0 = ((sLLNode *) list)->next, pRover1 = pOutList; pRover0;
            pRover0 = pRover0->next, pRover1 = pRover1->next) {
        pRover1->next = memset(Mem_Malloc(size, "LL Node"), 0, size);
        memcpy(pRover1->next, pRover0, size);
        pRover1->next->prev = pRover1;
        pRover1->next->next = NULL;
    }
    return pOutList;
}
