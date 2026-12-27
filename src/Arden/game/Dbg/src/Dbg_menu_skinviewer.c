// Dbg_menu_skinviewer.c -- the developers' page that shows one character with one animation

#include "common.h"
#include "Core/game/maths/inc/ps2_vecmat.h"
#include "Arden/game/BCWorld/inc/bcworld.h"

static sDbgMenuPage gPageSkinViewer = { PAGE_SKINVIEWER_MAX, PAGE_SKINVIEWER_WIREFRAMEMODE, PageSkinViewerUpdate, PageSkinViewerDisplay, NULL };
sDbgMenuPage *gpPageSkinViewer = &gPageSkinViewer;
static sDbgDataSkinViewer gDbgDataSkinViewer = { 0, 0, 0, 0, 0, 0, 0, 0, 17, 0.0f, 0 };
sDbgDataSkinViewer *gpDbgDataSkinViewer = &gDbgDataSkinViewer;

/*
================
PageSkinViewerUpdate

Cross switches the marked option or steps its value up; left and right switch options off and on or step values down and up.
Changing the character resets the skin and animation to the first one and reads the new limits from that character's data
================
*/
void PageSkinViewerUpdate(void)
{
    sAnimSet *aset;

    if (Inp_KeyDown(gController[1], INP_BUTTON_CROSS)) {
        switch (gpMenuPage->currentOption) {
        case PAGE_SKINVIEWER_WIREFRAMEMODE:
            gDbgDataSkinViewer.wireMode = !gDbgDataSkinViewer.wireMode;
            gDbgDataSkinViewer.somethingChanged = TRUE;
            break;
        case PAGE_SKINVIEWER_DEBUGMODEL:
            gDbgDataSkinViewer.debugModel = !gDbgDataSkinViewer.debugModel;
            gDbgDataSkinViewer.somethingChanged = TRUE;
            break;
        case PAGE_SKINVIEWER_SKIN:
            if (gDbgDataSkinViewer.skinIndex < gDbgDataSkinViewer.skinLimit) {
                gDbgDataSkinViewer.skinIndex++;
                gDbgDataSkinViewer.somethingChanged = TRUE;
            }
            break;
        case PAGE_SKINVIEWER_MESH:
            if (gDbgDataSkinViewer.meshIndex < DBG_SKINVIEWER_MESH_MAX - 1) {
                gDbgDataSkinViewer.meshIndex++;
                gDbgDataSkinViewer.animIndex = 0;
                gDbgDataSkinViewer.skinIndex = 0;

                switch (gDbgDataSkinViewer.meshIndex) {
                case DBG_SKINVIEWER_MESH_FEMALE:
                    aset = BCWorld_GetAnimSet(gpFemaleChars, 0);
                    gDbgDataSkinViewer.animLimit = aset->nNumAnims - 1;
                    gDbgDataSkinViewer.skinLimit = BCWorld_GetNumSkins(gpFemaleChars) - 1;
                    break;
                case DBG_SKINVIEWER_MESH_MALE:
                    aset = BCWorld_GetAnimSet(gpMaleChars, 0);
                    gDbgDataSkinViewer.animLimit = aset->nNumAnims - 1;
                    gDbgDataSkinViewer.skinLimit = BCWorld_GetNumSkins(gpMaleChars) - 1;
                    break;
                }

                gDbgDataSkinViewer.somethingChanged = TRUE;
            }
            break;
        case PAGE_SKINVIEWER_ANIM:
            if (gDbgDataSkinViewer.animIndex < gDbgDataSkinViewer.animLimit) {
                gDbgDataSkinViewer.animIndex++;
                gDbgDataSkinViewer.somethingChanged = TRUE;
            }
            break;
        case PAGE_SKINVIEWER_FRAMETIME:
            if (gDbgDataSkinViewer.frameTime < 60) {
                gDbgDataSkinViewer.frameTime++;
                gDbgDataSkinViewer.somethingChanged = TRUE;
            }
            break;
        case PAGE_SKINVIEWER_PAUSED:
            gDbgDataSkinViewer.paused = 1 - gDbgDataSkinViewer.paused;
            break;
        case PAGE_SKINVIEWER_HEIGHT:
            if (gDbgDataSkinViewer.height < 200.0f) {
                gDbgDataSkinViewer.height += 1.0f;
                gDbgDataSkinViewer.somethingChanged = TRUE;
            }
            break;
        }
    }

    if (Inp_Pressed(gController[1], INP_BUTTON_LEFT)) {
        if (Inp_IsButtonHeld(gController[1], INP_BUTTON_LEFT)) {
            switch (gpMenuPage->currentOption) {
            case PAGE_SKINVIEWER_WIREFRAMEMODE:
                gDbgDataSkinViewer.wireMode = FALSE;
                gDbgDataSkinViewer.somethingChanged = FALSE;
                break;
            case PAGE_SKINVIEWER_DEBUGMODEL:
                gDbgDataSkinViewer.debugModel = FALSE;
                gDbgDataSkinViewer.somethingChanged = FALSE;
                break;
            case PAGE_SKINVIEWER_SKIN:
                if (gDbgDataSkinViewer.skinIndex > 0) {
                    gDbgDataSkinViewer.skinIndex--;
                    gDbgDataSkinViewer.somethingChanged = TRUE;
                }
                break;
            case PAGE_SKINVIEWER_MESH:
                if (gDbgDataSkinViewer.meshIndex > 0) {
                    gDbgDataSkinViewer.meshIndex--;
                    gDbgDataSkinViewer.animIndex = 0;
                    gDbgDataSkinViewer.skinIndex = 0;

                    switch (gDbgDataSkinViewer.meshIndex) {
                    case DBG_SKINVIEWER_MESH_FEMALE:
                        aset = BCWorld_GetAnimSet(gpFemaleChars, 0);
                        gDbgDataSkinViewer.animLimit = aset->nNumAnims - 1;
                        gDbgDataSkinViewer.skinLimit = BCWorld_GetNumSkins(gpFemaleChars) - 1;
                        break;
                    case DBG_SKINVIEWER_MESH_MALE:
                        aset = BCWorld_GetAnimSet(gpMaleChars, 0);
                        gDbgDataSkinViewer.animLimit = aset->nNumAnims - 1;
                        gDbgDataSkinViewer.skinLimit = BCWorld_GetNumSkins(gpMaleChars) - 1;
                        break;
                    }

                    gDbgDataSkinViewer.somethingChanged = TRUE;
                }
                break;
            case PAGE_SKINVIEWER_ANIM:
                if (gDbgDataSkinViewer.animIndex > 0) {
                    gDbgDataSkinViewer.animIndex--;
                    gDbgDataSkinViewer.somethingChanged = TRUE;
                }
                break;
            case PAGE_SKINVIEWER_FRAMETIME:
                if (gDbgDataSkinViewer.frameTime > 0) {
                    gDbgDataSkinViewer.frameTime--;
                    gDbgDataSkinViewer.somethingChanged = TRUE;
                }
                break;
            case PAGE_SKINVIEWER_PAUSED:
                gDbgDataSkinViewer.paused = FALSE;
                break;
            case PAGE_SKINVIEWER_HEIGHT:
                if (gDbgDataSkinViewer.height > 0.0f) {
                    gDbgDataSkinViewer.height -= 1.0f;
                    gDbgDataSkinViewer.somethingChanged = TRUE;
                }
                break;
            }
        }
    } else if (Inp_Pressed(gController[1], INP_BUTTON_RIGHT)) {
        if (Inp_IsButtonHeld(gController[1], INP_BUTTON_RIGHT)) {
            switch (gpMenuPage->currentOption) {
            case PAGE_SKINVIEWER_WIREFRAMEMODE:
                gDbgDataSkinViewer.wireMode = TRUE;
                gDbgDataSkinViewer.somethingChanged = TRUE;
                break;
            case PAGE_SKINVIEWER_DEBUGMODEL:
                gDbgDataSkinViewer.debugModel = TRUE;
                gDbgDataSkinViewer.somethingChanged = TRUE;
                break;
            case PAGE_SKINVIEWER_SKIN:
                if (gDbgDataSkinViewer.skinIndex < gDbgDataSkinViewer.skinLimit) {
                    gDbgDataSkinViewer.skinIndex++;
                    gDbgDataSkinViewer.somethingChanged = TRUE;
                }
                break;
            case PAGE_SKINVIEWER_MESH:
                if (gDbgDataSkinViewer.meshIndex < DBG_SKINVIEWER_MESH_MAX - 1) {
                    gDbgDataSkinViewer.meshIndex++;
                    gDbgDataSkinViewer.animIndex = 0;
                    gDbgDataSkinViewer.skinIndex = 0;

                    switch (gDbgDataSkinViewer.meshIndex) {
                    case DBG_SKINVIEWER_MESH_FEMALE:
                        aset = BCWorld_GetAnimSet(gpFemaleChars, 0);
                        gDbgDataSkinViewer.animLimit = aset->nNumAnims - 1;
                        gDbgDataSkinViewer.skinLimit = BCWorld_GetNumSkins(gpFemaleChars) - 1;
                        break;
                    case DBG_SKINVIEWER_MESH_MALE:
                        aset = BCWorld_GetAnimSet(gpMaleChars, 0);
                        gDbgDataSkinViewer.animLimit = aset->nNumAnims - 1;
                        gDbgDataSkinViewer.skinLimit = BCWorld_GetNumSkins(gpMaleChars) - 1;
                        break;
                    }

                    gDbgDataSkinViewer.somethingChanged = TRUE;
                }
                break;
            case PAGE_SKINVIEWER_ANIM:
                if (gDbgDataSkinViewer.animIndex < gDbgDataSkinViewer.animLimit) {
                    gDbgDataSkinViewer.animIndex++;
                    gDbgDataSkinViewer.somethingChanged = TRUE;
                }
                break;
            case PAGE_SKINVIEWER_FRAMETIME:
                if (gDbgDataSkinViewer.frameTime < 60) {
                    gDbgDataSkinViewer.frameTime++;
                    gDbgDataSkinViewer.somethingChanged = TRUE;
                }
                break;
            case PAGE_SKINVIEWER_PAUSED:
                gDbgDataSkinViewer.paused = TRUE;
                break;
            case PAGE_SKINVIEWER_HEIGHT:
                if (gDbgDataSkinViewer.height < 200.0f) {
                    gDbgDataSkinViewer.height += 1.0f;
                    gDbgDataSkinViewer.somethingChanged = TRUE;
                }
                break;
            }
        }
    }
}

/*
================
PageSkinViewerDisplay

Writes the page from the height yPos on. Returns the height of the line behind it
================
*/
u32 PageSkinViewerDisplay(u32 yPos)
{
    char tempStr[1024];
    char characterStr[2][8] = { "Female", "Male" };

    sprintf(tempStr, "SKIN VIEWER:");
    Rdr_FntPrintf(180, yPos, tempStr);
    yPos += 26;

    sprintf(tempStr, "WireFrame Mode - %s", gDbgDataSkinViewer.wireMode ? "ON" : "OFF");
    Rdr_FntPrintf(200, yPos, tempStr);
    yPos += 26;

    sprintf(tempStr, "Debug Model - %s", gDbgDataSkinViewer.debugModel ? "ON" : "OFF");
    Rdr_FntPrintf(200, yPos, tempStr);
    yPos += 26;

    sprintf(tempStr, "Character - %s", characterStr[gDbgDataSkinViewer.meshIndex]);
    Rdr_FntPrintf(200, yPos, tempStr);
    yPos += 26;

    sprintf(tempStr, "Skin - %d", gDbgDataSkinViewer.skinIndex);
    Rdr_FntPrintf(200, yPos, tempStr);
    yPos += 26;

    sprintf(tempStr, "Anim - %d", gDbgDataSkinViewer.animIndex);
    Rdr_FntPrintf(200, yPos, tempStr);
    yPos += 26;

    sprintf(tempStr, "Anim time per game frame - %d ms", gDbgDataSkinViewer.frameTime);
    Rdr_FntPrintf(200, yPos, tempStr);
    yPos += 26;

    sprintf(tempStr, "Pause - %s", gDbgDataSkinViewer.paused ? "ON" : "OFF");
    Rdr_FntPrintf(200, yPos, tempStr);
    yPos += 26;

    sprintf(tempStr, "Height - %.1f", gDbgDataSkinViewer.height);
    Rdr_FntPrintf(200, yPos, tempStr);
    yPos += 26;

    return yPos;
}
