// gridcollision.c -- which cells of a grid a triangle or a line lies over, seen from above

#include "common.h"
#include "Core/game/maths/inc/ps2_vecmat.h"

static void CalculateEdgeSpans(sVec2 *pVec0, sVec2 *pVec1);
static void CalculateLineSpans(sVec2 *pVec0, sVec2 *pVec1);
static BOOL ClipGrid(u32 gridW, u32 gridH, sGridColResult *pResult);

static sColSpan gGridColSpan[128];

/*
================
Col_IndexTriGridIntersect

Which cells of a grid a triangle lies over, seen from above. The three indices lead into the list of corners. FALSE when it lies over none; else
pResult has the rows, and for each of them the first and the last cell, which stay right until the next test
================
*/
BOOL Col_IndexTriGridIntersect(sVec3 *pVec, u32 *pTriIndex, sGridColInfo *pGrid, sGridColResult *pResult)
{
    f32 minx, maxx, miny, maxy;
    f32 x0, y0, x1, y1;
    f32 scale;
    sVec2 vec0, vec1, vec2;

    // in units of a cell
    scale = 1.0f / pGrid->gridSize;
    vec0.x = (pVec[pTriIndex[0]].x - pGrid->x) * scale;
    vec0.y = (pVec[pTriIndex[0]].z - pGrid->z) * scale;
    vec1.x = (pVec[pTriIndex[1]].x - pGrid->x) * scale;
    vec1.y = (pVec[pTriIndex[1]].z - pGrid->z) * scale;
    vec2.x = (pVec[pTriIndex[2]].x - pGrid->x) * scale;
    vec2.y = (pVec[pTriIndex[2]].z - pGrid->z) * scale;

    minx = MIN(MIN(vec2.x, vec1.x), vec0.x);
    maxx = MAX(MAX(vec2.x, vec1.x), vec0.x);
    miny = MIN(MIN(vec2.y, vec1.y), vec0.y);
    maxy = MAX(MAX(vec2.y, vec1.y), vec0.y);

    // beside the grid
    if (maxx < 0.0f) {
        return FALSE;
    }
    if (minx > pGrid->gridW) {
        return FALSE;
    }
    if (maxy < 0.0f) {
        return FALSE;
    }
    if (miny > pGrid->gridH) {
        return FALSE;
    }

    pResult->x = floor(minx);
    pResult->y = floor(miny);
    pResult->pSpan = gGridColSpan;
    pResult->gridW = (s32) ceil(maxx) - pResult->x;
    pResult->gridH = (s32) ceil(maxy) - pResult->y;

    // the whole triangle in one cell
    if (pResult->gridW == 1 && pResult->gridH == 1) {
        pResult->pSpan->start = 0;
        pResult->pSpan->stop = 0;
        return TRUE;
    }

    // the edges have to go round in one direction
    x0 = vec1.x - vec0.x;
    y0 = vec1.y - vec0.y;
    x1 = vec2.x - vec0.x;
    y1 = vec2.y - vec0.y;
    if (y1 * x0 - x1 * y0 > 0.0f) {
        sVec2 tmp;

        Vec2_Copy(&tmp, &vec1);
        Vec2_Copy(&vec1, &vec2);
        Vec2_Copy(&vec2, &tmp);
    }

    vec0.x -= pResult->x;
    vec1.x -= pResult->x;
    vec2.x -= pResult->x;
    vec0.y -= pResult->y;
    vec1.y -= pResult->y;
    vec2.y -= pResult->y;

    CalculateEdgeSpans(&vec0, &vec1);
    CalculateEdgeSpans(&vec1, &vec2);
    CalculateEdgeSpans(&vec2, &vec0);

    return ClipGrid(pGrid->gridW, pGrid->gridH, pResult);
}

/*
================
Col_LineGrid2DIntersect

The same for a line between two points
================
*/
BOOL Col_LineGrid2DIntersect(sVec3 *pPt0, sVec3 *pPt1, sGridColInfo *pGrid, sGridColResult *pResult)
{
    f32 minx, maxx, miny, maxy;
    f32 scale;
    sVec2 vec0, vec1;

    scale = 1.0f / pGrid->gridSize;
    vec0.x = (pPt0->x - pGrid->x) * scale;
    vec0.y = (pPt0->z - pGrid->z) * scale;
    vec1.x = (pPt1->x - pGrid->x) * scale;
    vec1.y = (pPt1->z - pGrid->z) * scale;

    minx = MIN(vec1.x, vec0.x);
    maxx = MAX(vec1.x, vec0.x);
    miny = MIN(vec1.y, vec0.y);
    maxy = MAX(vec1.y, vec0.y);

    if (maxx < 0.0f) {
        return FALSE;
    }
    if (minx > pGrid->gridW) {
        return FALSE;
    }
    if (maxy < 0.0f) {
        return FALSE;
    }
    if (miny > pGrid->gridH) {
        return FALSE;
    }

    pResult->x = floor(minx);
    pResult->y = floor(miny);
    pResult->pSpan = gGridColSpan;
    pResult->gridW = (s32) ceil(maxx) - pResult->x;
    pResult->gridH = (s32) ceil(maxy) - pResult->y;

    vec0.x -= pResult->x;
    vec1.x -= pResult->x;
    vec0.y -= pResult->y;
    vec1.y -= pResult->y;

    CalculateLineSpans(&vec1, &vec0);

    return ClipGrid(pGrid->gridW, pGrid->gridH, pResult);
}

/*
================
Col_LineCellGrid2DIntersect

The same for a line and the cells that the level's collision is stored in
================
*/
BOOL Col_LineCellGrid2DIntersect(sVec3 *pPt0, sVec3 *pPt1, sColCellHdr *pColCellHdr, sGridColResult *pResult)
{
    f32 minx, maxx, miny, maxy;
    f32 scale;
    sVec2 vec0, vec1;

    scale = 1.0f / pColCellHdr->gridSize;
    vec0.x = (pPt0->x - pColCellHdr->minExtent.x) * scale;
    vec0.y = (pPt0->z - pColCellHdr->minExtent.z) * scale;
    vec1.x = (pPt1->x - pColCellHdr->minExtent.x) * scale;
    vec1.y = (pPt1->z - pColCellHdr->minExtent.z) * scale;

    minx = MIN(vec1.x, vec0.x);
    maxx = MAX(vec1.x, vec0.x);
    miny = MIN(vec1.y, vec0.y);
    maxy = MAX(vec1.y, vec0.y);

    if (maxx < 0.0f) {
        return FALSE;
    }
    if (minx > pColCellHdr->gridXDiv) {
        return FALSE;
    }
    if (maxy < 0.0f) {
        return FALSE;
    }
    if (miny > pColCellHdr->gridZDiv) {
        return FALSE;
    }

    pResult->x = floor(minx);
    pResult->y = floor(miny);
    pResult->pSpan = gGridColSpan;
    pResult->gridW = (s32) ceil(maxx) - pResult->x;
    pResult->gridH = (s32) ceil(maxy) - pResult->y;

    vec0.x -= pResult->x;
    vec1.x -= pResult->x;
    vec0.y -= pResult->y;
    vec1.y -= pResult->y;

    CalculateLineSpans(&vec1, &vec0);

    return ClipGrid(pColCellHdr->gridXDiv, pColCellHdr->gridZDiv, pResult);
}

/*
================
CalculateEdgeSpans

Enters one edge of a triangle into gGridColSpan: an edge that goes down gives the first cells of its rows, one that goes up the last ones
================
*/
static void CalculateEdgeSpans(sVec2 *pVec0, sVec2 *pVec1)
{
    s32 y1, y2, j;
    float height, width, gradient, x;
    sColSpan *pSpan;

    y1 = (s32) pVec0->y;
    y2 = (s32) pVec1->y;
    pSpan = &gGridColSpan[y1];

    if (y1 != y2) {
        if (y1 < y2) {
            height = pVec0->y - pVec1->y;
            width = pVec0->x - pVec1->x;
            gradient = width / height;

            // where the edge leaves its first row
            x = pVec0->x + gradient - (pVec0->y - y1) * gradient;

            if (pVec0->x < pVec1->x) {
                // a row begins where the edge comes in
                pSpan->start = pVec0->x;
                pSpan++;
                for (j = y1 + 1; j <= y2; j++, pSpan++) {
                    pSpan->start = x;
                    x += gradient;
                }
                return;
            } else {
                for (j = y1; j < y2; j++, pSpan++) {
                    pSpan->start = x;
                    x += gradient;
                }
                pSpan->start = pVec1->x;
                return;
            }
        } else {
            height = pVec0->y - pVec1->y;
            width = pVec1->x - pVec0->x;
            gradient = width / height;
            x = pVec0->x + (pVec0->y - y1) * gradient;

            if (pVec0->x < pVec1->x) {
                for (j = y2; j < y1; j++, pSpan--) {
                    pSpan->stop = x;
                    x += gradient;
                }
                pSpan->stop = pVec1->x;
                return;
            } else {
                pSpan->stop = pVec0->x;
                pSpan--;
                for (j = y2 + 1; j <= y1; j++, pSpan--) {
                    pSpan->stop = x;
                    x += gradient;
                }
                return;
            }
        }
    } else {
        // BUG: pSpan is the row already, so this is the row y1 further on
        if (pVec0->y <= pVec1->y) {
            pSpan[y1].start = MIN(pVec1->x, pVec0->x);
        }
        if (pVec0->y >= pVec1->y) {
            pSpan[y1].stop = MAX(pVec1->x, pVec0->x);
        }
    }
}

/*
================
CalculateLineSpans

Enters a line into gGridColSpan: the first and the last cell that it crosses in each row
================
*/
static void CalculateLineSpans(sVec2 *pVec0, sVec2 *pVec1)
{
    s32 y1, y2, j;
    float height, width, gradient, x;
    sColSpan *pSpan;

    y1 = (s32) pVec0->y;
    y2 = (s32) pVec1->y;
    pSpan = &gGridColSpan[y1];

    if (y1 != y2) {
        // downwards
        if (y1 > y2) {
            sVec2 *pTmp;
            s32 tmp;    // our name

            pTmp = pVec0;
            pVec0 = pVec1;
            pVec1 = pTmp;
            tmp = y1;
            y1 = y2;
            y2 = tmp;
            pSpan = &gGridColSpan[y1];
        }

        height = pVec0->y - pVec1->y;
        width = pVec0->x - pVec1->x;
        gradient = width / height;

        // where the line leaves its first row
        x = pVec0->x + gradient - (pVec0->y - y1) * gradient;

        if (pVec0->x < pVec1->x) {
            pSpan->start = pVec0->x;
            pSpan->stop = x;
            pSpan++;
            for (j = y1 + 2; j <= y2; j++, pSpan++) {
                pSpan->start = x;
                x += gradient;
                pSpan->stop = x;
            }
            pSpan->start = x;
            pSpan->stop = pVec1->x;
            return;
        } else {
            pSpan->stop = pVec0->x;
            pSpan->start = x;
            pSpan++;
            for (j = y1 + 2; j <= y2; j++, pSpan++) {
                pSpan->stop = x;
                x += gradient;
                pSpan->start = x;
            }
            pSpan->stop = x;
            pSpan->start = pVec1->x;
            return;
        }
    } else {
        // BUG: as in CalculateEdgeSpans
        pSpan[y1].start = MIN(pVec1->x, pVec0->x);
        pSpan[y1].stop = MAX(pVec1->x, pVec0->x);
        return;
    }
}

/*
================
ClipGrid

Takes away what lies outside of the grid. FALSE when nothing is left
================
*/
static BOOL ClipGrid(u32 gridW, u32 gridH, sGridColResult *pResult)
{
    if (pResult->y < 0) {
        u32 diff;

        diff = -pResult->y;

        pResult->y = 0;
        pResult->gridH -= diff;
        pResult->pSpan += diff;
    }

    if (pResult->y + pResult->gridH > gridH) {
        pResult->gridH = gridH - pResult->y;
    }

    if (pResult->x < 0) {
        u32 diff, lp;
        s32 firstValid, lastValid;

        diff = -pResult->x;

        firstValid = -1;
        lastValid = -1;

        for (lp = 0; lp < pResult->gridH; lp++) {
            pResult->pSpan[lp].stop -= diff;
            if (pResult->pSpan[lp].stop < 0) {
                if (firstValid != -1) {
                    break;
                }
            } else {
                lastValid = lp;
                if (firstValid == -1) {
                    firstValid = lp;
                }
            }

            pResult->pSpan[lp].start -= diff;
            if (pResult->pSpan[lp].start < 0) {
                pResult->pSpan[lp].start = 0;
            }
        }

        if (lastValid == -1) {
            return FALSE;
        }
        pResult->x = 0;
        pResult->gridW -= diff;

        pResult->gridH = lastValid - firstValid + 1;
        pResult->pSpan += firstValid;
        pResult->y += firstValid;
        if (pResult->gridH == 0) {
            return FALSE;
        }
    }

    if (pResult->x + pResult->gridW > gridW) {
        s32 width;
        u32 lp;
        s32 firstValid, lastValid;

        width = gridW - pResult->x;
        firstValid = -1;
        lastValid = -1;

        for (lp = 0; lp < pResult->gridH; lp++) {
            if (pResult->pSpan[lp].start >= width) {
                if (firstValid != -1) {
                    break;
                }
            } else {
                lastValid = lp;
                if (firstValid == -1) {
                    firstValid = lp;
                }
            }

            if (pResult->pSpan[lp].stop >= width) {
                pResult->pSpan[lp].stop = width - 1;
            }
        }

        if (lastValid == -1) {
            return FALSE;
        }

        pResult->gridW = width;

        pResult->gridH = lastValid - firstValid + 1;
        pResult->pSpan += firstValid;
        pResult->y += firstValid;
        if (pResult->gridH == 0) {
            return FALSE;
        }
    }

    return TRUE;
}
