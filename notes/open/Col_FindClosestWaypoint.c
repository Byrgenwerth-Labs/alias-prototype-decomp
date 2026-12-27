// Col_FindClosestWaypoint (Arden/game/CollisionDetect/src/CollisionDetect.c, 304 bytes): 7 of 76 instructions differ, only by the division
//
// OPEN: only the division. The original has `div.s` in front of both `jal fptoui` (13400C with a `nop` in the slot, 134024 with the `move` from in
// front of the division in the slot); ours has the jump first and the `div.s` in its slot. The source is taken for right: NOTES.md, "The division".
/*
================
Col_FindClosestWaypoint

A waypoint of a cell near pPos: the nearest one in the same square of the grid or, if that has none, in the nearest ring of squares around
it that has one, up to 16 squares away. NULL if there is none or pPos lies outside the grid
================
*/
sWaypoint *Col_FindClosestWaypoint(sCell *pCell, sVec3 *pPos)
{
    sColCellHdr *pColCellHdr;
    u32 gridX;
    u32 gridZ;
    sWaypoint *pClosestWaypoint = NULL;
    f32 minSqrDist = FLT_MAX;

    if (!pCell) {
        printf("ERROR in Col_FindClosestWaypoint - Null cell.\n");
        return NULL;
    }

    pColCellHdr = pCell->pColCellHdr;
    if (!pColCellHdr->pGrid) {
        return NULL;
    }

    gridX = (u32) ((pPos->x - pColCellHdr->minExtent.x) / pColCellHdr->gridSize);
    gridZ = (u32) ((pPos->z - pColCellHdr->minExtent.z) / pColCellHdr->gridSize);

    if (gridX >= pColCellHdr->gridXDiv || gridZ >= pColCellHdr->gridZDiv) {
        return NULL;
    }

    GetClosestWaypointInGridSquare(pColCellHdr->pGrid + gridX + gridZ * pColCellHdr->gridXDiv, pPos,
            &pClosestWaypoint, &minSqrDist);

    if (!pClosestWaypoint) {
        GetClosestWaypointInSurroundingSquares(1, gridX, gridZ, pColCellHdr, pPos, &pClosestWaypoint, &minSqrDist);
    }

    return pClosestWaypoint;
}
