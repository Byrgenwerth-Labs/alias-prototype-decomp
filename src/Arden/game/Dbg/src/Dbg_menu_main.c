// Dbg_menu_main.c -- the first page of the developers' menu

#include "common.h"
#include "Core/game/maths/inc/ps2_vecmat.h"

static sDbgMenuPage gPageMain = { PAGE_MAIN_MAX, PAGE_MAIN_AI, PageMainUpdate, PageMainDisplay, NULL };
sDbgMenuPage *gpPageMain = &gPageMain;

/*
================
PageMainUpdate

Cross opens the chosen sub-page, starts a new game or swaps which controller moves the camera and which moves the character. Left
and right also switch the controllers on the control line
================
*/
void PageMainUpdate(void)
{
    if (Inp_KeyDown(gController[1], INP_BUTTON_CROSS)) {
        switch (gpMenuPage->currentOption) {
        case PAGE_MAIN_AI:
            MenuChangePage(gpPageAI);
            break;
        case PAGE_MAIN_NEWGAME:
            gNewGame = TRUE;
            gRestart = TRUE;
            break;
        case PAGE_MAIN_CONTROL:
            gControl = (gControl + 1) % CONTROL_MAX;
            switch (gControl) {
            case CONTROL_CAMERA:
                gController[0] = 0;
                gController[1] = 1;
                break;
            case CONTROL_CHARACTER:
                gController[0] = 1;
                gController[1] = 0;
                break;
            }
            break;
        case PAGE_MAIN_INFO:
            MenuChangePage(gpPageInfo);
            break;
        case PAGE_MAIN_DEBUG:
            MenuChangePage(gpPageDebug);
            break;
        case PAGE_MAIN_CAM:
            MenuChangePage(gpPageCam);
            break;
        case PAGE_MAIN_SCREENSHOT:
            MenuChangePage(gpPageScreenshot);
            break;
        case PAGE_MAIN_TESTSKIN:
            MenuChangePage(gpPageSkinViewer);
            break;
        }
    }

    if (Inp_Pressed(gController[1], INP_BUTTON_LEFT)) {
        if (Inp_IsButtonHeld(gController[1], INP_BUTTON_LEFT)) {
            switch (gpMenuPage->currentOption) {
            case PAGE_MAIN_CONTROL:
                if (gControl > CONTROL_CAMERA) {
                    gControl--;
                }
                switch (gControl) {
                case CONTROL_CAMERA:
                    gController[0] = 0;
                    gController[1] = 1;
                    break;
                case CONTROL_CHARACTER:
                    gController[0] = 1;
                    gController[1] = 0;
                    break;
                }
                break;
            }
        }
    } else if (Inp_Pressed(gController[1], INP_BUTTON_RIGHT)) {
        if (Inp_IsButtonHeld(gController[1], INP_BUTTON_RIGHT)) {
            switch (gpMenuPage->currentOption) {
            case PAGE_MAIN_CONTROL:
                if (gControl < CONTROL_MAX - 1) {
                    gControl++;
                }
                switch (gControl) {
                case CONTROL_CAMERA:
                    gController[0] = 0;
                    gController[1] = 1;
                    break;
                case CONTROL_CHARACTER:
                    gController[0] = 1;
                    gController[1] = 0;
                    break;
                }
                break;
            }
        }
    }
}

/*
================
PageMainDisplay

Writes the page from the height yPos on. Returns the height of the line behind it
================
*/
u32 PageMainDisplay(u32 yPos)
{
    char tempStr[1024];
    char controlStr[2][32] = {
        "Pad1 - Cam   Pad2 - Char ",
        "Pad1 - Char  Pad2 - Cam  "
    };

    sprintf(tempStr, "MAIN:");
    Rdr_FntPrintf(180, yPos, tempStr);
    yPos += 26;

    sprintf(tempStr, "Artificial Intelligence . . .");
    Rdr_FntPrintf(200, yPos, tempStr);
    yPos += 26;

    sprintf(tempStr, "New Game");
    Rdr_FntPrintf(200, yPos, tempStr);
    yPos += 26;

    sprintf(tempStr, "Control: %s", controlStr[gControl]);
    Rdr_FntPrintf(200, yPos, tempStr);
    yPos += 26;

    sprintf(tempStr, "Info . . .");
    Rdr_FntPrintf(200, yPos, tempStr);
    yPos += 26;

    sprintf(tempStr, "Debug . . .");
    Rdr_FntPrintf(200, yPos, tempStr);
    yPos += 26;

    sprintf(tempStr, "Camera . . .");
    Rdr_FntPrintf(200, yPos, tempStr);
    yPos += 26;

    sprintf(tempStr, "Screenshot . . .");
    Rdr_FntPrintf(200, yPos, tempStr);
    yPos += 26;

    sprintf(tempStr, "Skin Viewer . . .");
    Rdr_FntPrintf(200, yPos, tempStr);
    yPos += 26;

    return yPos;
}
