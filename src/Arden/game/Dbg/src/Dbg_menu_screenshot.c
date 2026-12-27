// Dbg_menu_screenshot.c -- the developers' page for pictures of the screen. Both of its lines only close the menu

#include "common.h"
#include "Core/game/maths/inc/ps2_vecmat.h"

static void ShowScreenshot(void);

static sDbgMenuPage gPageScreenshot = { PAGE_SCREENSHOT_MAX, PAGE_SCREENSHOT_SHOW_SCREEN, PageScreenshotUpdate, PageScreenshotDisplay, NULL };
sDbgMenuPage *gpPageScreenshot = &gPageScreenshot;

/*
================
PageScreenshotUpdate
================
*/
void PageScreenshotUpdate(void)
{
    if (Inp_KeyDown(gController[1], INP_BUTTON_CROSS)) {
        switch (gpMenuPage->currentOption) {
        case PAGE_SCREENSHOT_SHOW_SCREEN:
            Dbg_MenuToggleDisplay();
            ShowScreenshot();
            break;
        case PAGE_SCREENSHOT_TAKE_SCREENSHOT:
            Dbg_MenuToggleDisplay();
            break;
        }
    }
}

/*
================
PageScreenshotDisplay

Writes the page from the height yPos on. Returns the height of the line behind it
================
*/
u32 PageScreenshotDisplay(u32 yPos)
{
    char tempStr[1024];

    sprintf(tempStr, "SCREENSHOT:");
    Rdr_FntPrintf(180, yPos, tempStr);
    yPos += 26;

    sprintf(tempStr, "Texture viewer");
    Rdr_FntPrintf(200, yPos, tempStr);
    yPos += 26;

    sprintf(tempStr, "Take screenshot");
    Rdr_FntPrintf(200, yPos, tempStr);
    yPos += 26;

    return yPos;
}

/*
================
ShowScreenshot

Does nothing in this build
================
*/
static void ShowScreenshot(void)
{
}
