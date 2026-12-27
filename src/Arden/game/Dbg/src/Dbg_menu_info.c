// Dbg_menu_info.c -- the developers' page that shows what stands in the level: axes, splines, helpers, cameras, lights, objects

#include "common.h"
#include "Core/game/maths/inc/ps2_vecmat.h"

static sDbgMenuPage gPageInfo = { PAGE_INFO_MAX, PAGE_INFO_SHOW_AXES, PageInfoUpdate, PageInfoDisplay, NULL };
sDbgMenuPage *gpPageInfo = &gPageInfo;
// showGameObjs: 0 for none, 1 for those of the current cell, 0xFFFFFFFF for all, otherwise the number of a cell plus 2
static sDbgDataInfo gDbgDataInfo = { 0, 0, 0, 0, 0, 0, 0xFFFFFFFF };
sDbgDataInfo *gpDbgDataInfo = &gDbgDataInfo;

/*
================
PageInfoUpdate

Cross switches the marked display option, steps the game-objects cell choice through every mode in a circle, or opens the
geometry and collision page. Left and right switch options off and on or step through the game-objects modes without wrapping
================
*/
void PageInfoUpdate(void)
{
    if (Inp_KeyDown(gController[1], INP_BUTTON_CROSS)) {
        switch (gpMenuPage->currentOption) {
        case PAGE_INFO_SHOW_AXES:
            gpDbgDataInfo->showAxes = 1 - gpDbgDataInfo->showAxes;
            break;
        case PAGE_INFO_SHOW_SPLINES:
            gpDbgDataInfo->showSplines = 1 - gpDbgDataInfo->showSplines;
            break;
        case PAGE_INFO_SHOW_HELPERS:
            gpDbgDataInfo->showHelpers = 1 - gpDbgDataInfo->showHelpers;
            break;
        case PAGE_INFO_SHOW_CAMERAS:
            gpDbgDataInfo->showCameras = 1 - gpDbgDataInfo->showCameras;
            break;
        case PAGE_INFO_SHOW_LIGHTS:
            gpDbgDataInfo->showLights = 1 - gpDbgDataInfo->showLights;
            break;
        case PAGE_INFO_SHOW_COMBAT:
            gpDbgDataInfo->showCombat = 1 - gpDbgDataInfo->showCombat;
            break;
        case PAGE_INFO_SHOW_GAMEOBJS:
            if (gpDbgDataInfo->showGameObjs < gNumCells + 1) {
                gpDbgDataInfo->showGameObjs++;
            } else if (gpDbgDataInfo->showGameObjs == gNumCells + 1) {
                gpDbgDataInfo->showGameObjs = 0xFFFFFFFF;
            } else {
                gpDbgDataInfo->showGameObjs = 0;
            }
            break;
        case PAGE_INFO_SHOW_WORLDCOL:
            MenuChangePage(gpPageInfoGeomCol);
            break;
        }
    }

    if (Inp_Pressed(gController[1], INP_BUTTON_LEFT)) {
        if (Inp_IsButtonHeld(gController[1], INP_BUTTON_LEFT)) {
            switch (gpMenuPage->currentOption) {
            case PAGE_INFO_SHOW_AXES:
                gpDbgDataInfo->showAxes = FALSE;
                break;
            case PAGE_INFO_SHOW_SPLINES:
                gpDbgDataInfo->showSplines = FALSE;
                break;
            case PAGE_INFO_SHOW_HELPERS:
                gpDbgDataInfo->showHelpers = FALSE;
                break;
            case PAGE_INFO_SHOW_CAMERAS:
                gpDbgDataInfo->showCameras = FALSE;
                break;
            case PAGE_INFO_SHOW_LIGHTS:
                gpDbgDataInfo->showLights = FALSE;
                break;
            case PAGE_INFO_SHOW_COMBAT:
                gpDbgDataInfo->showCombat = 0;
                break;
            case PAGE_INFO_SHOW_GAMEOBJS:
                if (gpDbgDataInfo->showGameObjs == 0xFFFFFFFF) {
                    gpDbgDataInfo->showGameObjs = gNumCells + 1;
                } else if (gpDbgDataInfo->showGameObjs > 0) {
                    gpDbgDataInfo->showGameObjs--;
                }
                break;
            }
        }
    } else if (Inp_Pressed(gController[1], INP_BUTTON_RIGHT)) {
        if (Inp_IsButtonHeld(gController[1], INP_BUTTON_RIGHT)) {
            switch (gpMenuPage->currentOption) {
            case PAGE_INFO_SHOW_AXES:
                gpDbgDataInfo->showAxes = TRUE;
                break;
            case PAGE_INFO_SHOW_SPLINES:
                gpDbgDataInfo->showSplines = TRUE;
                break;
            case PAGE_INFO_SHOW_HELPERS:
                gpDbgDataInfo->showHelpers = TRUE;
                break;
            case PAGE_INFO_SHOW_CAMERAS:
                gpDbgDataInfo->showCameras = TRUE;
                break;
            case PAGE_INFO_SHOW_LIGHTS:
                gpDbgDataInfo->showLights = TRUE;
                break;
            case PAGE_INFO_SHOW_COMBAT:
                gpDbgDataInfo->showCombat = 1;
                break;
            case PAGE_INFO_SHOW_GAMEOBJS:
                if (gpDbgDataInfo->showGameObjs < gNumCells + 1) {
                    gpDbgDataInfo->showGameObjs++;
                } else if (gpDbgDataInfo->showGameObjs == gNumCells + 1) {
                    gpDbgDataInfo->showGameObjs = 0xFFFFFFFF;
                }
                break;
            }
        }
    }
}

/*
================
PageInfoDisplay

Writes the page from the height yPos on. Returns the height of the line behind it
================
*/
u32 PageInfoDisplay(u32 yPos)
{
    char tempStr[1024];
    char noYesStr[2][4] = { "No", "Yes" };
    char showCellModeStr[3][32] = { "No", "Current Cell", "All Cells" };
    char showPortalModeStr[3][32] = { "No", "Current Portal", "All Portals" }; // nothing reads it

    sprintf(tempStr, "INFO:");
    Rdr_FntPrintf(180, yPos, tempStr);
    yPos += 26;

    sprintf(tempStr, "Show Axes: %s", noYesStr[gpDbgDataInfo->showAxes]);
    Rdr_FntPrintf(200, yPos, tempStr);
    yPos += 26;

    sprintf(tempStr, "Show Splines: %s", noYesStr[gpDbgDataInfo->showSplines]);
    Rdr_FntPrintf(200, yPos, tempStr);
    yPos += 26;

    sprintf(tempStr, "Show Helpers: %s", noYesStr[gpDbgDataInfo->showHelpers]);
    Rdr_FntPrintf(200, yPos, tempStr);
    yPos += 26;

    sprintf(tempStr, "Show Cameras: %s", noYesStr[gpDbgDataInfo->showCameras]);
    Rdr_FntPrintf(200, yPos, tempStr);
    yPos += 26;

    sprintf(tempStr, "Show Lights: %s", noYesStr[gpDbgDataInfo->showLights]);
    Rdr_FntPrintf(200, yPos, tempStr);
    yPos += 26;

    sprintf(tempStr, "Show Combat: %s", noYesStr[gpDbgDataInfo->showCombat]);
    Rdr_FntPrintf(200, yPos, tempStr);
    yPos += 26;

    if (gpDbgDataInfo->showGameObjs < 2) {
        sprintf(tempStr, "Show GameObjs: %s", showCellModeStr[gpDbgDataInfo->showGameObjs]);
    } else if (gpDbgDataInfo->showGameObjs == 0xFFFFFFFF) {
        sprintf(tempStr, "Show GameObjs: %s", showCellModeStr[2]);
    } else {
        sprintf(tempStr, "Show GameObjs: Cell 0x%x", gpDbgDataInfo->showGameObjs - 2);
    }
    Rdr_FntPrintf(200, yPos, tempStr);
    yPos += 26;

    sprintf(tempStr, "Info Geometry and Collision . . .");
    Rdr_FntPrintf(200, yPos, tempStr);
    yPos += 26;

    return yPos;
}
