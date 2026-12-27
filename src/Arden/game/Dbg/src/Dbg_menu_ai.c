// Dbg_menu_ai.c -- the developers' page for the enemies: what is drawn of their search for ways, their hearing and their plans

#include "common.h"
#include "Core/game/maths/inc/ps2_vecmat.h"
#include "Arden/game/GameObj/inc/obj_characternpc.h"
#include "Arden/game/GameObj/inc/obj_character.h"
#include "Arden/game/GameObj/inc/obj_game.h"

enum _eMenuDebug {
    PAGE_AI_SHOW_GEOMETRY_SEARCHSPACE = 0,
    PAGE_AI_SHOW_OBJECT_SEARCHSPACE = 1,
    PAGE_AI_SHOW_PATROL_PATHS = 2,
    PAGE_AI_SHOW_BEHAVIOURS = 3,
    PAGE_AI_SHOW_HEARING_VALUES = 4,
    PAGE_AI_SHOW_AGENT_PATHS = 5,
    PAGE_AI_DISABLE_AGENT_SENSES = 6,
    PAGE_AI_DISABLE_AGENT = 7,
    PAGE_AI_DISABLE_SQUAD = 8,
    PAGE_AI_MAX = 9
};
typedef enum _eMenuDebug eMenuDebug;    // the same name as in Dbg_menu_debug.c, in the original as well

static sObjGame *GetNextCharacterNPC(s32 *pIndex);

static sDbgMenuPage gPageAI = { PAGE_AI_MAX, PAGE_AI_SHOW_GEOMETRY_SEARCHSPACE, PageAIUpdate, PageAIDisplay, NULL };
sDbgMenuPage *gpPageAI = &gPageAI;
static sDbgDataAI gDbgDataAI = { 0 };
sDbgDataAI *gpDbgDataAI = &gDbgDataAI;
sObjGame *gpDisableAgent = NULL;
sObjGame *gpDisableSquad = NULL;
s32 giAgentIndex = 0;

/*
================
PageAIUpdate

Cross switches the marked line over, left switches it off and right on. An enemy or a squad can only be taken off the page here
================
*/
void PageAIUpdate(void)
{
    if (Inp_KeyDown(gController[1], INP_BUTTON_CROSS)) {
        switch (gpMenuPage->currentOption) {
        case PAGE_AI_SHOW_GEOMETRY_SEARCHSPACE:
            gpDbgDataAI->showGeomSS = 1 - gpDbgDataAI->showGeomSS;
            break;
        case PAGE_AI_SHOW_OBJECT_SEARCHSPACE:
            gpDbgDataAI->showObjSS = 1 - gpDbgDataAI->showObjSS;
            break;
        case PAGE_AI_SHOW_PATROL_PATHS:
            gpDbgDataAI->showPatrol = 1 - gpDbgDataAI->showPatrol;
            break;
        case PAGE_AI_SHOW_BEHAVIOURS:
            gpDbgDataAI->showBehaviour = 1 - gpDbgDataAI->showBehaviour;
            break;
        case PAGE_AI_SHOW_HEARING_VALUES:
            gpDbgDataAI->showHearing = 1 - gpDbgDataAI->showHearing;
            break;
        case PAGE_AI_SHOW_AGENT_PATHS:
            gpDbgDataAI->showAgentPaths = 1 - gpDbgDataAI->showAgentPaths;
            break;
        case PAGE_AI_DISABLE_AGENT_SENSES:
            gpDbgDataAI->agentSenses = 1 - gpDbgDataAI->agentSenses;
            break;
        case PAGE_AI_DISABLE_AGENT:
        case PAGE_AI_DISABLE_SQUAD:
            break; // an enemy and a squad can't be chosen here
        }
    }
    if (Inp_Pressed(gController[1], INP_BUTTON_LEFT)) {
        if (Inp_IsButtonHeld(gController[1], INP_BUTTON_LEFT)) {
            switch (gpMenuPage->currentOption) {
            case PAGE_AI_SHOW_GEOMETRY_SEARCHSPACE:
                gpDbgDataAI->showGeomSS = 0;
                break;
            case PAGE_AI_SHOW_OBJECT_SEARCHSPACE:
                gpDbgDataAI->showObjSS = 0;
                break;
            case PAGE_AI_SHOW_PATROL_PATHS:
                gpDbgDataAI->showPatrol = 0;
                break;
            case PAGE_AI_SHOW_BEHAVIOURS:
                gpDbgDataAI->showBehaviour = FALSE;
                break;
            case PAGE_AI_SHOW_HEARING_VALUES:
                gpDbgDataAI->showHearing = FALSE;
                break;
            case PAGE_AI_SHOW_AGENT_PATHS:
                gpDbgDataAI->showAgentPaths = FALSE;
                break;
            case PAGE_AI_DISABLE_AGENT_SENSES:
                gpDbgDataAI->agentSenses = FALSE;
                break;
            case PAGE_AI_DISABLE_AGENT:
                gpDbgDataAI->pAgent = NULL;
                break;
            case PAGE_AI_DISABLE_SQUAD:
                gpDbgDataAI->pSquad = NULL;
                break;
            }
        }
    } else if (Inp_Pressed(gController[1], INP_BUTTON_RIGHT)) {
        if (Inp_IsButtonHeld(gController[1], INP_BUTTON_RIGHT)) {
            switch (gpMenuPage->currentOption) {
            case PAGE_AI_SHOW_GEOMETRY_SEARCHSPACE:
                gpDbgDataAI->showGeomSS = 1;
                break;
            case PAGE_AI_SHOW_OBJECT_SEARCHSPACE:
                gpDbgDataAI->showObjSS = 1;
                break;
            case PAGE_AI_SHOW_PATROL_PATHS:
                gpDbgDataAI->showPatrol = 1;
                break;
            case PAGE_AI_SHOW_BEHAVIOURS:
                gpDbgDataAI->showBehaviour = TRUE;
                break;
            case PAGE_AI_SHOW_HEARING_VALUES:
                gpDbgDataAI->showHearing = TRUE;
                break;
            case PAGE_AI_SHOW_AGENT_PATHS:
                gpDbgDataAI->showAgentPaths = TRUE;
                break;
            case PAGE_AI_DISABLE_AGENT_SENSES:
                gpDbgDataAI->agentSenses = TRUE;
                break;
            case PAGE_AI_DISABLE_AGENT:
            case PAGE_AI_DISABLE_SQUAD:
                break;
            }
        }
    }
}

/*
================
PageAIDisplay

Writes the page from the height yPos on. Returns the height of the line behind it
================
*/
u32 PageAIDisplay(u32 yPos)
{
    char tempStr[1024];
    char noYesStr[2][4] = { "No", "Yes" };

    sprintf(tempStr, "Artificial Intelligence:");
    Rdr_FntPrintf(180, yPos, tempStr);
    yPos += 26;

    sprintf(tempStr, "Show Geometry Searchspace: %s", noYesStr[gpDbgDataAI->showGeomSS]);
    Rdr_FntPrintf(200, yPos, tempStr);
    yPos += 26;

    sprintf(tempStr, "Show Object Searchspace: %s", noYesStr[gpDbgDataAI->showObjSS]);
    Rdr_FntPrintf(200, yPos, tempStr);
    yPos += 26;

    sprintf(tempStr, "Show Patrol Paths: %s", noYesStr[gpDbgDataAI->showPatrol]);
    Rdr_FntPrintf(200, yPos, tempStr);
    yPos += 26;

    sprintf(tempStr, "Show Behaviours: %s", noYesStr[gpDbgDataAI->showBehaviour]);
    Rdr_FntPrintf(200, yPos, tempStr);
    yPos += 26;

    sprintf(tempStr, "Show Hearing Values: %s", noYesStr[gpDbgDataAI->showHearing]);
    Rdr_FntPrintf(200, yPos, tempStr);
    yPos += 26;

    sprintf(tempStr, "Show Agent Paths: %s", noYesStr[gpDbgDataAI->showAgentPaths]);
    Rdr_FntPrintf(200, yPos, tempStr);
    yPos += 26;

    sprintf(tempStr, "Disable Agent Senses: %s", noYesStr[gpDbgDataAI->agentSenses]);
    Rdr_FntPrintf(200, yPos, tempStr);
    yPos += 26;

    if (gpDbgDataAI->pAgent) {
        sprintf(tempStr, "Disable Agent: %s", gpDbgDataAI->pAgent->name);
    } else {
        sprintf(tempStr, "Disable Agent: %s", "none");
    }
    Rdr_FntPrintf(200, yPos, tempStr);
    yPos += 26;

    if (gpDbgDataAI->pSquad) {
        sprintf(tempStr, "Disable Squad: %s", gpDbgDataAI->pSquad->name);
    } else {
        sprintf(tempStr, "Disable Squad: %s", "none");
    }
    Rdr_FntPrintf(200, yPos, tempStr);
    yPos += 26;

    return yPos;
}

/*
================
GetNextCharacterNPC

The next enemy behind the object with the number *pIndex, counted in a circle; *pIndex becomes its number. NULL if there is no
other one, and *pIndex goes on by one. Nothing calls it
================
*/
static sObjGame *GetNextCharacterNPC(s32 *pIndex)
{
    sObjGame *pObj;
    s32 iIndex;
    s32 iStart; // our name

    iIndex = *pIndex + 1;
    iStart = *pIndex;

    while (iIndex != iStart) {
        pObj = Obj_GetByIndex(iIndex);

        if (!pObj) {
            iIndex = 0;
        } else {
            if (Obj_IsCharacterNPC(pObj)) {
                *pIndex = iIndex;

                return pObj;
            }

            iIndex++;
        }
    }

    *pIndex = iStart + 1;

    return NULL;
}
