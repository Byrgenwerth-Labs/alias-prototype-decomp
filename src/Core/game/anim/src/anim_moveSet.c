// anim_moveSet.c -- sets of moves: which animation a character walks or runs with, by speed and direction

#include "common.h"
#include "Core/game/maths/inc/ps2_vecmat.h"

/*
================
Anim_MoveSetInit

A set that has moves for one direction only
================
*/
void Anim_MoveSetInit(sAnimMoveSet *pMoveSet, sAnimSet *pAnimSet, u32 nMoves)
{
    pMoveSet->nFlags = 0;
    pMoveSet->pAnimSet = pAnimSet;
    pMoveSet->aMoveDir[CHARACTER_MOVEDIR_FORWARD].pMoves = malloc(nMoves * sizeof(sAnimMove));
    pMoveSet->aMoveDir[CHARACTER_MOVEDIR_FORWARD].nMoves = nMoves;

    pMoveSet->aMoveDir[CHARACTER_MOVEDIR_BACKWARD].nMoves = 0;
    pMoveSet->aMoveDir[CHARACTER_MOVEDIR_LEFT].nMoves = 0;
    pMoveSet->aMoveDir[CHARACTER_MOVEDIR_RIGHT].nMoves = 0;
}

/*
================
Anim_MoveSetInitDirectional

A set with moves for four directions. Anim_MoveSetSetupDirections has to give their angles
================
*/
void Anim_MoveSetInitDirectional(sAnimMoveSet *pMoveSet, sAnimSet *pAnimSet, u32 nMovesForward, u32 nMovesRight, u32 nMovesBack, u32 nMovesLeft)
{
    pMoveSet->pAnimSet = pAnimSet;
    pMoveSet->nFlags = 0;

    pMoveSet->aMoveDir[CHARACTER_MOVEDIR_FORWARD].nMoves = nMovesForward;
    pMoveSet->aMoveDir[CHARACTER_MOVEDIR_FORWARD].pMoves = malloc(nMovesForward * sizeof(sAnimMove));
    pMoveSet->aMoveDir[CHARACTER_MOVEDIR_BACKWARD].nMoves = nMovesBack;
    pMoveSet->aMoveDir[CHARACTER_MOVEDIR_BACKWARD].pMoves = malloc(nMovesBack * sizeof(sAnimMove));
    pMoveSet->aMoveDir[CHARACTER_MOVEDIR_LEFT].nMoves = nMovesLeft;
    pMoveSet->aMoveDir[CHARACTER_MOVEDIR_LEFT].pMoves = malloc(nMovesLeft * sizeof(sAnimMove));
    pMoveSet->aMoveDir[CHARACTER_MOVEDIR_RIGHT].nMoves = nMovesRight;
    pMoveSet->aMoveDir[CHARACTER_MOVEDIR_RIGHT].pMoves = malloc(nMovesRight * sizeof(sAnimMove));
}

/*
================
Anim_MoveSetSetupDirections

The angle up to which each direction counts
================
*/
void Anim_MoveSetSetupDirections(sAnimMoveSet *pMoveSet, tAngle nForward, tAngle nRight, tAngle nBackward, tAngle nLeft)
{
    pMoveSet->aMoveDir[CHARACTER_MOVEDIR_FORWARD].nMaxAngle = nForward;
    pMoveSet->aMoveDir[CHARACTER_MOVEDIR_BACKWARD].nMaxAngle = nBackward;
    pMoveSet->aMoveDir[CHARACTER_MOVEDIR_LEFT].nMaxAngle = nLeft;
    pMoveSet->aMoveDir[CHARACTER_MOVEDIR_RIGHT].nMaxAngle = nRight;
}

/*
================
Anim_MoveSetFindMove

The animation for a rate from 0 to 127, how far the stick is pushed for example, and the speed that goes with it if pfSpeed isn't NULL. The moves
stand in the order of their rates; below the first of them the character stands still
================
*/
s32 Anim_MoveSetFindMove(sAnimMoveSet *pMoveSet, u32 nRate, f32 *pfSpeed)
{
    u32 nMove;
    s32 nAnim = pMoveSet->nStaticAnim;

    for (nMove = 0; nMove < pMoveSet->aMoveDir[CHARACTER_MOVEDIR_FORWARD].nMoves; nMove++) {
        if (nRate > pMoveSet->aMoveDir[CHARACTER_MOVEDIR_FORWARD].pMoves[nMove].nStartRate) {
            nAnim = pMoveSet->aMoveDir[CHARACTER_MOVEDIR_FORWARD].pMoves[nMove].nAnim;
        } else {
            break;
        }
    }

    if (pfSpeed) {
        if (nAnim == pMoveSet->nStaticAnim) {
            *pfSpeed = 0.0f;
        } else {
            nMove--;
            *pfSpeed = pMoveSet->aMoveDir[CHARACTER_MOVEDIR_FORWARD].pMoves[nMove].fMinSpeed + nRate *
                    (pMoveSet->aMoveDir[CHARACTER_MOVEDIR_FORWARD].pMoves[nMove].fMaxSpeed -
                            pMoveSet->aMoveDir[CHARACTER_MOVEDIR_FORWARD].pMoves[nMove].fMinSpeed) / 127.0f;
        }
    }
    return nAnim;
}

/*
================
Anim_MoveSetFindMoveInDirection

The same for the moves of one direction
================
*/
s32 Anim_MoveSetFindMoveInDirection(sAnimMoveSet *pMoveSet, u32 nRate, ECharacterMoveDir eMoveDir, f32 *pfSpeed)
{
    u32 nMove;
    s32 nAnim = pMoveSet->nStaticAnim;

    for (nMove = 0; nMove < pMoveSet->aMoveDir[eMoveDir].nMoves; nMove++) {
        if (nRate > pMoveSet->aMoveDir[eMoveDir].pMoves[nMove].nStartRate) {
            nAnim = pMoveSet->aMoveDir[eMoveDir].pMoves[nMove].nAnim;
        } else {
            break;
        }
    }

    if (pfSpeed) {
        if (nAnim == pMoveSet->nStaticAnim) {
            *pfSpeed = 0.0f;
        } else {
            nMove--;
            *pfSpeed = pMoveSet->aMoveDir[eMoveDir].pMoves[nMove].fMinSpeed + nRate *
                    (pMoveSet->aMoveDir[eMoveDir].pMoves[nMove].fMaxSpeed - pMoveSet->aMoveDir[eMoveDir].pMoves[nMove].fMinSpeed) / 127.0f;
        }
    }
    return nAnim;
}

/*
================
Anim_MoveSetFindMoveFromAngle

The same for the direction that an angle lies in: nForeToMove leads from where the character looks to where it goes. A set without directions takes
the moves forward. The speed lies between the lowest and the highest of the move, as the rate does between its own start and that of the next move
================
*/
s32 Anim_MoveSetFindMoveFromAngle(sAnimMoveSet *pMoveSet, u32 nRate, tAngle nForeToMove, f32 *pfSpeed, ECharacterMoveDir *peMoveDir)
{
    u32 nMove = 0;
    s32 nAnim = pMoveSet->nStaticAnim;
    f32 fMinRate, fMaxRate = 127.0f;
    sAnimMove *pMove = NULL;

    *peMoveDir = CHARACTER_MOVEDIR_FORWARD;
    if (pMoveSet->nFlags & 0x1) {    // it has directions
        for (nMove = 0; nMove < CHARACTER_MOVEDIR_TOTAL; nMove++) {
            if (nForeToMove < pMoveSet->aMoveDir[nMove].nMaxAngle) {
                *peMoveDir = nMove;
                break;
            }
        }
    }

    for (nMove = 0; nMove < pMoveSet->aMoveDir[*peMoveDir].nMoves; nMove++) {
        if (nRate > pMoveSet->aMoveDir[*peMoveDir].pMoves[nMove].nStartRate) {
            pMove = &pMoveSet->aMoveDir[*peMoveDir].pMoves[nMove];
            nAnim = pMove->nAnim;
            fMinRate = pMove->nStartRate;
        } else {
            fMaxRate = pMoveSet->aMoveDir[*peMoveDir].pMoves[nMove].nStartRate;
            break;
        }
    }

    if (pfSpeed) {
        if (nAnim == pMoveSet->nStaticAnim) {
            *pfSpeed = 0.0f;
        } else {
            *pfSpeed = pMove->fMinSpeed;
            *pfSpeed += (nRate - fMinRate) * (pMove->fMaxSpeed - pMove->fMinSpeed) / (fMaxRate - fMinRate);
        }
    }
    return nAnim;
}

/*
================
Anim_IsAnimInMoveSet
================
*/
BOOL Anim_IsAnimInMoveSet(sAnimMoveSet *pMoveSet, s32 nAnim)
{
    ECharacterMoveDir eMoveDir;    // our name
    u32 nMove;

    if (pMoveSet->nStaticAnim == nAnim) {
        return TRUE;
    }
    for (eMoveDir = 0; eMoveDir < CHARACTER_MOVEDIR_TOTAL; eMoveDir++) {
        for (nMove = 0; nMove < pMoveSet->aMoveDir[eMoveDir].nMoves; nMove++) {
            if (pMoveSet->aMoveDir[eMoveDir].pMoves[nMove].nAnim == nAnim) {
                return TRUE;
            }
        }
    }
    return FALSE;
}

/*
================
Anim_MoveSetFindMoveFromID

The first move with this animation, or NULL
================
*/
sAnimMove *Anim_MoveSetFindMoveFromID(sAnimMoveSet *pMoveSet, s32 nAnim)
{
    ECharacterMoveDir eMoveDir;    // our name
    u32 nMove;

    for (eMoveDir = 0; eMoveDir < CHARACTER_MOVEDIR_TOTAL; eMoveDir++) {
        for (nMove = 0; nMove < pMoveSet->aMoveDir[eMoveDir].nMoves; nMove++) {
            if (pMoveSet->aMoveDir[eMoveDir].pMoves[nMove].nAnim == nAnim) {
                return &pMoveSet->aMoveDir[eMoveDir].pMoves[nMove];
            }
        }
    }
    return NULL;
}
