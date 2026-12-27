// main.c -- the program's start and its main loop

#include "common.h"
#include "Core/game/maths/inc/ps2_vecmat.h"

u32 gController[4] = { 0, 1, 2, 3 };
sSaveData gSaveData = { 0 };
sGameData gGameData = { 0 };
eMode gMode = MODE_NORMAL;
eControl gControl = CONTROL_CHARACTER;
u32 gLevel = 0;
BOOL gNewGame = FALSE;
BOOL gRestart = FALSE;
u32 gNumCmdLineParams = 0;
char gCmdLineParams[8][128];

static void Main_Init(int argc, char **argv);
static void Main_Update(void);
static void Main_Term(void);
static void StoreCmdLineParams(int argc, char **argv);

/*
================
main

Starts everything and then runs the game, one picture after the other. The loop has no end
================
*/
s32 main(int argc, char **argv)
{
    Main_Init(argc, argv);

    while (1) {
        Main_Update();
    }
}

/*
================
Main_Init
================
*/
static void Main_Init(int argc, char **argv)
{
    StoreCmdLineParams(argc, argv);
    Platform_Init();
    Cam_Init();
    Scr_Init();
    PathManager_Init();
    mFnt_Init();
    Menu_Init();
    Test_Init();
    Dbg_MenuInit();
}

/*
================
Main_Update

One picture: read the controllers, move the game, draw it
================
*/
static void Main_Update(void)
{
    Platform_UpdateBegin();
    Platform_ProcessInput();
    Test_ProcessInput();
    Menu_Update();
    Test_Update();
    Platform_UpdateEnd();
}

/*
================
Main_Term
================
*/
static void Main_Term(void)
{
    Platform_Term();
    Scr_Term();
    PathManager_Term();
    Cam_Term();
    Test_Term();
}

/*
================
StoreCmdLineParams

Keeps the program's arguments in gCmdLineParams, without the first one, which is the program's own name
================
*/
static void StoreCmdLineParams(int argc, char **argv)
{
    u32 i;

    for (i = 0; i < 8; i++) {
        gCmdLineParams[i][0] = '\0';
    }

    if (argc == 0) {
        gNumCmdLineParams = 0;
        return;
    }

    gNumCmdLineParams = argc - 1;

    if (gNumCmdLineParams > 8) {
        gNumCmdLineParams = 8;
    }

    for (i = 0; i < gNumCmdLineParams; i++) {
        strncpy(gCmdLineParams[i], argv[i + 1], 127);
    }
}
