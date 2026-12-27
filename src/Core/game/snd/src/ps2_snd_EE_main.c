// ps2_snd_EE_main.c -- sound effects. The driver on the I/O processor does the work: this file loads the samples, sends them over and gives the driver its commands

#include "common.h"
#include "Core/game/maths/inc/ps2_vecmat.h"

#define SND_RPC_NUMBER 0x12345    // our name: the number under which the driver can be found

// Commands that only this file sends, our names like those of names.h
#define SND_CMD_INIT 0x100                      // 1: it has been started before
#define SND_CMD_SET_CORE_EFFECT 0x300
#define SND_CMD_GET_TRANSFER_BUFFER 0x700
#define SND_CMD_DOWNLOAD_SAMPLE 0x800
#define SND_CMD_MASK 0xFFFFFF00

// How SND_CMD_DOWNLOAD_SAMPLE has to take a piece of a sample. The rest of its number is the size, times 4
#define SND_DOWNLOAD_HEADER 1
#define SND_DOWNLOAD_MARKERS 2
#define SND_DOWNLOAD_DATA 3

#define SND_MAX_SOURCES 256
#define SND_NUM_GROUPS 8

static s32 Snd_InitRPC(void);
static s32 Snd_DownloadSample(sSndSample *pSample);
static BOOL Snd_TransferToIOP(u32 IOPAddress, void *pEEAddress, s32 size);
static void Snd_SetupGlobals(void);
static void Snd_SendRPC(void);

s32 gCurrentSample = -1;
static BOOL gbInitOK = FALSE;
static u8 gEETextBuffer[1024] = "RPC Message Init";
static u8 *gpRPCBufferPos = NULL;
s32 gSampleID[128];
sSndGlobal *gpSndGlobal;
sSndGlobal gSndGlobal;
static u32 gEEBuffer[16];
static sceSifClientData gClientData;
static sceSifDmaData gTransferData;
static u8 gRPCBuffer[16384];

/*
================
Platform_LoadSamplesInit

Loads all sound effects of the game and writes the numbers of the samples to `pSampleID`, which has to be gSampleID
================
*/
void Platform_LoadSamplesInit(s32 *pSampleID)
{
    memset(gSampleID, 0xFF, sizeof(gSampleID));

    *pSampleID++ = Snd_AddSample("back.smp");
    *pSampleID++ = Snd_AddSample("fselect.smp");
    *pSampleID++ = Snd_AddSample("move.smp");
    *pSampleID++ = Snd_AddSample("select.smp");
    *pSampleID++ = Snd_AddSample("wrong.smp");

    *pSampleID++ = Snd_AddSample("alarm1.smp");
    *pSampleID++ = Snd_AddSample("camwhir.smp");
    *pSampleID++ = Snd_AddSample("alert.smp");
    *pSampleID++ = Snd_AddSample("alert2.smp");
    *pSampleID++ = Snd_AddSample("allunitsfx.smp");
    *pSampleID++ = Snd_AddSample("huhfx.smp");
    *pSampleID++ = Snd_AddSample("huh2fx.smp");
    *pSampleID++ = Snd_AddSample("intruderspottedfx.smp");
    *pSampleID++ = Snd_AddSample("sighfx.smp");
    *pSampleID++ = Snd_AddSample("thisispatrolfx.smp");
    *pSampleID++ = Snd_AddSample("whoistherefx.smp");

    *pSampleID++ = Snd_AddSample("A1.smp");
    *pSampleID++ = Snd_AddSample("A2.smp");
    *pSampleID++ = Snd_AddSample("A3.smp");
    *pSampleID++ = Snd_AddSample("A4.smp");
    *pSampleID++ = Snd_AddSample("A5.smp");
    *pSampleID++ = Snd_AddSample("A6.smp");
    *pSampleID++ = Snd_AddSample("A7.smp");
    *pSampleID++ = Snd_AddSample("B1.smp");
    *pSampleID++ = Snd_AddSample("B2.smp");
    *pSampleID++ = Snd_AddSample("B3.smp");
    *pSampleID++ = Snd_AddSample("BLOCK2.smp");
    *pSampleID++ = Snd_AddSample("BLOCK4.smp");
    *pSampleID++ = Snd_AddSample("DUBKIK.smp");
    *pSampleID++ = Snd_AddSample("FALL1.smp");
    *pSampleID++ = Snd_AddSample("FALL11.smp");
    *pSampleID++ = Snd_AddSample("FALL2.smp");
    *pSampleID++ = Snd_AddSample("FALL4.smp");
    *pSampleID++ = Snd_AddSample("FALL5.smp");
    *pSampleID++ = Snd_AddSample("FEMHIT.smp");
    *pSampleID++ = Snd_AddSample("HEAD2.smp");
    *pSampleID++ = Snd_AddSample("HEAD3.smp");
    *pSampleID++ = Snd_AddSample("HIT10.smp");
    *pSampleID++ = Snd_AddSample("HIT11.smp");
    *pSampleID++ = Snd_AddSample("HIT15.smp");
    *pSampleID++ = Snd_AddSample("HIT17.smp");
    *pSampleID++ = Snd_AddSample("HIT3.smp");
    *pSampleID++ = Snd_AddSample("HIT4.smp");
    *pSampleID++ = Snd_AddSample("HUH10.smp");
    *pSampleID++ = Snd_AddSample("HUH11.smp");
    *pSampleID++ = Snd_AddSample("HUH13.smp");
    *pSampleID++ = Snd_AddSample("HURT.smp");
    *pSampleID++ = Snd_AddSample("MISS3.smp");
    *pSampleID++ = Snd_AddSample("MISS6.smp");
    *pSampleID++ = Snd_AddSample("MISSMOVE.smp");
    *pSampleID++ = Snd_AddSample("MOVE11.smp");
    *pSampleID++ = Snd_AddSample("MOVE15.smp");
    *pSampleID++ = Snd_AddSample("MOVE17.smp");
    *pSampleID++ = Snd_AddSample("MOVE3.smp");
    *pSampleID++ = Snd_AddSample("MOVE8.smp");
    *pSampleID++ = Snd_AddSample("SLO.smp");
    *pSampleID++ = Snd_AddSample("ZHIT6.smp");
    *pSampleID++ = Snd_AddSample("ZHUH.smp");
    *pSampleID++ = Snd_AddSample("ZHUH3.smp");

    *pSampleID++ = Snd_AddSample("foot1aLhard.smp");
    *pSampleID++ = Snd_AddSample("foot1aRhard.smp");
    *pSampleID++ = Snd_AddSample("foot2aLhard.smp");
    *pSampleID++ = Snd_AddSample("foot2aRhard.smp");
    *pSampleID++ = Snd_AddSample("hevpunch1.smp");
    *pSampleID++ = Snd_AddSample("hevpunch2.smp");
    *pSampleID++ = Snd_AddSample("lightpunch1.smp");
    *pSampleID++ = Snd_AddSample("lightpunch2.smp");
    *pSampleID++ = Snd_AddSample("lightpunch3.smp");
    *pSampleID++ = Snd_AddSample("lightpunch4.smp");
    *pSampleID++ = Snd_AddSample("lightpunch5.smp");
    *pSampleID++ = Snd_AddSample("lightpunch6.smp");
    *pSampleID++ = Snd_AddSample("lightpunch7.smp");
    *pSampleID++ = Snd_AddSample("lightpunch8.smp");
    *pSampleID++ = Snd_AddSample("medpunch1.smp");
    *pSampleID++ = Snd_AddSample("medpunch2.smp");
    *pSampleID++ = Snd_AddSample("neckbreak.smp");
    *pSampleID++ = Snd_AddSample("premove.smp");
    *pSampleID++ = Snd_AddSample("whoosh1.smp");
    *pSampleID++ = Snd_AddSample("whoosh2.smp");
    *pSampleID++ = Snd_AddSample("whoosh3.smp");
    *pSampleID++ = Snd_AddSample("whoosh4.smp");
    *pSampleID++ = Snd_AddSample("whoosh5.smp");
    *pSampleID++ = Snd_AddSample("whoosh6.smp");

    *pSampleID++ = Snd_AddSample("fizz.smp");
    *pSampleID++ = Snd_AddSample("flare1.smp");
}

/*
================
Platform_Play

Plays a sound effect with full volume
================
*/
void Platform_Play(s32 sampleID)
{
    sSndSource *pSndSource;

    if (!gbInitOK) {
        return;
    }

    if (Snd_IsSampleUsed(sampleID)) {
        return;
    }

    pSndSource = Snd_AddSource(sampleID);
    if (pSndSource) {
        pSndSource->info.volume = SND_MAX_VOLUME;
        pSndSource->update |= SND_FLAG_VOLUME;
    }
}

/*
================
Platform_Stop
================
*/
void Platform_Stop(s32 sampleID)
{
    if (!gbInitOK) {
        return;
    }

    if (Snd_IsSampleUsed(sampleID)) {
        Snd_RemoveSampleSources(sampleID);
    }
}

/*
================
Snd_Init

Starts the driver, or resets it if it runs already. Each of the two cores of the sound chip gets its effect at the first start only
================
*/
void Snd_Init(s32 effectType0, s32 effectType1)
{
    Snd_SetupGlobals();

    if (gbInitOK) {
        Snd_SendRPCMessage(SND_CMD_INIT, 1);
    } else {
        Snd_InitRPC();
        Snd_SendRPCMessage(SND_CMD_INIT, 0);
    }

    Snd_SendRPCMessage(SND_CMD_SET_MASTER_VOLUME | 0, SND_MAX_VOLUME);
    Snd_SendRPCMessage(SND_CMD_SET_MASTER_VOLUME | 1, SND_MAX_VOLUME);

    if (!gbInitOK) {
        Snd_SendRPCMessage(SND_CMD_SET_CORE_EFFECT | 0, effectType0);
        Snd_SendRPCMessage(SND_CMD_SET_CORE_EFFECT | 1, effectType1);
    }

    gbInitOK = TRUE;
}

/*
================
Snd_Term
================
*/
void Snd_Term(void)
{
}

/*
================
Snd_Update

Called once a frame
================
*/
void Snd_Update(void)
{
    if (!gbInitOK) {
        return;
    }

    Snd_UpdateSources();
    Snd_SendRPC();
}

/*
================
Snd_AddSample

Loads a sample and sends it to the driver. Returns its number, or -1
================
*/
s32 Snd_AddSample(char *fileName)
{
    s32 length;
    sSndSample *pSample; // our name
    s32 sampleIndex;

    pSample = Res_Load(fileName, &length, "sSndSample");

    sampleIndex = Snd_DownloadSample(pSample);
    if (sampleIndex < 0) {
        return -1;
    }

    gCurrentSample = sampleIndex;
    gpRPCBufferPos = gRPCBuffer;

    return sampleIndex;
}

/*
================
Snd_ShowInfo
================
*/
void Snd_ShowInfo(void)
{
    Snd_SendRPCMessage(SND_CMD_SHOW_INFO, 0);
}

/*
================
Snd_GetMessages

What the driver has to say, as a text
================
*/
char *Snd_GetMessages(u32 type)
{
    Snd_SendRPCMessage(SND_CMD_GET_MESSAGES, type);

    return (char *) gEETextBuffer;
}

/*
================
Snd_GetKeyEnd
================
*/
u32 Snd_GetKeyEnd(s32 channel)
{
    return Snd_SendRPCMessage(SND_CMD_GET_KEY_END | channel, 0);
}

/*
================
Snd_GetKeyOn
================
*/
u32 Snd_GetKeyOn(s32 channel)
{
    return Snd_SendRPCMessage(SND_CMD_GET_KEY_ON | channel, 0);
}

/*
================
Snd_GetKeyOff
================
*/
u32 Snd_GetKeyOff(s32 channel)
{
    return Snd_SendRPCMessage(SND_CMD_GET_KEY_OFF | channel, 0);
}

/*
================
Snd_SendRPCMessage

Sends a command to the driver, waits, and returns the answer. `data` is a number, or for two of the commands the address of what they need
================
*/
s32 Snd_SendRPCMessage(s32 command, s32 data)
{
    s32 *pRPCCommand;

    pRPCCommand = (s32 *) gpRPCBufferPos;

    switch (command & SND_CMD_MASK) {
    case SND_CMD_SOURCE_PLAY:
        memcpy(gEEBuffer, (void *) data, sizeof(sSndInfo));
        sceSifCallRpc(&gClientData, command, 0, gEEBuffer, 32, gEEBuffer, 4, NULL, NULL);
        break;

    case SND_CMD_STREAM_PLAY:
        memcpy(gEEBuffer, (void *) data, sizeof(sSndStreamInfo));
        sceSifCallRpc(&gClientData, command, 0, gEEBuffer, 64, gEEBuffer, 4, NULL, NULL);
        break;

    case SND_CMD_GET_MESSAGES:
        gEEBuffer[0] = data;
        sceSifCallRpc(&gClientData, command, 0, gEEBuffer, 16, gEETextBuffer, sizeof(gEETextBuffer), NULL, NULL);
        break;

    default:
        gEEBuffer[0] = data;
        sceSifCallRpc(&gClientData, command, 0, gEEBuffer, 16, gEEBuffer, 4, NULL, NULL);
        break;
    }

    // the list of commands is only kept: Snd_SendRPC throws it away
    *pRPCCommand = command;
    pRPCCommand++;
    gpRPCBufferPos = (u8 *) pRPCCommand;

    return gEEBuffer[0];
}

/*
================
Snd_IsSampleUsed

Whether a source has this number. guess: `active` once held the number of the sample, which is what Platform_Play asks for
================
*/
int Snd_IsSampleUsed(u32 sample)
{
    sSndSource *pSource;
    u32 lp;

    if (sample == -1) {
        return FALSE;
    }

    pSource = gSource;
    for (lp = 0; lp < gNumSources; lp++) {
        if (pSource->active == sample) {
            return TRUE;
        }
        pSource++;
    }

    return FALSE;
}

/*
================
Snd_IsSampleIDPlaying

Whether a source plays this sample
================
*/
int Snd_IsSampleIDPlaying(u32 sampleID)
{
    sSndSource *pSource;
    u32 lp;

    if (sampleID == -1) {
        return FALSE;
    }

    pSource = gSource;
    for (lp = 0; lp < gNumSources; lp++) {
        if (pSource->info.sample == sampleID) {
            return TRUE;
        }
        pSource++;
    }

    return FALSE;
}

/*
================
Snd_RemoveSampleIDSources

Stops all sources that play this sample
================
*/
void Snd_RemoveSampleIDSources(u32 sampleID)
{
    sSndSource *pSource; // our name
    u32 lp;

    for (lp = 0; lp < gNumSources; lp++) {
        pSource = &gSource[lp];
        if (pSource->info.sample == sampleID) {
            Snd_RemoveSource(pSource);
        }
    }
}

/*
================
Snd_RemoveSampleSources

Stops the source with this number: see Snd_IsSampleUsed
================
*/
void Snd_RemoveSampleSources(u32 sample)
{
    sSndSource *pSource; // our name
    u32 lp;

    for (lp = 0; lp < gNumSources; lp++) {
        pSource = &gSource[lp];
        if (pSource->active == sample) {
            Snd_RemoveSource(pSource);
        }
    }
}

/*
================
Snd_InitRPC

Finds the driver. Returns 0, or -1 if that isn't possible
================
*/
static s32 Snd_InitRPC(void)
{
    sceSifInitRpc(0);

    while (1) {
        if (sceSifBindRpc(&gClientData, SND_RPC_NUMBER, 0) < 0) {
            return -1;
        }

        if (gClientData.serve) {
            break;
        }
    }

    return 0;
}

/*
================
Snd_DownloadSample

Sends a sample to the driver in small pieces: first its header, then the markers and the sound itself. Returns its number, or -1
================
*/
static s32 Snd_DownloadSample(sSndSample *pSample)
{
    u32 iopTransferBuf;
    s32 sizeRemaining;
    u8 *pData;
    s32 sampleID;

    iopTransferBuf = Snd_SendRPCMessage(SND_CMD_GET_TRANSFER_BUFFER, 0);
    sizeRemaining = pSample->dataSize + sizeof(sSndSample) + pSample->numMarkers * sizeof(sSndSampleMark);
    pData = (u8 *) pSample;
    sampleID = -1;

    while (sizeRemaining > 0) {
        u32 sendBufferSize;
        s32 bytesTransferred;

        sendBufferSize = MIN(sizeRemaining, sizeof(gEEBuffer));

        memcpy(gEEBuffer, pData, sendBufferSize);

        if (!Snd_TransferToIOP(iopTransferBuf, gEEBuffer, sendBufferSize)) {
            continue;
        }

        if (pData == (u8 *) pSample) {
            sampleID = Snd_SendRPCMessage(SND_CMD_DOWNLOAD_SAMPLE, (sendBufferSize << 2) | SND_DOWNLOAD_HEADER);
            if (sampleID < 0) {
                break;
            }
            bytesTransferred = sizeof(sSndSample);
        } else if (pData >= (u8 *) pSample + pSample->dataOffset) {
            bytesTransferred = Snd_SendRPCMessage(SND_CMD_DOWNLOAD_SAMPLE, (sendBufferSize << 2) | SND_DOWNLOAD_DATA);
        } else {
            bytesTransferred = Snd_SendRPCMessage(SND_CMD_DOWNLOAD_SAMPLE, (sendBufferSize << 2) | SND_DOWNLOAD_MARKERS);
        }

        if (bytesTransferred < 0) {
            return -1;
        }

        sizeRemaining -= bytesTransferred;
        pData += bytesTransferred;
    }

    return sampleID;
}

/*
================
Snd_TransferToIOP

Copies data into the memory of the I/O processor. Returns FALSE if the transfer couldn't be started
================
*/
static BOOL Snd_TransferToIOP(u32 IOPAddress, void *pEEAddress, s32 size)
{
    u32 queueID;

    gTransferData.data = (u32) pEEAddress;
    gTransferData.addr = IOPAddress;
    gTransferData.size = size;
    gTransferData.mode = 0;

    FlushCache(WRITEBACK_DCACHE);

    queueID = sceSifSetDma(&gTransferData, 1);
    if (queueID == 0) {
        return FALSE;
    }

    while (sceSifDmaStat(queueID) >= 0) {
    }

    return TRUE;
}

/*
================
Snd_SetupGlobals

Sets all volumes to their maximum, says how a new source sounds, and forgets all sources
================
*/
static void Snd_SetupGlobals(void)
{
    u32 i;

    gpSndGlobal = &gSndGlobal;

    gSndGlobal.mode = 1;
    gSndGlobal.masterVolume = SND_MAX_VOLUME;

    for (i = 0; i < SND_NUM_GROUPS; i++) {
        gSndGlobal.groupVolume[i] = SND_MAX_VOLUME;
    }

    gpSndGlobal->effects.type = 0;
    gpSndGlobal->effects.volume = SND_MAX_VOLUME;
    gpSndGlobal->effects.pan = SND_PAN_CENTRE;

    gpSndGlobal->defaultSrc.update = SND_FLAG_VOLUME | SND_FLAG_PAN | SND_FLAG_PITCH;

    gpSndGlobal->defaultSrc.info.mode = 2;
    gpSndGlobal->defaultSrc.info.proc = 0;
    gpSndGlobal->defaultSrc.info.volume = SND_MAX_VOLUME;
    gpSndGlobal->defaultSrc.info.pan = SND_PAN_CENTRE;
    gpSndGlobal->defaultSrc.info.pitch = SND_PITCH_NORMAL;
    gpSndGlobal->defaultSrc.info.group = 0;
    gpSndGlobal->defaultSrc.info.sample = -1;

    gpSndGlobal->defaultSrc.priority = 0.0f;
    gpSndGlobal->defaultSrc.object = NULL;
    gpSndGlobal->defaultSrc.minDistance = 1.0f;
    gpSndGlobal->defaultSrc.maxDistance = 1000.0f;

    gpSndGlobal->defaultSrc.playing = -1;
    gpSndGlobal->defaultSrc.active = -1;

    for (i = 0; i < SND_MAX_SOURCES; i++) {
        gSource[i].active = -1;
    }
    gNumSources = 0;

    gpRPCBufferPos = gRPCBuffer;
}

/*
================
Snd_SendRPC

Forgets the list of commands. guess: it was to send them all at once, but Snd_SendRPCMessage sends each one itself
================
*/
static void Snd_SendRPC(void)
{
    s32 *pRPCCommand;

    pRPCCommand = (s32 *) gRPCBuffer;

    while (pRPCCommand < (s32 *) gpRPCBufferPos) {
        pRPCCommand++;
    }

    gpRPCBufferPos = gRPCBuffer;
}
