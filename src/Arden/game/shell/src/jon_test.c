// jon_test.c -- the program that runs the levels: loads one, puts the characters into it, and moves and draws everything once a frame

#include "common.h"
#include "Core/game/rdr2/inc/ps2_rdr_primbuffers.h"
#include "Core/game/maths/inc/ps2_vecmat.h"
#include "Core/game/maths/inc/mathtrig.h"
#include "Arden/game/BCWorld/inc/bcworld.h"
#include "Core/game/timer/inc/timer.h"
#include "Core/game/timer/inc/ps2_timer.h"
#include "Arden/game/SFX/inc/sfx_debris.h"
#include "Arden/game/GameObj/inc/obj_characternpc.h"
#include "Arden/game/GameObj/inc/obj_character.h"
#include "Arden/game/GameObj/inc/obj_game.h"
#include "Core/game/maths/inc/maths.h"
#include "Arden/game/SFX/inc/sfx_fire.h"

static void Test_SetupGlobalFlags(void);
static void Test_SetupPlayerCharacter(void);
static void Test_AddGameObjsToActiveList(void);
static void Test_UpdateGameObjsInActiveList(void);
static void Test_SetupStartCamera(void);
static void Test_SetupSound(void);
static void Test_NewGame(void);
static void Test_DrawInfo(void);
static void Test_RenderWorld(void);
static void SetupTimers(void);
static void DisplayGameInfo(void);
static void DisplayTimerInfo(u32 sx, u32 sy);
static void ShowNPCInfo(u32 sx, u32 sy);
static void SetupAgentStuff(void);
static void SetupThugAgent(void);
static void SetupThugSquad(void);
static BOOL CheckAttackSquadDestruction(void);
static void SetupAttackSquad(void);
static void PatrolNodes_Draw(void);
static void DrawPatrolLinkArrow(sVec3 *pPatrolPoint1, sVec3 *pPatrolPoint2, sRdrRGBA *pColour);
static void GetCurrentColCells(sObjGame *pObj, sCell **ppColCells, u32 *pNumColCells);
static void SetAllNPCSearchSpaces(void);
static void DrawAllSearchSpaces(void);

f32 gDSVStretch = 800.0f;
u32 FIRE_START_INTERVAL = 10000;
u32 FIRE_LIFETIME = 5000;
u32 FIRE_DEBRIS_START_TIME = 1000;
u32 DEBRIS_LIFETIME = 3000;
u32 gNevTimer = 0;
sVec3 gSkinPos = { -1600.0f, 0.0f, 1100.0f };
sObjGame *gpActionCharacter1 = NULL;
sObjGame *gpActionCharacter2 = NULL;
sObjGame *gpActionCharacter3 = NULL;
sObjGame *gpActionAgentSquad = NULL;
sObjGame *gpMasterAgentSquad = NULL;
sObjGame *gpGunmanAgentSquad = NULL;
sVec3 gFreeCamStartPos = { 0.0f };
sVec3 gPlayerCharacterPos = { -215.0f, 880.0f, -2255.0f };
sVec3 gActionCharacter1Pos = { 1705.0f, -2248.0f, 760.0f };
sVec3 gActionCharacter2Pos = { 2660.0f, -2248.0f, -1550.0f };
sVec3 gActionCharacter3Pos = { 3360.0f, -2248.0f, 40.0f };
u32 gStartCell = 9;
u32 gStartCellNPC1 = 46;
u32 gStartCellNPC2 = 45;
u32 gStartCellNPC3 = 45;
char gWorldFilename[256] = "embassy.wld";
BOOL gUsePlayerCharacter = 1;
BOOL gUseAICharacters = 1;
BOOL gSquadActive = 1;
u32 gNumColCells = 0;
BOOL gbDrawLogo = 1;
u32 gLogoX = 460;
u32 gLogoY = 380;
u32 gLogoWidth = 128;
u32 gLogoHeight = 64;
sVec3 gShadowLightInitOffset = { 0.0f, 100.0f, 0.0f };
BOOL gbDrawShadow = 1;
char *gShadowNamesList[5] = { "PlayerCharacter", "test_mesh", "test_skin_thug1", "test_skin_thug2", "test_skin_thug3" };
s32 gNumShadows = 1;
u32 gObjRdrFlags = 255;
static sMat33 gIdentityMat = { 1.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 1.0f };
sMat33 *gpIdentityMat = &gIdentityMat;
BOOL gbAttackSquadActive = 0;
sSfxFire *gpXplo;
sSfxFire *gpXploSmoke;
sSfxDebris *gpDebris;
static u32 prevFireStartTime;
static BOOL bStartDebris;
sBCWorld *gpMaleChars;
sBCWorld *gpFemaleChars;
sBCWorld *gpWorld;
s32 gNumLights;
sObjGame *gpGameScript;
sVec3 gStartPos;
sVec3 gEndPos;
sAnimCtrl gNevAnim;
sAnimOutput gNevOutput;
sRdrSkin *gNevSkin;
sAnimSet *gNevAnimSet;
sObjGame *gapSquads[15];
s32 gnSquads;
sObjGame *gpRangedWeapon;
u32 gnLastTime;
sObjGame *gpobjStaff;
sObjGame *gpobjStick;
sCell *gpColCells[16];
sRdrTexture *gpLogoTexture;
sRdrPrimBufEntry gTempPrimBufEntry;
sRdrPBVFSprite gTempSpriteVert[4];
sRdrPBVFLine gTempLineVert[2];
sVec3 gHalfVec;
sVec3 gShadowLightPos;
sCharShadowInfo gCharShadowInfo[32];
sBCWorld *gpShadows;
sSfxHair *gpHair;
sBCWorld *gpHairWorld;
sObjGame *gpSquadAttack;
sObjGame *gpSquaddie1;
sObjGame *gpSquaddie2;
sObjGame *gpSquaddie3;
sRdrPrimBufEntry gStallPrimBufEntry;
sRdrPBVFSprite gStallSpriteVert[4];

/*
================
StallScreen

Draws the picture with the notes on rights, which consists of 20 textures, twice: once for each picture buffer. With showMessage there
is pMessage on it, and how much memory is free
================
*/
void StallScreen(s32 showMessage, u8 *pMessage)
{
    u32 repeat;
    u32 lp;
    u32 i;
    u32 idx;
    f32 yoffset = 30.0f;
    u8 buffer[32];
    u8 bufferL[256];
    u32 freemem;
    u32 large;

    Mem_GetFree(&freemem, &large);
    itoa(freemem, buffer, 10);
    strcpy(bufferL, "Free mem - ");
    strcat(bufferL, buffer);

    for (repeat = 0; repeat < 2; repeat++) {
        Rdr_StartFrame();

        idx = 0;
        for (lp = 0; lp < 4; lp++) {
            for (i = 0; i < 5; i++) {
                memset(&gStallPrimBufEntry, 0, sizeof(gStallPrimBufEntry));
                memset(gStallSpriteVert, 0, sizeof(gStallSpriteVert));

                gStallPrimBufEntry.prim.pTexObj[0] = gpTexLegal[idx];
                Rdr_PrimSetSpriteColour(gStallSpriteVert, 255, 255, 255, 255);
                Rdr_PrimInitSpriteOrtho(&gStallPrimBufEntry);
                gStallPrimBufEntry.basicPrimType = RDR_BASICPRIMSHADER_OPAQUE;
                Rdr_PrimSetSpritePos(gStallSpriteVert, i * 128.0f, lp * 128.0f - yoffset, 128.0f, 128.0f);
                Rdr_PrimSetSpriteUV(gStallSpriteVert, 0.0f, 0.0f, 1.0f, 1.0f);
                Rdr_PrimAddSprite(RDR_PRIMBUF_SPRITE, &gStallPrimBufEntry, gStallSpriteVert);
                idx++;
            }
        }

        if (showMessage) {
            Rdr_FntPrintf(200, 300, pMessage);
            Rdr_FntPrintf(200, 332, bufferL);
        }

        Rdr_EndFrame();
    }
}

/*
================
Stall

Shows the picture with the notes on rights until the first player presses start. The message blinks on it. Nothing calls it
================
*/
void Stall(u8 *pMessage)
{
    s32 blinker = 0;
    s32 start = 0;

    while (!start) {
        if (blinker <= 0 && gRdr.frameNumber % 35 == 1) {
            blinker = 50;
        }

        StallScreen(blinker > 1, pMessage);
        blinker--;
        Inp_FrameUpdate();

        if (Inp_KeyDown(gController[0], INP_BUTTON_START)) {
            start = 1;
        }
    }
}

// nothing uses it
s32 gLevelSelectWait = 1;

/*
================
Test_Init

Loads the level that the command line names, or the one of gWorldFilename, and the characters, and puts everything into it. Then the
picture with the notes on rights stays until the first player presses start
================
*/
void Test_Init(void)
{
    s32 start = 0;
    s32 blinker = 0;

    // BUG: this sets the clock for PAL, but Platform_Init has started an NTSC picture, so it runs 0.7 per cent too fast from here on
    Timer_Init(0);
    mFnt_Init();
    ObjActive_Init();
    ObjInstanceManager_Init(20);

    if (gCmdLineParams[0][0]) {
        strcpy(gWorldFilename, gCmdLineParams[0]);
    }

    SetUpWorld("thugnav.wld", &gpMaleChars);
    SetUpWorld("nav.wld", &gpFemaleChars);
    SetUpWorld("shadows.wld", &gpShadows);

    {
        sMat33 gTestShapeMat;
        sVec3 gTestShapePos = { 0.0f, 0.0f, 0.0f };
        sVec3 colSpherePos = { 0.0f, -100.0f, 0.0f };

        Mat33_SetIdentity(&gTestShapeMat);
        SetUpWorld("hair.wld", &gpHairWorld);
        gpHair = Sfx_HairCreate(0, &BCWorld_GetAnimSet(gpHairWorld, 0)->animSkel, &gTestShapeMat, &gTestShapePos,
                (sRdrSkin *) gpHairWorld->pSkinData[2], &colSpherePos, 1.0f);
    }

    {
        sVec3 vfxPos = { -3954.0f, 899.0f, -1160.0f };

        gpXplo = Sfx_FireCreate(2, &vfxPos, NULL);
        gpXploSmoke = Sfx_FireCreate(3, &vfxPos, NULL);
        gpDebris = Sfx_DebrisCreate(0, &vfxPos, NULL);
    }

    SetUpWorld(gWorldFilename, &gpWorld);
    Test_SetupGlobalFlags();
    Ptl_Init(gStartCell);
    SetupTimers();
    Test_SetupPlayerCharacter();
    Obj_Init();
    Test_AddGameObjsToActiveList();
    Test_SetupStartCamera();
    Mem_Log();
    Test_SetupSound();
    SetAllNPCSearchSpaces();

    gpLogoTexture = Res_Load("aliaslogo.tex", NULL, "sGfxTexture");
    Rdr_TextureConstruct(gpLogoTexture);

    Cutscene_Init();
    SetupAttackSquad();
    Mem_Log();

    while (!start) {
        if (blinker <= 0 && gRdr.frameNumber % 35 == 1) {
            blinker = 50;
        }

        LegalScreen(blinker > 1);
        blinker--;

        Inp_FrameUpdate();

        if (Inp_KeyDown(gController[0], INP_BUTTON_START)) {
            start = 1;
        }
    }

    gnLastTime = Timer_GetTime();
}

/*
================
Test_Term
================
*/
void Test_Term(void)
{
    Cutscene_Term();
    ObjInstanceManager_Term();
}

/*
================
Test_ProcessInput

The buttons that work in every mode: start on the second controller opens the developers' menu and start on the first one the
game's, each in place of the other; up and down on the first one change the player's weapon
================
*/
void Test_ProcessInput(void)
{
    EPlayerWeapon eWeapon;
    sObjCharacterPlayer *pPlayer;

    Timer_StartSection(TIMER_INPUT);

    if (Inp_KeyDown(gController[1], INP_BUTTON_START)) {
        Dbg_MenuToggleDisplay();

        if (Menu_IsDisplayed()) {
            Menu_ToggleDisplay();
        }
    }

    if (Inp_KeyDown(gController[0], INP_BUTTON_START)) {
        if (Menu_IsDisplayed() & 0x1) {
            gNewGame = TRUE;
        }
        Menu_ToggleDisplay();

        if (Dbg_MenuIsDisplayed()) {
            Dbg_MenuToggleDisplay();
        }
    }

    if (Menu_IsDisplayed()) {
        char tempStr[1024];

        sprintf(tempStr, "- GAME PAUSED -");
        Rdr_FntPrintf(280, 240, tempStr);
    }

    if (gUsePlayerCharacter) {
        pPlayer = ((sObjCharacter *) ((sObjInteractive *) gpPlayerCharacter->pInfo)->pInfo)->pInfo;
        eWeapon = pPlayer->eWeapon;

        if (Inp_KeyDown(gController[0], INP_BUTTON_UP)) {
            eWeapon++;
        } else if (Inp_KeyDown(gController[0], INP_BUTTON_DOWN)) {
            eWeapon--;
        }

        if (eWeapon == -1) {
            eWeapon = PLAYER_WEAPON_LONG;
        }
        if (eWeapon == PLAYER_WEAPON_RANGED) {
            eWeapon = PLAYER_WEAPON_NONE;
        }

        if (eWeapon != pPlayer->eWeapon) {
            pPlayer->eWeapon = eWeapon;

            switch (eWeapon) {
            case PLAYER_WEAPON_NONE:
                ObjCharacter_SetRightHandObj(gpPlayerCharacter, NULL);
                break;
            case PLAYER_WEAPON_SHORT:
                ObjCharacter_SetRightHandObj(gpPlayerCharacter, gpobjStick);
                break;
            case PLAYER_WEAPON_LONG:
                ObjCharacter_SetRightHandObj(gpPlayerCharacter, gpobjStaff);
                break;
            }
        }
    }

    if (gUsePlayerCharacter) {
        GetCurrentColCells(gpPlayerCharacter, gpColCells, &gNumColCells);
        Ptl_SetCurrentCell(gpPlayerCharacter->pCell);
    }

    Timer_StopSection(TIMER_INPUT);
}

/*
================
Test_SetupGlobalFlags

Leaves out what the loaded level has no data for: the player without collision, the enemies without waypoints or patrols, the
shadows without shadow skins
================
*/
static void Test_SetupGlobalFlags(void)
{
    if (!gpWorld->pCollisionData) {
        gUsePlayerCharacter = FALSE;
        gUseAICharacters = FALSE;
    }

    if (!gpWorld->pWayPointData || !gpWorld->pPatrolData) {
        gUseAICharacters = FALSE;
    }

    if (!strcasecmp(gWorldFilename, "testrooms.wld")) {
        Vec3_Set(&gFreeCamStartPos, -1300.0f, 80.0f, 1200.0f);
        Vec3_Set(&gPlayerCharacterPos, 0.0f, 0.0f, 0.0f);
        gStartCell = 0;
    }

    if (!gpShadows || !gpShadows->pShadowSkinData) {
        gbDrawShadow = FALSE;
    }
}

/*
================
Test_SetupAIScript

Makes the object that runs the level's script. Nothing calls it
================
*/
static void Test_SetupAIScript(void)
{
    if (gUseAICharacters) {
        ObjObjectScripted_Create(&gpGameScript);
        strcpy(gpGameScript->name, "gamescript");
        Scr_Setup("ai_area1.asb", gpGameScript);
        ObjActive_AddObj(gpGameScript);
    }
}

/*
================
Test_SetupPlayerCharacter

Puts the player's character at the start of the level, with the light that throws its shadow
================
*/
static void Test_SetupPlayerCharacter(void)
{
    sObjCharacter *pChar;

    if (gUsePlayerCharacter) {
        ObjPlayer_Create(&gpPlayerCharacter);
        ObjPlayer_Init(gpPlayerCharacter, BCWorld_GetSkin(gpFemaleChars, 0), BCWorld_GetAnimSet(gpFemaleChars, 0));
        ObjCharacter_SetAnimation(gpPlayerCharacter, 0, TRUE);
        strcpy(gpPlayerCharacter->name, "PlayerCharacter");
        ObjCharacter_SetStartPosition(gpPlayerCharacter, &gPlayerCharacterPos, gpIdentityMat);
        gpPlayerCharacter->pCell = (sCell *) ((u32) gpWorld->pCellData + gpWorld->pCellData[gStartCell + 1]);
        Ptl_SetCurrentCell(gpPlayerCharacter->pCell);

        pChar = ((sObjInteractive *) gpPlayerCharacter->pInfo)->pInfo;
        Vec3_Add(&pChar->camTargetPos, &gpPlayerCharacter->pos, &pChar->colData.vColOffset);
        pChar->camTargetPos.y += pChar->colData.vColVol.y;
        Vec3_AddEq(&pChar->camTargetPos, &pChar->camTargetPosOffset);

        ObjActive_AddObj(gpPlayerCharacter);

        {
            sCharShadowInfo *pCharSI = &gCharShadowInfo[0];

            Vec3_Copy(&pCharSI->shadowLightPos, pChar->apvJointPos[1]);
            Vec3_AddEq(&pCharSI->shadowLightPos, &gShadowLightInitOffset);
            pCharSI->pChar = pChar;
            pCharSI->shadowVolIndex = 0;
        }
    }
}

/*
================
Test_SetupEnemyCharacters

Makes three enemies at fixed places, and their squad. Nothing calls it: the level's own objects are used, see
Test_AddGameObjsToActiveList
================
*/
static void Test_SetupEnemyCharacters(void)
{
    if (gUseAICharacters) {
        ObjCharacterNPC_Create(&gpActionCharacter1);
        ObjCharacterNPC_Init(gpActionCharacter1, BCWorld_GetSkin(gpMaleChars, 0), BCWorld_GetAnimSet(gpMaleChars, 0));
        ObjCharacter_SetAnimation(gpActionCharacter1, 0, TRUE);
        ObjCharacter_SetStartPosition(gpActionCharacter1, &gActionCharacter1Pos, gpIdentityMat);
        strcpy(gpActionCharacter1->name, "ActionCharacter1");
        gpActionCharacter1->pCell = (sCell *) ((u32) gpWorld->pCellData + gpWorld->pCellData[gStartCellNPC1 + 1]);
        ObjActive_AddObj(gpActionCharacter1);

        ObjCharacterNPC_Create(&gpActionCharacter2);
        ObjCharacterNPC_Init(gpActionCharacter2, BCWorld_GetSkin(gpMaleChars, 1), BCWorld_GetAnimSet(gpMaleChars, 0));
        ObjCharacter_SetAnimation(gpActionCharacter2, 0, TRUE);
        ObjCharacter_SetStartPosition(gpActionCharacter2, &gActionCharacter2Pos, gpIdentityMat);
        strcpy(gpActionCharacter2->name, "ActionCharacter2");
        gpActionCharacter2->pCell = (sCell *) ((u32) gpWorld->pCellData + gpWorld->pCellData[gStartCellNPC2 + 1]);
        ObjActive_AddObj(gpActionCharacter2);

        ObjCharacterNPC_Create(&gpActionCharacter3);
        ObjCharacterNPC_Init(gpActionCharacter3, BCWorld_GetSkin(gpMaleChars, 2), BCWorld_GetAnimSet(gpMaleChars, 0));
        ObjCharacter_SetAnimation(gpActionCharacter3, 0, TRUE);
        ObjCharacter_SetStartPosition(gpActionCharacter3, &gActionCharacter3Pos, gpIdentityMat);
        strcpy(gpActionCharacter3->name, "ActionCharacter3");
        gpActionCharacter3->pCell = (sCell *) ((u32) gpWorld->pCellData + gpWorld->pCellData[gStartCellNPC3 + 1]);
        ObjActive_AddObj(gpActionCharacter3);

        SetupAgentStuff();
        ObjActive_AddObj(gpActionAgentSquad);
    }
}

/*
================
Test_AddGameObjsToActiveList

Goes through the objects of the loaded level: makes a squad of all enemies who begin in the same room, puts everything else on the list of
active objects, and gives each character a light for its shadow. The enemies come on the list later, see Test_UpdateGameObjsInActiveList
================
*/
static void Test_AddGameObjsToActiveList(void)
{
    u32 objNum = 0;
    sObjGame *pObjGame;
    sObjSquad *pSquad;

    ObjActive_GetObjGameActiveList();

    Thug_SetupCombatMoves();
    Master_SetupCombatMoves();

    pObjGame = Obj_GetByIndex(objNum);
    while (pObjGame) {
        if (Obj_IsCharacterNPC(pObjGame)) {
            sObjCharacter *pChar = ((sObjInteractive *) pObjGame->pInfo)->pInfo;
            sObjCharacterNPC *pCharNPC = pChar->pInfo;
            s32 i;
            char szName[128];

            if (pChar->pAnimSet && pChar->pSkin) {
                strcpy(szName, pObjGame->name);
                szName[strlen(szName) - 2] = '\0';
                strlwr(szName);

                for (i = 0; i < gnSquads; i++) {
                    if (gapSquads[i]->pCell == pObjGame->pCell) {
                        pSquad = ((sObjObject *) ((sObjInteractive *) gapSquads[i]->pInfo)->pInfo)->pInfo;
                        pCharNPC->pSquad = pSquad;
                        break;
                    }
                }

                if (i == gnSquads) {
                    if (i < 15) {
                        ObjSquad_Create(&gapSquads[i]);
                        ObjSquad_Init(gapSquads[gnSquads]);
                        strcpy(gapSquads[gnSquads]->name, szName);
                        gapSquads[gnSquads]->pCell = pObjGame->pCell;

                        pSquad = ((sObjObject *) ((sObjInteractive *) gapSquads[gnSquads]->pInfo)->pInfo)->pInfo;
                        pSquad->iNumNodes = GetNumPatrolPoints();
                        pSquad->pPatrolPath = GetPatrolPoints();
                        pSquad->iNumSquadAgents = 0;

                        pCharNPC->pSquad = pSquad;

                        if (gabCharacterNPCSkeleton[pCharNPC->eNPCType] == CHAR_SKELETON_BASIC_MALE) {
                            ObjSquad_SetBehaviourRule(pSquad, ThugSquad_Rule);
                        } else {
                            ObjSquad_SetBehaviourRule(pSquad, MasterSquad_Rule);
                        }

                        ObjActive_AddObj(gapSquads[gnSquads]);
                        gnSquads++;
                    }
                }
            }
        } else {
            ObjActive_AddObj(pObjGame);
        }

        {
            u32 i;

            if (Obj_IsCharacter(pObjGame)) {
                sObjCharacter *pChar = ((sObjInteractive *) pObjGame->pInfo)->pInfo;
                sCharShadowInfo *pCharSI = &gCharShadowInfo[gNumShadows];

                Vec3_Copy(&pCharSI->shadowLightPos, pChar->apvJointPos[1]);
                Vec3_AddEq(&pCharSI->shadowLightPos, &gShadowLightInitOffset);
                pCharSI->pChar = pChar;

                for (i = 0; i < 5; i++) {
                    if (!strcasecmp((char *) pChar->pSkin->name, gShadowNamesList[i])) {
                        pCharSI->shadowVolIndex = i;
                        break;
                    }
                }

                gNumShadows++;
            }
        }

        objNum++;
        pObjGame = Obj_GetByIndex(objNum);
    }
}

/*
================
Test_UpdateGameObjsInActiveList

Wakes the enemies who are about as high as the player, on the same floor, and lets those sleep who are further above or below. A sleeping
enemy isn't on the list of active objects nor in its squad
================
*/
static void Test_UpdateGameObjsInActiveList(void)
{
    u32 objNum = 0;
    sObjGame *pObjGame;
    f32 testYMax;
    f32 testYMin;
    sObjCharacter *pChar;

    ObjActive_GetObjGameActiveList();

    pChar = ((sObjInteractive *) gpPlayerCharacter->pInfo)->pInfo;
    testYMax = gpPlayerCharacter->pos.y + pChar->colData.vColOffset.y + pChar->colData.vColVol.y * 3.0f;
    testYMin = gpPlayerCharacter->pos.y + pChar->colData.vColOffset.y - pChar->colData.vColVol.y * 3.0f;

    pObjGame = Obj_GetByIndex(objNum);
    while (pObjGame) {
        if (Obj_IsCharacterNPC(pObjGame)) {
            sObjCharacterNPC *pCharNPC = ((sObjCharacter *) ((sObjInteractive *) pObjGame->pInfo)->pInfo)->pInfo;

            if (pCharNPC->pSquad) {
                if (pObjGame->pos.y > testYMin && pObjGame->pos.y < testYMax) {
                    if (!(pObjGame->status & OBJ_STATUS_ACTIVE)) {
                        sObjSquad *pSquad = pCharNPC->pSquad; // our name

                        ObjActive_AddObj(pObjGame);
                        pSquad->pSquadAgents[pSquad->iNumSquadAgents] = pObjGame;
                        pSquad->iNumSquadAgents++;
                        ObjCharacterNPC_Reset(pObjGame);
                    }
                } else if (pObjGame->status & OBJ_STATUS_ACTIVE) {
                    sObjSquad *pSquad = pCharNPC->pSquad;
                    u32 squadAgentNum = 0;

                    AgentCollision_ClearAvoidanceList(pObjGame);

                    while (pCharNPC->pSquad->pSquadAgents[squadAgentNum] != pObjGame) {
                        squadAgentNum++;
                    }

                    while (squadAgentNum < pSquad->iNumSquadAgents - 1) {
                        pSquad->pSquadAgents[squadAgentNum] = pSquad->pSquadAgents[squadAgentNum + 1];
                        squadAgentNum++;
                    }

                    pSquad->pSquadAgents[squadAgentNum] = NULL;
                    pSquad->iNumSquadAgents--;
                    ObjActive_RemoveObj(pObjGame);
                }
            }
        }

        objNum++;
        pObjGame = Obj_GetByIndex(objNum);
    }
}

/*
================
Test_SetupStartCamera

Begins with the camera behind the player, or with one that flies freely when there is no player
================
*/
static void Test_SetupStartCamera(void)
{
    if (!gUsePlayerCharacter) {
        sCamTransInfo camTransInfo;

        Vec3_Copy(&gFreeCamPos, &gFreeCamStartPos);
        gFreeCamRot.x = 0;
        gFreeCamRot.y = DEG2ANGLE_65536(270.0f);
        gFreeCamRot.z = 0;

        camTransInfo.type = CAM_TRANS_CUT;
        camTransInfo.follow = CAM_FOLLOW_LOOK_AT;
        camTransInfo.nextMode = CAM_MODE_FREE;
        camTransInfo.controller = 1;
        camTransInfo.pObjCamera = NULL;
        camTransInfo.pObjTarget = NULL;
        Cam_SetTrans(&camTransInfo);
    } else {
        sCamTransInfo camTransInfo;

        camTransInfo.type = CAM_TRANS_CUT;
        camTransInfo.follow = CAM_FOLLOW_LOOK_AT;
        camTransInfo.nextMode = CAM_MODE_FOLLOW;
        camTransInfo.controller = 1;
        camTransInfo.pObjTarget = gpPlayerCharacter;
        camTransInfo.pObjCamera = NULL;
        Cam_SetTrans(&camTransInfo);
    }

    ObjActive_FindBySubType(2, gpDbgCameraObj, &gDbgNumCameraObjs);
}

/*
================
Test_SetupSound

Loads the samples and starts the level's music
================
*/
static void Test_SetupSound(void)
{
    u8 *pSoundLoadBuffer;
    u8 *pBufferPos;
    s32 len;

    pSoundLoadBuffer = Mem_Malloc(0x140000, "Sound Load Buffer");
    pBufferPos = pSoundLoadBuffer;

    Res_PureLoadAll(pBufferPos, "frontend.all", &len);
    pBufferPos += (len + 31) / 32 * 32;
    Res_PureLoadAll(pBufferPos, "demo.all", &len);
    pBufferPos += (len + 31) / 32 * 32;
    Res_PureLoadAll(pBufferPos, "fightSFX.all", &len);

    Snd_LoadSamplesInit();

    Snd_StreamStop(0);
    Snd_StreamPlay(gStream[0], "Alias.ads", TRUE);
    Snd_StreamSetVolume(0, 100);

    Mem_Free(pSoundLoadBuffer);
}

/*
================
Test_NewGame

Begins again: with gRestart at the start of the level, otherwise a few steps in front of the camera
================
*/
static void Test_NewGame(void)
{
    if (gUsePlayerCharacter) {
        sObjCharacter *pChar = ((sObjInteractive *) gpPlayerCharacter->pInfo)->pInfo;

        if (gRestart) {
            sCamTransInfo camTransInfo;
            sCell *pCell;

            pCell = (sCell *) ((u32) gpWorld->pCellData + gpWorld->pCellData[gStartCell + 1]);
            Vec3_Set(&pChar->colData.vVelocity, 0.0f, 0.0f, 0.0f);
            pChar->colData.fSpeed = 0.0f;
            pChar->colData.fDownSpeed = 0.0f;
            Ptl_SetCurrentCell(pCell);
            ObjCharacter_SetPosition(gpPlayerCharacter, &gPlayerCharacterPos);
            gpPlayerCharacter->pCell = pCell;

            camTransInfo.type = CAM_TRANS_CUT;
            camTransInfo.follow = CAM_FOLLOW_LOOK_AT;
            camTransInfo.nextMode = CAM_MODE_FOLLOW;
            camTransInfo.controller = 1;
            camTransInfo.pObjTarget = gpPlayerCharacter;
            camTransInfo.pObjCamera = NULL;
            Cam_SetTrans(&camTransInfo);
            Cam_Reinit();

            gNewGame = FALSE;
        } else {
            sVec3 frontVec;

            Vec3_Set(&pChar->colData.vVelocity, 0.0f, 0.0f, 0.0f);
            pChar->colData.fSpeed = 0.0f;
            pChar->colData.fDownSpeed = 0.0f;

            Vec3_Copy(&frontVec, (sVec3 *) &gpCamera->mat.Zx);
            Vec3_Scale(&frontVec, 500.0f);
            Vec3_AddEq(&frontVec, &gpCamera->pos);
            frontVec.y += 85.0f;
            ObjCharacter_SetPosition(gpPlayerCharacter, &frontVec);

            gNewGame = FALSE;
        }

        gRestart = FALSE;
    }

    if (gUseAICharacters) {
        AgentUtil_ResetAllCharacters();
    }
}

/*
================
Test_DrawInfo

Draws into the level what is switched on in the developers' menu: collision, axes, edges, waypoints, patrols, portals
================
*/
static void Test_DrawInfo(void)
{
    if (gpDbgDataInfoGeomCol->showCollision) {
        if (gpDbgDataInfoGeomCol->showCollision == 0xFFFFFFFF) {
            u32 cellNum;

            for (cellNum = 0; cellNum < gpWorld->pCellData[0]; cellNum++) {
                sCell *pCell = (sCell *) ((u32) gpWorld->pCellData + gpWorld->pCellData[cellNum + 1]);

                Col_DrawAllColTrisAndQuads(pCell, gpDbgDataInfoGeomCol->showNormals);
                if (gUsePlayerCharacter) {
                    Col_DrawGrid(pCell, gpPlayerCharacter);
                } else {
                    Col_DrawGrid(pCell, NULL);
                }
            }
        } else if (gpDbgDataInfoGeomCol->showCollision == 1) {
            if (gUsePlayerCharacter) {
                Col_DrawAllColTrisAndQuads(gpPlayerCharacter->pCell, gpDbgDataInfoGeomCol->showNormals);
                Col_DrawGrid(gpPlayerCharacter->pCell, gpPlayerCharacter);
            } else {
                Col_DrawAllColTrisAndQuads((sCell *) ((u32) gpWorld->pCellData + gpWorld->pCellData[1]), gpDbgDataInfoGeomCol->showNormals);
                Col_DrawGrid((sCell *) ((u32) gpWorld->pCellData + gpWorld->pCellData[1]), NULL);
            }
        } else {
            sCell *pCell = (sCell *) ((u32) gpWorld->pCellData + gpWorld->pCellData[gpDbgDataInfoGeomCol->showCollision - 1]);

            Col_DrawAllColTrisAndQuads(pCell, gpDbgDataInfoGeomCol->showNormals);
            if (gUsePlayerCharacter) {
                Col_DrawGrid(pCell, gpPlayerCharacter);
            } else {
                Col_DrawGrid(pCell, NULL);
            }
        }

        Col_DrawAllDynamicColTrisAndQuads(gpDbgDataInfoGeomCol->showNormals);

        if (gUsePlayerCharacter) {
            sObjCharacter *pChar = ((sObjInteractive *) gpPlayerCharacter->pInfo)->pInfo;
            sVec3 pos;
            sMat33 identityMat;
            sRdrRGBA colour = { 0, 175, 175, 255 };

            Vec3_Add(&pos, &gpPlayerCharacter->pos, &pChar->colData.vColOffset);
            Mat33_SetIdentity(&identityMat);
            Dbg_DrawBoxCentred(&pos, &identityMat, pChar->colData.vColVol.x * 2.0f, pChar->colData.vColVol.z * 2.0f, pChar->colData.vColVol.y * 2.0f,
                    &colour);
        }
    }

    if (gpDbgDataInfo->showAxes) {
        Dbg_DrawAxes(200.0f);
    }

    if (gpDbgDataInfoGeomCol->showEdges) {
        if (gpDbgDataInfoGeomCol->showEdges == 0xFFFFFFFF) {
            u32 cellNum;

            for (cellNum = 0; cellNum < gpWorld->pCellData[0]; cellNum++) {
                sCell *pCell = (sCell *) ((u32) gpWorld->pCellData + gpWorld->pCellData[cellNum + 1]);

                Col_DrawDropEdges(pCell);
                Col_DrawPeerEdges(pCell);
            }
        } else if (gpDbgDataInfoGeomCol->showEdges == 1) {
            if (gUsePlayerCharacter) {
                Col_DrawDropEdges(gpPlayerCharacter->pCell);
                Col_DrawPeerEdges(gpPlayerCharacter->pCell);
            } else {
                Col_DrawDropEdges((sCell *) ((u32) gpWorld->pCellData + gpWorld->pCellData[1]));
                Col_DrawPeerEdges((sCell *) ((u32) gpWorld->pCellData + gpWorld->pCellData[1]));
            }
        } else {
            sCell *pCell = (sCell *) ((u32) gpWorld->pCellData + gpWorld->pCellData[gpDbgDataInfoGeomCol->showEdges - 1]);

            Col_DrawDropEdges(pCell);
            Col_DrawPeerEdges(pCell);
        }
    }

    if (gpDbgDataAI->showBehaviour) {
        AgentUtil_DisplayAgentStuff();
    }

    if (gpDbgDataAI->showGeomSS) {
        DrawAllSearchSpaces();
    }

    if (gpDbgDataAI->showObjSS) {
        SearchSpace_Draw(&gObjectSearchSpace);
    }

    if (gpDbgDataAI->showPatrol) {
        PatrolNodes_Draw();
    }

    if (gpDbgDataInfo->showCombat) {
        ObjPlayer_DrawTargetBoxes(gpPlayerCharacter);
    }

    if (gpDbgDataInfoGeomCol->showPortals) {
        u32 portalNum;
        u32 startPortal;
        u32 endPortal;

        if (gpDbgDataInfoGeomCol->showPortals == 0xFFFFFFFF) {
            startPortal = 0;
            endPortal = gpWorld->pCellData[gpWorld->pCellData[0] + 1];
        } else if (gpDbgDataInfoGeomCol->showPortals == 1) {
            startPortal = 0;
            endPortal = 1;
        } else {
            startPortal = gpDbgDataInfoGeomCol->showPortals - 2;
            endPortal = gpDbgDataInfoGeomCol->showPortals - 1;
        }

        for (portalNum = startPortal; portalNum < endPortal; portalNum++) {
            sPortal *pPortal = (sPortal *) ((u32) gpWorld->pCellData + gpWorld->pCellData[portalNum + gpWorld->pCellData[0] + 2]);
            sRdrRGBA clr = { 255, 255, 0, 255 };

            Dbg_DrawLine(&pPortal->colQuad.v[0], &pPortal->colQuad.v[1], &clr);
            Dbg_DrawLine(&pPortal->colQuad.v[1], &pPortal->colQuad.v[2], &clr);
            Dbg_DrawLine(&pPortal->colQuad.v[2], &pPortal->colQuad.v[3], &clr);
            Dbg_DrawLine(&pPortal->colQuad.v[3], &pPortal->colQuad.v[0], &clr);
        }
    }
}

/*
================
Test_RenderCharShadow

Draws the shadow of a character. The light for the player's shadow moves slowly towards the best light near the player, and stays within a
range of distances and heights; all other characters use the same one
================
*/
void Test_RenderCharShadow(sCharShadowInfo *pCharSI)
{
    sObjCharacter *pChar = pCharSI->pChar;
    sObjOldLight *pShadowLight = NULL;
    sObjOldLight *pLight;
    u32 i;
    f32 h;
    f32 hCur = 0.0f;
    f32 dist;
    static f32 htFac = 0.0f;
    static f32 dirFac = 1.0f;
    sVec3 v0;
    sVec3 v1;
    f32 maxHt;
    f32 minHt;
    sRdrDSV *pDSV; // our name
    static f32 lightPosInterpolationFac = 0.01f;
    static f32 minMoveDist = 1000.0f;
    static f32 minZ = 400.0f;
    static f32 minY = 400.0f;
    static f32 maxZ = 600.0f;
    static f32 maxY = 600.0f;

    if (!gbDrawShadow) {
        return;
    }

    if (pChar == ((sObjInteractive *) gpPlayerCharacter->pInfo)->pInfo) {
        for (i = 0; i < 2; i++) {
            pLight = pChar->lightInfo.aActiveLights[i];
            h = 0.0f;

            if (pLight) {
                dist = pLight->pRdrLight->worldPos.y - pChar->animCtrl.vCurPos.y;
                h += dist * htFac;

                Vec3_Sub(&v0, &pLight->pRdrLight->worldPos, &pChar->animCtrl.vCurPos);
                Vec3_Sub(&v1, &gpCamera->pos, &pChar->animCtrl.vCurPos);
                Vec3_Normalise(&v0);
                Vec3_Normalise(&v1);

                h += Vec3_Dot(&v0, &v1) * dirFac;

                if (h > hCur) {
                    pShadowLight = pLight;
                    hCur = h;
                }
            }
        }

        // BUG: h goes on from the light before in both of these, it isn't set back to 0 as in the loop
        pLight = pChar->lightInfo.pLightIn;
        if (pLight) {
            dist = pLight->pRdrLight->worldPos.y - pChar->animCtrl.vCurPos.y;
            h += dist * htFac;

            Vec3_Sub(&v0, &pLight->pRdrLight->worldPos, &pChar->animCtrl.vCurPos);
            Vec3_Sub(&v1, &gpCamera->pos, &pChar->animCtrl.vCurPos);
            Vec3_Normalise(&v0);
            Vec3_Normalise(&v1);

            h += Vec3_Dot(&v0, &v1) * dirFac;

            if (h > hCur) {
                pShadowLight = pLight;
                hCur = h;
            }
        }

        pLight = pChar->lightInfo.pLightOut;
        if (pLight) {
            dist = pLight->pRdrLight->worldPos.y - pChar->animCtrl.vCurPos.y;
            h += dist * htFac;

            Vec3_Sub(&v0, &pLight->pRdrLight->worldPos, &pChar->animCtrl.vCurPos);
            Vec3_Sub(&v1, &gpCamera->pos, &pChar->animCtrl.vCurPos);
            Vec3_Normalise(&v0);
            Vec3_Normalise(&v1);

            h += Vec3_Dot(&v0, &v1) * dirFac;

            if (h > hCur) {
                pShadowLight = pLight;
            }
        }

        if (pShadowLight) {
            if (Vec3_Dot(&pChar->animCtrl.pAnim->vTotalDistance, &pChar->animCtrl.pAnim->vTotalDistance) > minMoveDist) {
                Vec3_Sub(&v0, &pShadowLight->pRdrLight->worldPos, &pCharSI->shadowLightPos);
                Vec3_Scale(&v0, lightPosInterpolationFac);
                Vec3_AddEq(&pCharSI->shadowLightPos, &v0);
            }

            Vec3_Sub(&v0, &pCharSI->shadowLightPos, &pChar->animCtrl.vCurPos);
            dist = -Vec3_Dot(&v0, (sVec3 *) &gpCamera->mat.Zx);

            if (dist < minZ) {
                dist = minZ - dist;
            } else if (dist > maxZ) {
                dist = maxZ - dist;
            } else {
                dist = 0.0f;
            }

            Vec3_Scale(&v1, dist);
            Vec3_AddEq(&pCharSI->shadowLightPos, &v1);

            if (v0.y < minY) {
                pCharSI->shadowLightPos.y += minY - v0.y;
            } else if (v0.y > maxY) {
                pCharSI->shadowLightPos.y += maxY - v0.y;
            }
        }
    } else {
        Vec3_Copy(&pCharSI->shadowLightPos, &gCharShadowInfo[0].shadowLightPos);
    }

    maxHt = minHt = pChar->apvJointPos[1]->y;
    for (i = 0; i < 6; i++) {
        maxHt = MAX(pChar->apvJointPos[i]->y, maxHt);
        minHt = MIN(pChar->apvJointPos[i]->y, minHt);
    }

    pDSV = BCWorld_GetShadowSkin(gpShadows, pCharSI->shadowVolIndex);
    SetupSkinMatrices(&pChar->animOutput, &pChar->pAnimSet->animSkel);
    Rdr_DSVRenderSkin(pDSV, (sRdrLight *) &pCharSI->shadowLightPos, &pChar->animCtrl.vCurPos, (maxHt - minHt) * 0.5f, gDSVStretch);
}

/*
================
Test_RenderWorld

Draws the level's rooms and then the shadows of the characters
================
*/
static void Test_RenderWorld(void)
{
    sMat33 mat;
    u32 i;
    u32 j;

    Rdr_TransformsSetView();
    Mat33_SetIdentity(&mat);
    Rdr_StartFrame();

    if (gpDbgDataDebug->renderPortals) {
        Ptl_UpdateCellsVisibility();
        Ptl_RenderVisibleCells();
    } else {
        for (i = 0; i < BCWorld_GetNumRdrShapes(gpWorld); i++) {
            sBCShape *pBCShape = BCWorld_GetBCShape(gpWorld, i); // our name

            Ptl_RenderBCShape(pBCShape);
        }
    }

    Rdr_DSVStartFrame();

    for (i = 0; i < ObjActive_GetNumActiveObj(); i++) {
        sObjGame *pObjGame = ObjActive_GetGameObj(i);

        if (Obj_IsCharacter(pObjGame)) {
            sObjCharacter *pChar = ((sObjInteractive *) pObjGame->pInfo)->pInfo;

            if (Ptl_IsCellVisible(pObjGame->pCell)) {
                j = 0;
                while (TRUE) {
                    sCharShadowInfo *pCharSI = &gCharShadowInfo[j];

                    if (!pCharSI->pChar) {
                        break;
                    }
                    if (pCharSI->pChar == pChar) {
                        Test_RenderCharShadow(pCharSI);
                        break;
                    }
                    j++;
                }
            }
        }
    }

    Rdr_DSVEndFrame();

    if (!dbugShadow && gbDrawShadow) {
        Rdr_CopyShadowToAlpha(128);
        Rdr_ApplyShadowBuffer();
    }

    Rdr_AddDmaFlushRefDirect(RDR_DMA_VIF1, &gRdr_FsAA.backEnv, gRdr_FsAA.backEnv.gifTag.NLOOP + 1);
    gRdr.currBasicPrim = NUM_PRIM_BASIC_TYPES; // none
}

/*
================
Test_RenderDynob

Draws the level's animated objects where they were built. Nothing calls it
================
*/
static void Test_RenderDynob(void)
{
    sMat33 mat;
    sVec3 offset = { 0.0f, 0.0f, 0.0f };
    u32 j;
    u32 i;
    u32 *pDynob;
    u32 numDynobs; // our name
    u32 numShapes; // our name

    if (!gpWorld->pDynobData) {
        return;
    }

    numDynobs = BCWorld_GetNumDynobs(gpWorld);
    Mat33_SetIdentity(&mat);

    for (j = 0; j < numDynobs; j++) {
        pDynob = BCWorld_GetDynob(gpWorld, j);
        numShapes = BCWorld_GetNumDynobShapes(pDynob);

        for (i = 0; i < numShapes; i++) {
            Rdr_ShapeRender(BCWorld_GetDynobShape(pDynob, i), &mat, &offset);
        }
    }
}

/*
================
Test_Culling

Tests the sphere around a shape against what the camera sees. Sets 0x4000 in its flags if it can't be seen, and 4 if nothing of it has
to be cut off at the edges of the picture. Nothing calls it, Ptl_TestCul is the same
================
*/
static void Test_Culling(sRdrShape *pShape, sMat33 *pMat, sVec3 *pPos)
{
    u32 bClipEnabled;
    sVec3 pos;

    pShape->flags = 0;

    Vec3_MulMat(&pos, &pShape->offsetC, pMat);
    Vec3_AddEq(&pos, pPos);
    if (Rdr_SphereViewConeReject(&pos, pShape->radius, &bClipEnabled)) {
        pShape->flags |= 0x4000;
    }
    if (!bClipEnabled) {
        pShape->flags |= 4;
    }
}

/*
================
SetupTimers

Names the parts of a frame whose time is measured, for DisplayTimerInfo
================
*/
static void SetupTimers(void)
{
    Timer_InitSection(TIMER_INPUT, "Input");
    Timer_InitSection(TIMER_MENU, "Menu Display");
    Timer_InitSection(TIMER_CAMERA, "Camera Update");
    Timer_InitSection(TIMER_OBJ_LIST_UPDATE, "Object Update");
    Timer_InitSection(TIMER_COLLISION, "Collision");
    Timer_InitSection(TIMER_PC_UPDATE, "PC Update");
    Timer_InitSection(TIMER_NPC_UPDATE, "NPC Update");
    Timer_InitSection(TIMER_CHAR_DECISION, "Char Decision");
    Timer_InitSection(TIMER_CHAR_FACING, "Char Facing");
    Timer_InitSection(TIMER_CHAR_MOVEMENT, "Char Movement");
    Timer_InitSection(TIMER_CHAR_ANIMATION, "Char Anim");
    Timer_InitSection(TIMER_CHAR_TEST1, "Char Test 1");
    Timer_InitSection(TIMER_CHAR_TEST2, "Char Test 2");
    Timer_InitSection(TIMER_CHAR_TEST3, "Char Test 3");
    Timer_InitSection(TIMER_CHAR_TEST4, "Char Test 4");
}

/*
================
DisplayGameInfo

Writes on the picture what is switched on in the developers' menu: missing data of the level, positions, times, the camera
================
*/
static void DisplayGameInfo(void)
{
    char tempStr[1024];

    if (gpDbgDataDebug->showWarning) {
        if (!gpWorld->pCollisionData) {
            sprintf(tempStr, "NO COLLISION DATA");
            Rdr_FntPrintf(450, 20, tempStr);
        }

        if (!gpWorld->pPatrolData) {
            sprintf(tempStr, "NO PATROL POINTS");
            Rdr_FntPrintf(250, 20, tempStr);
        }

        if (!gpWorld->pWayPointData) {
            sprintf(tempStr, "NO WAYPOINTS");
            Rdr_FntPrintf(20, 20, tempStr);
        }
    }

    if (gpDbgDataDebug->showPos) {
        sprintf(tempStr, "CAM: %.2f %.2f %.2f - %d %d %d", gpCamera->pos.x, gpCamera->pos.y, gpCamera->pos.z, gFreeCamRot.x, gFreeCamRot.y,
                gFreeCamRot.z);
        Rdr_FntPrintf(20, 400, tempStr);

        if (gUsePlayerCharacter) {
            sprintf(tempStr, "PLYR: %.2f %.2f %.2f", gpPlayerCharacter->pos.x, gpPlayerCharacter->pos.y, gpPlayerCharacter->pos.z);
            Rdr_FntPrintf(20, 420, tempStr);
        }
    }

    if (gpDbgDataDebug->showTimer) {
        DisplayTimerInfo(20, 20);
    }

    if (gpDbgDataDebug->showCamera) {
        Cam_DisplayDebugInfo();
    }

    if (gpDbgDataDebug->showPos) {
        if (gUsePlayerCharacter) {
            u32 cellNum;
            f32 offset = 0.0f;
            sCell *pCamCell = Ptl_GetCurrentCell();

            sprintf(tempStr, "Plyr Cell: 0x%x", gpPlayerCharacter->pCell->index);
            Rdr_FntPrintf(150, 360, tempStr);

            sprintf(tempStr, "Cam Cell:  0x%x", pCamCell->index);
            Rdr_FntPrintf(150, 380, tempStr);

            for (cellNum = 0; cellNum < gNumColCells; cellNum++) {
                sCell *pCell = gpColCells[cellNum];

                sprintf(tempStr, "Col Cell: 0x%x", pCell->index);
                Rdr_FntPrintf(20, offset + 360.0f, tempStr);
                offset += 20.0f;
            }
        }
    }
}

/*
================
DisplayTimerInfo

Writes the table of times from (sx, sy) on: the frame rate, a frame's time and the processor's part of it, and for each part of a frame that
SetupTimers has named the time of one call and of all calls, each with the highest and the average
================
*/
static void DisplayTimerInfo(u32 sx, u32 sy)
{
    u32 i;
    u32 yPos;
    u32 xPos;
    char tempStr[1024];

    yPos = sy;
    xPos = sx;

    sprintf(tempStr, "FPS : %3.1f (Worst %3.1f)", Timer_GetFrameRate(), Timer_GetFrameMinRate());
    Rdr_FntPrintf(xPos, yPos, tempStr);
    yPos += 22;

    sprintf(tempStr, "Frame Time : %.0f (Worst %.0f)", (f32) Timer_GetFrameTime(), (f32) Timer_GetFrameMaxTime());
    Rdr_FntPrintf(sx, yPos, tempStr);
    yPos += 22;

    sprintf(tempStr, "CPU Time : %.0f (Worst %.0f)", (f32) Timer_GetFrameCpuTime(), (f32) Timer_GetFrameMaxCpuTime());
    Rdr_FntPrintf(sx, yPos, tempStr);
    yPos += 32;

    ShowNPCInfo(sx, sy);

    sprintf(tempStr, "Each");
    Rdr_FntPrintf(sx, yPos, tempStr);
    xPos = sx + 150;

    sprintf(tempStr, "Total");
    Rdr_FntPrintf(xPos, yPos, tempStr);
    xPos = sx + 300;

    sprintf(tempStr, "Name");
    Rdr_FntPrintf(xPos, yPos, tempStr);
    yPos += 22;

    for (i = 0; i < TIMER_NUM_SECTIONS; i++) {
        u32 used = Timer_IsSectionUsed(i);

        if (used && used != -1) {
            xPos = sx;

            sprintf(tempStr, "%.0f", (f32) Timer_GetSectionTime(i));
            Rdr_FntPrintf(xPos, yPos, tempStr);
            xPos += 50;

            sprintf(tempStr, "%.0f", (f32) Timer_GetSectionMaxTime(i));
            Rdr_FntPrintf(xPos, yPos, tempStr);
            xPos += 50;

            sprintf(tempStr, "%.1f", Timer_GetSectionAverageTime(i));
            Rdr_FntPrintf(xPos, yPos, tempStr);
            xPos += 50;

            sprintf(tempStr, "%.0f", (f32) Timer_GetSectionFrameTime(i));
            Rdr_FntPrintf(xPos, yPos, tempStr);
            xPos += 50;

            sprintf(tempStr, "%.0f", (f32) Timer_GetSectionMaxFrameTime(i));
            Rdr_FntPrintf(xPos, yPos, tempStr);
            xPos += 50;

            sprintf(tempStr, "%.1f", Timer_GetSectionAverageFrameTime(i));
            Rdr_FntPrintf(xPos, yPos, tempStr);
            xPos += 50;

            sprintf(tempStr, "%s", Timer_GetSectionName(i));
            Rdr_FntPrintf(xPos, yPos, tempStr);
            yPos += 20;
        }
    }
}

/*
================
ShowNPCInfo

Writes how many enemies are active
================
*/
static void ShowNPCInfo(u32 sx, u32 sy)
{
    char tempStr[128];
    sObjGameActiveList *pObjGameActiveList = ObjActive_GetObjGameActiveList();
    u32 tempXPos = sx + 300.0f;

    sprintf(tempStr, "%.0f NPCs", (f32) pObjGameActiveList->interactive.character.NPC.numObjects);
    Rdr_FntPrintf(tempXPos, sy, tempStr);
}

/*
================
SetupAgentStuff

The squad of Test_SetupEnemyCharacters, which nothing calls
================
*/
static void SetupAgentStuff(void)
{
    SetupThugSquad();
    SetupThugAgent();
    Thug_SetupCombatMoves();
}

/*
================
SetupThugAgent

Makes the three enemies thugs of gpActionAgentSquad that are after the player
================
*/
static void SetupThugAgent(void)
{
    sObjGame *pObj;
    sObjCharacter *pCharacter;
    sObjCharacterNPC *pCharacterNPC;
    sObjGame *pSquad = gpActionAgentSquad;

    pObj = gpActionCharacter1;
    pCharacter = ((sObjInteractive *) pObj->pInfo)->pInfo;
    pCharacterNPC = pCharacter->pInfo;
    pCharacter->pCombatTarget = gpPlayerCharacter;
    pCharacterNPC->eNPCType = CHARACTER_NPC_TYPE_STANDARD_THUG;
    pCharacterNPC->pSquad = ((sObjObject *) ((sObjInteractive *) pSquad->pInfo)->pInfo)->pInfo;

    pObj = gpActionCharacter2;
    pCharacter = ((sObjInteractive *) pObj->pInfo)->pInfo;
    pCharacterNPC = pCharacter->pInfo;
    pCharacter->pCombatTarget = gpPlayerCharacter;
    pCharacterNPC->eNPCType = CHARACTER_NPC_TYPE_STANDARD_THUG;
    pCharacterNPC->pSquad = ((sObjObject *) ((sObjInteractive *) pSquad->pInfo)->pInfo)->pInfo;

    pObj = gpActionCharacter3;
    pCharacter = ((sObjInteractive *) pObj->pInfo)->pInfo;
    pCharacterNPC = pCharacter->pInfo;
    pCharacter->pCombatTarget = gpPlayerCharacter;
    pCharacterNPC->eNPCType = CHARACTER_NPC_TYPE_STANDARD_THUG;
    pCharacterNPC->pSquad = ((sObjObject *) ((sObjInteractive *) pSquad->pInfo)->pInfo)->pInfo;
}

/*
================
SetupThugSquad

A squad of all three enemies, with the patrol of the level
================
*/
static void SetupThugSquad(void)
{
    PtrObjSquad pSquad;

    ObjSquad_Create(&gpActionAgentSquad);
    ObjSquad_Init(gpActionAgentSquad);
    strcpy(gpActionAgentSquad->name, "ThugSquad");

    pSquad = ((sObjObject *) ((sObjInteractive *) gpActionAgentSquad->pInfo)->pInfo)->pInfo;
    pSquad->iNumNodes = GetNumPatrolPoints();
    pSquad->pPatrolPath = GetPatrolPoints();
    pSquad->iNumSquadAgents = 3;
    pSquad->pSquadAgents[0] = gpActionCharacter1;
    pSquad->pSquadAgents[1] = gpActionCharacter2;
    pSquad->pSquadAgents[2] = gpActionCharacter3;
    ObjSquad_SetBehaviourRule(pSquad, ThugSquad_Rule);
}

/*
================
TestScript_StartFire

For a script: starts the explosion of the level, with its smoke and noise. The pieces fly a little later, see Test_Update
================
*/
s32 TestScript_StartFire(sVirtualMachine *pVirtualMachine)
{
    u32 time = Timer_GetTime(); // our name

    Sfx_FireStart(gpXplo, FIRE_LIFETIME);
    Sfx_FireStart(gpXploSmoke, FIRE_LIFETIME);

    prevFireStartTime = time;
    bStartDebris = TRUE;
    Snd_AddSource(gSampleID[84]);

    return 0;
}

/*
================
CheckAttackSquadDestruction

Takes the attacking squad out of the level when each of its members is dead or in a room that can't be seen. Returns TRUE when
it has done so
================
*/
static BOOL CheckAttackSquadDestruction(void)
{
    if (gbAttackSquadActive) {
        if ((((sObjCharacter *) ((sObjInteractive *) gpSquaddie1->pInfo)->pInfo)->bDead == TRUE || !Ptl_IsCellVisible(gpSquaddie1->pCell))
                && (((sObjCharacter *) ((sObjInteractive *) gpSquaddie2->pInfo)->pInfo)->bDead == TRUE || !Ptl_IsCellVisible(gpSquaddie2->pCell))
                && (((sObjCharacter *) ((sObjInteractive *) gpSquaddie3->pInfo)->pInfo)->bDead == TRUE || !Ptl_IsCellVisible(gpSquaddie3->pCell))) {
            ObjActive_RemoveObj(gpSquadAttack);
            ObjActive_RemoveObj(gpSquaddie1);
            ObjActive_RemoveObj(gpSquaddie2);
            ObjActive_RemoveObj(gpSquaddie3);

            gbAttackSquadActive = FALSE;

            return TRUE;
        }
    }

    return FALSE;
}

/*
================
LaunchAttackSquad

Lets the squad of SetupAttackSquad attack: puts its three enemies around pPos in the room pCell, healthy and awake. Does nothing while the
last attack isn't over
================
*/
void LaunchAttackSquad(sVec3 *pPos, sCell *pCell)
{
    sVec3 vPos;

    if (gbAttackSquadActive && !CheckAttackSquadDestruction()) {
        return;
    }

    gbAttackSquadActive = TRUE;

    Vec3_Copy(&vPos, pPos);
    vPos.x += 50.0f;
    ObjCharacter_SetStartPosition(gpSquaddie1, &vPos, &gIdentity33);
    vPos.z += 100.0f;
    ObjCharacter_SetStartPosition(gpSquaddie2, &vPos, &gIdentity33);
    vPos.x -= 100.0f;
    vPos.z -= 100.0f;
    ObjCharacter_SetStartPosition(gpSquaddie3, &vPos, &gIdentity33);

    gpSquaddie1->pCell = pCell;
    gpSquaddie2->pCell = pCell;
    gpSquaddie3->pCell = pCell;

    ObjCharacterNPC_LoadedInit(gpSquaddie1);
    ObjCharacterNPC_LoadedInit(gpSquaddie2);
    ObjCharacterNPC_LoadedInit(gpSquaddie3);

    ObjCharacter_SetAction(gpSquaddie1, CHAR_ACTION_NONE);
    ObjCharacter_SetAction(gpSquaddie2, CHAR_ACTION_NONE);
    ObjCharacter_SetAction(gpSquaddie3, CHAR_ACTION_NONE);

    ObjCharacter_TriggerAction(gpSquaddie1, NPCACTIONS_ATK_BASIC1, CHAR_ACTION_MISC);
    ObjCharacter_TriggerAction(gpSquaddie2, NPCACTIONS_ATK_BASIC1, CHAR_ACTION_MISC);
    ObjCharacter_TriggerAction(gpSquaddie3, NPCACTIONS_ATK_BASIC1, CHAR_ACTION_MISC);

    ((sObjCharacter *) ((sObjInteractive *) gpSquaddie1->pInfo)->pInfo)->health =
            ((sObjCharacter *) ((sObjInteractive *) gpSquaddie1->pInfo)->pInfo)->startHealth;
    ((sObjCharacter *) ((sObjInteractive *) gpSquaddie2->pInfo)->pInfo)->health =
            ((sObjCharacter *) ((sObjInteractive *) gpSquaddie2->pInfo)->pInfo)->startHealth;
    ((sObjCharacter *) ((sObjInteractive *) gpSquaddie3->pInfo)->pInfo)->health =
            ((sObjCharacter *) ((sObjInteractive *) gpSquaddie3->pInfo)->pInfo)->startHealth;

    ((sObjCharacter *) ((sObjInteractive *) gpSquaddie1->pInfo)->pInfo)->Stamina =
            ((sObjCharacter *) ((sObjInteractive *) gpSquaddie1->pInfo)->pInfo)->startStamina;
    ((sObjCharacter *) ((sObjInteractive *) gpSquaddie2->pInfo)->pInfo)->Stamina =
            ((sObjCharacter *) ((sObjInteractive *) gpSquaddie2->pInfo)->pInfo)->startStamina;
    ((sObjCharacter *) ((sObjInteractive *) gpSquaddie3->pInfo)->pInfo)->Stamina =
            ((sObjCharacter *) ((sObjInteractive *) gpSquaddie3->pInfo)->pInfo)->startStamina;

    {
        sObjCharacterNPC *pCharacterNPC;
        sObjGame *pSquad; // our name

        ((sObjCharacter *) ((sObjInteractive *) gpSquaddie1->pInfo)->pInfo)->bDead = FALSE;
        ((sObjCharacter *) ((sObjInteractive *) gpSquaddie2->pInfo)->pInfo)->bDead = FALSE;
        ((sObjCharacter *) ((sObjInteractive *) gpSquaddie3->pInfo)->pInfo)->bDead = FALSE;

        ((sObjCharacter *) ((sObjInteractive *) gpSquaddie1->pInfo)->pInfo)->bUnconscious = FALSE;
        ((sObjCharacter *) ((sObjInteractive *) gpSquaddie2->pInfo)->pInfo)->bUnconscious = FALSE;
        ((sObjCharacter *) ((sObjInteractive *) gpSquaddie3->pInfo)->pInfo)->bUnconscious = FALSE;

        ((sObjCharacterNPC *) ((sObjCharacter *) ((sObjInteractive *) gpSquaddie1->pInfo)->pInfo)->pInfo)->pSearchSpace =
                SearchSpace_GetAgentSearchSpace(gpSquaddie1);
        ((sObjCharacterNPC *) ((sObjCharacter *) ((sObjInteractive *) gpSquaddie2->pInfo)->pInfo)->pInfo)->pSearchSpace =
                SearchSpace_GetAgentSearchSpace(gpSquaddie2);
        ((sObjCharacterNPC *) ((sObjCharacter *) ((sObjInteractive *) gpSquaddie3->pInfo)->pInfo)->pInfo)->pSearchSpace =
                SearchSpace_GetAgentSearchSpace(gpSquaddie3);

        ObjCharacterNPC_ChangeLevel(gpSquaddie1, &gThugSpawnedCombatRules, THUG_ACTION_COMBAT);
        ObjCharacterNPC_ChangeLevel(gpSquaddie2, &gThugSpawnedCombatRules, THUG_ACTION_COMBAT);
        ObjCharacterNPC_ChangeLevel(gpSquaddie3, &gThugSpawnedCombatRules, THUG_ACTION_COMBAT);

        pCharacterNPC = ((sObjCharacter *) ((sObjInteractive *) gpSquaddie1->pInfo)->pInfo)->pInfo;
        pSquad = gpSquadAttack;
        pCharacterNPC->target.bSensesOverride = TRUE;
        pCharacterNPC->eBaseAction = CHARACTER_NPC_BASE_ACTION_SPAWNED_ATTACK;

        pCharacterNPC = ((sObjCharacter *) ((sObjInteractive *) gpSquaddie2->pInfo)->pInfo)->pInfo;
        pCharacterNPC->target.bSensesOverride = TRUE;
        pCharacterNPC->eBaseAction = CHARACTER_NPC_BASE_ACTION_SPAWNED_ATTACK;

        pCharacterNPC = ((sObjCharacter *) ((sObjInteractive *) gpSquaddie3->pInfo)->pInfo)->pInfo;
        pCharacterNPC->target.bSensesOverride = TRUE;
        pCharacterNPC->eBaseAction = CHARACTER_NPC_BASE_ACTION_SPAWNED_ATTACK;

        ObjActive_AddObj(pSquad);
        ObjActive_AddObj(gpSquaddie1);
        ObjActive_AddObj(gpSquaddie2);
        ObjActive_AddObj(gpSquaddie3);
    }
}

/*
================
SetupAttackSquad

Makes three thugs and their squad, for LaunchAttackSquad. They stay out of the level until then
================
*/
static void SetupAttackSquad(void)
{
    PtrObjSquad pSquad;
    sObjCharacter *pCharacter;
    sObjCharacterNPC *pCharacterNPC;

    ObjCharacterNPC_Create(&gpSquaddie1);
    ObjCharacterNPC_Init(gpSquaddie1, BCWorld_GetSkin(gpMaleChars, 2), BCWorld_GetAnimSet(gpMaleChars, 0));
    ObjCharacter_SetAnimation(gpSquaddie1, 0, TRUE);
    strcpy(gpSquaddie1->name, "AttackCharacter1");

    pCharacter = ((sObjInteractive *) gpSquaddie1->pInfo)->pInfo;
    pCharacterNPC = pCharacter->pInfo;
    pCharacter->pCombatTarget = gpPlayerCharacter;
    pCharacterNPC->eBaseAction = CHARACTER_NPC_BASE_ACTION_SPAWNED_ATTACK;
    pCharacterNPC->eNPCType = CHARACTER_NPC_TYPE_STANDARD_THUG;
    pCharacterNPC->eNPCAllegiance = CHARACTER_NPC_ALLEGIANCE_BAD;

    {
        u32 i;
        sCharShadowInfo *pCharSI = &gCharShadowInfo[gNumShadows];

        Vec3_Copy(&pCharSI->shadowLightPos, pCharacter->apvJointPos[1]);
        Vec3_AddEq(&pCharSI->shadowLightPos, &gShadowLightInitOffset);
        pCharSI->pChar = pCharacter;

        for (i = 0; i < 5; i++) {
            if (!strcasecmp((char *) pCharacter->pSkin->name, gShadowNamesList[i])) {
                pCharSI->shadowVolIndex = i;
                break;
            }
        }
    }
    gNumShadows++;

    ObjCharacterNPC_Create(&gpSquaddie2);
    ObjCharacterNPC_Init(gpSquaddie2, BCWorld_GetSkin(gpMaleChars, 2), BCWorld_GetAnimSet(gpMaleChars, 0));
    ObjCharacter_SetAnimation(gpSquaddie2, 0, TRUE);
    strcpy(gpSquaddie2->name, "AttackCharacter2");

    pCharacter = ((sObjInteractive *) gpSquaddie2->pInfo)->pInfo;
    pCharacterNPC = pCharacter->pInfo;
    pCharacter->pCombatTarget = gpPlayerCharacter;
    pCharacterNPC->eBaseAction = CHARACTER_NPC_BASE_ACTION_SPAWNED_ATTACK;
    pCharacterNPC->eNPCType = CHARACTER_NPC_TYPE_STANDARD_THUG;
    pCharacterNPC->eNPCAllegiance = CHARACTER_NPC_ALLEGIANCE_BAD;

    {
        u32 i;
        sCharShadowInfo *pCharSI = &gCharShadowInfo[gNumShadows];

        Vec3_Copy(&pCharSI->shadowLightPos, pCharacter->apvJointPos[1]);
        Vec3_AddEq(&pCharSI->shadowLightPos, &gShadowLightInitOffset);
        pCharSI->pChar = pCharacter;

        for (i = 0; i < 5; i++) {
            if (!strcasecmp((char *) pCharacter->pSkin->name, gShadowNamesList[i])) {
                pCharSI->shadowVolIndex = i;
                break;
            }
        }
    }
    gNumShadows++;

    ObjCharacterNPC_Create(&gpSquaddie3);
    ObjCharacterNPC_Init(gpSquaddie3, BCWorld_GetSkin(gpMaleChars, 2), BCWorld_GetAnimSet(gpMaleChars, 0));
    ObjCharacter_SetAnimation(gpSquaddie3, 0, TRUE);
    strcpy(gpSquaddie3->name, "AttackCharacter3");

    pCharacter = ((sObjInteractive *) gpSquaddie3->pInfo)->pInfo;
    pCharacterNPC = pCharacter->pInfo;
    pCharacter->pCombatTarget = gpPlayerCharacter;
    pCharacterNPC->eBaseAction = CHARACTER_NPC_BASE_ACTION_SPAWNED_ATTACK;
    pCharacterNPC->eNPCType = CHARACTER_NPC_TYPE_STANDARD_THUG;
    pCharacterNPC->eNPCAllegiance = CHARACTER_NPC_ALLEGIANCE_BAD;

    {
        u32 i;
        sCharShadowInfo *pCharSI = &gCharShadowInfo[gNumShadows];

        Vec3_Copy(&pCharSI->shadowLightPos, pCharacter->apvJointPos[1]);
        Vec3_AddEq(&pCharSI->shadowLightPos, &gShadowLightInitOffset);
        pCharSI->pChar = pCharacter;

        for (i = 0; i < 5; i++) {
            if (!strcasecmp((char *) pCharacter->pSkin->name, gShadowNamesList[i])) {
                pCharSI->shadowVolIndex = i;
                break;
            }
        }
    }
    gNumShadows++;

    ObjSquad_Create(&gpSquadAttack);
    ObjSquad_Init(gpSquadAttack);
    strcpy(gpSquadAttack->name, "AttackSquad");

    pSquad = ((sObjObject *) ((sObjInteractive *) gpSquadAttack->pInfo)->pInfo)->pInfo;
    pSquad->iNumNodes = GetNumPatrolPoints();
    pSquad->pPatrolPath = GetPatrolPoints();
    pSquad->iNumSquadAgents = 3;
    pSquad->pSquadAgents[0] = gpSquaddie1;
    pSquad->pSquadAgents[1] = gpSquaddie2;
    pSquad->pSquadAgents[2] = gpSquaddie3;
    ((sObjCharacterNPC *) ((sObjCharacter *) ((sObjInteractive *) gpSquaddie1->pInfo)->pInfo)->pInfo)->pSquad = pSquad;
    ((sObjCharacterNPC *) ((sObjCharacter *) ((sObjInteractive *) gpSquaddie2->pInfo)->pInfo)->pInfo)->pSquad = pSquad;
    ((sObjCharacterNPC *) ((sObjCharacter *) ((sObjInteractive *) gpSquaddie3->pInfo)->pInfo)->pInfo)->pSquad = pSquad;

    ObjSquad_SetBehaviourRule(pSquad, ThugSquad_Rule);
}

/*
================
SetupMasterAgent

Makes the second enemy a master of martial arts who patrols and is after the player. Nothing calls it
================
*/
static void SetupMasterAgent(void)
{
    sObjGame *pObj;
    sObjCharacter *pCharacter;
    sObjCharacterNPC *pCharacterNPC;
    sObjGame *pSquad;

    pObj = gpActionCharacter2;
    pCharacter = ((sObjInteractive *) pObj->pInfo)->pInfo;
    pCharacterNPC = pCharacter->pInfo;
    pSquad = gpMasterAgentSquad;

    pCharacter->pCombatTarget = gpPlayerCharacter;
    pCharacterNPC->eBaseAction = CHARACTER_NPC_BASE_ACTION_PATROL;
    pCharacterNPC->eNPCType = CHARACTER_NPC_TYPE_MARTIAL_ARTS_MASTER;
    pCharacterNPC->pSquad = ((sObjObject *) ((sObjInteractive *) pSquad->pInfo)->pInfo)->pInfo;
}

/*
================
SetupMasterSquad

A squad of the second enemy alone, which follows the rules of a master. Nothing calls it
================
*/
static void SetupMasterSquad(void)
{
    PtrObjSquad pSquad;

    ObjSquad_Create(&gpMasterAgentSquad);
    ObjSquad_Init(gpMasterAgentSquad);
    strcpy(gpMasterAgentSquad->name, "MasterSquad");

    pSquad = ((sObjObject *) ((sObjInteractive *) gpMasterAgentSquad->pInfo)->pInfo)->pInfo;
    pSquad->iNumNodes = GetNumPatrolPoints();
    pSquad->pPatrolPath = GetPatrolPoints();
    pSquad->iNumSquadAgents = 1;
    pSquad->pSquadAgents[0] = gpActionCharacter2;
    ObjSquad_SetBehaviourRule(pSquad, MasterSquad_Rule);
}

/*
================
SetupGunmanAgent

Makes the third enemy a gunman who is after the player. Nothing calls it
================
*/
static void SetupGunmanAgent(void)
{
    sObjGame *pObj;
    sObjCharacter *pCharacter;
    sObjCharacterNPC *pCharacterNPC;
    sObjGame *pSquad;

    pObj = gpActionCharacter3;
    pCharacter = ((sObjInteractive *) pObj->pInfo)->pInfo;
    pCharacterNPC = pCharacter->pInfo;
    pSquad = gpGunmanAgentSquad;

    pCharacter->pCombatTarget = gpPlayerCharacter;
    pCharacterNPC->eNPCType = CHARACTER_NPC_TYPE_GUNMAN;
    pCharacterNPC->pSquad = ((sObjObject *) ((sObjInteractive *) pSquad->pInfo)->pInfo)->pInfo;
}

/*
================
SetupGunmanSquad

A squad of the third enemy alone. Nothing calls it
================
*/
static void SetupGunmanSquad(void)
{
    PtrObjSquad pSquad;

    ObjSquad_Create(&gpGunmanAgentSquad);
    ObjSquad_Init(gpGunmanAgentSquad);
    strcpy(gpGunmanAgentSquad->name, "GunmanSquad");

    pSquad = ((sObjObject *) ((sObjInteractive *) gpGunmanAgentSquad->pInfo)->pInfo)->pInfo;
    pSquad->iNumNodes = GetNumPatrolPoints();
    pSquad->pPatrolPath = GetPatrolPoints();
    pSquad->iNumSquadAgents = 1;
    pSquad->pSquadAgents[0] = gpActionCharacter3;
    ObjSquad_SetBehaviourRule(pSquad, ThugSquad_Rule);
}

/*
================
SkinViewerSet

Puts the character that the developers' page has chosen on its place, at the start of the chosen animation. isInit is TRUE for the first
time, when the limits of the choice aren't known yet. Nothing calls it, so of the page's lines only that for wire frames does anything
================
*/
void SkinViewerSet(s32 isInit)
{
    sVec3 startPos = gSkinPos;

    startPos.y += gpDbgDataSkinViewer->height;

    if (isInit) {
        sAnimSet *aset = BCWorld_GetAnimSet(gpFemaleChars, 0); // our name

        gpDbgDataSkinViewer->animLimit = aset->nNumAnims - 1;
        gpDbgDataSkinViewer->skinLimit = BCWorld_GetNumSkins(gpFemaleChars) - 1;
    }

    if (gpDbgDataSkinViewer->meshIndex == DBG_SKINVIEWER_MESH_FEMALE) {
        gNevAnimSet = BCWorld_GetAnimSet(gpFemaleChars, 0);
        Anim_Init(&gNevAnim, &gNevAnimSet->animSkel);
        Anim_Install(&gNevAnim, gNevAnimSet->ppAnims[gpDbgDataSkinViewer->animIndex]);
        Anim_SetRate(&gNevAnim, 30.0f);
        Vec3_Copy(&gNevAnim.vCurPos, &startPos);
        gNevSkin = BCWorld_GetSkin(gpFemaleChars, gpDbgDataSkinViewer->skinIndex);
    } else if (gpDbgDataSkinViewer->meshIndex == DBG_SKINVIEWER_MESH_MALE) {
        gNevAnimSet = BCWorld_GetAnimSet(gpMaleChars, 0);
        Anim_Init(&gNevAnim, &gNevAnimSet->animSkel);
        Anim_Install(&gNevAnim, gNevAnimSet->ppAnims[gpDbgDataSkinViewer->animIndex]);
        Anim_SetRate(&gNevAnim, 30.0f);
        Vec3_Copy(&gNevAnim.vCurPos, &startPos);
        gNevSkin = BCWorld_GetSkin(gpMaleChars, gpDbgDataSkinViewer->skinIndex);
    }

    gNevTimer = 0;
    gpDbgDataSkinViewer->somethingChanged = FALSE;
}

/*
================
PatrolNodes_Draw

Draws the ways of the level's patrols, with an arrow in the middle of each
================
*/
static void PatrolNodes_Draw(void)
{
    u32 i;
    u32 j;
    u32 numPatrolNodes;
    sPatrolPathNode *pPatrolNode;
    sPatrolPathNode **pConnectNode;
    sRdrRGBA colour = { 255, 255, 63, 255 };

    if (gpWorld->pPatrolData) {
        numPatrolNodes = gpWorld->pPatrolData[0];
        pPatrolNode = (sPatrolPathNode *) (gpWorld->pPatrolData + 1);

        for (i = 0; i < numPatrolNodes; i++) {
            pConnectNode = pPatrolNode->pConnections;

            for (j = 0; j < pPatrolNode->iNumConnections; j++) {
                Dbg_DrawLine(&pPatrolNode->pos, &(*pConnectNode)->pos, &colour);
                DrawPatrolLinkArrow(&pPatrolNode->pos, &(*pConnectNode)->pos, &colour);
                pConnectNode++;
            }

            pPatrolNode++;
        }
    }
}

/*
================
DrawPatrolLinkArrow

The two short lines of an arrow head, half way between two points of a patrol
================
*/
static void DrawPatrolLinkArrow(sVec3 *pPatrolPoint1, sVec3 *pPatrolPoint2, sRdrRGBA *pColour)
{
    sVec3 linkNorm;
    sVec3 upVec = { 0.0f, 1.0f, 0.0f };
    sVec3 midPoint;
    sVec3 perpVec;
    sVec3 arrowPoint;

    Vec3_Sub(&linkNorm, pPatrolPoint1, pPatrolPoint2);
    Vec3_NormaliseAcc(&linkNorm);
    Vec3_Cross(&perpVec, &linkNorm, &upVec);
    Vec3_Add(&midPoint, pPatrolPoint1, pPatrolPoint2);
    Vec3_Scale(&midPoint, 0.5f);
    Vec3_Scale(&linkNorm, 50.0f);
    Vec3_Scale(&perpVec, 25.0f);

    Vec3_Add(&arrowPoint, &midPoint, &linkNorm);
    Vec3_SubEq(&arrowPoint, &perpVec);
    Dbg_DrawLine(&midPoint, &arrowPoint, pColour);

    Vec3_Add(&arrowPoint, &midPoint, &linkNorm);
    Vec3_AddEq(&arrowPoint, &perpVec);
    Dbg_DrawLine(&midPoint, &arrowPoint, pColour);
}

/*
================
GetCurrentColCells

All cells whose collision data surrounds the player, in ppColCells, and their number in pNumColCells. pObj isn't used: it is always
the player's position
================
*/
static void GetCurrentColCells(sObjGame *pObj, sCell **ppColCells, u32 *pNumColCells)
{
    u32 cellNum;
    u32 numColCells = 0;

    for (cellNum = 0; cellNum < gpWorld->pCellData[0]; cellNum++) {
        sColAABB colBox;
        sCell *pCell = (sCell *) ((u32) gpWorld->pCellData + gpWorld->pCellData[cellNum + 1]);
        sColCellHdr *pColCellHdr = pCell->pColCellHdr;

        Vec3_Add(&colBox.pos, &pColCellHdr->minExtent, &pColCellHdr->maxExtent);
        Vec3_Scale(&colBox.pos, 0.5f);
        Vec3_Sub(&colBox.h, &pColCellHdr->maxExtent, &pColCellHdr->minExtent);
        Vec3_Scale(&colBox.h, 0.5f);

        if (Col_PtInAABB(&gpPlayerCharacter->pos, &colBox)) {
            ppColCells[numColCells] = pCell;
            numColCells++;
        }
    }

    *pNumColCells = numColCells;
}

/*
================
compareSections

For qsort: the parts of a level in the order of their addresses
================
*/
int compareSections(void *pArg1, void *pArg2)
{
    sWorldSectionInfo *pSection1 = pArg1; // our name
    sWorldSectionInfo *pSection2 = pArg2; // our name

    return (u32) pSection1->pData - (u32) pSection2->pData;
}

/*
================
OutputWorldInfo

Prints how much memory each part of a level takes: the distance to the part behind it. The last part, whose end isn't known, is left out;
light maps are told apart from the other textures. Nothing calls it
================
*/
static void OutputWorldInfo(sBCWorld *pWorld)
{
    u32 i;
    u32 texSize;
    sWorldSectionInfo section[19] = {
        { "Textures", pWorld->pTexData, 0 },
        { "RdrShapes", pWorld->pRdrShapeData, 1 },
        { "BCShapes", pWorld->pBCShapeData, 2 },
        { "Skins", pWorld->pSkinData, 3 },
        { "Anim Sets", pWorld->pAnimSetData, 4 },
        { "Dynobs", pWorld->pDynobData, 5 },
        { "Dynob Anims", pWorld->pDynobAnimData, 6 },
        { "Dynob Collision", pWorld->pDynobColData, 7 },
        { "Cells", pWorld->pCellData, 8 },
        { "Helpers", pWorld->pHelperData, 9 },
        { "Lights", pWorld->pLightData, 10 },
        { "Cameras", pWorld->pCameraData, 11 },
        { "Waypoints", pWorld->pWayPointData, 12 },
        { "Patrol Nodes", pWorld->pPatrolData, 13 },
        { "Collision", pWorld->pCollisionData, 14 },
        { "Game Objects", pWorld->pGameObjData, 15 },
        { "Cut Scenes", pWorld->pCutSceneData, 16 },
        { "Shadow Volumes", pWorld->pShadowVolData, 17 },
        { "Shadow Skins", pWorld->pShadowSkinData, 18 }
    };
    sWorldSectionInfo *pSection = section;

    printf("===============================================================\n");
    printf("                           WORLD INFO                          \n");
    printf("===============================================================\n\n");
    printf("Version: %f\n\n", pWorld->version);

    qsort(section, 19, sizeof(sWorldSectionInfo), compareSections);

    for (i = 0; i < 18; i++) {
        if (pSection->pData) {
            u32 j;
            u32 end = 0;
            u32 dataSize;

            // the next part that the level has
            for (j = i + 1; j < 19; j++) {
                if (section[j].pData) {
                    end = (u32) section[j].pData;
                    break;
                }
            }

            dataSize = end - (u32) pSection->pData;
            if (!end) {
                dataSize = 0;
            }

            if (section[i].idx == 0) {
                texSize = dataSize;
            }

            printf("%-32s %.0fK  (%.0f bytes)\n", pSection->nameStr, (f32) (dataSize / 1024), (f32) dataSize);
        }

        pSection++;
    }

    if (pWorld->pRdrShapeData && pWorld->pTexData) {
        u32 num = pWorld->pTexData[0];
        u32 lmapSize = 0;
        sTexFixList *pFixList = (sTexFixList *) &pWorld->pTexData[2]; // our name

        for (i = 0; i < num; i++) {
            u32 bpp8Format = pFixList[i].pTexture->flags & 0x3;

            if (bpp8Format == 1) {
                lmapSize += pFixList[i].pTexture->ht * pFixList[i].pTexture->wd;
            } else if (bpp8Format == 2) {
                lmapSize += pFixList[i].pTexture->ht * 3 * pFixList[i].pTexture->wd;
            }
        }

        texSize -= lmapSize;

        printf("%-32s %.0fK  (%.0f bytes)\n", "Textures", (f32) (texSize / 1024), (f32) texSize);
        printf("%-32s %.0fK  (%.0f bytes)\n", "LMaps", (f32) (lmapSize / 1024), (f32) lmapSize);
    }

    printf("===============================================================\n");
}

/*
================
SetAllNPCSearchSpaces

Tells every enemy on which waypoints it looks for its way
================
*/
static void SetAllNPCSearchSpaces(void)
{
    s32 i;
    sObjGame *pObj;

    ObjActive_GetNumActiveObj();

    i = 0;
    while ((pObj = Obj_GetByIndex(i++))) {
        if (Obj_IsCharacterNPC(pObj)) {
            sObjCharacterNPC *pCharacterNPC = ((sObjCharacter *) ((sObjInteractive *) pObj->pInfo)->pInfo)->pInfo;

            pCharacterNPC->pSearchSpace = SearchSpace_GetAgentSearchSpace(pObj);
        }
    }
}

/*
================
DrawAllSearchSpaces

Draws the waypoints of all areas
================
*/
static void DrawAllSearchSpaces(void)
{
    u32 i;
    PtrSearchSpace pAreaSearchSpace;
    u32 kiNumAreaSearchSpaces;

    pAreaSearchSpace = SearchSpace_Get();
    kiNumAreaSearchSpaces = SearchSpace_GetNumber();

    if (pAreaSearchSpace) {
        for (i = 0; i < kiNumAreaSearchSpaces; i++) {
            SearchSpace_Draw(pAreaSearchSpace);
            pAreaSearchSpace++;
        }
    }
}
