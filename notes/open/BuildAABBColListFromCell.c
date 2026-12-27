// BuildAABBColListFromCell (Arden/game/CollisionDetect/src/CollisionDetect.c, 784 bytes): 7 of 196 instructions differ, only by the division
//
// OPEN: only the division. The original has `div.s` in front of both `jal fptoui` (138B28 with a `nop` in the slot, 138B40 with the `move` from in
// front of the division in the slot); ours has the jump first and the `div.s` in its slot. The source is taken for right: NOTES.md, "The division".
/*
================
BuildAABBColListFromCell

Collects the quads and triangles of a cell that a box may touch: those in the square of the grid with its centre and in the neighbours
that it reaches into
================
*/
static void BuildAABBColListFromCell(sColAABB *pBox, sColCellHdr *pColCellHdr)
{
    f32 gridSize;
    u32 gridX;
    u32 gridZ;
    sVec3 squarePos;

    gridSize = pColCellHdr->gridSize;

    gridX = (u32) ((pBox->pos.x - pColCellHdr->minExtent.x) / gridSize);
    gridZ = (u32) ((pBox->pos.z - pColCellHdr->minExtent.z) / gridSize);

    squarePos.x = pColCellHdr->minExtent.x + gridX * gridSize;
    squarePos.z = pColCellHdr->minExtent.z + gridZ * gridSize;

    BuildAABBColListFromSquare(pColCellHdr, gridX, gridZ, pBox);

    if (pBox->pos.x - squarePos.x < pBox->h.x) {
        if (pBox->pos.z - squarePos.z < pBox->h.z) {
            BuildAABBColListFromSquare(pColCellHdr, gridX - 1, gridZ, pBox);
            BuildAABBColListFromSquare(pColCellHdr, gridX - 1, gridZ - 1, pBox);
            BuildAABBColListFromSquare(pColCellHdr, gridX, gridZ - 1, pBox);
        } else if (squarePos.z + gridSize - pBox->pos.z < pBox->h.z) {
            BuildAABBColListFromSquare(pColCellHdr, gridX - 1, gridZ, pBox);
            BuildAABBColListFromSquare(pColCellHdr, gridX - 1, gridZ + 1, pBox);
            BuildAABBColListFromSquare(pColCellHdr, gridX, gridZ + 1, pBox);
        } else {
            BuildAABBColListFromSquare(pColCellHdr, gridX - 1, gridZ, pBox);
        }
    } else if (squarePos.x + gridSize - pBox->pos.x < pBox->h.x) {
        if (pBox->pos.z - squarePos.z < pBox->h.z) {
            BuildAABBColListFromSquare(pColCellHdr, gridX + 1, gridZ, pBox);
            BuildAABBColListFromSquare(pColCellHdr, gridX + 1, gridZ - 1, pBox);
            BuildAABBColListFromSquare(pColCellHdr, gridX, gridZ - 1, pBox);
        } else if (squarePos.z + gridSize - pBox->pos.z < pBox->h.z) {
            BuildAABBColListFromSquare(pColCellHdr, gridX + 1, gridZ, pBox);
            BuildAABBColListFromSquare(pColCellHdr, gridX + 1, gridZ + 1, pBox);
            BuildAABBColListFromSquare(pColCellHdr, gridX, gridZ + 1, pBox);
        } else {
            BuildAABBColListFromSquare(pColCellHdr, gridX + 1, gridZ, pBox);
        }
    } else if (pBox->pos.z - squarePos.z < pBox->h.z) {
        BuildAABBColListFromSquare(pColCellHdr, gridX, gridZ - 1, pBox);
    } else if (squarePos.z + gridSize - pBox->pos.z < pBox->h.z) {
        BuildAABBColListFromSquare(pColCellHdr, gridX, gridZ + 1, pBox);
    }
}
