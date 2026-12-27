// Dbg_menu_debug.c -- the developers' page for times, positions, warnings and portals

#include "common.h"
#include "Core/game/maths/inc/ps2_vecmat.h"
#include "Core/game/timer/inc/timer.h"

enum _eMenuDebug {
    PAGE_DEBUG_SHOW_TIMER = 0,
    PAGE_DEBUG_RESET_TIMER = 1,
    PAGE_DEBUG_RESET_TIMER_SECTIONS = 2,
    PAGE_DEBUG_SHOW_POSITIONS = 3,
    PAGE_DEBUG_SHOW_CAMERA = 4,
    PAGE_DEBUG_SHOW_WARNING = 5,
    PAGE_DEBUG_RENDER_PORTALS = 6,
    PAGE_DEBUG_MAX = 7
};
typedef enum _eMenuDebug eMenuDebug;

static sDbgMenuPage gPageDebug = { PAGE_DEBUG_MAX, PAGE_DEBUG_SHOW_TIMER, PageDebugUpdate, PageDebugDisplay, NULL };
sDbgMenuPage *gpPageDebug = &gPageDebug;
static sDbgDataDebug gDbgDataDebug = { 0, 0, 0, 0, 1 };
sDbgDataDebug *gpDbgDataDebug = &gDbgDataDebug;

/*
================
PageDebugUpdate

Cross switches the marked line over or clears the stored peak frame and section times; switching the timers also clears them.
Left switches a line off and right switches it on
================
*/
void PageDebugUpdate(void)
{
    u32 i;

    if (Inp_KeyDown(gController[1], INP_BUTTON_CROSS)) {
        switch (gpMenuPage->currentOption) {
        case PAGE_DEBUG_SHOW_TIMER:
            gpDbgDataDebug->showTimer = 1 - gpDbgDataDebug->showTimer;
            Timer_ResetFrameMax();
            for (i = 0; i < TIMER_NUM_SECTIONS; i++) {
                Timer_ResetSectionMaxTime(i);
                Timer_ResetSectionMaxFrameTime(i);
            }
            break;
        case PAGE_DEBUG_RESET_TIMER:
            Timer_ResetFrameMax();
            break;
        case PAGE_DEBUG_RESET_TIMER_SECTIONS:
            for (i = 0; i < TIMER_NUM_SECTIONS; i++) {
                Timer_ResetSectionMaxTime(i);
                Timer_ResetSectionMaxFrameTime(i);
            }
            break;
        case PAGE_DEBUG_SHOW_POSITIONS:
            gpDbgDataDebug->showPos = 1 - gpDbgDataDebug->showPos;
            break;
        case PAGE_DEBUG_SHOW_CAMERA:
            gpDbgDataDebug->showCamera = 1 - gpDbgDataDebug->showCamera;
            break;
        case PAGE_DEBUG_SHOW_WARNING:
            gpDbgDataDebug->showWarning = 1 - gpDbgDataDebug->showWarning;
            break;
        case PAGE_DEBUG_RENDER_PORTALS:
            gpDbgDataDebug->renderPortals = 1 - gpDbgDataDebug->renderPortals;
            break;
        }
    }

    if (Inp_Pressed(gController[1], INP_BUTTON_LEFT)) {
        if (Inp_IsButtonHeld(gController[1], INP_BUTTON_LEFT)) {
            switch (gpMenuPage->currentOption) {
            case PAGE_DEBUG_SHOW_TIMER:
                gpDbgDataDebug->showTimer = FALSE;
                break;
            case PAGE_DEBUG_SHOW_POSITIONS:
                gpDbgDataDebug->showPos = FALSE;
                break;
            case PAGE_DEBUG_SHOW_CAMERA:
                gpDbgDataDebug->showCamera = FALSE;
                break;
            case PAGE_DEBUG_SHOW_WARNING:
                gpDbgDataDebug->showWarning = FALSE;
                break;
            case PAGE_DEBUG_RENDER_PORTALS:
                gpDbgDataDebug->renderPortals = FALSE;
                break;
            }
        }
    } else if (Inp_Pressed(gController[1], INP_BUTTON_RIGHT)) {
        if (Inp_IsButtonHeld(gController[1], INP_BUTTON_RIGHT)) {
            switch (gpMenuPage->currentOption) {
            case PAGE_DEBUG_SHOW_TIMER:
                gpDbgDataDebug->showTimer = TRUE;
                break;
            case PAGE_DEBUG_SHOW_POSITIONS:
                gpDbgDataDebug->showPos = TRUE;
                break;
            case PAGE_DEBUG_SHOW_CAMERA:
                gpDbgDataDebug->showCamera = TRUE;
                break;
            case PAGE_DEBUG_SHOW_WARNING:
                gpDbgDataDebug->showWarning = TRUE;
                break;
            case PAGE_DEBUG_RENDER_PORTALS:
                gpDbgDataDebug->renderPortals = TRUE;
                break;
            }
        }
    }
}

/*
================
PageDebugDisplay

Writes the page from the height yPos on. Returns the height of the line behind it
================
*/
u32 PageDebugDisplay(u32 yPos)
{
    char tempStr[1024];
    char noYesStr[2][4] = { "No", "Yes" };

    sprintf(tempStr, "DEBUG:");
    Rdr_FntPrintf(180, yPos, tempStr);
    yPos += 26;

    sprintf(tempStr, "Show Timers: %s", noYesStr[gpDbgDataDebug->showTimer]);
    Rdr_FntPrintf(200, yPos, tempStr);
    yPos += 26;

    sprintf(tempStr, "Reset Frame Timer");
    Rdr_FntPrintf(200, yPos, tempStr);
    yPos += 26;

    sprintf(tempStr, "Reset Timer Sections");
    Rdr_FntPrintf(200, yPos, tempStr);
    yPos += 26;

    sprintf(tempStr, "Show Positions: %s", noYesStr[gpDbgDataDebug->showPos]);
    Rdr_FntPrintf(200, yPos, tempStr);
    yPos += 26;

    sprintf(tempStr, "Show Camera Info: %s", noYesStr[gpDbgDataDebug->showCamera]);
    Rdr_FntPrintf(200, yPos, tempStr);
    yPos += 26;

    sprintf(tempStr, "Show Warning Info: %s", noYesStr[gpDbgDataDebug->showWarning]);
    Rdr_FntPrintf(200, yPos, tempStr);
    yPos += 26;

    sprintf(tempStr, "Render Portals: %s", noYesStr[gpDbgDataDebug->renderPortals]);
    Rdr_FntPrintf(200, yPos, tempStr);
    yPos += 26;

    return yPos;
}
