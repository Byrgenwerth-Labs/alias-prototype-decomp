// Col_DrawGrid (Arden/game/CollisionDetect/src/CollisionDetect.c, 1380 bytes): 7 of 345 instructions differ, only by the division
//
// OPEN: only the division. The original has `div.s` in front of both `jal fptoui` (134CC4 with a `nop` in the slot, 134CDC with the `move` from
// in front of the division in the slot); ours has the jump first and the `div.s` in its slot. The source is taken for right: NOTES.md, "The division".
/*
================
Col_DrawGrid

For the developers: draws the grid that sorts the triangles and quads of a cell, and in bright green the squares that the box of the
character pObj touches. pObj may be NULL
================
*/
void Col_DrawGrid(sCell *pCell, sObjGame *pObj)
{
    f32 gridSize;
    u32 gridX;
    u32 gridZ;
    sColCellHdr *pColCellHdr;
    sVec3 v0;
    sVec3 v1;
    sVec3 squarePos;
    sRdrRGBA green = { 0, 63, 0, 63 };
    sRdrRGBA brightGreen = { 0, 255, 0, 255 };

    if (!pCell) {
        printf("ERROR in Col_DrawGrid - Null cell.\n");
        return;
    }

    pColCellHdr = pCell->pColCellHdr;
    gridSize = pColCellHdr->gridSize;

    v0.x = pColCellHdr->minExtent.x;
    v0.y = pColCellHdr->minExtent.y + 50.0f;
    v0.z = pColCellHdr->minExtent.z;

    v1.x = v0.x + pColCellHdr->gridXDiv * gridSize;
    v1.y = v0.y;
    v1.z = v0.z;

    for (gridZ = 0; gridZ < pColCellHdr->gridZDiv + 1; gridZ++) {
        Dbg_DrawLine(&v0, &v1, &green);
        v0.z += gridSize;
        v1.z += gridSize;
    }

    v0.x = pColCellHdr->minExtent.x;
    v0.z = pColCellHdr->minExtent.z;

    v1.x = v0.x;
    v1.z = v0.z + pColCellHdr->gridZDiv * gridSize;

    for (gridX = 0; gridX < pColCellHdr->gridXDiv + 1; gridX++) {
        Dbg_DrawLine(&v0, &v1, &green);
        v0.x += gridSize;
        v1.x += gridSize;
    }

    if (pObj) {
        sVec3 *pPos = &pObj->pos;
        sObjCharacter *pCharacter = ((sObjInteractive *) pObj->pInfo)->pInfo;

        if (pPos->x > pColCellHdr->maxExtent.x || pPos->x < pColCellHdr->minExtent.x) {
            return;
        }
        if (pPos->z > pColCellHdr->maxExtent.z || pPos->z < pColCellHdr->minExtent.z) {
            return;
        }

        gridX = (pPos->x - pColCellHdr->minExtent.x) / gridSize;
        gridZ = (pPos->z - pColCellHdr->minExtent.z) / gridSize;

        squarePos.x = pColCellHdr->minExtent.x + gridX * gridSize;
        squarePos.y = v0.y + 2.0f;
        squarePos.z = pColCellHdr->minExtent.z + gridZ * gridSize;

        DrawGridSquare(&squarePos, gridSize, &brightGreen);

        if (pPos->x - squarePos.x < pCharacter->colData.vColVol.x) {
            if (pPos->z - squarePos.z < pCharacter->colData.vColVol.z) {
                squarePos.x -= gridSize;
                DrawGridSquare(&squarePos, gridSize, &brightGreen);
                squarePos.z -= gridSize;
                DrawGridSquare(&squarePos, gridSize, &brightGreen);
                squarePos.x += gridSize;
                DrawGridSquare(&squarePos, gridSize, &brightGreen);
            } else if (squarePos.z + gridSize - pPos->z < pCharacter->colData.vColVol.z) {
                squarePos.x -= gridSize;
                DrawGridSquare(&squarePos, gridSize, &brightGreen);
                squarePos.z += gridSize;
                DrawGridSquare(&squarePos, gridSize, &brightGreen);
                squarePos.x += gridSize;
                DrawGridSquare(&squarePos, gridSize, &brightGreen);
            } else {
                squarePos.x -= gridSize;
                DrawGridSquare(&squarePos, gridSize, &brightGreen);
            }
        } else if (squarePos.x + gridSize - pPos->x < pCharacter->colData.vColVol.x) {
            if (pPos->z - squarePos.z < pCharacter->colData.vColVol.z) {
                squarePos.x += gridSize;
                DrawGridSquare(&squarePos, gridSize, &brightGreen);
                squarePos.z -= gridSize;
                DrawGridSquare(&squarePos, gridSize, &brightGreen);
                squarePos.x -= gridSize;
                DrawGridSquare(&squarePos, gridSize, &brightGreen);
            } else if (squarePos.z + gridSize - pPos->z < pCharacter->colData.vColVol.z) {
                squarePos.x += gridSize;
                DrawGridSquare(&squarePos, gridSize, &brightGreen);
                squarePos.z += gridSize;
                DrawGridSquare(&squarePos, gridSize, &brightGreen);
                squarePos.x -= gridSize;
                DrawGridSquare(&squarePos, gridSize, &brightGreen);
            } else {
                squarePos.x += gridSize;
                DrawGridSquare(&squarePos, gridSize, &brightGreen);
            }
        } else {
            if (pPos->z - squarePos.z < pCharacter->colData.vColVol.z) {
                squarePos.z -= gridSize;
                DrawGridSquare(&squarePos, gridSize, &brightGreen);
            } else if (squarePos.z + gridSize - pPos->z < pCharacter->colData.vColVol.z) {
                squarePos.z += gridSize;
                DrawGridSquare(&squarePos, gridSize, &brightGreen);
            }
        }
    }
}
