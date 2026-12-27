// Dbg_menu_sound.c -- the developers' page that plays samples

#include "common.h"
#include "Core/game/maths/inc/ps2_vecmat.h"

static sDbgMenuPage gPageSound = { PAGE_SOUND_MAX, PAGE_SOUND_SAMPLEID, PageSoundUpdate, PageSoundDisplay, NULL };
sDbgMenuPage *gpPageSound = &gPageSound;
static sDbgDataSound gDbgDataSound = { 0, 0, 100 };
sDbgDataSound *gpDbgDataSound = &gDbgDataSound;
static u32 gDbgCurrentSource = 0;
static sSndSource *gpDbgSource[64];

/*
================
PageSoundUpdate

Cross plays the chosen sample or stops the last source that was started. Left and right change the sample number and the two
options
================
*/
void PageSoundUpdate(void)
{
    if (Inp_KeyDown(gController[1], INP_BUTTON_CROSS)) {
        switch (gpMenuPage->currentOption) {
        case PAGE_SOUND_SAMPLEID:
            if (gDbgCurrentSource < 64) {
                gpDbgSource[gDbgCurrentSource] = Snd_AddSource(gSampleID[gpDbgDataSound->sampleID]);
                gDbgCurrentSource++;
            }
            break;
        case PAGE_SOUND_STOP:
            if (gDbgCurrentSource > 0) {
                gDbgCurrentSource--;
                Snd_RemoveSource(gpDbgSource[gDbgCurrentSource]);
            }
            break;
        }
    }

    if (Inp_Pressed(gController[1], INP_BUTTON_LEFT)) {
        if (Inp_IsButtonHeld(gController[1], INP_BUTTON_LEFT)) {
            switch (gpMenuPage->currentOption) {
            case PAGE_SOUND_SAMPLEID:
                if (gpDbgDataSound->sampleID > 0) {
                    gpDbgDataSound->sampleID--;
                }
                break;
            case PAGE_SOUND_1:
                if (gpDbgDataSound->option1 > 0) {
                    gpDbgDataSound->option1--;
                }
                break;
            case PAGE_SOUND_2:
                if (gpDbgDataSound->option2 > 5) {
                    gpDbgDataSound->option2--;
                }
                break;
            }
        }
    } else if (Inp_Pressed(gController[1], INP_BUTTON_RIGHT)) {
        if (Inp_IsButtonHeld(gController[1], INP_BUTTON_RIGHT)) {
            switch (gpMenuPage->currentOption) {
            case PAGE_SOUND_SAMPLEID:
                if (gpDbgDataSound->sampleID < 2) {
                    gpDbgDataSound->sampleID++;
                }
                break;
            case PAGE_SOUND_1:
                if (gpDbgDataSound->option1 < 10) {
                    gpDbgDataSound->option1++;
                }
                break;
            case PAGE_SOUND_2:
                if (gpDbgDataSound->option2 < 200) {
                    gpDbgDataSound->option2++;
                }
                break;
            }
        }
    }
}

/*
================
PageSoundDisplay

Writes the page from the height yPos on. Returns the height of the line behind it
================
*/
u32 PageSoundDisplay(u32 yPos)
{
    char tempStr[1024];

    sprintf(tempStr, "SOUND:");
    Rdr_FntPrintf(180, yPos, tempStr);
    yPos += 26;

    sprintf(tempStr, "Play sample %d", gpDbgDataSound->sampleID);
    Rdr_FntPrintf(200, yPos, tempStr);
    yPos += 26;

    sprintf(tempStr, "Stop source %d", gDbgCurrentSource > 0 ? gDbgCurrentSource - 1 : 0);
    Rdr_FntPrintf(200, yPos, tempStr);
    yPos += 26;

    sprintf(tempStr, "Option 1 = %d", gpDbgDataSound->option1);
    Rdr_FntPrintf(200, yPos, tempStr);
    yPos += 26;

    sprintf(tempStr, "Option 2 = %d", gpDbgDataSound->option2);
    Rdr_FntPrintf(200, yPos, tempStr);
    yPos += 26;

    return yPos;
}
