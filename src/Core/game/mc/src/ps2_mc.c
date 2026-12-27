// ps2_mc.c -- the memory cards. Sony's functions only start something; Mc_Update asks once a frame how far it is and goes on with the next step.
// The names of the saved game show that the file was taken over from Crazy Taxi

#include "common.h"

#define MC_SAVE_SIZE 9745
#define MC_WAIT_FRAMES 3                // how long a state is only shown before its work begins
#define MC_CHECK_FRAMES 50              // how often the cards are looked at
#define MC_TITLE_LINE_BREAK 22          // where the title in the browser goes on in the second line

// The steps of Mc_WriteFile and Mc_FileErase, in sCardOps::subState. Our names. The caller sets the first one of each
#define MC_STEP_OPEN 0
#define MC_STEP_OPENING 1
#define MC_STEP_WRITE 2
#define MC_STEP_WRITING 3
#define MC_STEP_CLOSE 4
#define MC_STEP_CLOSING 5
#define MC_STEP_EXISTS 6                // nothing asks for this one
#define MC_STEP_ERASE 8
#define MC_STEP_ERASING 9
#define MC_STEP_DONE 14

char gCrazyTaxiProductId[20] = "BASLUS-20202CZYTAXI";
char gCrazyTaxiGameSaveName[22] = "Crazy Taxi Saved Game";
char *gpIconName1[3] = { "slime1.ico", "slime2.ico", "slime3.ico" };
u32 gIconSize1[3] = { 118016, 118016, 118016 };
sceVu0IVECTOR gColor1[4] = {
    { 240, 124, 31 },
    { 241, 205, 31 },
    { 240, 124, 31 },
    { 241, 205, 31 }
};
sceVu0FVECTOR gLightDir1[3] = { { 0.0f } };
sceVu0FVECTOR gLightCol1[3] = { { 0.0f } };
u32 gTrans1 = 96;
sceVu0FVECTOR gAmbient1 = { 0.65f, 0.65f, 0.65f };
sCardClass gCardVar;
sCardOps gCardOps;
void *gpCTGamebackup;
void *gpIcon;
s32 gLoopCount;

/*
================
Mc_Init

Needs 0x80000 bytes for the icons of the saved game
================
*/
void Mc_Init(void)
{
    sCardOps *pCardOps = &gCardOps;

    gLoopCount = 0;

    gCardVar.cardSelected = CARD_1;

    sceMcInit();

    pCardOps->cardMode = CARD_MODE_AUTOLOAD_GAME;
    pCardOps->cardSelected = CARD_1;

    pCardOps->card1Status = CARD_NOT_PRESENT;
    pCardOps->cardStatus = CARD_NOT_PRESENT;
    pCardOps->card2Status = CARD_NOT_PRESENT;
    pCardOps->status = STATE_FIRST_TIME;

    pCardOps->checkingCards = FALSE;
    pCardOps->card1Checked = FALSE;
    pCardOps->card2Checked = FALSE;

    gpCTGamebackup = Mem_Malloc(9648, "CT - Save game backup");
    gpIcon = Mem_Malloc(0x80000, "Icon Mem");

    Mc_CardMarkAllRefreshNeeded();
}

/*
================
Mc_Term
================
*/
void Mc_Term(void)
{
    Mem_Free(gpCTGamebackup);
}

/*
================
Mc_Update

Goes one step on with what Mc_CardSetOps has ordered. In STATE_WAITING, when nothing is ordered, it watches which cards are there. Call it once
a frame; it always returns 0
================
*/
s32 Mc_Update(void)
{
    sCardOps *pCardOps = &gCardOps;
    sCardClass *pCardVar = &gCardVar;

    gLoopCount++;

    switch (pCardOps->status) {
    case STATE_FIRST_TIME:
        pCardOps->status = STATE_INITIALISING;
        break;

    case STATE_INITIALISING:
        pCardOps->status = STATE_CHECKING;
        pCardOps->waitCount = MC_WAIT_FRAMES;
        break;

    case STATE_CHECKING:
        pCardOps->waitCount--;
        if (pCardOps->waitCount == 0) {
            Mc_CardWaitASyncFuncTerm();

            pCardOps->card1Status = Mc_CardGetStatus(CARD_1);
            pCardOps->card2Status = Mc_CardGetStatus(CARD_2);

            // stay with the card that was chosen, or take the other one if only that is there
            if (pCardOps->cardSelected != CARD_NONE) {
                if (pCardOps->cardSelected == CARD_1) {
                    if (pCardOps->card1Status == CARD_NOT_PRESENT || pCardOps->card1Status == CARD_LIBRARY_BUG) {
                        if (pCardOps->card2Status != CARD_NOT_PRESENT && pCardOps->card2Status != CARD_LIBRARY_BUG) {
                            pCardOps->cardSelected = CARD_2;
                        }
                    }
                } else if (pCardOps->cardSelected == CARD_2) {
                    if (pCardOps->card2Status == CARD_NOT_PRESENT || pCardOps->card2Status == CARD_LIBRARY_BUG) {
                        if (pCardOps->card1Status != CARD_NOT_PRESENT && pCardOps->card1Status != CARD_LIBRARY_BUG) {
                            pCardOps->cardSelected = CARD_1;
                        }
                    }
                }
            } else {
                if (pCardOps->card1Status != CARD_NOT_PRESENT && pCardOps->card1Status != CARD_LIBRARY_BUG) {
                    pCardOps->cardSelected = CARD_1;
                } else if (pCardOps->card2Status != CARD_NOT_PRESENT && pCardOps->card2Status != CARD_LIBRARY_BUG) {
                    pCardOps->cardSelected = CARD_1;    // BUG: it is card 2 that is there
                }
            }

            pCardOps->status = STATE_WAITING;

            pCardOps->card1PrevStatus = CARD_NOT_PRESENT;
            pCardOps->card2PrevStatus = CARD_NOT_PRESENT;

            pCardOps->checkingCards = FALSE;
            pCardOps->card1Checked = FALSE;
            pCardOps->card2Checked = FALSE;
        }
        break;

    case STATE_PRE_WAITING:
        Mc_CardWaitASyncFuncTerm();

        pCardOps->checkingCards = FALSE;
        pCardOps->card1Checked = FALSE;
        pCardOps->card2Checked = FALSE;

        pCardOps->status = STATE_WAITING;
        break;

    case STATE_WAITING: {
        eCardStatus card1Status;
        eCardStatus card2Status;

        card1Status = pCardOps->card1Status;
        card2Status = pCardOps->card2Status;

        // look at the two cards in turn
        if (!pCardOps->checkingCards) {
            if (gLoopCount >= MC_CHECK_FRAMES) {
                gLoopCount = 0;

                if (!pCardOps->card1Checked) {
                    if (Mc_CardCheckStatusASync(CARD_1)) {
                        pCardOps->checkingCards = TRUE;
                    }
                } else {
                    if (Mc_CardCheckStatusASync(CARD_2)) {
                        pCardOps->checkingCards = TRUE;
                    }
                }
            }
        } else {
            if (!pCardOps->card1Checked) {
                if (Mc_CardGetStatusASync(CARD_1, &card1Status)) {
                    pCardOps->checkingCards = FALSE;
                    pCardOps->card2Checked = FALSE;
                    pCardOps->card1Checked = TRUE;
                }
            } else {
                if (Mc_CardGetStatusASync(CARD_2, &card2Status)) {
                    pCardOps->checkingCards = FALSE;
                    pCardOps->card1Checked = FALSE;
                    pCardOps->card2Checked = TRUE;
                }
            }
        }

        if (card1Status == CARD_NEW_CARD || card2Status == CARD_NEW_CARD) {
            pCardOps->status = STATE_INITIALISING;
            break;
        }

        if (pCardOps->cardSelected == CARD_NONE) {
            if (pCardOps->card1Status != card1Status || pCardOps->card2Status != card2Status) {
                pCardOps->status = STATE_INITIALISING;
            }
        } else {
            pCardOps->card1Status = card1Status;
            pCardOps->card2Status = card2Status;

            if (pCardOps->cardSelected == CARD_1) {
                if (pCardOps->card1Status == CARD_NOT_PRESENT || pCardOps->card1Status == CARD_LIBRARY_BUG) {
                    if (pCardOps->card2Status != CARD_NOT_PRESENT && pCardOps->card2Status != CARD_LIBRARY_BUG) {
                        pCardOps->cardSelected = CARD_2;
                    } else {
                        pCardOps->status = STATE_INITIALISING;
                        pCardOps->cardSelected = CARD_NONE;
                    }
                }
            } else {
                if (pCardOps->card2Status == CARD_NOT_PRESENT || pCardOps->card2Status == CARD_LIBRARY_BUG) {
                    if (pCardOps->card1Status != CARD_NOT_PRESENT && pCardOps->card1Status != CARD_LIBRARY_BUG) {
                        pCardOps->cardSelected = CARD_1;
                    } else {
                        pCardOps->status = STATE_INITIALISING;
                        pCardOps->cardSelected = CARD_NONE;
                    }
                }
            }
        }

        pCardOps->card1PrevStatus = pCardOps->card1Status;
        pCardOps->card2PrevStatus = pCardOps->card2Status;
        break;
    }

    case STATE_GET_CARDDIRECTORY:
        pCardOps->waitCount--;
        if (pCardOps->waitCount == 0) {
            Mc_CardWaitASyncFuncTerm();

            Mc_CardChangeDirectory(pCardOps->cardSelected, "/", NULL);

            Mc_CardGetDirectory(pCardOps->cardSelected, gCrazyTaxiProductId, 18, pCardVar->cardDirectory[pCardOps->cardSelected].dirTable);

            pCardOps->cardStatus = Mc_CardGetStatus(pCardOps->cardSelected);

            if (pCardOps->cardStatus != CARD_OKAY && pCardOps->cardStatus != CARD_UNFORMATTED) {
                pCardOps->status = STATE_INITIALISING;
            } else {
                pCardOps->status = STATE_WAITING;
            }

            pCardOps->cardPrevStatus = CARD_OKAY;

            pCardVar->cardDirectory[pCardOps->cardSelected].bRefreshNeeded = FALSE;
        }
        break;

    case STATE_CONFIRMING_FORMAT:
        if (pCardOps->cardStatus != CARD_OKAY && pCardOps->cardStatus != CARD_UNFORMATTED) {
            pCardOps->status = STATE_INITIALISING;
        } else {
            pCardOps->status = STATE_WAITING;
        }
        break;

    case STATE_FORMATTING:
        pCardOps->waitCount--;
        if (pCardOps->waitCount == 0) {
            pCardOps->status = STATE_DO_FORMATTING;
        }
        break;

    case STATE_DO_FORMATTING:
        Mc_CardWaitASyncFuncTerm();

        if (Mc_CardFormatASync(pCardOps->cardSelected)) {
            pCardOps->status = STATE_AWAIT_FORMATTING_END;
        } else {
            pCardOps->status = STATE_FORMAT_FAILED;
        }
        break;

    case STATE_AWAIT_FORMATTING_END: {
        s32 result;

        if (Mc_CardWaitASyncFuncResult(&result)) {
            if (result == TRUE) {
                pCardOps->cardStatus = Mc_CardGetStatus(pCardOps->cardSelected);

                if (pCardOps->cardMode == CARD_MODE_GAMESAVE) {
                    pCardOps->gameSaveLoaded = FALSE;
                    pCardVar->cardDirectory[pCardOps->cardSelected].bRefreshNeeded = FALSE;

                    pCardOps->status = STATE_WAITING;
                    pCardOps->waitCount = MC_WAIT_FRAMES;
                } else {
                    pCardOps->status = STATE_CONFIRMING_FORMAT;
                }
            } else {
                pCardOps->status = STATE_FORMAT_FAILED;
            }
        }
        break;
    }

    case STATE_GAME_LOADING:
        pCardOps->waitCount--;
        if (pCardOps->waitCount == 0) {
            pCardOps->status = STATE_DO_GAME_LOADING;
        }
        break;

    case STATE_DO_GAME_LOADING: {
        char fileName[256];

        Mc_CardWaitASyncFuncTerm();

        strcpy(fileName, "/");
        strcat(fileName, gCrazyTaxiProductId);
        strcat(fileName, "/");
        strcat(fileName, gCrazyTaxiProductId);

        if (!Mc_CardReadData(pCardOps->cardSelected, fileName, MC_SAVE_SIZE, pCardOps->pSaveBuffer)) {
            pCardOps->status = STATE_LOAD_FAILED;
        } else {
            pCardOps->status = STATE_LOAD_SUCCESSFUL;
        }
        break;
    }

    case STATE_SAVE_SUCCESSFUL:
        pCardOps->status = STATE_PRE_WAITING;
        pCardVar->cardDirectory[CARD_1].bRefreshNeeded = TRUE;
        pCardVar->cardDirectory[CARD_2].bRefreshNeeded = TRUE;
        Mc_UnloadIconRes();
        break;

    case STATE_SAVE_FAILED:
        pCardOps->status = STATE_SAVE_FAILED_MSG;
        Mc_UnloadIconRes();
        break;

    case STATE_FORMAT_FAILED:
    case STATE_SAVE_FAILED_MSG:
    case STATE_LOAD_FAILED:
    case STATE_LOAD_SUCCESSFUL:
    case STATE_ERASE_SUCCESSFUL:
    case STATE_ERASE_FAILED:
        pCardOps->status = STATE_PRE_WAITING;
        break;

    case STATE_GAME_ERASE:
        pCardOps->waitCount--;
        if (pCardOps->waitCount == 0) {
            pCardOps->status = STATE_DO_GAME_ERASE;
        }
        break;

    case STATE_DO_GAME_ERASE: {
        s32 result;
        char gameDir[256];

        strcpy(gameDir, "/");
        strcat(gameDir, gCrazyTaxiProductId);
        strcat(gameDir, "/");
        strcat(gameDir, gCrazyTaxiProductId);    // BUG: the name isn't used

        Mc_CardWaitASyncFuncTerm();

        if (Mc_FileErase(pCardOps->cardSelected, gCrazyTaxiProductId, &result)) {
            if (result == TRUE) {
                pCardOps->status = STATE_ERASE_SUCCESSFUL;
            } else {
                pCardOps->status = STATE_ERASE_FAILED;
            }
        }
        break;
    }

    case STATE_GAME_LOAD_Q:
        if (pCardOps->cardStatus != CARD_OKAY && pCardOps->cardPrevStatus != CARD_OKAY) {
            pCardOps->status = STATE_INITIALISING;
        } else {
            pCardOps->cardPrevStatus = pCardOps->cardStatus;
        }
        break;

    case STATE_GAME_SAVE_Q:
        if (pCardOps->cardStatus != CARD_OKAY && pCardOps->cardPrevStatus != CARD_OKAY) {
            pCardOps->status = STATE_INITIALISING;
        } else {
            pCardOps->cardPrevStatus = pCardOps->cardStatus;
        }
        break;

    case STATE_GAME_SAVING:
        pCardOps->waitCount--;
        if (pCardOps->waitCount == 0) {
            pCardOps->status = STATE_DO_GAME_SAVING;
        }
        break;

    case STATE_DO_GAME_SAVING: {
        char dirFolder[64];

        if (!Mc_LoadIconRes()) {
            pCardOps->status = STATE_SAVE_FAILED;
            break;
        }

        Mc_CardWaitASyncFuncTerm();

        strcpy(dirFolder, "/");
        strcat(dirFolder, gCrazyTaxiProductId);

        Mc_CardChangeDirectoryASync(pCardOps->cardSelected, dirFolder, NULL);

        if (pCardOps->gameSaveLoaded == TRUE) {
            pCardOps->status = STATE_DO_GAME_SAVING_PATH1_A;
        } else {
            pCardOps->status = STATE_DO_GAME_SAVING_PATH2_A;
        }
        break;
    }

    // Path 1: the saved game is there already, so only its data is written anew
    case STATE_DO_GAME_SAVING_PATH1_A: {
        s32 result;

        if (Mc_CardWaitASyncFuncResult(&result)) {
            if (result == TRUE) {
                pCardOps->status = STATE_DO_GAME_SAVING_PATH1_B;
                pCardOps->subState = MC_STEP_ERASE;
            } else {
                pCardOps->status = STATE_SAVE_FAILED;
            }
        }
        break;
    }

    case STATE_DO_GAME_SAVING_PATH1_B: {
        s32 result;

        if (Mc_FileErase(pCardOps->cardSelected, gCrazyTaxiProductId, &result)) {
            if (result == TRUE) {
                pCardOps->status = STATE_DO_GAME_SAVING_PATH1_C;
                pCardOps->subState = MC_STEP_OPEN;
            } else {
                pCardOps->status = STATE_SAVE_FAILED;
            }
        }
        break;
    }

    case STATE_DO_GAME_SAVING_PATH1_C: {
        s32 result;

        if (Mc_WriteFile(pCardOps->cardSelected, gCrazyTaxiProductId, MC_SAVE_SIZE, pCardOps->pSaveBuffer, &result)) {
            if (result == TRUE) {
                pCardOps->status = STATE_SAVE_SUCCESSFUL;
            } else {
                pCardOps->status = STATE_SAVE_FAILED;
            }
        }
        break;
    }

    // Path 2: a new saved game: its folder, the description for the browser, three icons, and then the data
    case STATE_DO_GAME_SAVING_PATH2_A: {
        char directoryName[64];
        s32 result;

        if (Mc_CardWaitASyncFuncResult(&result)) {
            if (result == FALSE) {
                strcpy(directoryName, "/");
                strcat(directoryName, gCrazyTaxiProductId);

                if (Mc_CardCreateDirectoryASync(pCardOps->cardSelected, directoryName)) {
                    pCardOps->status = STATE_DO_GAME_SAVING_PATH2_B;
                } else {
                    pCardOps->status = STATE_SAVE_FAILED;
                }
            } else {
                pCardOps->status = STATE_DO_GAME_SAVING_PATH3_A;
                pCardOps->subState = MC_STEP_EXISTS;
            }
        }
        break;
    }

    case STATE_DO_GAME_SAVING_PATH2_B: {
        char directoryName[64];
        s32 result;

        if (Mc_CardWaitASyncFuncResult(&result)) {
            if (result == FALSE) {
                pCardOps->status = STATE_SAVE_FAILED;
            } else {
                strcpy(directoryName, "/");
                strcat(directoryName, gCrazyTaxiProductId);

                if (Mc_CardChangeDirectoryASync(pCardOps->cardSelected, directoryName, NULL)) {
                    pCardOps->status = STATE_DO_GAME_SAVING_PATH2_C;
                } else {
                    pCardOps->status = STATE_SAVE_FAILED;
                }
            }
        }
        break;
    }

    case STATE_DO_GAME_SAVING_PATH2_C: {
        s32 result;

        if (Mc_CardWaitASyncFuncResult(&result)) {
            if (result == FALSE) {
                pCardOps->status = STATE_SAVE_FAILED;
            } else {
                Mc_CardCreateIconHeader(&pCardVar->icon, gColor1, gLightDir1, gLightCol1, &gAmbient1, gCrazyTaxiGameSaveName, gpIconName1, gTrans1,
                        MC_TITLE_LINE_BREAK);
                pCardOps->status = STATE_DO_GAME_SAVING_PATH2_D;
                pCardOps->subState = MC_STEP_OPEN;
            }
        }
        break;
    }

    case STATE_DO_GAME_SAVING_PATH2_D: {
        s32 result;

        if (Mc_WriteFile(pCardOps->cardSelected, "icon.sys", sizeof(sceMcIconSys), (u8 *) &pCardVar->icon, &result)) {
            if (result == FALSE) {
                pCardOps->status = STATE_SAVE_FAILED;
            } else {
                pCardOps->status = STATE_DO_GAME_SAVING_PATH2_E;
                pCardOps->subState = MC_STEP_OPEN;
            }
        }
        break;
    }

    case STATE_DO_GAME_SAVING_PATH2_E: {
        s32 result;

        if (Mc_WriteFile(pCardOps->cardSelected, gpIconName1[0], gIconSize1[0], pCardOps->loadSaveData.pGameSaveIcon[0], &result)) {
            if (result == FALSE) {
                pCardOps->status = STATE_SAVE_FAILED;
            } else {
                pCardOps->status = STATE_DO_GAME_SAVING_PATH2_F;
                pCardOps->subState = MC_STEP_OPEN;
            }
        }
        break;
    }

    case STATE_DO_GAME_SAVING_PATH2_F: {
        s32 result;

        if (Mc_WriteFile(pCardOps->cardSelected, gpIconName1[1], gIconSize1[1], pCardOps->loadSaveData.pGameSaveIcon[1], &result)) {
            if (result == FALSE) {
                pCardOps->status = STATE_SAVE_FAILED;
            } else {
                pCardOps->status = STATE_DO_GAME_SAVING_PATH2_G;
                pCardOps->subState = MC_STEP_OPEN;
            }
        }
        break;
    }

    case STATE_DO_GAME_SAVING_PATH2_G: {
        s32 result;

        if (Mc_WriteFile(pCardOps->cardSelected, gpIconName1[2], gIconSize1[2], pCardOps->loadSaveData.pGameSaveIcon[2], &result)) {
            if (result == FALSE) {
                pCardOps->status = STATE_SAVE_FAILED;
            } else {
                pCardOps->status = STATE_DO_GAME_SAVING_PATH1_C;
                pCardOps->subState = MC_STEP_OPEN;
            }
        }
        break;
    }

    // Path 3: the folder is there, but its content isn't known: delete what there is of it and go on with path 2
    case STATE_DO_GAME_SAVING_PATH3_A:
        if (Mc_CardFileExists(pCardOps->cardSelected, "icon.sys")) {
            pCardOps->status = STATE_DO_GAME_SAVING_PATH3_B;
            pCardOps->subState = MC_STEP_ERASE;
        } else {
            pCardOps->status = STATE_DO_GAME_SAVING_PATH3_C;
            pCardOps->subState = MC_STEP_EXISTS;
        }
        break;

    case STATE_DO_GAME_SAVING_PATH3_B: {
        s32 result;

        if (Mc_FileErase(pCardOps->cardSelected, "icon.sys", &result)) {
            if (result == TRUE) {
                pCardOps->status = STATE_DO_GAME_SAVING_PATH3_C;
                pCardOps->subState = MC_STEP_EXISTS;
            } else {
                pCardOps->status = STATE_SAVE_FAILED;
            }
        }
        break;
    }

    case STATE_DO_GAME_SAVING_PATH3_C:
        if (Mc_CardFileExists(pCardOps->cardSelected, gpIconName1[0])) {
            pCardOps->status = STATE_DO_GAME_SAVING_PATH3_D;
            pCardOps->subState = MC_STEP_ERASE;
        } else {
            pCardOps->status = STATE_DO_GAME_SAVING_PATH3_E;
            pCardOps->subState = MC_STEP_EXISTS;
        }
        break;

    case STATE_DO_GAME_SAVING_PATH3_D: {
        s32 result;

        if (Mc_FileErase(pCardOps->cardSelected, gpIconName1[0], &result)) {
            if (result == TRUE) {
                pCardOps->status = STATE_DO_GAME_SAVING_PATH3_E;
                pCardOps->subState = MC_STEP_EXISTS;
            } else {
                pCardOps->status = STATE_SAVE_FAILED;
            }
        }
        break;
    }

    case STATE_DO_GAME_SAVING_PATH3_E:
        if (Mc_CardFileExists(pCardOps->cardSelected, gpIconName1[1])) {
            pCardOps->status = STATE_DO_GAME_SAVING_PATH3_F;
            pCardOps->subState = MC_STEP_ERASE;
        } else {
            pCardOps->status = STATE_DO_GAME_SAVING_PATH3_G;
            pCardOps->subState = MC_STEP_EXISTS;
        }
        break;

    case STATE_DO_GAME_SAVING_PATH3_F: {
        s32 result;

        if (Mc_FileErase(pCardOps->cardSelected, gpIconName1[1], &result)) {
            if (result == TRUE) {
                pCardOps->status = STATE_DO_GAME_SAVING_PATH3_G;
                pCardOps->subState = MC_STEP_EXISTS;
            } else {
                pCardOps->status = STATE_SAVE_FAILED;
            }
        }
        break;
    }

    case STATE_DO_GAME_SAVING_PATH3_G:
        if (Mc_CardFileExists(pCardOps->cardSelected, gpIconName1[2])) {
            pCardOps->status = STATE_DO_GAME_SAVING_PATH3_H;
            pCardOps->subState = MC_STEP_ERASE;
        } else {
            pCardOps->status = STATE_DO_GAME_SAVING_PATH3_I;
            pCardOps->subState = MC_STEP_EXISTS;
        }
        break;

    case STATE_DO_GAME_SAVING_PATH3_H: {
        s32 result;

        if (Mc_FileErase(pCardOps->cardSelected, gpIconName1[2], &result)) {
            if (result == TRUE) {
                pCardOps->status = STATE_DO_GAME_SAVING_PATH3_I;
                pCardOps->subState = MC_STEP_EXISTS;
            } else {
                pCardOps->status = STATE_SAVE_FAILED;
            }
        }
        break;
    }

    case STATE_DO_GAME_SAVING_PATH3_I:
        if (Mc_CardFileExists(pCardOps->cardSelected, gCrazyTaxiProductId)) {
            pCardOps->status = STATE_DO_GAME_SAVING_PATH3_J;
            pCardOps->subState = MC_STEP_ERASE;
        } else {
            pCardOps->status = STATE_DO_GAME_SAVING_PATH3_K;
        }
        break;

    case STATE_DO_GAME_SAVING_PATH3_J: {
        s32 result;

        if (Mc_FileErase(pCardOps->cardSelected, gCrazyTaxiProductId, &result)) {
            if (result == TRUE) {
                pCardOps->status = STATE_DO_GAME_SAVING_PATH3_K;
            } else {
                pCardOps->status = STATE_SAVE_FAILED;
            }
        }
        break;
    }

    case STATE_DO_GAME_SAVING_PATH3_K:
        Mc_CardCreateIconHeader(&pCardVar->icon, gColor1, gLightDir1, gLightCol1, &gAmbient1, gCrazyTaxiGameSaveName, gpIconName1, gTrans1,
                MC_TITLE_LINE_BREAK);
        pCardOps->status = STATE_DO_GAME_SAVING_PATH2_D;
        pCardOps->subState = MC_STEP_OPEN;
        break;

    case STATE_SHOW_ERROR:
        if (pCardOps->waitCount) {
            pCardOps->waitCount--;
        }
        break;
    }

    return 0;
}

/*
================
Mc_CardSetOps

Orders the next operation. Returns FALSE while another one is under way
================
*/
s32 Mc_CardSetOps(eOperationStatus opStatus)
{
    if (gCardOps.status != STATE_WAITING) {
        return FALSE;
    }

    gCardOps.status = opStatus;
    gCardOps.waitCount = MC_WAIT_FRAMES;

    return TRUE;
}

/*
================
Mc_CardGetOps
================
*/
eOperationStatus Mc_CardGetOps(void)
{
    return gCardOps.status;
}

/*
================
Mc_CardGetStatus

Looks at a card and waits for the answer. Only a PlayStation 2 card counts as present
================
*/
eCardStatus Mc_CardGetStatus(eCard card)
{
    sCardClass *pCardVar = &gCardVar;
    s32 type;
    s32 free;
    s32 formatted;
    s32 result;

    if (sceMcGetInfo(card, 0, &type, &free, &formatted) != 0) {
        return CARD_LIBRARY_BUG;
    }

    sceMcSync(0, NULL, &result);

    switch (result) {
    case sceMcResSucceed:
        break;

    case sceMcResChangedCard:
        pCardVar->cardDirectory[card].bRefreshNeeded = TRUE;
        break;

    case sceMcResNoFormat:
        pCardVar->cardDirectory[card].bRefreshNeeded = TRUE;
        break;

    default:
        pCardVar->cardDirectory[card].status = CARD_NOT_PRESENT;
        return CARD_NOT_PRESENT;
    }

    switch (type) {
    case sceMcTypePS2:
        if (formatted) {
            pCardVar->cardDirectory[card].status = CARD_OKAY;
        } else {
            pCardVar->cardDirectory[card].status = CARD_UNFORMATTED;
        }
        pCardVar->cardDirectory[card].freeClusters = free;
        break;

    case sceMcTypePS1:
        pCardVar->cardDirectory[card].status = CARD_NOT_PRESENT;
        break;

    case sceMcTypePDA:
        pCardVar->cardDirectory[card].status = CARD_NOT_PRESENT;
        break;

    default:
        pCardVar->cardDirectory[card].status = CARD_NOT_PRESENT;
        break;
    }

    return pCardVar->cardDirectory[card].status;
}

/*
================
Mc_CardCheckFreeSpace

Whether a new saved game still fits on the card
================
*/
s32 Mc_CardCheckFreeSpace(eCard card)
{
    s32 sizeNeeded;

    sizeNeeded = 370961;

    return gCardVar.cardDirectory[card].freeClusters * 1024 > sizeNeeded;
}

/*
================
Mc_CardCheckStatusASync

Begins to look at a card. Mc_CardGetStatusASync tells what came out
================
*/
s32 Mc_CardCheckStatusASync(eCard card)
{
    sCardClass *pCardVar = &gCardVar;

    return sceMcGetInfo(card, 0, &pCardVar->type, &pCardVar->free, &pCardVar->formatted) == 0;
}

/*
================
Mc_CardGetStatusASync

Returns FALSE while the answer isn't there yet
================
*/
s32 Mc_CardGetStatusASync(eCard card, eCardStatus *pCardStatus)
{
    sCardClass *pCardVar = &gCardVar;
    s32 result;

    if (sceMcSync(1, NULL, &result) == sceMcExecRun) {
        return FALSE;
    }

    switch (result) {
    case sceMcResSucceed:
        break;

    case sceMcResChangedCard:
        pCardVar->cardDirectory[card].bRefreshNeeded = TRUE;
        break;

    case sceMcResNoFormat:
        pCardVar->cardDirectory[card].bRefreshNeeded = TRUE;
        break;

    default:
        pCardVar->cardDirectory[card].status = CARD_NOT_PRESENT;
        *pCardStatus = CARD_NOT_PRESENT;
        return TRUE;
    }

    switch (pCardVar->type) {
    case sceMcTypePS2:
        if (pCardVar->formatted) {
            pCardVar->cardDirectory[card].status = CARD_OKAY;
        } else {
            pCardVar->cardDirectory[card].status = CARD_UNFORMATTED;
        }
        pCardVar->cardDirectory[card].freeClusters = pCardVar->free;
        break;

    case sceMcTypePS1:
        pCardVar->cardDirectory[card].status = CARD_NOT_PRESENT;
        break;

    case sceMcTypePDA:
        pCardVar->cardDirectory[card].status = CARD_NOT_PRESENT;
        break;

    default:
        pCardVar->cardDirectory[card].status = CARD_NOT_PRESENT;
        break;
    }

    *pCardStatus = pCardVar->cardDirectory[card].status;

    return TRUE;
}

/*
================
Mc_CardWaitASyncFuncTerm

Waits until nothing is under way
================
*/
void Mc_CardWaitASyncFuncTerm(void)
{
    s32 result;

    sceMcSync(0, NULL, &result);
}

/*
================
Mc_CardWaitASyncFuncResult

Returns FALSE while the last function is still at work. After that `pResult` tells whether it has succeeded
================
*/
s32 Mc_CardWaitASyncFuncResult(s32 *pResult)
{
    s32 result1;

    if (sceMcSync(1, NULL, &result1) == sceMcExecRun) {
        return FALSE;
    }

    if (result1 == sceMcResSucceed) {
        *pResult = TRUE;
    } else {
        *pResult = FALSE;
    }

    return TRUE;
}

/*
================
Mc_CardWaitASyncWriteResult

The same behind Mc_CardWriteDataASync. It keeps how many bytes were written
================
*/
s32 Mc_CardWaitASyncWriteResult(s32 *pResult)
{
    sCardClass *pCardVar = &gCardVar;
    s32 bytesWritten;

    if (sceMcSync(1, NULL, &bytesWritten) == sceMcExecRun) {
        return FALSE;
    }

    if (bytesWritten < 0) {
        *pResult = FALSE;
    } else {
        pCardVar->bytesWritten = bytesWritten;
        *pResult = TRUE;
    }

    return TRUE;
}

/*
================
Mc_CardWaitASyncOpenResult

The same behind Mc_CardOpenFileASync. It keeps the number of the file
================
*/
s32 Mc_CardWaitASyncOpenResult(s32 *pResult)
{
    sCardClass *pCardVar = &gCardVar;
    s32 fileHandle;

    if (sceMcSync(1, NULL, &fileHandle) == sceMcExecRun) {
        return FALSE;
    }

    if (fileHandle < 0) {
        *pResult = FALSE;
    } else {
        pCardVar->fileHandle = fileHandle;
        *pResult = TRUE;
    }

    return TRUE;
}

/*
================
Mc_CardWaitASyncExistResult

The same behind Mc_CardFileExistsASync. The file is open then
================
*/
s32 Mc_CardWaitASyncExistResult(s32 *pResult)
{
    sCardClass *pCardVar = &gCardVar;
    s32 fileHandle;

    if (sceMcSync(1, NULL, &fileHandle) == sceMcExecRun) {
        return FALSE;
    }

    if (fileHandle < 0) {
        *pResult = FALSE;
    } else {
        pCardVar->fileHandle = fileHandle;
        *pResult = TRUE;
    }

    return TRUE;
}

/*
================
Mc_CardFileRenameASync

Like all functions that end in ASync it only starts the work, and returns whether that was possible
================
*/
s32 Mc_CardFileRenameASync(eCard card, char *oldName, char *newName)
{
    return sceMcRename(card, 0, oldName, newName) == 0;
}

/*
================
Mc_CardFormatASync
================
*/
s32 Mc_CardFormatASync(eCard card)
{
    return sceMcFormat(card, 0) == 0;
}

/*
================
Mc_CardUnFormat

Makes a card useless again and waits until it is done
================
*/
s32 Mc_CardUnFormat(eCard card)
{
    s32 result;

    if (sceMcUnformat(card, 0) != 0) {
        return FALSE;
    }

    sceMcSync(0, NULL, &result);

    return result == sceMcResSucceed;
}

/*
================
Mc_CardGetDirectory

Loads the list of files of this name and waits for it. Returns FALSE on an error; how many there are is kept with the card
================
*/
s32 Mc_CardGetDirectory(eCard card, char *name, s32 maxEnt, sceMcTblGetDir *pDirTable)
{
    sCardClass *pCardVar = &gCardVar;
    s32 entriesFound;

    if (sceMcGetDir(card, 0, name, 0, maxEnt, pDirTable) != 0) {
        pCardVar->cardDirectory[card].entriesFound = 0;
        return FALSE;
    }

    sceMcSync(0, NULL, &entriesFound);

    if (entriesFound >= 0) {
        pCardVar->cardDirectory[card].entriesFound = entriesFound;
        return TRUE;
    }

    pCardVar->cardDirectory[card].entriesFound = 0;
    return FALSE;
}

/*
================
Mc_CardCreateIconHeader

Fills in the file icon.sys, from which the memory card's browser knows the title, the icons and their light
================
*/
void Mc_CardCreateIconHeader(sceMcIconSys *pIcon, sceVu0IVECTOR *pBgColor, sceVu0FVECTOR *pLightDir, sceVu0FVECTOR *pLightCol,
        sceVu0FVECTOR *pAmbient, char *title, char **iconName, u32 bgTrans, u16 lineBreakPos)
{
    memset(pIcon, 0, sizeof(sceMcIconSys));

    strcpy((char *) pIcon->Head, "PS2D");
    strncpy((char *) pIcon->TitleName, title, 32);

    Jis_ASCIIStringToJIS(title, (u16 *) pIcon->TitleName, 32);

    pIcon->OffsLF = lineBreakPos;
    pIcon->TransRate = bgTrans;

    memcpy(pIcon->BgColor, pBgColor, sizeof(pIcon->BgColor));
    memcpy(pIcon->LightDir, pLightDir, sizeof(pIcon->LightDir));
    memcpy(pIcon->LightColor, pLightCol, sizeof(pIcon->LightColor));
    memcpy(pIcon->Ambient, pAmbient, sizeof(pIcon->Ambient));

    strcpy((char *) pIcon->FnameView, iconName[0]);
    strcpy((char *) pIcon->FnameCopy, iconName[1]);
    strcpy((char *) pIcon->FnameDel, iconName[2]);
}

/*
================
Mc_CardOpenFileASync
================
*/
s32 Mc_CardOpenFileASync(eCard card, char *fileName, u32 flags)
{
    return sceMcOpen(card, 0, fileName, flags) == 0;
}

/*
================
Mc_CardCloseFileASync

Closes the file of Mc_CardWaitASyncOpenResult
================
*/
s32 Mc_CardCloseFileASync(void)
{
    sCardClass *pCardVar = &gCardVar;

    return sceMcClose(pCardVar->fileHandle) == 0;
}

/*
================
Mc_CardWriteDataASync

Writes to the file of Mc_CardWaitASyncOpenResult: the card and the name are not used
================
*/
s32 Mc_CardWriteDataASync(eCard card, char *fileName, u32 numBytes, u8 *pData)
{
    sCardClass *pCardVar = &gCardVar;

    return sceMcWrite(pCardVar->fileHandle, pData, numBytes) == 0;
}

/*
================
Mc_CardFileExistsASync
================
*/
s32 Mc_CardFileExistsASync(eCard card, char *fileName)
{
    return sceMcOpen(card, 0, fileName, SCE_WRONLY) == 0;
}

/*
================
Mc_CardFileExists

Opens the file, closes it again, and waits for both
================
*/
s32 Mc_CardFileExists(eCard card, char *fileName)
{
    u32 descriptor;
    u32 result;

    if (sceMcOpen(card, 0, fileName, SCE_WRONLY) != 0) {
        return FALSE;
    }

    sceMcSync(0, NULL, (int *) &descriptor);

    sceMcClose(descriptor);
    sceMcSync(0, NULL, (int *) &result);

    return result == sceMcResSucceed;
}

/*
================
Mc_CardFileEraseASync
================
*/
s32 Mc_CardFileEraseASync(eCard card, char *fileName)
{
    return sceMcDelete(card, 0, fileName) == 0;
}

/*
================
Mc_CardReadData

Loads a whole file and waits for it. Returns FALSE if it can't be read or has another length
================
*/
s32 Mc_CardReadData(eCard card, char *fileName, u32 numBytes, u8 *pData)
{
    u32 descriptor;
    u32 len;
    u32 result;

    if (!Mc_CardFileExists(card, fileName)) {
        return FALSE;
    }

    if (sceMcOpen(card, 0, fileName, SCE_RDONLY) != 0) {
        return FALSE;
    }
    sceMcSync(0, NULL, (int *) &descriptor);

    if (sceMcRead(descriptor, pData, numBytes) != 0) {
        sceMcClose(descriptor);
        return FALSE;
    }
    sceMcSync(0, NULL, (int *) &len);
    sceMcClose(descriptor);
    sceMcSync(0, NULL, (int *) &result);

    if (result != sceMcResSucceed || numBytes != len) {
        return FALSE;
    }

    return TRUE;
}

/*
================
Mc_CardMarkAllRefreshNeeded
================
*/
void Mc_CardMarkAllRefreshNeeded(void)
{
    sCardClass *pCardVar = &gCardVar;
    u32 i;

    for (i = 0; i < CARD_MAX; i++) {
        pCardVar->cardDirectory[i].bRefreshNeeded = TRUE;
    }
}

/*
================
Mc_CardCreateDirectoryASync
================
*/
s32 Mc_CardCreateDirectoryASync(eCard card, char *dirName)
{
    return sceMcMkdir(card, 0, dirName) == 0;
}

/*
================
Mc_CardChangeDirectoryASync
================
*/
s32 Mc_CardChangeDirectoryASync(eCard card, char *path, char *pwd)
{
    return sceMcChdir(card, 0, path, pwd) == 0;
}

/*
================
Mc_CardChangeDirectory

The same, and waits until it is done
================
*/
s32 Mc_CardChangeDirectory(eCard card, char *path, char *pwd)
{
    s32 result;

    if (sceMcChdir(card, 0, path, pwd) != 0) {
        return FALSE;
    }

    sceMcSync(0, NULL, &result);

    return result == sceMcResSucceed;
}

/*
================
Mc_FileErase

Deletes a file in steps, from MC_STEP_ERASE on: call it once a frame until it returns TRUE. `result` tells then whether it has succeeded
================
*/
s32 Mc_FileErase(eCard card, char *fileName, s32 *result)
{
    sCardOps *pCardOps = &gCardOps;
    s32 retVal;

    retVal = FALSE;

    switch (pCardOps->subState) {
    case MC_STEP_ERASE:
        if (!Mc_CardFileEraseASync(card, fileName)) {
            *result = FALSE;
            retVal = TRUE;
        } else {
            pCardOps->subState = MC_STEP_ERASING;
        }
        break;

    case MC_STEP_ERASING:
        if (Mc_CardWaitASyncFuncResult(result)) {
            pCardOps->subState = MC_STEP_DONE;
            retVal = TRUE;
        }
        break;

    case MC_STEP_DONE:
        break;
    }

    return retVal;
}

/*
================
Mc_WriteFile

Writes a whole file in steps, from MC_STEP_OPEN on: call it once a frame until it returns TRUE. `result` tells then whether it has succeeded
================
*/
s32 Mc_WriteFile(eCard card, char *fileName, u32 numBytes, u8 *pData, s32 *result)
{
    sCardOps *pCardOps = &gCardOps;
    sCardClass *pCardVar = &gCardVar;
    s32 retVal = FALSE;

    switch (pCardOps->subState) {
    case MC_STEP_OPEN:
        if (!Mc_CardOpenFileASync(card, fileName, SCE_CREAT | SCE_RDWR)) {
            *result = FALSE;
            retVal = TRUE;
        } else {
            pCardOps->subState = MC_STEP_OPENING;
            retVal = FALSE;
        }
        break;

    case MC_STEP_OPENING:
        if (!Mc_CardWaitASyncOpenResult(result)) {
            retVal = FALSE;
        } else {
            if (*result == TRUE) {
                pCardOps->subState = MC_STEP_WRITE;
                retVal = FALSE;
            } else {
                retVal = TRUE;
            }
        }
        break;

    case MC_STEP_WRITE:
        if (!Mc_CardWriteDataASync(card, fileName, numBytes, pData)) {
            *result = FALSE;
            retVal = TRUE;
        } else {
            pCardOps->subState = MC_STEP_WRITING;
            retVal = FALSE;
        }
        break;

    case MC_STEP_WRITING:
        if (!Mc_CardWaitASyncWriteResult(result)) {
            retVal = FALSE;
        } else {
            if (*result == TRUE && pCardVar->bytesWritten == numBytes) {
                pCardOps->subState = MC_STEP_CLOSE;
                retVal = FALSE;
            } else {
                *result = FALSE;
                retVal = TRUE;
            }
        }
        break;

    case MC_STEP_CLOSE:
        if (!Mc_CardCloseFileASync()) {
            *result = FALSE;
            retVal = TRUE;
        } else {
            pCardOps->subState = MC_STEP_CLOSING;
            retVal = FALSE;
        }
        break;

    case MC_STEP_CLOSING:
        if (!Mc_CardWaitASyncFuncResult(result)) {
            retVal = FALSE;
        } else {
            pCardOps->subState = MC_STEP_DONE;
            retVal = TRUE;
        }
        break;

    case MC_STEP_DONE:
        break;
    }

    return retVal;
}

/*
================
Mc_CheckCardChange

Whether the first card is missing or has just been put in
================
*/
s32 Mc_CheckCardChange(void)
{
    return gCardOps.card1Status == CARD_NOT_PRESENT || gCardOps.card1Status == CARD_NEW_CARD;
}

/*
================
Mc_LoadIconRes

Loads the three icons of the saved game, one behind the other. Returns FALSE if one is missing
================
*/
s32 Mc_LoadIconRes(void)
{
    u32 len;
    u8 *pIcon;
    char pIconName[20];

    pIcon = gpIcon;

    strcpy(pIconName, "icons\\");
    strcat(pIconName, gpIconName1[0]);
    Res_PureUnload(pIconName);
    if (!Res_PureLoad(pIcon, pIconName, (s32 *) &len)) {
        return FALSE;
    }
    gCardOps.loadSaveData.pGameSaveIcon[0] = pIcon;
    pIcon += len;

    strcpy(pIconName, "icons\\");
    strcat(pIconName, gpIconName1[1]);
    Res_PureUnload(pIconName);
    if (!Res_PureLoad(pIcon, pIconName, (s32 *) &len)) {
        return FALSE;
    }
    gCardOps.loadSaveData.pGameSaveIcon[1] = pIcon;
    pIcon += len;

    strcpy(pIconName, "icons\\");
    strcat(pIconName, gpIconName1[2]);
    Res_PureUnload(pIconName);
    if (!Res_PureLoad(pIcon, pIconName, (s32 *) &len)) {
        return FALSE;
    }
    gCardOps.loadSaveData.pGameSaveIcon[2] = pIcon;

    return TRUE;
}

/*
================
Mc_UnloadIconRes
================
*/
void Mc_UnloadIconRes(void)
{
}
