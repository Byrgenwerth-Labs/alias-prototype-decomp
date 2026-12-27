// Master_SetupMovesArray (Arden/game/AI/src/master.c, 260 bytes): 3 of 65 instructions differ, only by the division
//
// OPEN: only the division. At 0x149F84 the original has the jump over the second half of the conversion to f32 with a `nop` in its slot, and
// the `div.s` where that jump goes to; ours has the `div.s` in the slot. The source is taken for right: NOTES.md, "The division".
/*
================
Master_SetupMovesArray

Finds out which blows haven't had their share of all blows yet. Before the first blow that is all of them
================
*/
static void Master_SetupMovesArray(void)
{
    u32 i = 0;
    sCombatMove *pCurrent;
    f32 fRatio;
    f32 fNumTimes;
    f32 fNumMoves;

    fNumMoves = (f32) giNumMasterSuccessfulMoves;

    if (giNumMasterSuccessfulMoves > 0) {
        pCurrent = gMasterCombatMoves;

        while (i < giNumMasterCombatMoves) {
            fNumTimes = (f32) pCurrent->iNumTimesUsed;
            fRatio = fNumTimes / fNumMoves;
            pCurrent->bAvailable = fRatio <= pCurrent->fAttackRatio;

            i++;
            pCurrent++;
        }
    } else {
        while (i < giNumMasterCombatMoves) {
            gMasterCombatMoves[i++].bAvailable = TRUE;
        }
    }
}
