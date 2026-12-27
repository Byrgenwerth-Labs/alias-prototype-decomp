// Thug_SetupBatonMovesArray (Arden/game/AI/src/thug.c, 260 bytes): 3 of 65 instructions differ, only by the division
//
// OPEN: only the division. At 0x142F7C the original has the jump over the second half of the conversion to f32 with a `nop` in its slot, and
// the `div.s` where that jump goes to; ours has the `div.s` in the slot. The source is taken for right: NOTES.md, "The division".
/*
================
Thug_SetupBatonMovesArray

The same for the blows with a stick
================
*/
static void Thug_SetupBatonMovesArray(void)
{
    u32 i = 0;
    sCombatMove *pCurrent;
    f32 fRatio;
    f32 fNumTimes;
    f32 fNumMoves;

    fNumMoves = (f32) giNumThugBatonSuccessfulMoves;

    if (giNumThugBatonSuccessfulMoves > 0) {
        pCurrent = gThugBatonCombatMoves;

        while (i < giNumThugBatonCombatMoves) {
            fNumTimes = (f32) pCurrent->iNumTimesUsed;
            fRatio = fNumTimes / fNumMoves;
            pCurrent->bAvailable = fRatio <= pCurrent->fAttackRatio;

            i++;
            pCurrent++;
        }
    } else {
        while (i < giNumThugBatonCombatMoves) {
            gThugBatonCombatMoves[i++].bAvailable = TRUE;
        }
    }
}
