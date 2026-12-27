// cutscenecontrol.c -- loads a cutscene and plays it: one camera, helpers, lights, meshes and characters

#include "common.h"
#include "Core/game/maths/inc/ps2_vecmat.h"
#include "Core/game/timer/inc/timer.h"

// gCutscene.flags, our names
#define CUTSCENE_RUNNING 0x1        // its time goes on
#define CUTSCENE_PLAYING 0x2        // it is on the screen
#define CUTSCENE_LOADED 0x4

#define CUTSCENE_FRAMES_PER_MS 0.03f    // our name: 30 frames in a second

sCutsceneController gCutscene;

/*
================
Cutscene_Init
================
*/
s32 Cutscene_Init(void)
{
    memset(&gCutscene, 0, sizeof(gCutscene));
    return TRUE;
}

/*
================
Cutscene_Term

Stops the cutscene and gives back its memory
================
*/
s32 Cutscene_Term(void)
{
    Cutscene_Stop();

    if (gCutscene.world) {
        Mem_Free(gCutscene.world);
    }
    if (gCutscene.staticMeshControls) {
        Mem_Free(gCutscene.staticMeshControls);
    }
    if (gCutscene.skinMeshControls) {
        Mem_Free(gCutscene.skinMeshControls);
    }
    if (gCutscene.movingMeshControls) {
        Mem_Free(gCutscene.movingMeshControls);
    }

    memset(&gCutscene, 0, sizeof(gCutscene));
    return TRUE;
}

/*
================
Cutscene_Load

Loads the cutscene's level file and finds the block of each kind of object in it. A block begins with their number.
Does nothing when a cutscene is loaded already
================
*/
s32 Cutscene_Load(char *name)
{
    u8 *pData;

    if (!(gCutscene.flags & CUTSCENE_LOADED)) {
        SetUpWorld(name, &gCutscene.world);
        gCutscene.flags |= CUTSCENE_LOADED;

        pData = (u8 *) gCutscene.world->pCutSceneData;
        gCutscene.pDataHeader = (sCutsceneDataHeader *) pData;

        gCutscene.workingHeader.pCutsceneCameraPtr = pData + gCutscene.pDataHeader->cutsceneCameraBlockOffset;
        gCutscene.workingHeader.cutsceneCameraCount = *(s32 *) gCutscene.workingHeader.pCutsceneCameraPtr;
        gCutscene.workingHeader.pCutsceneHelperPtr = pData + gCutscene.pDataHeader->cutsceneHelperBlockOffset;
        gCutscene.workingHeader.cutsceneHelperCount = *(s32 *) gCutscene.workingHeader.pCutsceneHelperPtr;
        gCutscene.workingHeader.pCutsceneStaticLightPtr = pData + gCutscene.pDataHeader->cutsceneStaticLightBlockOffset;
        gCutscene.workingHeader.cutsceneStaticLightCount = *(s32 *) gCutscene.workingHeader.pCutsceneStaticLightPtr;
        gCutscene.workingHeader.pCutsceneMovingLightPtr = pData + gCutscene.pDataHeader->cutsceneMovingLightBlockOffset;
        gCutscene.workingHeader.cutsceneMovingLightCount = *(s32 *) gCutscene.workingHeader.pCutsceneMovingLightPtr;
        gCutscene.workingHeader.pCutsceneStaticMeshPtr = pData + gCutscene.pDataHeader->cutsceneStaticMeshBlockOffset;
        gCutscene.workingHeader.cutsceneStaticMeshCount = *(s32 *) gCutscene.workingHeader.pCutsceneStaticMeshPtr;
        gCutscene.workingHeader.pCutsceneSkinMeshPtr = pData + gCutscene.pDataHeader->cutsceneSkinMeshBlockOffset;
        gCutscene.workingHeader.cutsceneSkinMeshCount = *(s32 *) gCutscene.workingHeader.pCutsceneSkinMeshPtr;
        gCutscene.workingHeader.pCutsceneMovingMeshPtr = pData + gCutscene.pDataHeader->cutsceneMovingMeshBlockOffset;
        gCutscene.workingHeader.cutsceneMovingMeshCount = *(s32 *) gCutscene.workingHeader.pCutsceneMovingMeshPtr;

        if (gCutscene.workingHeader.cutsceneStaticMeshCount > 0) {
            gCutscene.staticMeshControls = Mem_Malloc(gCutscene.workingHeader.cutsceneStaticMeshCount * sizeof(sCutsceneDynMeshControl), "Cutscene");
            memset(gCutscene.staticMeshControls, 0, gCutscene.workingHeader.cutsceneStaticMeshCount * sizeof(sCutsceneDynMeshControl));
        }

        if (gCutscene.workingHeader.cutsceneSkinMeshCount > 0) {
            gCutscene.skinMeshControls = Mem_Malloc(gCutscene.workingHeader.cutsceneSkinMeshCount * sizeof(sCutsceneSkinMeshControl), "Cutscene");
            memset(gCutscene.skinMeshControls, 0, gCutscene.workingHeader.cutsceneSkinMeshCount * sizeof(sCutsceneSkinMeshControl));
        }

        if (gCutscene.workingHeader.cutsceneMovingMeshCount > 0) {
            gCutscene.movingMeshControls = Mem_Malloc(gCutscene.workingHeader.cutsceneMovingMeshCount * sizeof(sCutsceneDynMeshControl), "Cutscene");
            memset(gCutscene.movingMeshControls, 0, gCutscene.workingHeader.cutsceneMovingMeshCount * sizeof(sCutsceneDynMeshControl));
        }
    }

    return TRUE;
}

/*
================
Cutscene_Unload
================
*/
s32 Cutscene_Unload(void)
{
    Cutscene_Term();
    return TRUE;
}

/*
================
Cutscene_Play

Starts the loaded cutscene from its first frame. It is as long as the longest of its objects
================
*/
s32 Cutscene_Play(void)
{
    f32 ret;
    s32 i;
    u32 *pOffsetTable;  // the start and the size of each object in the block
    u8 *pHeader;        // our name

    gCutscene.timer.reset = TRUE;
    gCutscene.mainFrameTotal = 0.0f;
    gCutscene.mainFrameCounter = 0.0f;
    gCutscene.flags |= CUTSCENE_RUNNING | CUTSCENE_PLAYING;

    pOffsetTable = (u32 *) (gCutscene.workingHeader.pCutsceneCameraPtr + 4);
    for (i = 0; i < gCutscene.workingHeader.cutsceneCameraCount; i++) {
        // there is only one camera
        if (i > 0) {
            continue;
        }
        pHeader = gCutscene.workingHeader.pCutsceneCameraPtr + *pOffsetTable;
        ret = Cutscene_InitCamera(&gCutscene.cameraBackup, (sCutsceneCameraHeader *) pHeader);
        if (gCutscene.mainFrameTotal < ret) {
            gCutscene.mainFrameTotal = ret;
        }
        pOffsetTable += 2;
    }

    pOffsetTable = (u32 *) (gCutscene.workingHeader.pCutsceneHelperPtr + 4);
    for (i = 0; i < gCutscene.workingHeader.cutsceneHelperCount; i++) {
        pHeader = gCutscene.workingHeader.pCutsceneHelperPtr + *pOffsetTable;
        ret = Cutscene_InitHelper((sCutsceneHelperHeader *) pHeader);
        if (gCutscene.mainFrameTotal < ret) {
            gCutscene.mainFrameTotal = ret;
        }
        pOffsetTable += 2;
    }

    pOffsetTable = (u32 *) (gCutscene.workingHeader.pCutsceneStaticLightPtr + 4);
    for (i = 0; i < gCutscene.workingHeader.cutsceneStaticLightCount; i++) {
        pHeader = gCutscene.workingHeader.pCutsceneStaticLightPtr + *pOffsetTable;
        ret = Cutscene_InitStaticLight((sObjOldLight *) pHeader);
        if (gCutscene.mainFrameTotal < ret) {
            gCutscene.mainFrameTotal = ret;
        }
        pOffsetTable += 2;
    }

    pOffsetTable = (u32 *) (gCutscene.workingHeader.pCutsceneMovingLightPtr + 4);
    for (i = 0; i < gCutscene.workingHeader.cutsceneMovingLightCount; i++) {
        pHeader = gCutscene.workingHeader.pCutsceneMovingLightPtr + *pOffsetTable;
        ret = Cutscene_InitMovingLight((sCutsceneMovingLightHeader *) pHeader);
        if (gCutscene.mainFrameTotal < ret) {
            gCutscene.mainFrameTotal = ret;
        }
        pOffsetTable += 2;
    }

    pOffsetTable = (u32 *) (gCutscene.workingHeader.pCutsceneStaticMeshPtr + 4);
    for (i = 0; i < gCutscene.workingHeader.cutsceneStaticMeshCount; i++) {
        pHeader = gCutscene.workingHeader.pCutsceneStaticMeshPtr + *pOffsetTable;
        ret = Cutscene_InitStaticMesh(&gCutscene.staticMeshControls[i], gCutscene.world, (sCutsceneMeshVisHeader *) pHeader);
        if (gCutscene.mainFrameTotal < ret) {
            gCutscene.mainFrameTotal = ret;
        }
        pOffsetTable += 2;
    }

    pOffsetTable = (u32 *) (gCutscene.workingHeader.pCutsceneSkinMeshPtr + 4);
    for (i = 0; i < gCutscene.workingHeader.cutsceneSkinMeshCount; i++) {
        pHeader = gCutscene.workingHeader.pCutsceneSkinMeshPtr + *pOffsetTable;
        ret = Cutscene_InitSkinMesh(&gCutscene.skinMeshControls[i], gCutscene.world, (sCutsceneMeshVisHeader *) pHeader);
        if (gCutscene.mainFrameTotal < ret) {
            gCutscene.mainFrameTotal = ret;
        }
        pOffsetTable += 2;
    }

    pOffsetTable = (u32 *) (gCutscene.workingHeader.pCutsceneMovingMeshPtr + 4);
    for (i = 0; i < gCutscene.workingHeader.cutsceneMovingMeshCount; i++) {
        pHeader = gCutscene.workingHeader.pCutsceneMovingMeshPtr + *pOffsetTable;
        ret = Cutscene_InitMovingMesh(&gCutscene.movingMeshControls[i], gCutscene.world, (sCutsceneMeshVisHeader *) pHeader);
        if (gCutscene.mainFrameTotal < ret) {
            gCutscene.mainFrameTotal = ret;
        }
        pOffsetTable += 2;
    }

    return TRUE;
}

/*
================
Cutscene_Stop
================
*/
s32 Cutscene_Stop(void)
{
    s32 i;
    u32 *pOffsetTable;
    u8 *pHeader;        // our name

    gCutscene.mainFrameCounter = 0.0f;
    gCutscene.flags &= ~CUTSCENE_RUNNING;
    gCutscene.flags &= ~CUTSCENE_PLAYING;

    pOffsetTable = (u32 *) (gCutscene.workingHeader.pCutsceneCameraPtr + 4);
    for (i = 0; i < gCutscene.workingHeader.cutsceneCameraCount; i++) {
        // there is only one camera
        if (i > 0) {
            continue;
        }
        pHeader = gCutscene.workingHeader.pCutsceneCameraPtr + *pOffsetTable;
        Cutscene_DeInitCamera(&gCutscene.cameraBackup, (sCutsceneCameraHeader *) pHeader);
        pOffsetTable += 2;
    }

    pOffsetTable = (u32 *) (gCutscene.workingHeader.pCutsceneHelperPtr + 4);
    for (i = 0; i < gCutscene.workingHeader.cutsceneHelperCount; i++) {
        pHeader = gCutscene.workingHeader.pCutsceneHelperPtr + *pOffsetTable;
        Cutscene_DeInitHelper((sCutsceneHelperHeader *) pHeader);
        pOffsetTable += 2;
    }

    pOffsetTable = (u32 *) (gCutscene.workingHeader.pCutsceneStaticLightPtr + 4);
    for (i = 0; i < gCutscene.workingHeader.cutsceneStaticLightCount; i++) {
        pHeader = gCutscene.workingHeader.pCutsceneStaticLightPtr + *pOffsetTable;
        Cutscene_DeInitStaticLight((sObjOldLight *) pHeader);
        pOffsetTable += 2;
    }

    pOffsetTable = (u32 *) (gCutscene.workingHeader.pCutsceneMovingLightPtr + 4);
    for (i = 0; i < gCutscene.workingHeader.cutsceneMovingLightCount; i++) {
        pHeader = gCutscene.workingHeader.pCutsceneMovingLightPtr + *pOffsetTable;
        Cutscene_DeInitMovingLight((sCutsceneMovingLightHeader *) pHeader);
        pOffsetTable += 2;
    }

    pOffsetTable = (u32 *) (gCutscene.workingHeader.pCutsceneStaticMeshPtr + 4);
    for (i = 0; i < gCutscene.workingHeader.cutsceneStaticMeshCount; i++) {
        pHeader = gCutscene.workingHeader.pCutsceneStaticMeshPtr + *pOffsetTable;
        Cutscene_DeInitStaticMesh(&gCutscene.staticMeshControls[i], (sCutsceneMeshVisHeader *) pHeader);
        pOffsetTable += 2;
    }

    pOffsetTable = (u32 *) (gCutscene.workingHeader.pCutsceneSkinMeshPtr + 4);
    for (i = 0; i < gCutscene.workingHeader.cutsceneSkinMeshCount; i++) {
        pHeader = gCutscene.workingHeader.pCutsceneSkinMeshPtr + *pOffsetTable;
        Cutscene_DeInitSkinMesh(&gCutscene.skinMeshControls[i], (sCutsceneMeshVisHeader *) pHeader);
        pOffsetTable += 2;
    }

    pOffsetTable = (u32 *) (gCutscene.workingHeader.pCutsceneMovingMeshPtr + 4);
    for (i = 0; i < gCutscene.workingHeader.cutsceneMovingMeshCount; i++) {
        pHeader = gCutscene.workingHeader.pCutsceneMovingMeshPtr + *pOffsetTable;
        Cutscene_DeInitMovingMesh(&gCutscene.movingMeshControls[i], (sCutsceneMeshVisHeader *) pHeader);
        pOffsetTable += 2;
    }

    return TRUE;
}

/*
================
Cutscene_Pause
================
*/
s32 Cutscene_Pause(void)
{
    gCutscene.flags &= ~CUTSCENE_RUNNING;
    return TRUE;
}

/*
================
Cutscene_Resume
================
*/
s32 Cutscene_Resume(void)
{
    gCutscene.flags |= CUTSCENE_RUNNING;
    return TRUE;
}

/*
================
Cutscene_Update

Shows the current frame of the cutscene and moves its time on. At the end it begins again
================
*/
s32 Cutscene_Update(void)
{
    s32 i;
    u32 *pOffsetTable;
    u8 *pHeader;        // our name

    if (!(gCutscene.flags & CUTSCENE_PLAYING)) {
        return TRUE;
    }

    pOffsetTable = (u32 *) (gCutscene.workingHeader.pCutsceneCameraPtr + 4);
    for (i = 0; i < gCutscene.workingHeader.cutsceneCameraCount; i++) {
        // there is only one camera
        if (i > 0) {
            continue;
        }
        pHeader = gCutscene.workingHeader.pCutsceneCameraPtr + *pOffsetTable;
        pOffsetTable += 2;
        Cutscene_ProcessCamera(gCutscene.mainFrameCounter, (sCutsceneCameraHeader *) pHeader);
    }

    pOffsetTable = (u32 *) (gCutscene.workingHeader.pCutsceneHelperPtr + 4);
    for (i = 0; i < gCutscene.workingHeader.cutsceneHelperCount; i++) {
        pHeader = gCutscene.workingHeader.pCutsceneHelperPtr + *pOffsetTable;
        pOffsetTable += 2;
        Cutscene_ProcessHelper(gCutscene.mainFrameCounter, (sCutsceneHelperHeader *) pHeader);
    }

    pOffsetTable = (u32 *) (gCutscene.workingHeader.pCutsceneStaticLightPtr + 4);
    for (i = 0; i < gCutscene.workingHeader.cutsceneStaticLightCount; i++) {
        pHeader = gCutscene.workingHeader.pCutsceneStaticLightPtr + *pOffsetTable;
        pOffsetTable += 2;
        Cutscene_ProcessStaticLight(gCutscene.mainFrameCounter, (sObjOldLight *) pHeader);
    }

    pOffsetTable = (u32 *) (gCutscene.workingHeader.pCutsceneMovingLightPtr + 4);
    for (i = 0; i < gCutscene.workingHeader.cutsceneMovingLightCount; i++) {
        pHeader = gCutscene.workingHeader.pCutsceneMovingLightPtr + *pOffsetTable;
        pOffsetTable += 2;
        Cutscene_ProcessMovingLight(gCutscene.mainFrameCounter, (sCutsceneMovingLightHeader *) pHeader);
    }

    pOffsetTable = (u32 *) (gCutscene.workingHeader.pCutsceneStaticMeshPtr + 4);
    for (i = 0; i < gCutscene.workingHeader.cutsceneStaticMeshCount; i++) {
        pHeader = gCutscene.workingHeader.pCutsceneStaticMeshPtr + *pOffsetTable;
        pOffsetTable += 2;
        Cutscene_ProcessStaticMesh(gCutscene.mainFrameCounter, &gCutscene.staticMeshControls[i], (sCutsceneMeshVisHeader *) pHeader);
    }

    pOffsetTable = (u32 *) (gCutscene.workingHeader.pCutsceneSkinMeshPtr + 4);
    for (i = 0; i < gCutscene.workingHeader.cutsceneSkinMeshCount; i++) {
        pHeader = gCutscene.workingHeader.pCutsceneSkinMeshPtr + *pOffsetTable;
        pOffsetTable += 2;
        Cutscene_ProcessSkinMesh(gCutscene.mainFrameCounter, &gCutscene.skinMeshControls[i], (sCutsceneMeshVisHeader *) pHeader);
    }

    pOffsetTable = (u32 *) (gCutscene.workingHeader.pCutsceneMovingMeshPtr + 4);
    for (i = 0; i < gCutscene.workingHeader.cutsceneMovingMeshCount; i++) {
        pHeader = gCutscene.workingHeader.pCutsceneMovingMeshPtr + *pOffsetTable;
        pOffsetTable += 2;
        Cutscene_ProcessMovingMesh(gCutscene.mainFrameCounter, &gCutscene.movingMeshControls[i], (sCutsceneMeshVisHeader *) pHeader);
    }

    if (gCutscene.flags & CUTSCENE_RUNNING) {
        if (gCutscene.timer.reset == TRUE) {
            gCutscene.timer.oldTime = Timer_GetTime();
            gCutscene.timer.delta = 0.0f;
            gCutscene.timer.reset = FALSE;
        } else {
            gCutscene.timer.newTime = Timer_GetTime();
            gCutscene.timer.delta = (gCutscene.timer.newTime - gCutscene.timer.oldTime) * CUTSCENE_FRAMES_PER_MS;
        }
        gCutscene.mainFrameCounter = gCutscene.timer.delta;
    }

    if (gCutscene.mainFrameCounter > gCutscene.mainFrameTotal) {
        Cutscene_Play();
    }

    return TRUE;
}
