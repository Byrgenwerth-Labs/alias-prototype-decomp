// menu.c -- the menus: their pages and options, the documents that the player reads, and the texts of both

#include "common.h"
#include "Core/game/maths/inc/ps2_vecmat.h"

// The numbers of the texts for Menu_DisplayHowToSelect. Our names, after the values of eHowToSelect that each is used for
#define TEXT_CANCEL 1
#define TEXT_SELECT 68
#define TEXT_SET 69
#define TEXT_CONFIRM 70
#define TEXT_DEFAULT 71
#define TEXT_BACK 72

static void Menu_FixupSelectLevel(void);
static void Menu_FixupMainMenu(void);
static void Menu_FixupAudioOptions(void);
static u16 *GetText_HistoryCheck(u32 text_id, u16 *pUniFile);
static void GetText_AddHistory(u32 text_id, u16 *pPtr, u16 *pUniFile);

sMenuTable gMenuTable;
sMenuTable gMenuTable_UndoBkup;
sMenu gMenu;

/*
================
Menu_Init

Loads the menus and the display, and gives the options what they need: their functions, and the places of the settings that they change
================
*/
void Menu_Init(void)
{
    memset(&gMenu, 0, sizeof(gMenu));
    memset(&gMenuTable, 0, sizeof(gMenuTable));

    PlatformMenu_Init();
    Hud_Init();

    Menu_FixupAudioOptions();
    Menu_FixupSelectLevel();
    Menu_FixupMainMenu();

    gMenuTable_UndoBkup = gMenuTable;

    gGameData.cinematicMode = 0;
    gGameData.cinematicTimer = 100;
}

/*
================
Menu_AcceptChangesAndExit

Keeps the settings as they are now, and goes back to the page that led here. The menu ends if there is none
================
*/
void Menu_AcceptChangesAndExit(void)
{
    sMenuDetails *pCurrent = (sMenuDetails *) gMenu.pMenuData[gMenu.activeMenuDataPage];
    s32 prev; // our name

    gMenuTable_UndoBkup = gMenuTable;

    if (pCurrent->previous != MENU_NOT_SET) {
        prev = pCurrent->previous;
        pCurrent->previous = MENU_NOT_SET;
        gMenu.activeMenuDataPage = prev;
        pCurrent->currentOption = 0;
        memset(gMenu.pMenuTextHistory, 0, sizeof(gMenu.pMenuTextHistory));
        memset(gMenu.menuTextHistoryId, -1, sizeof(gMenu.menuTextHistoryId));
    } else {
        gMenu.menuOnOff = 0;
        gMenu.activeMenuDataPage = MAIN_MENU;
        pCurrent->currentOption = -1;
        pCurrent->previous = MENU_NOT_SET;
    }
}

/*
================
Menu_ToggleDisplay

Shows the menu, or takes it away again
================
*/
void Menu_ToggleDisplay(void)
{
    gMenu.menuOnOff = 1 - gMenu.menuOnOff;
}

/*
================
Menu_Update

Once for every picture. While no menu is shown it only moves the logo that fades in at the start. Otherwise the page that led to the present one is
drawn behind it
================
*/
void Menu_Update(void)
{
    sMenuDetails *pCurrent;
    sMenuDetails *pParent;

    if (gMenu.menuOnOff == 0) {
        if (gHud.bIsFadeIn) {
            Hud_FadeInUpdate();
        }
    } else {
        pCurrent = (sMenuDetails *) gMenu.pMenuData[gMenu.activeMenuDataPage];
        if (pCurrent) {
            if (pCurrent->previous != MENU_NOT_SET) {
                pParent = (sMenuDetails *) gMenu.pMenuData[pCurrent->previous];
                Menu_DisplayGhost((u8 *) pParent, pParent->currentOption);
            }
        }

        Menu_UpdateInput();
        pParent = (sMenuDetails *) gMenu.pMenuData[gMenu.activeMenuDataPage];
        Menu_Display((u8 *) pParent);
    }
}

/*
================
Menu_IsDisplayed

Not 0 while a menu (1) or a document (2) is on the screen
================
*/
BOOL Menu_IsDisplayed(void)
{
    return gMenu.menuOnOff | (gMenu.stateShowingDocument << 1);
}

/*
================
Menu_ChangePage

Goes on to another page of the menu, which remembers the present one as the way back. A negative number does nothing
================
*/
void Menu_ChangePage(s32 newPage)
{
    sMenuDetails *pCurrent;

    if (newPage >= 0) {
        memset(gMenu.pMenuTextHistory, 0, sizeof(gMenu.pMenuTextHistory));
        memset(gMenu.menuTextHistoryId, -1, sizeof(gMenu.menuTextHistoryId));
        pCurrent = (sMenuDetails *) gMenu.pMenuData[newPage];
        pCurrent->previous = gMenu.activeMenuDataPage;
        gMenu.activeMenuDataPage = newPage;
        pCurrent->currentOption = 0;
        gMenu.fadeState = 0;
    }
}

/*
================
GetTextFromUnicodeFile

The text with the number text_id, NULL if the file doesn't have it. A file is a list of numbers and texts, each ended by a letter below 26
================
*/
u16 *GetTextFromUnicodeFile(u32 text_id, u16 *pUniFile)
{
    u8 textId[20];
    u16 wTextId[20];
    u16 *pSearch = pUniFile;
    u16 *pHistory;
    u32 lp;
    s32 found;

    if (!pSearch) {
        return NULL;
    }

    pHistory = GetText_HistoryCheck(text_id, pSearch);
    if (pHistory) {
        return pHistory;
    }

    memset(textId, 0, sizeof(textId));
    itoa(text_id, textId, 10);
    for (lp = 0; lp < strlen(textId); lp++) {
        wTextId[lp] = textId[lp];
    }
    pSearch++;

    do {
        found = TRUE;
        for (lp = 0; lp < strlen(textId); lp++) {
            if (pSearch[lp] != wTextId[lp]) {
                found = FALSE;
            }
        }
        if (found && pSearch[strlen(textId)] >= 26) {
            found = FALSE;
        }

        if (!found) {
            while (*pSearch >= 26) {
                pSearch++;
            }
            pSearch++;
        }
    } while (pSearch && !found);

    if (!found) {
        return NULL;
    }

    while (*pSearch >= 26) {
        pSearch++;
    }
    pSearch++;

    GetText_AddHistory(text_id, pSearch, pUniFile);
    return pSearch;
}

/*
================
Menu_Display

A page of the menu: its frame, its title, a line for each option with the setting that it stands for, and the buttons that can be used. The chosen
option is bright and the others are pale
================
*/
void Menu_Display(u8 *pData)
{
    sMenuOption *pMOpt = NULL;
    sMenuFn_OptionTable *pFn_ot;
    s32 lp;
    s32 lx;
    u32 yPos;
    u8 *pValStore;
    u16 *pTitleStr;
    u16 *pOptStr;
    s32 len;

    if (pData) {
        Menu_DrawFrameBk(TRUE);
        Menu_DrawFrame(((sMenuDetails *) pData)->xPos, ((sMenuDetails *) pData)->yPos, ((sMenuDetails *) pData)->ht,
                ((sMenuDetails *) pData)->wd);

        yPos = ((sMenuDetails *) pData)->yPos + 16;

        mFnt_Transparency(gMenu.fadeState / 255.0f);
        mFnt_XSpacing(8);
        mFnt_Colour(0xFF);
        pTitleStr = GetTextFromUnicodeFile(((sMenuDetails *) pData)->titleTextId, gMenu.pMenuText);
        len = mFnt_StrUnicodeLen(pTitleStr);

        mFnt_Locate(((sMenuDetails *) pData)->wd * 0.5f - len * 0.5f + ((sMenuDetails *) pData)->xPos, yPos);
        yPos += 40;
        mFnt_PutUnicodeStr(pTitleStr);
        mFnt_Colour(0xFFFFFFFF);

        for (lp = 0; lp < ((sMenuDetails *) pData)->numOptions; lp++) {
            pMOpt = (sMenuOption *) (pData + sizeof(sMenuDetails)) + lp;
            if (pMOpt) {
                pValStore = pMOpt->pStore;

                switch (pMOpt->func) {
                case eMENU_FUNCTIONCALL:
                    mFnt_Locate(((sMenuDetails *) pData)->xPos + 20, yPos - 7);
                    if (((sMenuDetails *) pData)->currentOption == lp) {
                        mFnt_Transparency(gMenu.fadeState / 255.0f);
                        Menu_DrawHighlighter(((sMenuDetails *) pData)->xPos + 3, yPos - 8, ((sMenuDetails *) pData)->wd - 7);
                    } else {
                        mFnt_Transparency(gMenu.fadeState / 255.0f * 0.5f);
                    }
                    mFnt_PutUnicodeStr(GetTextFromUnicodeFile(pMOpt->ref, gMenu.pMenuText));
                    yPos += 24;
                    break;

                case eMENU_OPTIONTABLE:
                    mFnt_Locate(((sMenuDetails *) pData)->xPos + 20, yPos - 7);
                    if (((sMenuDetails *) pData)->currentOption == lp) {
                        mFnt_Transparency(gMenu.fadeState / 255.0f);
                        Menu_DrawHighlighter(((sMenuDetails *) pData)->xPos + 3, yPos - 8, ((sMenuDetails *) pData)->wd - 7);
                    } else {
                        mFnt_Transparency(gMenu.fadeState / 255.0f * 0.5f);
                    }
                    mFnt_PutUnicodeStr(GetTextFromUnicodeFile(pMOpt->ref, gMenu.pMenuText));

                    len = 0;
                    for (lx = pMOpt->val - 1; lx >= 0; lx--) {
                        pFn_ot = (sMenuFn_OptionTable *) (pData + (u32) pMOpt->pFunc) + lx;
                        if (pFn_ot) {
                            pOptStr = GetTextFromUnicodeFile(pFn_ot->textID, gMenu.pMenuText);
                            len += mFnt_StrUnicodeLen(pOptStr);
                            mFnt_Locate(((sMenuDetails *) pData)->xPos + ((sMenuDetails *) pData)->wd - 14 - len, yPos - 7);
                            len += 8;

                            if (*(u8 *) pMOpt->pStore == lx) {
                                if (((sMenuDetails *) pData)->currentOption == lp) {
                                    mFnt_Transparency(gMenu.fadeState / 255.0f);
                                } else {
                                    mFnt_Transparency(gMenu.fadeState / 255.0f * 0.5f);
                                }
                            } else {
                                if (((sMenuDetails *) pData)->currentOption == lp) {
                                    mFnt_Transparency(gMenu.fadeState / 255.0f * 0.5f);
                                } else {
                                    mFnt_Transparency(gMenu.fadeState / 255.0f * 0.25f);
                                }
                            }
                            mFnt_PutUnicodeStr(pOptStr);
                        }
                    }
                    yPos += 24;
                    break;

                case eMENU_OPTIONBAR:
                    mFnt_Locate(((sMenuDetails *) pData)->xPos + 20, yPos - 7);
                    if (((sMenuDetails *) pData)->currentOption == lp) {
                        mFnt_Transparency(gMenu.fadeState / 255.0f);
                        Menu_DrawHighlighter(((sMenuDetails *) pData)->xPos + 3, yPos - 8, ((sMenuDetails *) pData)->wd - 7);
                        Menu_DrawBar(((sMenuDetails *) pData)->xPos + ((sMenuDetails *) pData)->wd / 2, yPos - 4,
                                ((sMenuDetails *) pData)->wd / 2 - 22, 14, 0xFFFFFFFF, *pValStore,
                                gMenu.fadeState / 255.0f);
                    } else {
                        Menu_DrawBar(((sMenuDetails *) pData)->xPos + ((sMenuDetails *) pData)->wd / 2, yPos - 4,
                                ((sMenuDetails *) pData)->wd / 2 - 22, 14, 0xFFFFFFFF, *pValStore,
                                gMenu.fadeState / 255.0f * 0.5f);
                        mFnt_Transparency(gMenu.fadeState / 255.0f * 0.5f);
                    }
                    mFnt_PutUnicodeStr(GetTextFromUnicodeFile(pMOpt->ref, gMenu.pMenuText));
                    yPos += 24;
                    break;

                case eMENU_PICTURE:
                    break;
                case eMENU_STATICTEXT:
                    break;
                case eMENU_LINEDRAW:
                    break;
                }
            }
        }

        pMOpt = (sMenuOption *) (pData + sizeof(sMenuDetails)) + ((sMenuDetails *) pData)->currentOption;
        if (pMOpt) {
            Menu_DisplayHowToSelect(pMOpt->howToSelectType, ((sMenuDetails *) pData)->xPos + 8, yPos, FALSE);
        }

        mFnt_XSpacing(2);
    }
}

/*
================
Menu_DisplayGameText

A box with a title and a text of the game, broken into lines at the ends of words. Nothing if msgID is -1
================
*/
void Menu_DisplayGameText(s32 msgID, s32 titleID)
{
    u16 *pTitleString;
    u16 *pCurrent;
    s32 len;
    s32 totalLen;
    s8 done = FALSE;
    s32 fntHt = gMenuFnt.fnt_Ht * gMenuFnt.scale_y;
    s32 moveCount;
    u16 xPos = 50;
    s32 preCalc_xpos = xPos + 18;
    s32 yLine = 0; // our name

    if (!gMenu.pInGameText) {
        return;
    }

    if (msgID == -1) {
        return;
    }

    pTitleString = GetTextFromUnicodeFile(titleID, gMenu.pInGameText);
    len = mFnt_StrUnicodeLen(pTitleString);

    Menu_DrawFrameBk(TRUE);
    Menu_DrawFrame(xPos, 229, 208, 340);

    mFnt_Transparency(gMenu.fadeState / 255.0f);
    mFnt_XSpacing(8);
    mFnt_Colour(0xFF);
    mFnt_Locate(170.0f - len * 0.5f + xPos, 245);
    mFnt_PutUnicodeStr(pTitleString);
    mFnt_Colour(0xFFFFFFFF);

    pCurrent = GetTextFromUnicodeFile(msgID, gMenu.pInGameText);

    mFnt_SetClipRect(xPos + 16, 285, 340 - 32, 208 - 112);
    mFnt_Locate(xPos + 16, 285);

    totalLen = mFnt_StrUnicodeCharCount(pCurrent);
    if (totalLen > 0) {
        do {
            if (mFnt_StrUnicodeWordLen(pCurrent) + gMenuFnt.scr_xpos < xPos + 340 - 16) {
                mFnt_PutUnicodeWord(pCurrent);
            } else {
                yLine++;
                gMenuFnt.scr_xpos = preCalc_xpos;
                mFnt_Locate(preCalc_xpos, 285 + yLine * fntHt);
                mFnt_PutUnicodeWord(pCurrent);
            }

            moveCount = mFnt_StrUnicodeWordCharCount(pCurrent);
            totalLen -= moveCount;
            if (totalLen <= 0) {
                done = TRUE;
            }
            pCurrent += moveCount;
        } while (!done);
    }

    mFnt_SetClipRect(0, 0, 0, 0);
}

/*
================
Menu_DisplayHowToSelect

The last line of a page: the buttons that work there, each with its picture and what it does. In the names of opts UD and LR stand for the buttons up
and down and left and right, SEL for choosing an option, SET for changing one
================
*/
void Menu_DisplayHowToSelect(eHowToSelect opts, s32 xPos, s32 yPos, s32 isGhost)
{
    u16 yPosFrame = yPos;
    u16 yPosText = yPosFrame + 4;
    u16 yPosSpr = yPosFrame + 8;
    u16 *pUniStr;

    if (isGhost) {
        mFnt_Transparency(0.7f);
    } else {
        mFnt_Transparency(gMenu.fadeState / 255.0f);
    }

    mFnt_Colour(0xFFFFFFFF);

    switch (opts) {
    case UDSET_LRSET_DEF_CONF_CANC:
        mFnt_Locate(128, yPosText);
        mFnt_PutUnicodeStr(GetTextFromUnicodeFile(TEXT_SET, gMenu.pMenuText));
        Menu_DrawButton(56, yPosSpr, UP_BUTTON, isGhost);
        Menu_DrawButton(72, yPosSpr, DN_BUTTON, isGhost);
        Menu_DrawButton(88, yPosSpr, L_BUTTON, isGhost);
        Menu_DrawButton(104, yPosSpr, R_BUTTON, isGhost);
        mFnt_Locate(288, yPosText);
        mFnt_PutUnicodeStr(GetTextFromUnicodeFile(TEXT_DEFAULT, gMenu.pMenuText));
        Menu_DrawButton(256, yPosFrame, B_BUTTON, isGhost);
        mFnt_Locate(424, yPosText);
        mFnt_PutUnicodeStr(GetTextFromUnicodeFile(TEXT_CONFIRM, gMenu.pMenuText));
        Menu_DrawButton(392, yPosFrame, A_BUTTON, isGhost);
        mFnt_Locate(544, yPosText);
        mFnt_PutUnicodeStr(GetTextFromUnicodeFile(TEXT_CANCEL, gMenu.pMenuText));
        Menu_DrawButton(512, yPosFrame, D_BUTTON, isGhost);
        break;

    case UDSET_LRSET_DEF_CONF_BACK:
        mFnt_Locate(128, yPosText);
        mFnt_PutUnicodeStr(GetTextFromUnicodeFile(TEXT_SET, gMenu.pMenuText));
        Menu_DrawButton(56, yPosSpr, UP_BUTTON, isGhost);
        Menu_DrawButton(72, yPosSpr, DN_BUTTON, isGhost);
        Menu_DrawButton(88, yPosSpr, L_BUTTON, isGhost);
        Menu_DrawButton(104, yPosSpr, R_BUTTON, isGhost);
        mFnt_Locate(288, yPosText);
        mFnt_PutUnicodeStr(GetTextFromUnicodeFile(TEXT_DEFAULT, gMenu.pMenuText));
        Menu_DrawButton(256, yPosFrame, B_BUTTON, isGhost);
        mFnt_Locate(424, yPosText);
        mFnt_PutUnicodeStr(GetTextFromUnicodeFile(TEXT_CONFIRM, gMenu.pMenuText));
        Menu_DrawButton(392, yPosFrame, A_BUTTON, isGhost);
        mFnt_Locate(544, yPosText);
        mFnt_PutUnicodeStr(GetTextFromUnicodeFile(TEXT_BACK, gMenu.pMenuText));
        Menu_DrawButton(512, yPosFrame, D_BUTTON, isGhost);
        break;

    case UDSET_LRSET_CONF_CANC:
        mFnt_Locate(128, yPosText);
        mFnt_PutUnicodeStr(GetTextFromUnicodeFile(TEXT_SET, gMenu.pMenuText));
        Menu_DrawButton(56, yPosSpr, UP_BUTTON, isGhost);
        Menu_DrawButton(72, yPosSpr, DN_BUTTON, isGhost);
        Menu_DrawButton(88, yPosSpr, L_BUTTON, isGhost);
        Menu_DrawButton(104, yPosSpr, R_BUTTON, isGhost);
        mFnt_Locate(424, yPosText);
        mFnt_PutUnicodeStr(GetTextFromUnicodeFile(TEXT_CONFIRM, gMenu.pMenuText));
        Menu_DrawButton(392, yPosFrame, A_BUTTON, isGhost);
        mFnt_Locate(544, yPosText);
        mFnt_PutUnicodeStr(GetTextFromUnicodeFile(TEXT_CANCEL, gMenu.pMenuText));
        Menu_DrawButton(512, yPosFrame, D_BUTTON, isGhost);
        break;

    case UDSET_LRSET_CONF_BACK:
        mFnt_Locate(128, yPosText);
        mFnt_PutUnicodeStr(GetTextFromUnicodeFile(TEXT_SET, gMenu.pMenuText));
        Menu_DrawButton(56, yPosSpr, UP_BUTTON, isGhost);
        Menu_DrawButton(72, yPosSpr, DN_BUTTON, isGhost);
        Menu_DrawButton(88, yPosSpr, L_BUTTON, isGhost);
        Menu_DrawButton(104, yPosSpr, R_BUTTON, isGhost);
        mFnt_Locate(424, yPosText);
        mFnt_PutUnicodeStr(GetTextFromUnicodeFile(TEXT_CONFIRM, gMenu.pMenuText));
        Menu_DrawButton(392, yPosFrame, A_BUTTON, isGhost);
        mFnt_Locate(544, yPosText);
        mFnt_PutUnicodeStr(GetTextFromUnicodeFile(TEXT_BACK, gMenu.pMenuText));
        Menu_DrawButton(512, yPosFrame, D_BUTTON, isGhost);
        break;

    case UDSEL_LRSEL_CONF_CANC:
        mFnt_Locate(128, yPosText);
        mFnt_PutUnicodeStr(GetTextFromUnicodeFile(TEXT_SELECT, gMenu.pMenuText));
        Menu_DrawButton(56, yPosSpr, UP_BUTTON, isGhost);
        Menu_DrawButton(72, yPosSpr, DN_BUTTON, isGhost);
        Menu_DrawButton(88, yPosSpr, L_BUTTON, isGhost);
        Menu_DrawButton(104, yPosSpr, R_BUTTON, isGhost);
        mFnt_Locate(424, yPosText);
        mFnt_PutUnicodeStr(GetTextFromUnicodeFile(TEXT_CONFIRM, gMenu.pMenuText));
        Menu_DrawButton(392, yPosFrame, A_BUTTON, isGhost);
        mFnt_Locate(544, yPosText);
        mFnt_PutUnicodeStr(GetTextFromUnicodeFile(TEXT_CANCEL, gMenu.pMenuText));
        Menu_DrawButton(512, yPosFrame, D_BUTTON, isGhost);
        break;

    case UDSEL_LRSEL_CONF_BACK:
        Menu_DrawButton(xPos, yPosSpr, UP_BUTTON, isGhost);
        xPos += 16;
        Menu_DrawButton(xPos, yPosSpr, DN_BUTTON, isGhost);
        xPos += 20;
        Menu_DrawButton(xPos, yPosSpr, L_BUTTON, isGhost);
        xPos += 20;
        Menu_DrawButton(xPos, yPosSpr, R_BUTTON, isGhost);
        xPos += 20;
        mFnt_Locate(xPos, yPosText);
        pUniStr = GetTextFromUnicodeFile(TEXT_SELECT, gMenu.pMenuText);
        xPos += mFnt_StrUnicodeWordLen(pUniStr) + 12;
        mFnt_PutUnicodeStr(pUniStr);
        Menu_DrawButton(xPos, yPosFrame, A_BUTTON, isGhost);
        xPos += 36;
        mFnt_Locate(xPos, yPosText);
        pUniStr = GetTextFromUnicodeFile(TEXT_CONFIRM, gMenu.pMenuText);
        xPos += mFnt_StrUnicodeWordLen(pUniStr) + 12;
        mFnt_PutUnicodeStr(pUniStr);
        Menu_DrawButton(xPos, yPosFrame, D_BUTTON, isGhost);
        xPos += 36;
        mFnt_Locate(xPos, yPosText);
        mFnt_PutUnicodeStr(GetTextFromUnicodeFile(TEXT_BACK, gMenu.pMenuText));
        break;

    case UDSEL_LRSET_CONF_BACK:
        Menu_DrawButton(xPos, yPosSpr, UP_BUTTON, isGhost);
        xPos += 16;
        Menu_DrawButton(xPos, yPosSpr, DN_BUTTON, isGhost);
        xPos += 20;
        mFnt_Locate(xPos, yPosText);
        pUniStr = GetTextFromUnicodeFile(TEXT_SELECT, gMenu.pMenuText);
        xPos += mFnt_StrUnicodeWordLen(pUniStr) + 12;
        mFnt_PutUnicodeStr(pUniStr);
        Menu_DrawButton(xPos, yPosSpr, L_BUTTON, isGhost);
        xPos += 20;
        Menu_DrawButton(xPos, yPosSpr, R_BUTTON, isGhost);
        xPos += 20;
        mFnt_Locate(xPos, yPosText);
        pUniStr = GetTextFromUnicodeFile(TEXT_SET, gMenu.pMenuText);
        xPos += mFnt_StrUnicodeWordLen(pUniStr) + 12;
        mFnt_PutUnicodeStr(pUniStr);
        Menu_DrawButton(xPos, yPosFrame, A_BUTTON, isGhost);
        xPos += 36;
        mFnt_Locate(xPos, yPosText);
        pUniStr = GetTextFromUnicodeFile(TEXT_CONFIRM, gMenu.pMenuText);
        xPos += mFnt_StrUnicodeWordLen(pUniStr) + 12;
        mFnt_PutUnicodeStr(pUniStr);
        Menu_DrawButton(xPos, yPosFrame, B_BUTTON, isGhost);
        xPos += 36;
        mFnt_Locate(xPos, yPosText);
        pUniStr = GetTextFromUnicodeFile(TEXT_BACK, gMenu.pMenuText);
        xPos += mFnt_StrUnicodeWordLen(pUniStr) + 12;
        mFnt_PutUnicodeStr(pUniStr);
        break;

    case UDSET_CONF_CANC:
        mFnt_Locate(128, yPosText);
        mFnt_PutUnicodeStr(GetTextFromUnicodeFile(TEXT_SET, gMenu.pMenuText));
        Menu_DrawButton(88, yPosSpr, UP_BUTTON, isGhost);
        Menu_DrawButton(104, yPosSpr, DN_BUTTON, isGhost);
        mFnt_Locate(424, yPosText);
        mFnt_PutUnicodeStr(GetTextFromUnicodeFile(TEXT_CONFIRM, gMenu.pMenuText));
        Menu_DrawButton(392, yPosFrame, A_BUTTON, isGhost);
        mFnt_Locate(544, yPosText);
        mFnt_PutUnicodeStr(GetTextFromUnicodeFile(TEXT_CANCEL, gMenu.pMenuText));
        Menu_DrawButton(512, yPosFrame, D_BUTTON, isGhost);
        break;

    case UDSET_CONF_BACK:
        mFnt_Locate(128, yPosText);
        mFnt_PutUnicodeStr(GetTextFromUnicodeFile(TEXT_SET, gMenu.pMenuText));
        Menu_DrawButton(88, yPosSpr, UP_BUTTON, isGhost);
        Menu_DrawButton(104, yPosSpr, DN_BUTTON, isGhost);
        mFnt_Locate(424, yPosText);
        mFnt_PutUnicodeStr(GetTextFromUnicodeFile(TEXT_CONFIRM, gMenu.pMenuText));
        Menu_DrawButton(392, yPosFrame, A_BUTTON, isGhost);
        mFnt_Locate(544, yPosText);
        mFnt_PutUnicodeStr(GetTextFromUnicodeFile(TEXT_BACK, gMenu.pMenuText));
        Menu_DrawButton(512, yPosFrame, D_BUTTON, isGhost);
        break;

    case LRSET_CONF_CANC:
        mFnt_Locate(128, yPosText);
        mFnt_PutUnicodeStr(GetTextFromUnicodeFile(TEXT_SET, gMenu.pMenuText));
        Menu_DrawButton(88, yPosSpr, L_BUTTON, isGhost);
        Menu_DrawButton(104, yPosSpr, R_BUTTON, isGhost);
        mFnt_Locate(424, yPosText);
        mFnt_PutUnicodeStr(GetTextFromUnicodeFile(TEXT_CONFIRM, gMenu.pMenuText));
        Menu_DrawButton(392, yPosFrame, A_BUTTON, isGhost);
        mFnt_Locate(544, yPosText);
        mFnt_PutUnicodeStr(GetTextFromUnicodeFile(TEXT_CANCEL, gMenu.pMenuText));
        Menu_DrawButton(512, yPosFrame, D_BUTTON, isGhost);
        break;

    case LRSET_CONF_BACK:
        mFnt_Locate(128, yPosText);
        mFnt_PutUnicodeStr(GetTextFromUnicodeFile(TEXT_SET, gMenu.pMenuText));
        Menu_DrawButton(88, yPosSpr, L_BUTTON, isGhost);
        Menu_DrawButton(104, yPosSpr, R_BUTTON, isGhost);
        mFnt_Locate(424, yPosText);
        mFnt_PutUnicodeStr(GetTextFromUnicodeFile(TEXT_CONFIRM, gMenu.pMenuText));
        Menu_DrawButton(392, yPosFrame, A_BUTTON, isGhost);
        mFnt_Locate(544, yPosText);
        mFnt_PutUnicodeStr(GetTextFromUnicodeFile(TEXT_BACK, gMenu.pMenuText));
        Menu_DrawButton(512, yPosFrame, D_BUTTON, isGhost);
        break;

    case UDSEL_CONF_CANC:
        mFnt_Locate(128, yPosText);
        mFnt_PutUnicodeStr(GetTextFromUnicodeFile(TEXT_SELECT, gMenu.pMenuText));
        Menu_DrawButton(88, yPosSpr, UP_BUTTON, isGhost);
        Menu_DrawButton(104, yPosSpr, DN_BUTTON, isGhost);
        mFnt_Locate(424, yPosText);
        mFnt_PutUnicodeStr(GetTextFromUnicodeFile(TEXT_CONFIRM, gMenu.pMenuText));
        Menu_DrawButton(392, yPosFrame, A_BUTTON, isGhost);
        mFnt_Locate(544, yPosText);
        mFnt_PutUnicodeStr(GetTextFromUnicodeFile(TEXT_CANCEL, gMenu.pMenuText));
        Menu_DrawButton(512, yPosFrame, D_BUTTON, isGhost);
        break;

    case UDSEL_CONF_BACK:
        mFnt_Locate(128, yPosText);
        mFnt_PutUnicodeStr(GetTextFromUnicodeFile(TEXT_SELECT, gMenu.pMenuText));
        Menu_DrawButton(88, yPosSpr, UP_BUTTON, isGhost);
        Menu_DrawButton(104, yPosSpr, DN_BUTTON, isGhost);
        mFnt_Locate(424, yPosText);
        mFnt_PutUnicodeStr(GetTextFromUnicodeFile(TEXT_CONFIRM, gMenu.pMenuText));
        Menu_DrawButton(392, yPosFrame, A_BUTTON, isGhost);
        mFnt_Locate(544, yPosText);
        mFnt_PutUnicodeStr(GetTextFromUnicodeFile(TEXT_BACK, gMenu.pMenuText));
        Menu_DrawButton(512, yPosFrame, D_BUTTON, isGhost);
        break;

    case LRSEL_CONF_CANC:
        mFnt_Locate(128, yPosText);
        mFnt_PutUnicodeStr(GetTextFromUnicodeFile(TEXT_SELECT, gMenu.pMenuText));
        Menu_DrawButton(88, yPosSpr, L_BUTTON, isGhost);
        Menu_DrawButton(104, yPosSpr, R_BUTTON, isGhost);
        mFnt_Locate(424, yPosText);
        mFnt_PutUnicodeStr(GetTextFromUnicodeFile(TEXT_CONFIRM, gMenu.pMenuText));
        Menu_DrawButton(392, yPosFrame, A_BUTTON, isGhost);
        mFnt_Locate(544, yPosText);
        mFnt_PutUnicodeStr(GetTextFromUnicodeFile(TEXT_CANCEL, gMenu.pMenuText));
        Menu_DrawButton(512, yPosFrame, D_BUTTON, isGhost);
        break;

    case LRSEL_CONF_BACK:
        mFnt_Locate(128, yPosText);
        mFnt_PutUnicodeStr(GetTextFromUnicodeFile(TEXT_SELECT, gMenu.pMenuText));
        Menu_DrawButton(88, yPosSpr, L_BUTTON, isGhost);
        Menu_DrawButton(104, yPosSpr, R_BUTTON, isGhost);
        mFnt_Locate(424, yPosText);
        mFnt_PutUnicodeStr(GetTextFromUnicodeFile(TEXT_CONFIRM, gMenu.pMenuText));
        Menu_DrawButton(392, yPosFrame, A_BUTTON, isGhost);
        mFnt_Locate(544, yPosText);
        mFnt_PutUnicodeStr(GetTextFromUnicodeFile(TEXT_BACK, gMenu.pMenuText));
        Menu_DrawButton(512, yPosFrame, D_BUTTON, isGhost);
        break;

    case LRSEL_CANC:
        mFnt_Locate(128, yPosText);
        mFnt_PutUnicodeStr(GetTextFromUnicodeFile(TEXT_SELECT, gMenu.pMenuText));
        Menu_DrawButton(88, yPosSpr, L_BUTTON, isGhost);
        Menu_DrawButton(104, yPosSpr, R_BUTTON, isGhost);
        mFnt_Locate(544, yPosText);
        mFnt_PutUnicodeStr(GetTextFromUnicodeFile(TEXT_CANCEL, gMenu.pMenuText));
        Menu_DrawButton(512, yPosFrame, D_BUTTON, isGhost);
        break;

    case LRSEL_BACK:
        mFnt_Locate(128, yPosText);
        mFnt_PutUnicodeStr(GetTextFromUnicodeFile(TEXT_SELECT, gMenu.pMenuText));
        Menu_DrawButton(88, yPosSpr, L_BUTTON, isGhost);
        Menu_DrawButton(104, yPosSpr, R_BUTTON, isGhost);
        mFnt_Locate(544, yPosText);
        mFnt_PutUnicodeStr(GetTextFromUnicodeFile(TEXT_BACK, gMenu.pMenuText));
        Menu_DrawButton(512, yPosFrame, D_BUTTON, isGhost);
        break;

    case UDSEL_CANC:
        Menu_DrawButton(xPos, yPosSpr, UP_BUTTON, isGhost);
        xPos += 16;
        Menu_DrawButton(xPos, yPosSpr, DN_BUTTON, isGhost);
        xPos += 20;
        mFnt_Locate(xPos, yPosText);
        pUniStr = GetTextFromUnicodeFile(TEXT_SELECT, gMenu.pMenuText);
        xPos += mFnt_StrUnicodeWordLen(pUniStr) + 12;
        mFnt_PutUnicodeStr(pUniStr);
        Menu_DrawButton(xPos, yPosFrame, D_BUTTON, isGhost);
        xPos += 36;
        mFnt_Locate(xPos, yPosText);
        mFnt_PutUnicodeStr(GetTextFromUnicodeFile(TEXT_CANCEL, gMenu.pMenuText));
        break;

    case UDSEL_BACK:
        Menu_DrawButton(xPos, yPosSpr, UP_BUTTON, isGhost);
        xPos += 16;
        Menu_DrawButton(104, yPosSpr, DN_BUTTON, isGhost); // BUG: 104 where xPos should stand
        xPos += 20;
        mFnt_Locate(xPos, yPosText);
        pUniStr = GetTextFromUnicodeFile(TEXT_SELECT, gMenu.pMenuText);
        xPos += mFnt_StrUnicodeWordLen(pUniStr) + 12;
        mFnt_PutUnicodeStr(pUniStr);
        Menu_DrawButton(xPos, yPosFrame, D_BUTTON, isGhost);
        xPos += 36;
        mFnt_Locate(xPos, yPosText);
        mFnt_PutUnicodeStr(GetTextFromUnicodeFile(TEXT_BACK, gMenu.pMenuText));
        break;

    case CONF_CANC:
        Menu_DrawButton(xPos, yPosFrame, A_BUTTON, isGhost);
        xPos += 36;
        mFnt_Locate(xPos, yPosText);
        pUniStr = GetTextFromUnicodeFile(TEXT_CONFIRM, gMenu.pMenuText);
        xPos += mFnt_StrUnicodeWordLen(pUniStr) + 12;
        mFnt_PutUnicodeStr(pUniStr);
        Menu_DrawButton(xPos, yPosFrame, B_BUTTON, isGhost);
        xPos += 36;
        mFnt_Locate(xPos, yPosText);
        mFnt_PutUnicodeStr(GetTextFromUnicodeFile(TEXT_CANCEL, gMenu.pMenuText));
        break;

    case CONF_BACK:
        Menu_DrawButton(xPos, yPosFrame, A_BUTTON, isGhost);
        xPos += 36;
        mFnt_Locate(xPos, yPosText);
        pUniStr = GetTextFromUnicodeFile(TEXT_CONFIRM, gMenu.pMenuText);
        xPos += mFnt_StrUnicodeWordLen(pUniStr) + 12;
        mFnt_PutUnicodeStr(pUniStr);
        Menu_DrawButton(xPos, yPosFrame, B_BUTTON, isGhost);
        xPos += 36;
        mFnt_Locate(xPos, yPosText);
        mFnt_PutUnicodeStr(GetTextFromUnicodeFile(TEXT_BACK, gMenu.pMenuText));
        break;

    case CONF:
        Menu_DrawButton(xPos, yPosFrame, A_BUTTON, isGhost);
        xPos += 36;
        mFnt_Locate(xPos, yPosText);
        mFnt_PutUnicodeStr(GetTextFromUnicodeFile(TEXT_CONFIRM, gMenu.pMenuText));
        break;

    case CANC:
        Menu_DrawButton(xPos, yPosFrame, B_BUTTON, isGhost);
        xPos += 36;
        mFnt_Locate(xPos, yPosText);
        mFnt_PutUnicodeStr(GetTextFromUnicodeFile(TEXT_CANCEL, gMenu.pMenuText));
        break;

    case BACK:
        Menu_DrawButton(xPos, yPosFrame, B_BUTTON, isGhost);
        xPos += 36;
        mFnt_Locate(xPos, yPosText);
        mFnt_PutUnicodeStr(GetTextFromUnicodeFile(TEXT_BACK, gMenu.pMenuText));
        break;
    }
}

/*
================
Menu_DisplayGhost

The page that led to the present one, drawn pale behind it. selection is the option that was chosen there
================
*/
void Menu_DisplayGhost(u8 *pData, s32 selection)
{
    sMenuOption *pMOpt;
    u32 yPos;
    u16 *pTitleStr;
    s32 lp;
    s32 len; // our name: Menu_Display has it

    if (!pData) {
        return;
    }

    Menu_DrawFrameBk(FALSE);
    Menu_DrawFrame(((sMenuDetails *) pData)->xPos, ((sMenuDetails *) pData)->yPos, ((sMenuDetails *) pData)->ht,
            ((sMenuDetails *) pData)->wd);
    yPos = ((sMenuDetails *) pData)->yPos + 16;

    mFnt_Transparency(0.7f);
    mFnt_XSpacing(8);
    mFnt_Colour(0xFF);
    pTitleStr = GetTextFromUnicodeFile(((sMenuDetails *) pData)->titleTextId, gMenu.pMenuText);
    len = mFnt_StrUnicodeLen(pTitleStr);
    mFnt_Locate(((sMenuDetails *) pData)->wd * 0.5f - len * 0.5f + ((sMenuDetails *) pData)->xPos, yPos);
    mFnt_PutUnicodeStr(pTitleStr);
    yPos += 40;
    mFnt_Colour(0xFFFFFFFF);

    for (lp = 0; lp < ((sMenuDetails *) pData)->numOptions; lp++) {
        pMOpt = (sMenuOption *) (pData + sizeof(sMenuDetails)) + lp;
        if (pMOpt) {
            if (lp == selection) {
                Menu_DrawHighlighter(((sMenuDetails *) pData)->xPos + 3, yPos - 8, ((sMenuDetails *) pData)->wd - 7);
                mFnt_Transparency(0.7f);
            } else {
                mFnt_Transparency(0.35f);
            }

            mFnt_Locate(((sMenuDetails *) pData)->xPos + 20, yPos - 7);
            mFnt_PutUnicodeStr(GetTextFromUnicodeFile(pMOpt->ref, gMenu.pMenuText));
            yPos += 24;
        }
    }

    pMOpt = (sMenuOption *) (pData + sizeof(sMenuDetails)) + ((sMenuDetails *) pData)->currentOption;
    if (pMOpt) {
        Menu_DisplayHowToSelect(pMOpt->howToSelectType, ((sMenuDetails *) pData)->xPos + 8, yPos, TRUE);
    }

    mFnt_XSpacing(2);
}

/*
================
Menu_DrawDocument

A document that the player reads: its frame, the title, the part of the text that fits, and the bar at the side. The text can be moved up and down,
faster the longer the button is held, and START closes the document
================
*/
void Menu_DrawDocument(sMenuDocument *pDoc)
{
    u32 seek = 0;
    u32 Row1 = 0;
    s32 fntHt = gMenuFnt.fnt_Ht * gMenuFnt.scale_y;
    u16 maxLines = (pDoc->ht - 48.0f) / fntHt;
    u32 yPos = 0;
    u32 len;
    s32 calc;
    s32 counter;
    u32 seek_lastwrap;
    s8 turnSliderOff = FALSE;
    s32 preCalc_xpos = pDoc->x_pos + 18;
    s32 preCalc_ypos = pDoc->y_pos + 56;

    if (pDoc->endLine < maxLines) {
        maxLines = pDoc->endLine;
        turnSliderOff = TRUE;
    }

    gMenuFnt.scr_xpos = preCalc_xpos;
    Menu_DrawFrameBk(TRUE);
    Menu_DrawFrame(pDoc->x_pos, pDoc->y_pos, pDoc->ht, pDoc->wd);
    Menu_DrawMessageArea(pDoc->x_pos + 3, pDoc->y_pos + 48, pDoc->ht - 96, pDoc->wd - 6);
    pDoc->pCurrent = &pDoc->pDocumentFile[pDoc->seek];
    mFnt_Colour(0xFF);

    if (pDoc->killDoc) {
        Menu_FadeDocument(pDoc);
        if (pDoc->killDoc >= 2) {
            mFnt_SetClipRect(0, 0, 0, 0);
            return;
        }
    }

    len = mFnt_Strlen(pDoc->title);
    mFnt_Locate(pDoc->wd * 0.5f - len * 0.5f + pDoc->x_pos + 8.0f, pDoc->y_pos + 12);
    mFnt_PutString(pDoc->title);
    gMenuFnt.scr_xpos = preCalc_xpos;

    mFnt_SetClipRect(pDoc->x_pos + 16, preCalc_ypos, pDoc->wd - 32, pDoc->ht - 112);

    if (Inp_Pressed(gController[0], INP_BUTTON_UP) && !Inp_Pressed(gController[0], INP_BUTTON_DOWN) && !turnSliderOff) {
        pDoc->fasterScrollUp += pDoc->fasterScrollUp < 254 ? 1 : 0;
        pDoc->pixShift -= pDoc->fasterScrollUp > 30 ? 2 : 1;
        pDoc->pixShift -= pDoc->fasterScrollUp > 50 ? 2 : 0;
        pDoc->pixShift -= pDoc->fasterScrollUp > 250 ? 2 : 0;

        if (pDoc->startLine > 0) {
            if (pDoc->pixShift < 0) {
                counter = 0;
                seek_lastwrap = 0;
                if (pDoc->seek > 0) {
                    pDoc->seek--;
                }
                pDoc->pCurrent = &pDoc->pDocumentFile[pDoc->seek];

                if (*pDoc->pCurrent == '\n') {
                    pDoc->seek -= 2;
                    pDoc->pCurrent = &pDoc->pDocumentFile[pDoc->seek];
                }

                while (*pDoc->pCurrent != '\n' && pDoc->seek > 0) {
                    pDoc->seek--;
                    pDoc->pCurrent = &pDoc->pDocumentFile[pDoc->seek];
                    counter++;
                }

                if (pDoc->seek > 0) {
                    pDoc->seek++;
                }
                pDoc->pCurrent = &pDoc->pDocumentFile[pDoc->seek];

                while (counter > 0) {
                    seek_lastwrap = counter;
                    calc = preCalc_xpos + mFnt_StrUnicodeWordLen(pDoc->pCurrent);
                    while (calc < pDoc->x_pos + pDoc->wd - 16) {
                        while (*pDoc->pCurrent > ' ') {
                            pDoc->seek++;
                            pDoc->pCurrent = &pDoc->pDocumentFile[pDoc->seek];
                            counter--;
                        }
                        while (*pDoc->pCurrent <= ' ') {
                            pDoc->seek++;
                            pDoc->pCurrent = &pDoc->pDocumentFile[pDoc->seek];
                            counter--;
                        }
                        calc += mFnt_StrUnicodeWordLen(pDoc->pCurrent);
                    }
                }

                pDoc->seek -= seek_lastwrap - counter;
                pDoc->pCurrent = &pDoc->pDocumentFile[pDoc->seek];
                if (pDoc->startLine > 0) {
                    pDoc->startLine--;
                    pDoc->pixShift = fntHt;
                }
            }
        } else {
            pDoc->seek = 0;
            if (pDoc->pixShift > 0) {
                pDoc->pixShift--;
            } else {
                pDoc->pixShift = 0;
            }
        }
    } else if (Inp_KeyUp(gController[0], INP_BUTTON_UP)) {
        pDoc->fasterScrollUp = 0;
    }

    do {
        mFnt_Locate(gMenuFnt.scr_xpos, preCalc_ypos + (yPos * fntHt - pDoc->pixShift));
        pDoc->pCurrent = pDoc->pDocumentFile + seek + pDoc->seek;

        len = mFnt_StrUnicodeWordLen(pDoc->pCurrent);
        if (len + gMenuFnt.scr_xpos < pDoc->x_pos + pDoc->wd - 16) {
            mFnt_PutUnicodeWord(pDoc->pCurrent);
        } else {
            yPos++;
            if (yPos >= maxLines) {
                break;
            }
            gMenuFnt.scr_xpos = preCalc_xpos;
            mFnt_Locate(preCalc_xpos, preCalc_ypos + (yPos * fntHt - pDoc->pixShift));
            mFnt_PutUnicodeWord(pDoc->pCurrent);

            if (!Row1) {
                Row1 = seek;
            }
        }

        while (*pDoc->pCurrent > ' ') {
            seek++;
            pDoc->pCurrent = pDoc->pDocumentFile + seek + pDoc->seek;
        }

        while (*pDoc->pCurrent <= ' ' && pDoc->pCurrent < &pDoc->pDocumentFile[pDoc->docLen]) {
            if (*pDoc->pCurrent == '\n') {
                yPos++;
                gMenuFnt.scr_xpos = preCalc_xpos;
                mFnt_Locate(preCalc_xpos, preCalc_ypos + (yPos * fntHt - pDoc->pixShift));
                if (!Row1) {
                    Row1 = seek + 1;
                }
            }
            seek++;
            pDoc->pCurrent = pDoc->pDocumentFile + seek + pDoc->seek;
        }

        if (pDoc->pCurrent >= &pDoc->pDocumentFile[pDoc->docLen]) {
            break;
        }
    } while (yPos < maxLines);

    if (Inp_Pressed(gController[0], INP_BUTTON_DOWN) && !Inp_Pressed(gController[0], INP_BUTTON_UP) && !turnSliderOff) {
        if (pDoc->startLine <= pDoc->endLine - maxLines + 1) {
            pDoc->fasterScrollDn += pDoc->fasterScrollDn < 254 ? 1 : 0;
            pDoc->pixShift += pDoc->fasterScrollDn > 30 ? 2 : 1;
            pDoc->pixShift += pDoc->fasterScrollDn > 50 ? 2 : 0;
            pDoc->pixShift += pDoc->fasterScrollDn > 250 ? 2 : 0;

            if (pDoc->pixShift >= fntHt) {
                pDoc->seek += Row1;
                pDoc->startLine++;
                pDoc->pixShift = 0;
            }
        }
    } else {
        pDoc->fasterScrollDn = 0;
    }

    if (!turnSliderOff) {
        Menu_DrawButton(pDoc->x_pos + pDoc->wd - 16, pDoc->y_pos + pDoc->ht - 68, SCROLL_DOWN, FALSE);
        Menu_DrawButton(pDoc->x_pos + pDoc->wd - 16, pDoc->y_pos + 54, SCROLL_UP, FALSE);
        Menu_DrawDocumentSliderMarker(pDoc->x_pos + pDoc->wd - 16, pDoc->y_pos + 66, pDoc->ht - 140, 0, pDoc->startLine, pDoc->endLine, maxLines - 2);
    }

    mFnt_Colour(0xFFFFFFFF);

    if (Inp_KeyDown(gController[0], INP_BUTTON_START)) {
        pDoc->killDoc = 1;
    }

    mFnt_SetClipRect(0, 0, 0, 0);

    mFnt_Locate(pDoc->x_pos + 16, pDoc->y_pos + pDoc->ht - 36);
    mFnt_PutString("Press START");
}

/*
================
Menu_AddDocument

Prepares a text for the player to read. title is its heading, len how many letters it has. Counts the lines that it takes in a frame wd pixels wide
================
*/
void Menu_AddDocument(sMenuDocument *pDoc, u16 *pFilePtr, s32 len, u16 x_pos, u16 y_pos, u16 wd, u16 ht, char *title)
{
    s32 calc;

    memset(pDoc, 0, sizeof(sMenuDocument));
    pDoc->pDocumentFile = pFilePtr;
    pDoc->docLen = len;
    pDoc->x_pos = x_pos;
    pDoc->y_pos = y_pos;
    pDoc->wd = wd;
    pDoc->ht = ht;

    strcpy((char *) pDoc->title, title);

    pDoc->startLine = 0;
    pDoc->endLine = 0;
    pDoc->pixShift = 0;

    pDoc->pCurrent = &pDoc->pDocumentFile[pDoc->seek];
    calc = pDoc->x_pos + 18;
    calc += mFnt_StrUnicodeWordLen(pDoc->pCurrent);

    while (pDoc->pCurrent < &pDoc->pDocumentFile[(u16) pDoc->docLen]) {
        if (calc < pDoc->x_pos + pDoc->wd - 16) {
            while (*pDoc->pCurrent > ' ') {
                pDoc->seek++;
                pDoc->pCurrent = &pDoc->pDocumentFile[pDoc->seek];
                if (pDoc->pCurrent >= &pDoc->pDocumentFile[(u16) pDoc->docLen]) {
                    break;
                }
            }

            while (*pDoc->pCurrent <= ' ') {
                if (*pDoc->pCurrent == '\n') {
                    pDoc->endLine++;
                    calc = pDoc->x_pos + 18;
                }

                pDoc->seek++;
                pDoc->pCurrent = &pDoc->pDocumentFile[pDoc->seek];
                if (pDoc->pCurrent >= &pDoc->pDocumentFile[(u16) pDoc->docLen]) {
                    break;
                }
            }
        } else {
            pDoc->endLine++;
            calc = pDoc->x_pos + 18;
        }

        calc += mFnt_StrUnicodeWordLen(pDoc->pCurrent);
    }

    pDoc->seek = 0;
    pDoc->startLine = 0;
}

/*
================
Menu_FadeDocument

Takes a document from the screen: once for every picture its letters grow paler, then the frame shrinks, until it is as small as it can be and gone
================
*/
void Menu_FadeDocument(sMenuDocument *pDoc)
{
    if (mFnt_GetTransparency() > 0.1f) {
        mFnt_Transparency(mFnt_GetTransparency() - 0.1f);
    } else {
        pDoc->killDoc = 2;
        if (pDoc->wd > 176) {
            pDoc->wd -= 48;
        } else {
            pDoc->wd = 176;
        }

        if (pDoc->ht > 212) {
            pDoc->ht -= 32;
        } else {
            pDoc->ht = 212;
        }

        if (pDoc->wd == 176 && pDoc->ht == 212) {
            pDoc->killDoc = 3;
            gMenu.stateShowingDocument = 0;
        }
    }
}

/*
================
Menu_NewGame

Starts the mission in the embassy from its beginning
================
*/
static void Menu_NewGame(void)
{
    sMenuDetails *pCurrent = (sMenuDetails *) gMenu.pMenuData[gMenu.activeMenuDataPage];

    GamePlayEmbassy_Restart();

    gMenu.menuOnOff = 0;
    gMenu.activeMenuDataPage = MAIN_MENU;
    pCurrent->currentOption = 0;
    pCurrent->previous = MENU_NOT_SET;
}

/*
================
Menu_SelectLevel1

Leaves the menu and starts the first test level
================
*/
void Menu_SelectLevel1(void)
{
    sMenuDetails *pCurrent = (sMenuDetails *) gMenu.pMenuData[gMenu.activeMenuDataPage];

    gNewGame = TRUE;
    strcpy(gWorldFilename, "test1.wld");

    gMenu.menuOnOff = 0;
    gMenu.activeMenuDataPage = MAIN_MENU;
    pCurrent->currentOption = 0;
    pCurrent->previous = MENU_NOT_SET;
}

/*
================
Menu_SelectLevel2

Leaves the menu and starts the second test level
================
*/
void Menu_SelectLevel2(void)
{
    sMenuDetails *pCurrent = (sMenuDetails *) gMenu.pMenuData[gMenu.activeMenuDataPage];

    gNewGame = TRUE;
    strcpy(gWorldFilename, "test23.wld");

    gMenu.menuOnOff = 0;
    gMenu.activeMenuDataPage = MAIN_MENU;
    pCurrent->currentOption = 0;
    pCurrent->previous = MENU_NOT_SET;
}

/*
================
Menu_SelectLevel3

Leaves the menu and starts the third test level
================
*/
void Menu_SelectLevel3(void)
{
    sMenuDetails *pCurrent = (sMenuDetails *) gMenu.pMenuData[gMenu.activeMenuDataPage];

    gNewGame = TRUE;
    strcpy(gWorldFilename, "test456.wld");

    gMenu.menuOnOff = 0;
    gMenu.activeMenuDataPage = MAIN_MENU;
    pCurrent->currentOption = 0;
    pCurrent->previous = MENU_NOT_SET;
}

/*
================
Menu_FixupSelectLevel

Gives each level of the page to choose from the function that starts it. An option is known by the number of its text
================
*/
static void Menu_FixupSelectLevel(void)
{
    sMenuDetails *pMD;
    sMenuOption *pMOpt; // our name
    s32 lp;

    pMD = (sMenuDetails *) gMenu.pMenuData[SELECT_LEVEL];

    if (pMD) {
        for (lp = 0; lp < pMD->numOptions; lp++) {
            pMOpt = (sMenuOption *) ((u8 *) pMD + sizeof(sMenuDetails) + lp * sizeof(sMenuOption));
            if (pMOpt) {
                switch (pMOpt->ref) {
                case 74:
                    pMOpt->val = -1;
                    pMOpt->pFunc = Menu_SelectLevel1;
                    break;
                case 75:
                    pMOpt->val = -1;
                    pMOpt->pFunc = Menu_SelectLevel2;
                    break;
                case 76:
                    pMOpt->val = -1;
                    pMOpt->pFunc = Menu_SelectLevel3;
                    break;
                }
            }
        }
    }
}

/*
================
Menu_FixupMainMenu

Gives the option for a new game its function
================
*/
static void Menu_FixupMainMenu(void)
{
    sMenuOption *pMOpt;
    u8 *pData;
    s32 lp;

    pData = gMenu.pMenuData[MAIN_MENU];

    if (pData) {
        for (lp = 0; lp < ((sMenuDetails *) pData)->numOptions; lp++) {
            pMOpt = (sMenuOption *) (pData + sizeof(sMenuDetails) + lp * sizeof(sMenuOption));
            if (pMOpt) {
                if (pMOpt->ref == 2) {
                    pMOpt->val = -1;
                    pMOpt->pFunc = Menu_NewGame;
                    break;
                }
            }
        }
    }
}

/*
================
Menu_FixupAudioOptions

Gives the options for the sound the places of their settings, and takes the volumes that the page starts with
================
*/
static void Menu_FixupAudioOptions(void)
{
    sMenuDetails *pMD;
    sMenuOption *pMOpt;
    s32 lp;

    pMD = (sMenuDetails *) gMenu.pMenuData[AUDIO_OPTIONS];

    if (pMD) {
        for (lp = 0; lp < pMD->numOptions; lp++) {
            pMOpt = (sMenuOption *) ((u8 *) pMD + sizeof(sMenuDetails) + lp * sizeof(sMenuOption));
            if (pMOpt) {
                switch (pMOpt->ref) {
                case 10:
                    pMOpt->pStore = &gMenuTable.audioOptions.audio;
                    break;
                case 14:
                    pMOpt->pStore = &gMenuTable.audioOptions.sfx_volume;
                    gMenuTable.audioOptions.sfx_volume = pMOpt->val;
                    break;
                case 15:
                    pMOpt->pStore = &gMenuTable.audioOptions.bgm_volume;
                    gMenuTable.audioOptions.bgm_volume = pMOpt->val;
                    break;
                case 16:
                    pMOpt->pStore = &gMenuTable.audioOptions.speech_volume;
                    gMenuTable.audioOptions.speech_volume = pMOpt->val;
                    break;
                case 17:
                    pMOpt->pStore = &gMenuTable.audioOptions.subtitles;
                    break;
                case 21:
                    pMOpt->pFunc = Menu_AcceptChangesAndExit;
                    break;
                }
            }
        }
    }
}

/*
================
GetText_HistoryCheck

The place of a text that was looked up a short time ago, NULL if it wasn't
================
*/
static u16 *GetText_HistoryCheck(u32 text_id, u16 *pUniFile)
{
    s32 lp;

    for (lp = 0; lp < 30; lp++) {
        if (gMenu.menuTextHistoryId[lp] == text_id && gMenu.pFileSource[lp] == pUniFile) {
            return gMenu.pMenuTextHistory[lp];
        }
    }

    return NULL;
}

/*
================
GetText_AddHistory

Remembers where a text stands, so that it need not be searched for again. Nothing once all 30 places are taken
================
*/
static void GetText_AddHistory(u32 text_id, u16 *pPtr, u16 *pUniFile)
{
    s32 lp;

    for (lp = 0; lp < 30; lp++) {
        if (gMenu.menuTextHistoryId[lp] == -1) {
            gMenu.menuTextHistoryId[lp] = text_id;
            gMenu.pMenuTextHistory[lp] = pPtr;
            gMenu.pFileSource[lp] = pUniFile;
            return;
        }
    }
}
