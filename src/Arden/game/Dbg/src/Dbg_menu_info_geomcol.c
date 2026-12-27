// Dbg_menu_info_geomcol.c -- the developers' page for the level's shapes and what characters run into

#include "common.h"
#include "Core/game/maths/inc/ps2_vecmat.h"

static sDbgMenuPage gPageInfoGeomCol = { PAGE_INFO_GEOMCOL_MAX, PAGE_INFO_SHOW_WORLD, PageInfoGeomColUpdate, PageInfoGeomColDisplay, NULL };
sDbgMenuPage *gpPageInfoGeomCol = &gPageInfoGeomCol;
// showCollision, showEdges and showPortals: 0 for none, 1 for the current cell or portal, 0xFFFFFFFF for all, otherwise the number of a cell or
// portal plus 2
static sDbgDataInfoGeomCol gDbgDataInfoGeomCol = { 1, 0, 0, 0, 0 };
sDbgDataInfoGeomCol *gpDbgDataInfoGeomCol = &gDbgDataInfoGeomCol;

/*
================
PageInfoGeomColUpdate

Cross switches world and normals over and cycles collision, edges and portals through off, current, each single cell or portal,
and all. Left and right turn world and normals off and on or step through the cell and portal choices without wrapping
================
*/
void PageInfoGeomColUpdate(void)
{
    if (Inp_KeyDown(gController[1], INP_BUTTON_CROSS)) {
        switch (gpMenuPage->currentOption) {
        case PAGE_INFO_SHOW_WORLD:
            gpDbgDataInfoGeomCol->showWorld = 1 - gpDbgDataInfoGeomCol->showWorld;
            break;
        case PAGE_INFO_SHOW_COLLISION:
            if (gpDbgDataInfoGeomCol->showCollision < gNumCells + 1) {
                gpDbgDataInfoGeomCol->showCollision++;
            } else if (gpDbgDataInfoGeomCol->showCollision == gNumCells + 1) {
                gpDbgDataInfoGeomCol->showCollision = 0xFFFFFFFF;
            } else {
                gpDbgDataInfoGeomCol->showCollision = 0;
            }
            break;
        case PAGE_INFO_SHOW_NORMALS:
            gpDbgDataInfoGeomCol->showNormals = 1 - gpDbgDataInfoGeomCol->showNormals;
            break;
        case PAGE_INFO_SHOW_EDGES:
            if (gpDbgDataInfoGeomCol->showEdges < gNumCells + 1) {
                gpDbgDataInfoGeomCol->showEdges++;
            } else if (gpDbgDataInfoGeomCol->showEdges == gNumCells + 1) {
                gpDbgDataInfoGeomCol->showEdges = 0xFFFFFFFF;
            } else {
                gpDbgDataInfoGeomCol->showEdges = 0;
            }
            break;
        case PAGE_INFO_SHOW_PORTALS:
            if (gpDbgDataInfoGeomCol->showPortals < gNumPortals + 1) {
                gpDbgDataInfoGeomCol->showPortals++;
            } else if (gpDbgDataInfoGeomCol->showPortals == gNumPortals + 1) {
                gpDbgDataInfoGeomCol->showPortals = 0xFFFFFFFF;
            } else {
                gpDbgDataInfoGeomCol->showPortals = 0;
            }
            break;
        }
    }

    if (Inp_Pressed(gController[1], INP_BUTTON_LEFT)) {
        if (Inp_IsButtonHeld(gController[1], INP_BUTTON_LEFT)) {
            switch (gpMenuPage->currentOption) {
            case PAGE_INFO_SHOW_WORLD:
                gpDbgDataInfoGeomCol->showWorld = FALSE;
                break;
            case PAGE_INFO_SHOW_COLLISION:
                if (gpDbgDataInfoGeomCol->showCollision == 0xFFFFFFFF) {
                    gpDbgDataInfoGeomCol->showCollision = gNumCells + 1;
                } else if (gpDbgDataInfoGeomCol->showCollision > 0) {
                    gpDbgDataInfoGeomCol->showCollision--;
                }
                break;
            case PAGE_INFO_SHOW_NORMALS:
                gpDbgDataInfoGeomCol->showNormals = FALSE;
                break;
            case PAGE_INFO_SHOW_EDGES:
                if (gpDbgDataInfoGeomCol->showEdges == 0xFFFFFFFF) {
                    gpDbgDataInfoGeomCol->showEdges = gNumCells + 1;
                } else if (gpDbgDataInfoGeomCol->showEdges > 0) {
                    gpDbgDataInfoGeomCol->showEdges--;
                }
                break;
            case PAGE_INFO_SHOW_PORTALS:
                if (gpDbgDataInfoGeomCol->showPortals == 0xFFFFFFFF) {
                    gpDbgDataInfoGeomCol->showPortals = gNumPortals + 1;
                } else if (gpDbgDataInfoGeomCol->showPortals > 0) {
                    gpDbgDataInfoGeomCol->showPortals--;
                }
                break;
            }
        }
    } else if (Inp_Pressed(gController[1], INP_BUTTON_RIGHT)) {
        if (Inp_IsButtonHeld(gController[1], INP_BUTTON_RIGHT)) {
            switch (gpMenuPage->currentOption) {
            case PAGE_INFO_SHOW_WORLD:
                gpDbgDataInfoGeomCol->showWorld = TRUE;
                break;
            case PAGE_INFO_SHOW_COLLISION:
                if (gpDbgDataInfoGeomCol->showCollision < gNumCells + 1) {
                    gpDbgDataInfoGeomCol->showCollision++;
                } else if (gpDbgDataInfoGeomCol->showCollision == gNumCells + 1) {
                    gpDbgDataInfoGeomCol->showCollision = 0xFFFFFFFF;
                }
                break;
            case PAGE_INFO_SHOW_NORMALS:
                gpDbgDataInfoGeomCol->showNormals = TRUE;
                break;
            case PAGE_INFO_SHOW_EDGES:
                if (gpDbgDataInfoGeomCol->showEdges < gNumCells + 1) {
                    gpDbgDataInfoGeomCol->showEdges++;
                } else if (gpDbgDataInfoGeomCol->showEdges == gNumCells + 1) {
                    gpDbgDataInfoGeomCol->showEdges = 0xFFFFFFFF;
                }
                break;
            case PAGE_INFO_SHOW_PORTALS:
                if (gpDbgDataInfoGeomCol->showPortals < gNumPortals + 1) {
                    gpDbgDataInfoGeomCol->showPortals++;
                } else if (gpDbgDataInfoGeomCol->showPortals == gNumPortals + 1) {
                    gpDbgDataInfoGeomCol->showPortals = 0xFFFFFFFF;
                }
                break;
            }
        }
    }
}

/*
================
PageInfoGeomColDisplay

Writes the page from the height yPos on. Returns the height of the line behind it
================
*/
u32 PageInfoGeomColDisplay(u32 yPos)
{
    char tempStr[1024];
    char noYesStr[2][4] = { "No", "Yes" };
    char showCellModeStr[3][32] = { "No", "Current Cell", "All Cells" };
    char showPortalModeStr[3][32] = { "No", "Current Portal", "All Portals" };

    sprintf(tempStr, "INFO Geometry and Collision:");
    Rdr_FntPrintf(180, yPos, tempStr);
    yPos += 26;

    sprintf(tempStr, "Show World: %s", noYesStr[gpDbgDataInfoGeomCol->showWorld]);
    Rdr_FntPrintf(200, yPos, tempStr);
    yPos += 26;

    if (gpDbgDataInfoGeomCol->showCollision < 2) {
        sprintf(tempStr, "Show Collision: %s", showCellModeStr[gpDbgDataInfoGeomCol->showCollision]);
    } else if (gpDbgDataInfoGeomCol->showCollision == 0xFFFFFFFF) {
        sprintf(tempStr, "Show Collision: %s", showCellModeStr[2]);
    } else {
        sprintf(tempStr, "Show Collision: Cell 0x%x", gpDbgDataInfoGeomCol->showCollision - 2);
    }
    Rdr_FntPrintf(200, yPos, tempStr);
    yPos += 26;

    sprintf(tempStr, "Show Normals: %s", noYesStr[gpDbgDataInfoGeomCol->showNormals]);
    Rdr_FntPrintf(200, yPos, tempStr);
    yPos += 26;

    if (gpDbgDataInfoGeomCol->showEdges < 2) {
        sprintf(tempStr, "Show Edges: %s", showCellModeStr[gpDbgDataInfoGeomCol->showEdges]);
    } else if (gpDbgDataInfoGeomCol->showEdges == 0xFFFFFFFF) {
        sprintf(tempStr, "Show Edges: %s", showCellModeStr[2]);
    } else {
        sprintf(tempStr, "Show Edges: Cell 0x%x", gpDbgDataInfoGeomCol->showEdges - 2);
    }
    Rdr_FntPrintf(200, yPos, tempStr);
    yPos += 26;

    if (gpDbgDataInfoGeomCol->showPortals < 2) {
        sprintf(tempStr, "Show Portals: %s", showPortalModeStr[gpDbgDataInfoGeomCol->showPortals]);
    } else if (gpDbgDataInfoGeomCol->showPortals == 0xFFFFFFFF) {
        sprintf(tempStr, "Show Portals: %s", showPortalModeStr[2]);
    } else {
        sprintf(tempStr, "Show Portals: Portal 0x%x", gpDbgDataInfoGeomCol->showPortals - 2);
    }
    Rdr_FntPrintf(200, yPos, tempStr);
    yPos += 26;

    return yPos;
}
