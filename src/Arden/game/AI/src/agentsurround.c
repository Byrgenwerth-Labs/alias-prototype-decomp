// agentsurround.c -- the places on a circle around the player that the attackers share out among themselves

#include "common.h"
#include "Core/game/maths/inc/ps2_vecmat.h"
#include "Core/game/maths/inc/mathtrig.h"

static s32 giNumAttackingArden = 0;
static s32 giTempNumAttackingArden = 0;
static BOOL gbSurroundPositionsChange = 0;
static sSurroundPositions gSurroundPositions[10];

/*
================
SurroundPositions_Update

Spreads the positions evenly on a circle around the player, the first one straight ahead. To be called in each frame, as the player moves
================
*/
void SurroundPositions_Update(void)
{
    // BUG: has six elements, but up to nine attackers are counted
    static f32 fSurroundAngles[] = {
        0.0f, 65536.0f / 2.0f, 65536.0f / 3.0f, 65536.0f / 4.0f, 65536.0f / 5.0f, 65536.0f / 6.0f
    };
    sObjGame *pPlayer = gpPlayerCharacter;
    tAngle angle;
    sVec3 radius = { 0.0f, 0.0f, 200.0f };
    sVec3 tempPos;
    sMat33 rot;
    sMat33 positionsMat[10];
    s32 i;

    if (giNumAttackingArden == 0) {
        return;
    }

    angle = fSurroundAngles[giNumAttackingArden - 1];

    for (i = 0; i < giNumAttackingArden; i++) {
        if (i == 0) {
            Mat33_Copy(&positionsMat[0], &pPlayer->mat);
            Mat33_SetIdentity(&rot);
            Mat33_SetRotY(&rot, angle);
        } else {
            Mat33_Mul(&positionsMat[i], &positionsMat[i - 1], &rot);
        }

        Vec3_MulMat(&tempPos, &radius, &positionsMat[i]);
        Vec3_Add(&gSurroundPositions[i].pos, &tempPos, &pPlayer->pos);
    }
}

/*
================
SurroundPositions_GetNumber
================
*/
s32 SurroundPositions_GetNumber(void)
{
    return giNumAttackingArden;
}

/*
================
SurroundPositions_GetPosition

Returns the place of an attacker that has one: nothing checks it
================
*/
sVec3 *SurroundPositions_GetPosition(sObjGame *pObj)
{
    s32 iPosition = SurroundPositions_SearchForAgent(pObj); // our name

    return SurroundPositions_GetPositionIndex(iPosition);
}

/*
================
SurroundPositions_GetPositionIndex
================
*/
sVec3 *SurroundPositions_GetPositionIndex(s32 iPosition)
{
    if (iPosition >= giNumAttackingArden) {
        return NULL;
    }

    return &gSurroundPositions[iPosition].pos;
}

/*
================
SurroundPositions_GetCurrentLocation

As SurroundPositions_GetPosition, but with everything that belongs to the place
================
*/
sSurroundPositions *SurroundPositions_GetCurrentLocation(sObjGame *pObj)
{
    s32 iPosition = SurroundPositions_SearchForAgent(pObj); // our name

    return &gSurroundPositions[iPosition];
}

/*
================
SurroundPositions_GetNextPosition

Returns the neighbour of pCurrent in the direction of eAction, or NULL if that is no direction
================
*/
sSurroundPositions *SurroundPositions_GetNextPosition(sSurroundPositions *pCurrent, ESurroundAction eAction)
{
    s32 iIndex = pCurrent - gSurroundPositions;
    s32 iLast = giNumAttackingArden - 1;

    if (eAction == SURROUND_ACTION_MOVE_CLOCKWISE) {
        if (iIndex < iLast) {
            return &gSurroundPositions[iIndex + 1];
        } else {
            return &gSurroundPositions[0];
        }
    } else if (eAction == SURROUND_ACTION_MOVE_ANTI_CLOCKWISE) {
        if (iIndex > 0) {
            return &gSurroundPositions[iIndex - 1];
        } else {
            return &gSurroundPositions[iLast];
        }
    }

    return NULL;
}

/*
================
SurroundPositions_IncNumber

Counts one more attacker, up to nine
================
*/
void SurroundPositions_IncNumber(sObjGame *pObj)
{
    giTempNumAttackingArden++;

    if (giTempNumAttackingArden >= 10) {
        giTempNumAttackingArden = 9;
    } else {
        SurroundPositions_Update();
    }
}

/*
================
SurroundPositions_DecNumber

Counts one attacker less and takes pObj's place away
================
*/
void SurroundPositions_DecNumber(sObjGame *pObj)
{
    giTempNumAttackingArden--;

    if (giTempNumAttackingArden < 0) {
        giTempNumAttackingArden = 0;
    } else {
        SurroundPositions_RemoveAgent(pObj);
    }

    SurroundPositions_Update();
}

/*
================
SurroundPositions_ResetNumber
================
*/
void SurroundPositions_ResetNumber(void)
{
    giNumAttackingArden = 0;
}

/*
================
SurroundPositions_ResetTempNumber

Begins to count the attackers. SurroundPositions_CheckNumber takes the result over
================
*/
void SurroundPositions_ResetTempNumber(void)
{
    giTempNumAttackingArden = 0;
}

/*
================
SurroundPositions_CheckNumber

Takes over the number of attackers that were counted. SurroundPositions_IsPositionChange tells then whether it is another one than before
================
*/
void SurroundPositions_CheckNumber(void)
{
    gbSurroundPositionsChange = giTempNumAttackingArden != giNumAttackingArden;

    if (gbSurroundPositionsChange) {
        giNumAttackingArden = giTempNumAttackingArden;
    }
}

/*
================
SurroundPositions_GetClosest

*pNearest becomes the number of the place nearest to pObj, *pFurthest that of its nearer neighbour, or -1 if there is only one place.
Always returns SURROUND_ACTION_NONE: SurroundPositions_GetDirection makes a direction of the two
================
*/
ESurroundAction SurroundPositions_GetClosest(sObjGame *pObj, s32 *pNearest, s32 *pFurthest)
{
    f32 fDistanceSquared[10];
    f32 fClosestDistance = FLT_MAX;
    s32 iClosest = 0;
    s32 iLeft = 0;
    s32 iRight = 0;
    s32 i;
    sVec3 tempVec;

    for (i = 0; i < giNumAttackingArden; i++) {
        Vec3_Sub(&tempVec, &gSurroundPositions[i].pos, &pObj->pos);
        fDistanceSquared[i] = Vec3_LenSquared(&tempVec);

        if (fDistanceSquared[i] < fClosestDistance) {
            fClosestDistance = fDistanceSquared[i];
            iClosest = i;
        }
    }

    *pNearest = iClosest;

    if (giNumAttackingArden == 1) {
        *pFurthest = -1;
    } else if (giNumAttackingArden == 2) {
        *pFurthest = iClosest == 0;
    } else {
        if (iClosest == 0) {
            iLeft = giNumAttackingArden - 1;
            iRight = 1;
        } else if (iClosest == giNumAttackingArden - 1) {
            iLeft = giNumAttackingArden - 2;
            iRight = 0;
        } else {
            iLeft = iClosest - 1;
            iRight = iClosest + 1;
        }

        if (fDistanceSquared[iLeft] < fDistanceSquared[iRight]) {
            *pFurthest = iLeft;
        } else {
            *pFurthest = iRight;
        }
    }

    return SURROUND_ACTION_NONE;
}

/*
================
SurroundPositions_GetInformation

Returns a place by its number, or NULL if there is none with this number
================
*/
sSurroundPositions *SurroundPositions_GetInformation(s32 iIndex)
{
    if (iIndex < 0 || iIndex >= giNumAttackingArden) {
        return NULL;
    }

    return &gSurroundPositions[iIndex];
}

/*
================
SurroundPositions_AddAgent
================
*/
void SurroundPositions_AddAgent(sObjGame *pObj, sSurroundPositions *pPosition)
{
    pPosition->pObj = pObj;
}

/*
================
SurroundPositions_RemoveAgent
================
*/
void SurroundPositions_RemoveAgent(sObjGame *pObj)
{
    s32 iIndex = SurroundPositions_SearchForAgent(pObj);

    if (iIndex >= 0) {
        gSurroundPositions[iIndex].pObj = NULL;
    }
}

/*
================
SurroundPositions_SearchForAgent

Returns the number of the place that pObj has, or -1
================
*/
s32 SurroundPositions_SearchForAgent(sObjGame *pObj)
{
    s32 i;

    for (i = 0; i < giNumAttackingArden; i++) {
        if (gSurroundPositions[i].pObj == pObj) {
            return i;
        }
    }

    return -1;
}

/*
================
SurroundPositions_IsPositionChange

Tells whether the number of places changed when SurroundPositions_CheckNumber was called last
================
*/
BOOL SurroundPositions_IsPositionChange(void)
{
    return gbSurroundPositionsChange;
}

/*
================
SurroundPositions_SetDirection

Sets the direction in which all attackers go round the player
================
*/
void SurroundPositions_SetDirection(ESurroundAction eAction)
{
    s32 i;

    for (i = 0; i < giNumAttackingArden; i++) {
        gSurroundPositions[i].eAction = eAction;
    }
}

/*
================
SurroundPositions_GetDirection

Returns the direction from one place to its neighbour, with what SurroundPositions_GetClosest found. The last place and the first one are
neighbours, too
================
*/
ESurroundAction SurroundPositions_GetDirection(s32 iClosest, s32 iFurthest)
{
    ESurroundAction direction = SURROUND_ACTION_NONE;
    s32 iLast = giNumAttackingArden - 1;

    if (iFurthest >= 0) {
        if (iClosest == 0 && iFurthest == iLast) {
            direction = SURROUND_ACTION_MOVE_CLOCKWISE;
        } else if (iClosest == iLast && iFurthest == 0) {
            direction = SURROUND_ACTION_MOVE_ANTI_CLOCKWISE;
        } else {
            direction = iClosest < iFurthest ? SURROUND_ACTION_MOVE_ANTI_CLOCKWISE : SURROUND_ACTION_MOVE_CLOCKWISE;
        }
    }

    return direction;
}

/*
================
SurroundPositions_Draw

For testing: draws the circle and the places on it
================
*/
void SurroundPositions_Draw(void)
{
    sRdrRGBA colRadius = { 255, 0, 0, 255 };
    s32 i;

    if (giNumAttackingArden == 0) {
        return;
    }

    Dbg_DrawCircle(&gpPlayerCharacter->pos, NULL, 200.0f, &colRadius, FALSE);

    for (i = 0; i < giNumAttackingArden; i++) {
        Dbg_DrawCircle(&gSurroundPositions[i].pos, NULL, 30.0f, &colRadius, FALSE);
    }
}
