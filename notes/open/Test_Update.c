// Test_Update (Arden/game/shell/src/jon_test.c, 1080 bytes): 3 of 270 instructions differ, only by the division
//
// OPEN: only the division. The original has `div.s`, then the jump, and a `nop` in the slot behind the jump (100E20, in Timer_Update, ps2_timer.h); ours has the
// jump first and the `div.s` in its slot. The source is taken for right: NOTES.md, "The division". Variables and blocks are the original's, too.
/*
================
Test_Update

One frame of the level: moves the characters, draws the level and everything in it, and then what lies over the picture. Called once a
frame, also while a menu is open
================
*/
void Test_Update(void)
{
    u32 nTime;

    Timer_Update();

    // how long the last frame took, for the characters; a long one counts as 60 thousandths of a second
    nTime = Timer_GetTime();
    gfCharFrameTime = nTime - gnLastTime;
    if (gfCharFrameTime > 60.0f) {
        gfCharFrameTime = 60.0f;
    }
    gnLastTime = nTime;

    Dbg_MenuDisplay();
    Cutscene_Update();

    if (gNewGame) {
        Test_NewGame();
    }

    Test_UpdateGameObjsInActiveList();

    if (gpDbgDataInfoGeomCol->showWorld) {
        Rdr_AddDmaRefDirect(RDR_DMA_VIF1, &gRdr_FsAA.backEnv, gRdr_FsAA.backEnv.gifTag.NLOOP + 1);
        Test_RenderWorld();
    }

    ObjActive_Update();

    Timer_StartSection(TIMER_COLLISION);
    if (gUsePlayerCharacter) {
        ObjPlayer_ResolveCollision(gpPlayerCharacter);
    }
    Timer_StopSection(TIMER_COLLISION);

    if (gpDbgDataInfo->showGameObjs) {
        ObjActive_RenderByType(gObjRdrFlags);
    }

    {
        u32 time = Timer_GetTime(); // our name

        // the pieces of the explosion that TestScript_StartFire has started
        if (bStartDebris && time - prevFireStartTime > FIRE_DEBRIS_START_TIME) {
            Sfx_DebrisStart(gpDebris, DEBRIS_LIFETIME);
            Snd_AddSource(gSampleID[83]);
            bStartDebris = FALSE;
        }
    }

    {
        sObjCharacter *pChar = ((sObjInteractive *) gpPlayerCharacter->pInfo)->pInfo;

        Sfx_HairSetWorldTransform(gpHair, pChar->apmatJointRot[1], pChar->apvJointPos[1], FALSE);
    }

    if (gSfxCoronaTx[0].pTex) {
        Rdr_TexUploadPath2(gSfxCoronaTx[0].pTex);
    }

    Sfx_Update();
    Sfx_Render();
    Test_DrawInfo();
    Cam_Update();
    DisplayGameInfo();

    if (gbDrawLogo) {
        gTempPrimBufEntry.prim.pTexObj[0] = gpLogoTexture;
        Rdr_PrimSetSpriteColour(gTempSpriteVert, 255, 255, 255, 255);
        Rdr_PrimInitSpriteOrtho(&gTempPrimBufEntry);
        gTempPrimBufEntry.basicPrimType = RDR_BASICPRIMSHADER_ALPHABLEND_NOZ;

        Rdr_PrimSetSpritePos(gTempSpriteVert, gLogoX, gLogoY, gLogoWidth, gLogoHeight);
        Rdr_PrimSetSpriteUV(gTempSpriteVert, 0.0f, 0.0f, 1.0f, 1.0f);
        Rdr_PrimAddSprite(RDR_PRIMBUF_SPRITE, &gTempPrimBufEntry, gTempSpriteVert);
    }
}
