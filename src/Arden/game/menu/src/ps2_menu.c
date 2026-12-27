// ps2_menu.c -- loads the menus' data, and what the buttons do in a menu

#include "common.h"
#include "Core/game/maths/inc/ps2_vecmat.h"

sMenuFrame gMenuFrame;

/*
================
PlatformMenu_Init

Loads what the menus need: the parts of the frame, the arrows and buttons, the pages, the texts and the font. No page is shown yet
================
*/
void PlatformMenu_Init(void)
{
    Res_LoadAll("menu.all", NULL);
    Res_LoadAll("ps2_menu.all", NULL);

    gMenuFrame.pMainFill = Res_Load("GreenGradient.tex", NULL, "sGfxTexture");
    Rdr_TextureConstruct(gMenuFrame.pMainFill);
    gMenuFrame.pMessageFill = Res_Load("MessageViewerBackground.tex", NULL, "sGfxTexture");
    Rdr_TextureConstruct(gMenuFrame.pMessageFill);

    gMenuFrame.pShadTL = Res_Load("ShadowTopCornerLeft.tex", NULL, "sGfxTexture");
    Rdr_TextureConstruct(gMenuFrame.pShadTL);
    gMenuFrame.pShadT = Res_Load("ShadowTop.tex", NULL, "sGfxTexture");
    Rdr_TextureConstruct(gMenuFrame.pShadT);
    gMenuFrame.pShadTR = Res_Load("ShadowTopCornerRight.tex", NULL, "sGfxTexture");
    Rdr_TextureConstruct(gMenuFrame.pShadTR);
    gMenuFrame.pShadR = Res_Load("ShadowRight.tex", NULL, "sGfxTexture");
    Rdr_TextureConstruct(gMenuFrame.pShadR);
    gMenuFrame.pShadBR = Res_Load("ShadowBottomCornerRight.tex", NULL, "sGfxTexture");
    Rdr_TextureConstruct(gMenuFrame.pShadBR);
    gMenuFrame.pShadB = Res_Load("ShadowBottom.tex", NULL, "sGfxTexture");
    Rdr_TextureConstruct(gMenuFrame.pShadB);
    gMenuFrame.pShadBL = Res_Load("ShadowBottomCornerLeft.tex", NULL, "sGfxTexture");
    Rdr_TextureConstruct(gMenuFrame.pShadBL);
    gMenuFrame.pShadL = Res_Load("ShadowLeft.tex", NULL, "sGfxTexture");
    Rdr_TextureConstruct(gMenuFrame.pShadL);

    gMenuFrame.pT = Res_Load("TopCentreTop.tex", NULL, "sGfxTexture");
    Rdr_TextureConstruct(gMenuFrame.pT);
    gMenuFrame.pTR = Res_Load("TopCornerRight.tex", NULL, "sGfxTexture");
    Rdr_TextureConstruct(gMenuFrame.pTR);
    gMenuFrame.pR = Res_Load("MiddleRight.tex", NULL, "sGfxTexture");
    Rdr_TextureConstruct(gMenuFrame.pR);
    gMenuFrame.pBR = Res_Load("BottomCornerRight.tex", NULL, "sGfxTexture");
    Rdr_TextureConstruct(gMenuFrame.pBR);
    gMenuFrame.pB = Res_Load("BottomCentre.tex", NULL, "sGfxTexture");
    Rdr_TextureConstruct(gMenuFrame.pB);
    gMenuFrame.pBL = Res_Load("BottomCornerLeft.tex", NULL, "sGfxTexture");
    Rdr_TextureConstruct(gMenuFrame.pBL);
    gMenuFrame.pL = Res_Load("MiddleLeft.tex", NULL, "sGfxTexture");
    Rdr_TextureConstruct(gMenuFrame.pL);
    gMenuFrame.pTL = Res_Load("TopCornerLeft.tex", NULL, "sGfxTexture");
    Rdr_TextureConstruct(gMenuFrame.pTL);

    gMenuFrame.pTRow2 = Res_Load("TopMiddleLeft.tex", NULL, "sGfxTexture");
    Rdr_TextureConstruct(gMenuFrame.pTRow2);
    gMenuFrame.pTRow3 = Res_Load("TopBottomLeft.tex", NULL, "sGfxTexture");
    Rdr_TextureConstruct(gMenuFrame.pTRow3);

    gMenuFrame.pBlackFill = Res_Load("BottomFill.tex", NULL, "sGfxTexture");
    Rdr_TextureConstruct(gMenuFrame.pBlackFill);

    gMenuFrame.arrowDown = Res_Load("downarrow.tex", NULL, "sGfxTexture");
    Rdr_TextureConstruct(gMenuFrame.arrowDown);
    gMenuFrame.arrowLeft = Res_Load("leftarrow.tex", NULL, "sGfxTexture");
    Rdr_TextureConstruct(gMenuFrame.arrowLeft);
    gMenuFrame.arrowRight = Res_Load("rightarrow.tex", NULL, "sGfxTexture");
    Rdr_TextureConstruct(gMenuFrame.arrowRight);
    gMenuFrame.arrowUp = Res_Load("uparrow.tex", NULL, "sGfxTexture");
    Rdr_TextureConstruct(gMenuFrame.arrowUp);

    gMenuFrame.buttonA = Res_Load("PS2X.tex", NULL, "sGfxTexture");
    Rdr_TextureConstruct(gMenuFrame.buttonA);
    gMenuFrame.buttonB = Res_Load("PS2triangle.tex", NULL, "sGfxTexture");
    Rdr_TextureConstruct(gMenuFrame.buttonB);
    gMenuFrame.buttonC = Res_Load("PS2square.tex", NULL, "sGfxTexture");
    Rdr_TextureConstruct(gMenuFrame.buttonC);
    gMenuFrame.buttonD = Res_Load("PS2circle.tex", NULL, "sGfxTexture");
    Rdr_TextureConstruct(gMenuFrame.buttonD);

    gMenuFrame.pScrollUp = Res_Load("scrollarrowup.tex", NULL, "sGfxTexture");
    Rdr_TextureConstruct(gMenuFrame.pScrollUp);
    gMenuFrame.pScrollDown = Res_Load("scrollarrowdown.tex", NULL, "sGfxTexture");
    Rdr_TextureConstruct(gMenuFrame.pScrollDown);

    gMenuFrame.pAcclaimLogo = Res_Load("AcclaimLogo.tex", NULL, "sGfxTexture");
    Rdr_TextureConstruct(gMenuFrame.pAcclaimLogo);

    gMenu.pMenuData[MAIN_MENU] = Res_Load("MainMenu.dat", NULL, "Menu data");
    gMenu.pMenuData[AUDIO_OPTIONS] = Res_Load("AudioOptionsMenu.dat", NULL, "Menu data");
    gMenu.pMenuData[SELECT_LEVEL] = Res_Load("SelectLevel.dat", NULL, "Menu data");

    gMenu.pMenuText = Res_Load("ArdenMenus.txt", NULL, "Unicode Text (u16)");
    gMenu.pInGameText = Res_Load("InGameText.txt", NULL, "Unicode Text (u16)");

    mFnt_Init();

    gMenu.menuOnOff = 0;
    gMenu.activeMenuDataPage = MAIN_MENU;
    gMenu.activeDocument = 0;
    gMenu.stateShowingDocument = 0;

    {
        sMenuDetails *pCurrent = (sMenuDetails *) gMenu.pMenuData[MAIN_MENU];

        pCurrent->previous = MENU_NOT_SET;
        pCurrent->currentOption = 0;
    }

    memset(gMenu.pMenuTextHistory, 0, sizeof(gMenu.pMenuTextHistory));
    memset(gMenu.menuTextHistoryId, -1, sizeof(gMenu.menuTextHistoryId));
}

/*
================
Menu_UpdateInput

What the buttons do on a page: up and down choose an option, triangle goes back to the page before, or leaves the menu. Settings that weren't
confirmed are taken back then
================
*/
void Menu_UpdateInput(void)
{
    sInput *pPad;
    sMenuDetails *pCurrent;
    eMenus prevPage; // our name

    pPad = Inp_GetDevice(gController[0], 0);
    pCurrent = (sMenuDetails *) gMenu.pMenuData[gMenu.activeMenuDataPage];

    Menu_UpdatePage(pCurrent);

    if (pPad->states > INP_BUTTON_DOWN && (pPad->state[INP_BUTTON_DOWN] & 1)) {
        pCurrent->currentOption = (pCurrent->currentOption + 1) % pCurrent->numOptions;
        Snd_AddSource(gSampleID[2]);
    } else if (pPad->states > INP_BUTTON_UP && (pPad->state[INP_BUTTON_UP] & 1)) {
        pCurrent->currentOption = (pCurrent->currentOption - 1 + pCurrent->numOptions) % pCurrent->numOptions;
        Snd_AddSource(gSampleID[2]);
    }

    if (pPad->states > INP_BUTTON_TRIANGLE && (pPad->state[INP_BUTTON_TRIANGLE] & 1)) {
        Snd_AddSource(gSampleID[0]);

        if (pCurrent->previous != MENU_NOT_SET) {
            prevPage = pCurrent->previous;
            pCurrent->previous = MENU_NOT_SET;
            gMenu.activeMenuDataPage = prevPage;
            pCurrent->currentOption = 0;
            gMenu.fadeState = 178;
            memset(gMenu.pMenuTextHistory, 0, sizeof(gMenu.pMenuTextHistory));
            memset(gMenu.menuTextHistoryId, -1, sizeof(gMenu.menuTextHistoryId));
        } else {
            gMenu.menuOnOff = 0;
            gMenu.activeMenuDataPage = MAIN_MENU;
            pCurrent->currentOption = 0;
            pCurrent->previous = MENU_NOT_SET;
        }

        gMenuTable = gMenuTable_UndoBkup;
    }
}

/*
================
Menu_UpdatePage

What the buttons do with the chosen option: cross opens another page or calls the option's function, left and right change its setting
================
*/
void Menu_UpdatePage(u8 *pData)
{
    sMenuOption *pMOpt;
    sInput *pPad;
    u8 *pValStore;

    pPad = Inp_GetDevice(gController[0], 0);

    if (!pData) {
        return;
    }

    if (pPad->states > INP_BUTTON_CROSS && (pPad->state[INP_BUTTON_CROSS] & 1)) {
        pMOpt = (sMenuOption *) (pData + sizeof(sMenuDetails)) + ((sMenuDetails *) pData)->currentOption;
        if (!pMOpt) {
            return;
        }

        Snd_AddSource(gSampleID[3]);

        if (pMOpt->func == eMENU_FUNCTIONCALL) {
            if (pMOpt->val != MENU_NOT_SET) {
                Menu_ChangePage(pMOpt->val);
            } else if (pMOpt->pFunc) {
                ((funcptr) pMOpt->pFunc)();
            }
        }
    }

    // bit 0 of a button's state is set when it has just been pressed, and the bits from 8 on say how hard it is pressed
    if ((pPad->states > INP_BUTTON_RIGHT && (pPad->state[INP_BUTTON_RIGHT] >> 8))
            || (pPad->states > INP_BUTTON_LEFT && (pPad->state[INP_BUTTON_LEFT] >> 8))
            || (pPad->states > INP_BUTTON_RIGHT && (pPad->state[INP_BUTTON_RIGHT] & 1))
            || (pPad->states > INP_BUTTON_LEFT && (pPad->state[INP_BUTTON_LEFT] & 1))) {
        pMOpt = (sMenuOption *) (pData + sizeof(sMenuDetails)) + ((sMenuDetails *) pData)->currentOption;
        if (!pMOpt) {
            return;
        }

        pValStore = pMOpt->pStore;

        switch (pMOpt->func) {
        case eMENU_OPTIONTABLE:
            if (pPad->states > INP_BUTTON_RIGHT && (pPad->state[INP_BUTTON_RIGHT] & 1)) {
                (*pValStore)++;
                if (*pValStore >= pMOpt->val) {
                    *pValStore = pMOpt->val - 1;
                }
            } else if (pPad->states > INP_BUTTON_LEFT && (pPad->state[INP_BUTTON_LEFT] & 1)) {
                if (*pValStore > 0) {
                    (*pValStore)--;
                }
            }
            break;

        case eMENU_OPTIONBAR:
            if (pPad->states > INP_BUTTON_RIGHT && (pPad->state[INP_BUTTON_RIGHT] >> 8)) {
                if (Inp_IsButtonHeld(gController[0], INP_BUTTON_RIGHT)) {
                    (*pValStore)++;
                    if (*pValStore > 100) {
                        *pValStore = 100;
                    }
                }
            } else if (pPad->states > INP_BUTTON_LEFT && (pPad->state[INP_BUTTON_LEFT] >> 8)) {
                if (Inp_IsButtonHeld(gController[0], INP_BUTTON_LEFT)) {
                    if (*pValStore > 0) {
                        (*pValStore)--;
                    }
                }
            }
            break;
        }
    }
}
