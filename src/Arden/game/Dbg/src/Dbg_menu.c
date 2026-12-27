// Dbg_menu.c -- the menu of the developers: which page is open, and what every page has in common

#include "common.h"
#include "Core/game/maths/inc/ps2_vecmat.h"
#include "Core/game/rdr2/inc/ps2_rdr_primbuffers.h"

static void DebugMenuUpdate(void);
static void DebugMenuDisplay(void);

u32 gDbgNumCameraObjs = 16;
sObjGame *gpDbgCameraObj[16];
sDbgMenuPage *gpMenuPage;
static BOOL gbDebugMenuOn;
u32 gNumSplines;
u32 gNumHelpers;
u32 gNumCells;
u32 gNumPortals;
sRdrPrimBufEntry bg_sp;
sRdrPBVFSprite bg_spv[4];

/*
================
Dbg_MenuInit

Begins with the main page and counts what the pages show of the level. gpWorld may be NULL
================
*/
void Dbg_MenuInit(void)
{
    gpMenuPage = gpPageMain;
    gbDebugMenuOn = FALSE;

    if (gpWorld) {
        if (gpWorld->pGameObjData) {
            gNumSplines = Obj_GetNumSplines(gpWorld->pGameObjData);
            gNumHelpers = gpWorld->pGameObjData[0];
        } else {
            gNumSplines = 0;
            gNumHelpers = 0;
        }

        gNumCells = gpWorld->pCellData[0];
        gNumPortals = gpWorld->pCellData[gpWorld->pCellData[0] + 1];
    } else {
        gNumSplines = 0;
        gNumHelpers = 0;
        gNumCells = 0;
        gNumPortals = 0;
    }

    Inp_SetAllAutoRepeat(16, 2);
}

/*
================
Dbg_MenuDisplay

Runs and draws the menu if it is open. Called once a frame
================
*/
void Dbg_MenuDisplay(void)
{
    Timer_StartSection(TIMER_MENU);

    if (gbDebugMenuOn) {
        DebugMenuUpdate();
        DebugMenuDisplay();
    }

    Timer_StopSection(TIMER_MENU);
}

/*
================
Dbg_MenuToggleDisplay

Opens or closes the menu
================
*/
void Dbg_MenuToggleDisplay(void)
{
    gbDebugMenuOn = 1 - gbDebugMenuOn;
}

/*
================
Dbg_MenuIsDisplayed
================
*/
BOOL Dbg_MenuIsDisplayed(void)
{
    return gbDebugMenuOn;
}

/*
================
DebugMenuUpdate

Up and down move the mark; the line behind the page's own is "Exit". Cross on it, or triangle anywhere, goes back to the page
before, or closes the menu on the first one. Everything else is the page's own business
================
*/
static void DebugMenuUpdate(void)
{
    sDbgMenuPage *pPrevious; // our name

    // left and right change a value, so the mark stays where it is
    if (!Inp_Pressed(gController[1], INP_BUTTON_LEFT) && !Inp_Pressed(gController[1], INP_BUTTON_RIGHT)) {
        if (Inp_KeyDown(gController[1], INP_BUTTON_DOWN)) {
            gpMenuPage->currentOption = (gpMenuPage->currentOption + 1) % (gpMenuPage->numOptions + 1);
        } else if (Inp_KeyDown(gController[1], INP_BUTTON_UP)) {
            gpMenuPage->currentOption = (gpMenuPage->currentOption + gpMenuPage->numOptions) % (gpMenuPage->numOptions + 1);
        }
    }

    if ((gpMenuPage->currentOption == gpMenuPage->numOptions && Inp_KeyDown(gController[1], INP_BUTTON_CROSS))
            || Inp_KeyDown(gController[1], INP_BUTTON_TRIANGLE)) {
        if (gpMenuPage->pPrevious) {
            pPrevious = gpMenuPage->pPrevious;
            gpMenuPage->pPrevious = NULL;
            gpMenuPage = pPrevious;
        } else {
            gbDebugMenuOn = FALSE;
        }
    } else {
        gpMenuPage->pFnUpdate();
    }
}

/*
================
DebugMenuDisplay

Darkens the picture and writes the open page on it, with a ">" in front of the marked line
================
*/
static void DebugMenuDisplay(void)
{
    u32 yPosHilight = 110 + (gpMenuPage->currentOption + 1) * 26;

    bg_sp.prim.pTexObj[0] = gpWhiteTexture;
    Rdr_PrimSetSpriteColour(bg_spv, 0, 0, 30, 128);
    Rdr_PrimInitSpriteOrtho(&bg_sp);
    bg_sp.basicPrimType = RDR_BASICPRIMSHADER_ALPHABLEND;

    Rdr_PrimSetSpritePos(bg_spv, 0.0f, 0.0f, gRdr.drawWd, gRdr.drawHt);
    Rdr_PrimSetSpriteUV(bg_spv, 0.0f, 0.0f, 1.0f, 1.0f);
    Rdr_PrimAddSprite(RDR_PRIMBUF_SPRITE, &bg_sp, bg_spv);

    Rdr_FntPrintf(250, 70, "--- DEBUG MENU  ---");
    Rdr_FntPrintf(180, yPosHilight, ">");
    Rdr_FntPrintf(200, gpMenuPage->pFnDisplay(110), "Exit");
}

/*
================
MenuChangePage

Opens a page. The one that is open now is where it goes back to
================
*/
void MenuChangePage(sDbgMenuPage *pMenuPage)
{
    pMenuPage->pPrevious = gpMenuPage;
    gpMenuPage = pMenuPage;
}
