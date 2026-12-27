// anim.c -- from the frames of an animation to the positions and turns of a skeleton's nodes

#include "common.h"
#include "Core/game/maths/inc/ps2_vecmat.h"
#include "Core/game/maths/inc/ps2_qtn.h"
#include "Core/game/maths/inc/mathtrig.h"
#include "Core/game/maths/inc/maths.h"

// Stands in the first element of a node's matrix while the node is relative to its parent. No turn has it there
#define MAT_MARK -10.0f    // our name

static void mixRecurseNode(s32 node, s32 parent);
static void recurseNode(s32 node, s32 parent);

static sVec3 gvForward = { 0.0f, 0.0f, 1.0f };
static sAnimOutput *gpOutput;
static sAnimSkel *gpSkel;
static sAnimCtrl *gpCtrl;
static sAnimCtrl *gpCtrl2;
static sAnim *gpAnim;
static sAnim *gpAnim2;
static f32 gTween;

/*
================
Anim_Init

A control without an animation. Anim_Install gives it one
================
*/
void Anim_Init(sAnimCtrl *pCtrl, sAnimSkel *pSkel)
{
    pCtrl->pSkel = pSkel;
    pCtrl->pAnim = NULL;

    Vec3_Set(&pCtrl->vLastAnimPos, 0.0f, 0.0f, 0.0f);
    Vec3_Set(&pCtrl->vCurPos, 0.0f, 0.0f, 0.0f);
    pCtrl->bMirror = FALSE;
}

/*
================
Anim_Install

Gives a control another animation, from its first frame. Rate and times are still to be set
================
*/
void Anim_Install(sAnimCtrl *pCtrl, sAnim *pAnim)
{
    // the height that the animation before has gained is in the character's position already
    if (pCtrl->pAnim) {
        Vec3_Set(&pCtrl->vLastAnimPos, 0.0f, pCtrl->vLastAnimPos.y - pCtrl->pAnim->vTotalDistance.y, 0.0f);
    }

    pCtrl->pAnim = pAnim;
    pCtrl->pFrame = (sAnimFrame *) (pAnim + 1);
    pCtrl->pEndFrame = (sAnimFrame *) ((char *) (pAnim + 1) + (pAnim->numFrames - 1) * pAnim->framesz);

    pCtrl->startFrame = 0;
    pCtrl->fFrame = 0.0f;
    pCtrl->bKillTranslation = FALSE;

    Qtn_Copy(&pCtrl->qatBlndRot, &gIdentityQtn);
}

/*
================
Anim_InitOutput
================
*/
void Anim_InitOutput(sAnimOutput *pOutput)
{
    pOutput->timeStamp = 0;
}

/*
================
Anim_SetRate

In frames a second. The control's startTime has to be set before
================
*/
void Anim_SetRate(sAnimCtrl *pCtrl, f32 rate)
{
    pCtrl->frameRate = rate;
    pCtrl->frameLen = 1000.0f / rate;

    pCtrl->endTime = pCtrl->startTime + (s32) ((pCtrl->pAnim->numFrames - 1) * pCtrl->frameLen);
}

/*
================
Anim_GetFrame

A frame of an animation, and if pqtnRot and pPos aren't NULL the turn and the position of its root. The rotations of all nodes stand behind the
frame. In an animation that repeats, the position goes on from round to round; with bKillTranslation only the height is left of it
================
*/
sAnimFrame *Anim_GetFrame(sAnim *pAnim, s32 nFrame, BOOL bKillTranslation, sQtn *pqtnRot, sVec3 *pPos)
{
    s32 nAnimFrame;
    sAnimFrame *pFrame = (sAnimFrame *) (pAnim + 1);

    if (pAnim->nFlags & 0x2) {    // it repeats
        nAnimFrame = nFrame % pAnim->numFrames;
        pFrame = (sAnimFrame *) ((char *) pFrame + nAnimFrame * pAnim->framesz);
    } else {
        nAnimFrame = MIN(pAnim->numFrames - 1, nFrame);
        pFrame = (sAnimFrame *) ((char *) pFrame + nAnimFrame * pAnim->framesz);
    }

    if (pqtnRot) {
        sEuler *pRot;

        pRot = (sEuler *) (pFrame + 1);
        Qtn_SetFromEuler(pqtnRot, pRot->x, pRot->y, pRot->z);
    }

    if (pPos) {
        if (bKillTranslation) {
            Vec3_Set(pPos, 0.0f, pFrame->rootPos.y, 0.0f);
        } else {
            f32 fCycle;

            fCycle = nFrame / pAnim->numFrames;
            Vec3_Copy(pPos, &pFrame->rootPos);

            if (pAnim->nFlags & 0x2) {
                pPos->x += pAnim->vTotalDistance.x * fCycle;
                pPos->y += pAnim->vTotalDistance.y * fCycle;
                pPos->z += pAnim->vTotalDistance.z * fCycle;
            }
        }
    }

    return pFrame;
}

/*
================
Anim_UpdateCtrl

Moves a control on to a time: the two frames that it lies between, and vCurPos by what the root has moved since the last call, turned by
pQtnAdjust. pRootRot gets the turn of the root unless it is NULL
================
*/
void Anim_UpdateCtrl(sAnimCtrl *pCtrl, s32 time, sQtn *pQtnAdjust, sQtn *pRootRot)
{
    sQtn q1, q2;
    sQtn temp_q;
    sVec3 pos1, pos2;
    sVec3 vTempPos;
    f32 beta, alpha;

    time -= pCtrl->startTime;

    pCtrl->fFrame = time / pCtrl->frameLen + pCtrl->startFrame;
    pCtrl->currFrame = Math_FToLTrunc(pCtrl->fFrame);
    pCtrl->tween = pCtrl->fFrame - pCtrl->currFrame;

    pCtrl->nextFrame = pCtrl->currFrame + 1;

    if (pCtrl->pAnim->nFlags & 0x2) {
        pCtrl->nCycles = pCtrl->nextFrame / pCtrl->pAnim->numFrames;
    } else {
        pCtrl->nCycles = 0;
    }
    pCtrl->pCurrFrame = Anim_GetFrame(pCtrl->pAnim, pCtrl->currFrame, pCtrl->bKillTranslation, &q1, &pos1);
    pCtrl->pNextFrame = Anim_GetFrame(pCtrl->pAnim, pCtrl->nextFrame, pCtrl->bKillTranslation, &q2, &pos2);

    Qtn_Slerp(&temp_q, &q1, &q2, pCtrl->tween);

    beta = pCtrl->tween;
    alpha = 1.0f - beta;

    vTempPos.x = alpha * pos1.x + beta * pos2.x;
    vTempPos.y = alpha * pos1.y + beta * pos2.y;
    vTempPos.z = alpha * pos1.z + beta * pos2.z;

    // how far since the last time
    Vec3_Sub(&pos1, &vTempPos, &pCtrl->vLastAnimPos);
    Vec3_Copy(&pCtrl->vLastAnimPos, &vTempPos);

    Qtn_RotPoint(&vTempPos, &pos1, pQtnAdjust);
    Vec3_AddEq(&pCtrl->vCurPos, &vTempPos);

    if (pRootRot) {
        Qtn_Mult(pRootRot, pQtnAdjust, &temp_q);
    }
}

/*
================
Anim_OutputFrame

Works out the positions and turns of all nodes for a time of one animation. pQtnAdjust is the turn of the character
================
*/
void Anim_OutputFrame(sAnimOutput *pOutput, sAnimCtrl *pCtrl, s32 time, sVec3 *pPos, sQtn *pQtnAdjust)
{
    s32 lp;

    gpOutput = pOutput;
    gpCtrl = pCtrl;
    gpSkel = pCtrl->pSkel;
    gpAnim = pCtrl->pAnim;

    pOutput->timeStamp = time;
    pOutput->numNodes = gpSkel->numNodes;

    Anim_UpdateCtrl(pCtrl, time, pQtnAdjust, &pOutput->aQtn[0]);

    Vec3_Set(&pOutput->vFloorOffset, 0.0f, -(pCtrl->vLastAnimPos.y + pCtrl->pSkel->aNode[0].pos.y), 0.0f);
    Vec3_Copy(&pOutput->aPos[0], &pCtrl->vCurPos);

    if (gpSkel->aNode[0].child == -1) {
        return;
    }
    recurseNode(gpSkel->aNode[0].child, 0);

    for (lp = 0; lp < pOutput->numNodes; lp++) {
        Qtn_ToMat(&pOutput->aMat[lp], &pOutput->aQtn[lp]);
    }
    Qtn_RotPoint(&pOutput->vLocalHeading, &gvForward, pQtnAdjust);
}

/*
================
Anim_InitBlend

Sets the times for changing from one animation into another: the first one ends when its frame delta1 is width frames old, and the second one begins
with its frame delta2 when the change does
================
*/
void Anim_InitBlend(sAnimCtrl *pCtrl1, sAnimCtrl *pCtrl2, s32 delta1, s32 delta2, s32 width, s32 nCurTime)
{
    pCtrl1->delta = delta1;
    pCtrl2->delta = delta2;
    pCtrl1->width = width;
    pCtrl2->width = width;

    pCtrl1->startBlendTime = pCtrl1->startTime + Math_FToLTrunc(delta1 * pCtrl1->frameLen + 1.0f);
    pCtrl1->endBlendTime = pCtrl1->startBlendTime + Math_FToLTrunc(width * pCtrl1->frameLen);
    pCtrl1->startFrame = 0;
    pCtrl1->endTime = pCtrl1->endBlendTime;

    pCtrl2->startTime = pCtrl1->startBlendTime;
    pCtrl2->startFrame = delta2;
    pCtrl2->endTime = pCtrl2->startTime + (s32) ((pCtrl2->pAnim->numFrames - delta2 - 1) * pCtrl2->frameLen);

    if (pCtrl2->endTime < pCtrl1->endBlendTime) {
        pCtrl2->endTime = pCtrl1->endBlendTime;
    }

    pCtrl2->currFrame = -1;    // it hasn't begun yet
    pCtrl1->nJointLock = -1;

    Vec3_Copy(&pCtrl2->vCurPos, &pCtrl1->vCurPos);
}

/*
================
blendRecurseNode

recurseNode for the time in which one animation changes into another one
================
*/
static void blendRecurseNode(s32 node, s32 parent)
{
    sAnimFrame *pFrame, *pNextFrame;
    sEuler *pRot, *pNextRot;
    sQtn q1, q2, q3, q4;
    sQtn rot;
    sVec3 skelPos, pos;

    pFrame = gpCtrl->pCurrFrame;
    pRot = (sEuler *) (pFrame + 1);
    pNextFrame = gpCtrl->pNextFrame;
    pNextRot = (sEuler *) (pNextFrame + 1);

    Qtn_SetFromEuler(&q1, pRot[node].x, pRot[node].y, pRot[node].z);
    Qtn_SetFromEuler(&q2, pNextRot[node].x, pNextRot[node].y, pNextRot[node].z);
    Qtn_Slerp(&q3, &q1, &q2, gpCtrl->tween);

    pFrame = gpCtrl2->pCurrFrame;
    pRot = (sEuler *) (pFrame + 1);
    pNextFrame = gpCtrl2->pNextFrame;
    pNextRot = (sEuler *) (pNextFrame + 1);

    Qtn_SetFromEuler(&q1, pRot[node].x, pRot[node].y, pRot[node].z);
    Qtn_SetFromEuler(&q2, pNextRot[node].x, pNextRot[node].y, pNextRot[node].z);
    Qtn_Slerp(&q4, &q1, &q2, gpCtrl2->tween);

    Qtn_Slerp(&rot, &q3, &q4, gTween);

    Qtn_Mult(&gpOutput->aQtn[node], &gpOutput->aQtn[parent], &rot);

    skelPos.x = gpSkel->aNode[node].pos.x - gpSkel->aNode[parent].pos.x;
    skelPos.y = gpSkel->aNode[node].pos.y - gpSkel->aNode[parent].pos.y;
    skelPos.z = gpSkel->aNode[node].pos.z - gpSkel->aNode[parent].pos.z;

    Qtn_RotPoint(&pos, &skelPos, &gpOutput->aQtn[parent]);

    gpOutput->aPos[node].x = pos.x + gpOutput->aPos[parent].x;
    gpOutput->aPos[node].y = pos.y + gpOutput->aPos[parent].y;
    gpOutput->aPos[node].z = pos.z + gpOutput->aPos[parent].z;

    if (gpSkel->aNode[node].child != -1) {
        blendRecurseNode(gpSkel->aNode[node].child, node);
    }

    if (gpSkel->aNode[node].peer != -1) {
        blendRecurseNode(gpSkel->aNode[node].peer, parent);
    }
}

/*
================
Anim_OutputBlend

Works out the positions and turns of all nodes for a time in which pCtrl1's animation changes into pCtrl2's: before and after the change from one of
them alone, else from both. Anim_InitBlend has set the times
================
*/
void Anim_OutputBlend(sAnimOutput *pOutput, sAnimCtrl *pCtrl1, sAnimCtrl *pCtrl2, s32 time, sVec3 *pPos, sQtn *pQtnAdjust)
{
    sQtn q1, q2;
    sVec3 pos1, pos2;
    s32 lp;
    f32 alpha, beta;
    sQtn qtnTurn;

    gpOutput = pOutput;
    gpSkel = pCtrl1->pSkel;

    pOutput->timeStamp = time;
    pOutput->numNodes = gpSkel->numNodes;

    // the second animation begins where the first one has brought the character
    if (pCtrl2->currFrame == -1 && time >= pCtrl2->startTime) {
        if (pCtrl1->pAnim->vTotalDistance.y != 0.0f) {
            Anim_UpdateCtrl(pCtrl1, pCtrl1->endTime, pQtnAdjust, NULL);
        } else {
            Anim_UpdateCtrl(pCtrl1, pCtrl1->startBlendTime, pQtnAdjust, NULL);
        }

        Vec3_Copy(&pCtrl2->vCurPos, &pCtrl1->vCurPos);
        Anim_GetFrame(pCtrl2->pAnim, pCtrl2->startFrame, pCtrl2->bKillTranslation, NULL, &pCtrl2->vLastAnimPos);

        if (pCtrl1->pAnim->vTotalDistance.y != 0.0f) {
            if (!(pCtrl1->pAnim->nFlags & 0x2)) {
                pCtrl2->vLastAnimPos.y = pCtrl1->vLastAnimPos.y - pCtrl1->pAnim->vTotalDistance.y;
            }
        } else {
            pCtrl2->vLastAnimPos.y = pCtrl1->vLastAnimPos.y;
        }

        if (pCtrl1->nJointLock != -1) {
            Vec3_Copy(&pCtrl1->vJointLockPos, &pOutput->aPos[pCtrl1->nJointLock]);
        }
    }

    if (time < pCtrl1->startBlendTime || time >= pCtrl1->endBlendTime) {
        sAnimCtrl *pCtrl;

        if (time > pCtrl2->startTime) {
            pCtrl = pCtrl2;
            Qtn_Mult(&qtnTurn, &pCtrl1->qatBlndRot, pQtnAdjust);
        } else {
            pCtrl = pCtrl1;
            Qtn_Copy(&qtnTurn, pQtnAdjust);
        }
        gpCtrl = pCtrl;
        gpAnim = pCtrl->pAnim;

        Anim_UpdateCtrl(pCtrl, time, &qtnTurn, &pOutput->aQtn[0]);

        Vec3_Set(&pOutput->vFloorOffset, 0.0f, -(pCtrl->vLastAnimPos.y + pCtrl->pSkel->aNode[0].pos.y), 0.0f);
        Vec3_Copy(&pOutput->aPos[0], &pCtrl->vCurPos);

        if (gpSkel->aNode[0].child == -1) {
            return;
        }
        recurseNode(gpSkel->aNode[0].child, 0);

        Qtn_RotPoint(&pOutput->vLocalHeading, &gvForward, &qtnTurn);

        for (lp = 0; lp < pOutput->numNodes; lp++) {
            Qtn_ToMat(&pOutput->aMat[lp], &pOutput->aQtn[lp]);
        }
        return;
    }

    gpOutput = pOutput;

    gpCtrl = pCtrl1;
    gpSkel = pCtrl1->pSkel;
    gpAnim = pCtrl1->pAnim;
    gpCtrl2 = pCtrl2;
    gpAnim2 = pCtrl2->pAnim;

    gTween = (f32) (time - pCtrl1->startBlendTime) / (f32) (pCtrl1->endBlendTime - pCtrl1->startBlendTime);

    Anim_UpdateCtrl(pCtrl1, time, pQtnAdjust, &q1);
    Vec3_Set(&pOutput->vFloorOffset, 0.0f, -(pCtrl1->vLastAnimPos.y * (1.0f - gTween) + pCtrl1->pSkel->aNode[0].pos.y), 0.0f);

    Qtn_Mult(&qtnTurn, &pCtrl1->qatBlndRot, pQtnAdjust);
    Anim_UpdateCtrl(pCtrl2, time, &qtnTurn, &q2);

    if (pCtrl1->pAnim->vTotalDistance.y != 0.0f) {
        Vec3_Set(&pOutput->vFloorOffset, 0.0f, -(pCtrl2->vLastAnimPos.y + pCtrl2->pSkel->aNode[0].pos.y), 0.0f);
    } else {
        pOutput->vFloorOffset.y -= pCtrl2->vLastAnimPos.y * gTween;
    }

    Qtn_Slerp(&pOutput->aQtn[0], &q1, &q2, gTween);

    beta = gTween;
    alpha = 1.0f - beta;

    pOutput->aPos[0].x = alpha * pCtrl1->vCurPos.x + beta * pCtrl2->vCurPos.x;
    pOutput->aPos[0].y = alpha * pCtrl1->vCurPos.y + beta * pCtrl2->vCurPos.y;
    pOutput->aPos[0].z = alpha * pCtrl1->vCurPos.z + beta * pCtrl2->vCurPos.z;

    if (gpSkel->aNode[0].child == -1) {
        return;
    }
    blendRecurseNode(gpSkel->aNode[0].child, 0);

    // one joint stays where it was when the change began, a foot on the ground for example
    if (pCtrl1->nJointLock != -1) {
        sVec3 vAdjust;

        Vec3_Sub(&vAdjust, &pCtrl1->vJointLockPos, &pOutput->aPos[pCtrl1->nJointLock]);
        if (pCtrl1->pAnim->vTotalDistance.y == 0.0f || pCtrl2->pAnim->vTotalDistance.y == 0.0f) {
            vAdjust.y = 0.0f;
        }
        for (lp = 0; lp < pOutput->numNodes; lp++) {
            Vec3_AddEq(&pOutput->aPos[lp], &vAdjust);
        }
        Vec3_AddEq(&pCtrl1->vCurPos, &vAdjust);
        Vec3_AddEq(&pCtrl2->vCurPos, &vAdjust);
    }

    Qtn_RotPoint(&pos1, &gvForward, pQtnAdjust);
    Qtn_RotPoint(&pos2, &gvForward, &qtnTurn);

    pOutput->vLocalHeading.x = alpha * pos1.x + beta * pos2.x;
    pOutput->vLocalHeading.z = alpha * pos1.z + beta * pos2.z;
    pOutput->vLocalHeading.y = 0.0f;

    for (lp = 0; lp < pOutput->numNodes; lp++) {
        Qtn_ToMat(&pOutput->aMat[lp], &pOutput->aQtn[lp]);
    }
}

/*
================
Anim_OutputMix

Works out the positions and turns of all nodes for two animations that run at the same time. mix is 0 for the first one alone and 1 for the second
one alone; pPos is added to the positions of both
================
*/
void Anim_OutputMix(sAnimOutput *pOutput, sAnimCtrl *pCtrl1, sAnimCtrl *pCtrl2, s32 time, f32 mix, sVec3 *pPos, sQtn *pQtnAdjust)
{
    f32 frame;
    sQtn q1, q2, q3, q4;
    sVec3 pos1, pos2, pos3, pos4;
    s32 lp;
    f32 alpha, beta;
    sQtn temp_q;
    sVec3 vTempPos;
    sVec3 vDelta;

    gpOutput = pOutput;
    gpSkel = pCtrl1->pSkel;
    gpCtrl = pCtrl1;
    gpAnim = pCtrl1->pAnim;
    gpCtrl2 = pCtrl2;
    gpAnim2 = pCtrl2->pAnim;

    pOutput->timeStamp = time;
    pOutput->numNodes = gpSkel->numNodes;

    frame = time - pCtrl1->startTime;
    frame /= pCtrl1->frameLen;

    pCtrl1->currFrame = Math_FToLTrunc(frame);
    pCtrl1->tween = frame - pCtrl1->currFrame;
    pCtrl1->nextFrame = pCtrl1->currFrame + 1;

    pCtrl1->pCurrFrame = Anim_GetFrame(pCtrl1->pAnim, pCtrl1->currFrame, pCtrl1->bKillTranslation, &q1, &pos1);
    pCtrl1->pNextFrame = Anim_GetFrame(pCtrl1->pAnim, pCtrl1->nextFrame, pCtrl1->bKillTranslation, &q2, &pos2);

    Qtn_Slerp(&temp_q, &q1, &q2, pCtrl1->tween);

    beta = pCtrl1->tween;
    alpha = 1.0f - beta;

    vTempPos.x = alpha * pos1.x + beta * pos2.x;
    vTempPos.y = alpha * pos1.y + beta * pos2.y;
    vTempPos.z = alpha * pos1.z + beta * pos2.z;

    Qtn_Mult(&q3, pQtnAdjust, &temp_q);

    Vec3_Sub(&vDelta, &vTempPos, &pCtrl1->vLastAnimPos);
    Vec3_Copy(&pCtrl1->vLastAnimPos, &vTempPos);

    Qtn_RotPoint(&pos3, &vDelta, pQtnAdjust);

    pos3.x += pCtrl1->vCurPos.x + pPos->x;
    pos3.y += pCtrl1->vCurPos.y + pPos->y;
    pos3.z += pCtrl1->vCurPos.z + pPos->z;
    Vec3_Copy(&pCtrl1->vCurPos, &pos3);

    frame = time - pCtrl2->startTime;
    frame /= pCtrl1->frameLen;    // guess: pCtrl2's was meant

    pCtrl2->currFrame = Math_FToLTrunc(frame);
    pCtrl2->tween = frame - pCtrl2->currFrame;
    pCtrl2->nextFrame = pCtrl2->currFrame + 1;

    pCtrl2->pCurrFrame = Anim_GetFrame(pCtrl2->pAnim, pCtrl2->currFrame, pCtrl2->bKillTranslation, &q1, &pos1);
    pCtrl2->pNextFrame = Anim_GetFrame(pCtrl2->pAnim, pCtrl2->nextFrame, pCtrl2->bKillTranslation, &q2, &pos2);

    Qtn_Slerp(&temp_q, &q1, &q2, pCtrl2->tween);

    beta = pCtrl2->tween;
    alpha = 1.0f - beta;

    vTempPos.x = alpha * pos1.x + beta * pos2.x;
    vTempPos.y = alpha * pos1.y + beta * pos2.y;
    vTempPos.z = alpha * pos1.z + beta * pos2.z;

    Qtn_Mult(&q4, pQtnAdjust, &temp_q);

    Vec3_Sub(&vDelta, &vTempPos, &pCtrl2->vLastAnimPos);
    Vec3_Copy(&pCtrl2->vLastAnimPos, &vTempPos);

    Qtn_RotPoint(&pos4, &vDelta, pQtnAdjust);

    pos4.x += pCtrl2->vCurPos.x + pPos->x;
    pos4.y += pCtrl2->vCurPos.y + pPos->y;
    pos4.z += pCtrl2->vCurPos.z + pPos->z;
    Vec3_Copy(&pCtrl2->vCurPos, &pos4);

    gTween = mix;

    Qtn_Slerp(&pOutput->aQtn[0], &q3, &q4, gTween);

    beta = gTween;
    alpha = 1.0f - beta;

    pOutput->aPos[0].x = alpha * pos3.x + beta * pos4.x;
    pOutput->aPos[0].y = alpha * pos3.y + beta * pos4.y;
    pOutput->aPos[0].z = alpha * pos3.z + beta * pos4.z;

    if (gpSkel->aNode[0].child == -1) {
        return;
    }
    mixRecurseNode(gpSkel->aNode[0].child, 0);

    for (lp = 0; lp < pOutput->numNodes; lp++) {
        Qtn_ToMat(&pOutput->aMat[lp], &pOutput->aQtn[lp]);
    }
}

/*
================
mixRecurseNode

recurseNode for Anim_OutputMix. All nodes below the first ones go to blendRecurseNode, which does the same
================
*/
static void mixRecurseNode(s32 node, s32 parent)
{
    sAnimFrame *pFrame, *pNextFrame;
    sEuler *pRot, *pNextRot;
    sQtn q1, q2, q3, q4;
    sQtn rot;
    sVec3 skelPos, pos;

    pFrame = gpCtrl->pCurrFrame;
    pRot = (sEuler *) (pFrame + 1);
    pNextFrame = gpCtrl->pNextFrame;
    pNextRot = (sEuler *) (pNextFrame + 1);

    Qtn_SetFromEuler(&q1, pRot[node].x, pRot[node].y, pRot[node].z);
    Qtn_SetFromEuler(&q2, pNextRot[node].x, pNextRot[node].y, pNextRot[node].z);
    Qtn_Slerp(&q3, &q1, &q2, gpCtrl->tween);

    pFrame = gpCtrl2->pCurrFrame;
    pRot = (sEuler *) (pFrame + 1);
    pNextFrame = gpCtrl2->pNextFrame;
    pNextRot = (sEuler *) (pNextFrame + 1);

    Qtn_SetFromEuler(&q1, pRot[node].x, pRot[node].y, pRot[node].z);
    Qtn_SetFromEuler(&q2, pNextRot[node].x, pNextRot[node].y, pNextRot[node].z);
    Qtn_Slerp(&q4, &q1, &q2, gpCtrl2->tween);

    Qtn_Slerp(&rot, &q3, &q4, gTween);

    Qtn_Mult(&gpOutput->aQtn[node], &gpOutput->aQtn[parent], &rot);

    skelPos.x = gpSkel->aNode[node].pos.x - gpSkel->aNode[parent].pos.x;
    skelPos.y = gpSkel->aNode[node].pos.y - gpSkel->aNode[parent].pos.y;
    skelPos.z = gpSkel->aNode[node].pos.z - gpSkel->aNode[parent].pos.z;

    Qtn_RotPoint(&pos, &skelPos, &gpOutput->aQtn[parent]);

    gpOutput->aPos[node].x = pos.x + gpOutput->aPos[parent].x;
    gpOutput->aPos[node].y = pos.y + gpOutput->aPos[parent].y;
    gpOutput->aPos[node].z = pos.z + gpOutput->aPos[parent].z;

    if (gpSkel->aNode[node].child != -1) {
        blendRecurseNode(gpSkel->aNode[node].child, node);
    }

    if (gpSkel->aNode[node].peer != -1) {
        blendRecurseNode(gpSkel->aNode[node].peer, parent);
    }
}

/*
================
Anim_MoveToOrigin

Moves all frames of an animation so that the first one stands at the origin. The height stays
================
*/
void Anim_MoveToOrigin(sAnim *pAnim)
{
    sAnimCtrl ctrl;
    sVec3 posAdjust;
    sAnimFrame *pFrame;
    s32 lp;

    Anim_Install(&ctrl, pAnim);    // BUG: it looks at the pAnim of ctrl, which was never set

    pFrame = ctrl.pFrame;
    Vec3_Copy(&posAdjust, &pFrame->rootPos);
    Vec3_Scale(&posAdjust, -1.0f);
    posAdjust.y = 0.0f;

    for (lp = 0; lp < pAnim->numFrames; lp++) {
        pFrame = (sAnimFrame *) ((char *) ctrl.pFrame + lp * pAnim->framesz);
        Vec3_AddEq(&pFrame->rootPos, &posAdjust);
    }
}

/*
================
recurseFindPosAtFrame

The position of a joint in relation to the root, for one frame's rotations, and its turn unless pQtn is NULL
================
*/
static void recurseFindPosAtFrame(sAnimSkel *pSkel, sEuler *pRot, s32 nJoint, sQtn *pQtn, sVec3 *pvPos)
{
    sVec3 vPar;
    sQtn qtnPar;
    sQtn qtnTemp;
    s32 nParent;

    nParent = pSkel->aNode[nJoint].parent;
    if (pQtn) {
        Qtn_SetFromEuler(pQtn, pRot[nJoint].x, pRot[nJoint].y, pRot[nJoint].z);
    }
    Vec3_Sub(pvPos, &pSkel->aNode[nJoint].pos, &pSkel->aNode[nParent].pos);

    while (nParent != -1 && pSkel->aNode[nParent].parent != -1) {
        nJoint = nParent;
        nParent = pSkel->aNode[nJoint].parent;

        Qtn_SetFromEuler(&qtnPar, pRot[nJoint].x, pRot[nJoint].y, pRot[nJoint].z);
        Vec3_Sub(&vPar, &pSkel->aNode[nJoint].pos, &pSkel->aNode[nParent].pos);

        Qtn_RotPoint(pvPos, pvPos, &qtnPar);
        Vec3_AddEq(pvPos, &vPar);

        if (pQtn) {
            Qtn_Mult(&qtnTemp, &qtnPar, pQtn);
            Qtn_Copy(pQtn, &qtnTemp);
        }
    }
}

/*
================
Anim_FindAnimPosAtFrame

Where a joint is in a frame of a control's animation, as the animation itself has it
================
*/
void Anim_FindAnimPosAtFrame(sAnimCtrl *pCtrl, s32 nFrame, s32 nJoint, sVec3 *pvPos)
{
    sVec3 vPos;
    sVec3 vDelta;
    sQtn quat;
    sAnimFrame *pFrame;

    pFrame = Anim_GetFrame(pCtrl->pAnim, nFrame, FALSE, &quat, pvPos);

    if (pCtrl->pSkel->aNode[0].child != -1) {
        recurseFindPosAtFrame(pCtrl->pSkel, (sEuler *) (pFrame + 1), nJoint, NULL, &vPos);
        Qtn_RotPoint(&vDelta, &vPos, &quat);
        Vec3_AddEq(pvPos, &vDelta);
    }
}

/*
================
Anim_FindPosAtFrame

Where a joint will be in the world in a frame of a control's animation. pQtnAdjust is the turn of the character, or NULL
================
*/
void Anim_FindPosAtFrame(sAnimCtrl *pCtrl, sQtn *pQtnAdjust, s32 nFrame, s32 nJoint, sVec3 *pvPos)
{
    sVec3 vPos;
    sVec3 vDelta;
    sQtn quat1, quat2;
    sAnimFrame *pFrame;

    pFrame = Anim_GetFrame(pCtrl->pAnim, nFrame, FALSE, &quat2, &vPos);

    if (pQtnAdjust) {
        Qtn_Mult(&quat1, pQtnAdjust, &quat2);
        Vec3_Sub(&vDelta, &vPos, &pCtrl->vLastAnimPos);
        Qtn_RotPoint(pvPos, &vDelta, pQtnAdjust);
    } else {
        Qtn_Copy(&quat1, &quat2);
        Vec3_Sub(&vDelta, &vPos, &pCtrl->vLastAnimPos);
        Vec3_Copy(pvPos, &vDelta);
    }
    Vec3_AddEq(pvPos, &pCtrl->vCurPos);

    if (pCtrl->pSkel->aNode[0].child != -1) {
        recurseFindPosAtFrame(pCtrl->pSkel, (sEuler *) (pFrame + 1), nJoint, &quat2, &vPos);
        Qtn_RotPoint(&vDelta, &vPos, &quat1);
        Vec3_AddEq(pvPos, &vDelta);
    }
}

/*
================
Anim_GetDistanceOverFrames

How far a control's animation moves the root between two frames
================
*/
void Anim_GetDistanceOverFrames(sAnimCtrl *pAnimCtrl, u32 nStartFrame, u32 nEndFrame, sVec3 *pvDistance)
{
    sVec3 vPos1, vPos2;

    Anim_GetFrame(pAnimCtrl->pAnim, nStartFrame, FALSE, NULL, &vPos1);
    Anim_GetFrame(pAnimCtrl->pAnim, nEndFrame, FALSE, NULL, &vPos2);
    Vec3_Sub(pvDistance, &vPos2, &vPos1);
}

/*
================
recurseNode

Works out the position and the turn of a node between the control's two frames, then those of all nodes below it and of its next brothers
================
*/
static void recurseNode(s32 node, s32 parent)
{
    sAnimFrame *pFrame, *pNextFrame;
    sEuler *pRot, *pNextRot;
    sQtn q1, q2;
    sQtn rot;
    sVec3 skelPos, pos;

    pFrame = gpCtrl->pCurrFrame;
    pRot = (sEuler *) (pFrame + 1);
    pNextFrame = gpCtrl->pNextFrame;
    pNextRot = (sEuler *) (pNextFrame + 1);

    Qtn_SetFromEuler(&q1, pRot[node].x, pRot[node].y, pRot[node].z);
    Qtn_SetFromEuler(&q2, pNextRot[node].x, pNextRot[node].y, pNextRot[node].z);
    Qtn_Slerp(&rot, &q1, &q2, gpCtrl->tween);

    Qtn_Mult(&gpOutput->aQtn[node], &gpOutput->aQtn[parent], &rot);

    skelPos.x = gpSkel->aNode[node].pos.x - gpSkel->aNode[parent].pos.x;
    skelPos.y = gpSkel->aNode[node].pos.y - gpSkel->aNode[parent].pos.y;
    skelPos.z = gpSkel->aNode[node].pos.z - gpSkel->aNode[parent].pos.z;

    Qtn_RotPoint(&pos, &skelPos, &gpOutput->aQtn[parent]);

    gpOutput->aPos[node].x = pos.x + gpOutput->aPos[parent].x;
    gpOutput->aPos[node].y = pos.y + gpOutput->aPos[parent].y;
    gpOutput->aPos[node].z = pos.z + gpOutput->aPos[parent].z;

    if (gpSkel->aNode[node].child != -1) {
        recurseNode(gpSkel->aNode[node].child, node);
    }

    if (gpSkel->aNode[node].peer != -1) {
        recurseNode(gpSkel->aNode[node].peer, parent);
    }
}

/*
================
Qtn_RotPointInv

Turns a point back by a quaternion
================
*/
static inline void Qtn_RotPointInv(sVec3 *pvOut, sVec3 *pvIn, sQtn *pQtn) // our name
{
    sQtn q3;

    q3.w = pQtn->x * pvIn->x + pQtn->y * pvIn->y + pQtn->z * pvIn->z;
    q3.x = pQtn->w * pvIn->x - pQtn->y * pvIn->z + pQtn->z * pvIn->y;
    q3.y = pQtn->w * pvIn->y - pQtn->z * pvIn->x + pQtn->x * pvIn->z;
    q3.z = pQtn->w * pvIn->z - pQtn->x * pvIn->y + pQtn->y * pvIn->x;

    pvOut->x = q3.x * pQtn->w + q3.w * pQtn->x + q3.y * pQtn->z - q3.z * pQtn->y;
    pvOut->y = q3.y * pQtn->w + q3.w * pQtn->y + q3.z * pQtn->x - q3.x * pQtn->z;
    pvOut->z = q3.z * pQtn->w + q3.w * pQtn->z + q3.x * pQtn->y - q3.y * pQtn->x;
}

/*
================
recurseRemoveParent

Makes the position and the turn of a node, of its next brothers and of all nodes below them relative to their parents. A node that MAT_MARK stands in
already keeps its turn
================
*/
void recurseRemoveParent(s32 nNode, s32 nParent)
{
    sQtn qtnTmp;

    if (gpSkel->aNode[nNode].child != -1) {
        recurseRemoveParent(gpSkel->aNode[nNode].child, nNode);
    }
    if (gpSkel->aNode[nNode].peer != -1) {
        recurseRemoveParent(gpSkel->aNode[nNode].peer, nParent);
    }

    Vec3_SubEq(&gpOutput->aPos[nNode], &gpOutput->aPos[nParent]);
    Qtn_RotPointInv(&gpOutput->aPos[nNode], &gpOutput->aPos[nNode], &gpOutput->aQtn[nParent]);
    Qtn_Copy(&qtnTmp, &gpOutput->aQtn[nNode]);

    if (gpOutput->aMat[nNode].Xx != MAT_MARK) {
        Qtn_MultInvLeft(&gpOutput->aQtn[nNode], &gpOutput->aQtn[nParent], &qtnTmp);
        gpOutput->aMat[nNode].Xx = MAT_MARK;
    }
}

/*
================
recurseApplyParent

The way back from recurseRemoveParent. A node whose matrix isn't marked any more has its turn already
================
*/
void recurseApplyParent(s32 nNode, s32 nParent)
{
    Qtn_RotPoint(&gpOutput->aPos[nNode], &gpOutput->aPos[nNode], &gpOutput->aQtn[nParent]);
    Vec3_AddEq(&gpOutput->aPos[nNode], &gpOutput->aPos[nParent]);

    if (gpOutput->aMat[nNode].Xx == MAT_MARK) {
        sQtn qtnTmp;

        Qtn_Copy(&qtnTmp, &gpOutput->aQtn[nNode]);
        Qtn_Mult(&gpOutput->aQtn[nNode], &gpOutput->aQtn[nParent], &qtnTmp);
        Qtn_ToMat(&gpOutput->aMat[nNode], &gpOutput->aQtn[nNode]);
    }

    if (gpSkel->aNode[nNode].peer != -1) {
        recurseApplyParent(gpSkel->aNode[nNode].peer, nParent);
    }
    if (gpSkel->aNode[nNode].child != -1) {
        recurseApplyParent(gpSkel->aNode[nNode].child, nNode);
    }
}

/*
================
Anim_RotateNode

Gives a node another turn, and moves all nodes below it along. The node's own matrix stays as it is
================
*/
void Anim_RotateNode(sAnimSkel *pAnimSkel, sAnimOutput *pAnimOut, s32 nNode, sQtn *pQtnRot)
{
    gpSkel = pAnimSkel;
    gpOutput = pAnimOut;

    recurseRemoveParent(pAnimSkel->aNode[nNode].child, nNode);
    Qtn_Copy(&pAnimOut->aQtn[nNode], pQtnRot);
    recurseApplyParent(pAnimSkel->aNode[nNode].child, nNode);
}

/*
================
Anim_RotateNodeHier

Turns a node towards pQtnRot together with up to nParents nodes above it. pfWeight has the share of the turn that each of them takes, from the node
itself upwards. The part fWeightPassDown of the parents' turns moves the nodes below them along, the rest doesn't
================
*/
void Anim_RotateNodeHier(sAnimSkel *pAnimSkel, sAnimOutput *pAnimOut, s32 nNode, sQtn *pQtnRot, f32 *pfWeight, f32 fWeightPassDown, s32 nParents)
{
    s32 nNodeParent, nParent;
    sQtn qtnTurn, qtnTurn2;
    sQtn qtnTemp;

    gpSkel = pAnimSkel;
    gpOutput = pAnimOut;

    // the whole turn, from what the node has now
    Qtn_MultInvRight(&qtnTurn, pQtnRot, &pAnimOut->aQtn[nNode]);

    nNodeParent = nNode;
    pAnimOut->aMat[nNodeParent].Xx = MAT_MARK;

    for (nParent = 0; nParent < nParents && pAnimSkel->aNode[nNodeParent].parent != -1; nParent++) {
        nNodeParent = pAnimSkel->aNode[nNodeParent].parent;
        pAnimOut->aMat[nNodeParent].Xx = MAT_MARK;
    }
    nParents = nParent;

    recurseRemoveParent(nNodeParent, pAnimSkel->aNode[nNodeParent].parent);

    nNodeParent = nNode;
    Qtn_Slerp(&qtnTurn2, &gIdentityQtn, &qtnTurn, pfWeight[0]);
    Qtn_Mult(&qtnTemp, &qtnTurn2, &pAnimOut->aQtn[nNodeParent]);
    Qtn_Copy(&pAnimOut->aQtn[nNodeParent], &qtnTemp);
    Qtn_ToMat(&gpOutput->aMat[nNodeParent], &gpOutput->aQtn[nNodeParent]);

    for (nParent = 0; nParent < nParents; nParent++) {
        nNodeParent = pAnimSkel->aNode[nNodeParent].parent;
        Qtn_Slerp(&qtnTurn2, &gIdentityQtn, &qtnTurn, pfWeight[nParent + 1] * fWeightPassDown);
        Qtn_Mult(&qtnTemp, &qtnTurn2, &pAnimOut->aQtn[nNodeParent]);
        Qtn_Copy(&pAnimOut->aQtn[nNodeParent], &qtnTemp);
        Qtn_ToMat(&pAnimOut->aMat[nNodeParent], &pAnimOut->aQtn[nNodeParent]);
    }

    recurseApplyParent(nNodeParent, pAnimSkel->aNode[nNodeParent].parent);

    nNodeParent = nNode;
    for (nParent = 0; nParent < nParents; nParent++) {
        nNodeParent = pAnimSkel->aNode[nNodeParent].parent;
        Qtn_Slerp(&qtnTurn2, &gIdentityQtn, &qtnTurn, pfWeight[nParent + 1] * (1.0f - fWeightPassDown));
        Qtn_Mult(&qtnTemp, &qtnTurn2, &pAnimOut->aQtn[nNodeParent]);
        Qtn_Copy(&pAnimOut->aQtn[nNodeParent], &qtnTemp);
        Qtn_ToMat(&pAnimOut->aMat[nNodeParent], &pAnimOut->aQtn[nNodeParent]);
    }
}
