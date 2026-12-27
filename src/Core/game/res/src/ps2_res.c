// ps2_res.c -- loads the game's files from the disc

#include "common.h"
#include "Core/game/maths/inc/ps2_vecmat.h"

static void Res_MakeHostName(char *pDest, char *fileName);
static void *Res_LoadCrunched(void *pAddr, char *hostName, u32 *pLen, char *typeStr);

sCrunch gResCrunch;

/*
================
PlatformRes_Init
================
*/
void PlatformRes_Init(void)
{
}

/*
================
Res_Wait

Waits until the stream has done its work
================
*/
int Res_Wait(void)
{
    int modret;

    if (!gRdr.inFrame) {
        modret = Strm_GetState(RES_STREAM, TRUE, NULL);
        return modret;
    }

    return modret;    // BUG: it has no value here, and nothing was waited for
}

/*
================
Res_Load

Loads a file into memory of its own, or returns the data that is there already. Returns NULL if the file can't be opened
================
*/
void *Res_Load(char *fileName, s32 *pLen, char *typeStr)
{
    char hostName[256];
    s32 len;
    void *pData;
    s32 bucket;

    bucket = Res_GetBucket(fileName);

    pData = Res_GetExistingFileData(fileName, bucket, pLen);
    if (pData) {
        return pData;
    }

    Res_MakeHostName(hostName, fileName);

    if (!Res_IsCrunched(fileName)) {
        Strm_OpenFile(RES_STREAM, hostName);
        if (Strm_GetState(RES_STREAM, TRUE, NULL) != STRM_IDLE) {
            return NULL;
        }

        len = Strm_GetFileSize(RES_STREAM);
        pData = Mem_Malloc(len, typeStr);
        Strm_ReadFile(RES_STREAM, 0, len, pData);
        Res_Wait();

        Strm_CloseFile(RES_STREAM);
    } else {
        pData = Res_LoadCrunched(NULL, hostName, &len, typeStr);
    }

    if (pLen) {
        *pLen = len;
    }

    Res_StoreFileRef(fileName, len, pData, bucket);

    return pData;
}

/*
================
Res_PureLoad

The same, but a file that isn't there yet is loaded to `pAddr`
================
*/
void *Res_PureLoad(void *pAddr, char *fileName, s32 *pLen)
{
    char hostName[256];
    s32 len;
    void *pData;
    s32 bucket;

    bucket = Res_GetBucket(fileName);

    pData = Res_GetExistingFileData(fileName, bucket, pLen);
    if (pData) {
        return pData;
    }

    Res_MakeHostName(hostName, fileName);

    if (!Res_IsCrunched(fileName)) {
        Strm_OpenFile(RES_STREAM, hostName);
        if (Strm_GetState(RES_STREAM, TRUE, NULL) != STRM_IDLE) {
            return NULL;
        }

        len = Strm_GetFileSize(RES_STREAM);
        pData = pAddr;
        Strm_ReadFile(RES_STREAM, 0, len, pData);
        Res_Wait();

        Strm_CloseFile(RES_STREAM);
    } else {
        pData = Res_LoadCrunched(pAddr, hostName, &len, NULL);
    }

    if (pLen) {
        *pLen = len;
    }

    Res_StoreFileRef(fileName, len, pData, bucket);

    return pData;
}

/*
================
Res_LoadAll

Loads a collection of files that was packed into one file, and remembers each of them, so that Res_Load finds it
================
*/
void *Res_LoadAll(char *fName, s32 *pLen)
{
    char hostName[256];
    s32 len;
    sResAll *pAll;
    char *pFileName;
    u32 lp;
    u8 *pData;
    s32 bucket;
    void *pExisting; // our name

    Res_MakeHostName(hostName, fName);

    if (!Res_IsCrunched(fName)) {
        Strm_OpenFile(RES_STREAM, hostName);
        if (Strm_GetState(RES_STREAM, TRUE, NULL) != STRM_IDLE) {
            return NULL;
        }

        len = Strm_GetFileSize(RES_STREAM);
        pAll = Mem_Malloc(len, fName);
        Strm_ReadFile(RES_STREAM, 0, len, pAll);
        Res_Wait();

        Strm_CloseFile(RES_STREAM);
    } else {
        pAll = Res_LoadCrunched(NULL, hostName, &len, fName);
    }

    if (pLen) {
        *pLen = len;
    }

    pAll->pFiles = (sResAllFile *) (pAll + 1);

    // the data of the files stands behind the list, each at a multiple of 32 bytes
    pData = (u8 *) pAll + (sizeof(sResAll) + pAll->numFiles * sizeof(sResAllFile) + 31) / 32 * 32;

    for (lp = 0; lp < pAll->numFiles; lp++) {
        pFileName = pAll->pFiles[lp].fName;

        bucket = Res_GetBucket(pFileName);

        pExisting = Res_GetExistingFileData(pFileName, bucket, NULL);

        if (!pExisting) {
            Res_StoreFileRef(pFileName, pAll->pFiles[lp].size, pData, bucket);
        }

        pData += pAll->pFiles[lp].size;
    }

    return pAll;
}

/*
================
Res_PureLoadAll

The same with the collection at `pAddr`
================
*/
void *Res_PureLoadAll(void *pAddr, char *fName, s32 *pLen)
{
    char hostName[256];
    s32 len;
    sResAll *pAll;
    char *pFileName;
    u32 lp;
    u8 *pData;
    s32 bucket;
    void *pExisting; // our name

    Res_MakeHostName(hostName, fName);

    if (!Res_IsCrunched(fName)) {
        Strm_OpenFile(RES_STREAM, hostName);
        if (Strm_GetState(RES_STREAM, TRUE, NULL) != STRM_IDLE) {
            return NULL;
        }

        len = Strm_GetFileSize(RES_STREAM);
        pAll = pAddr;
        Strm_ReadFile(RES_STREAM, 0, len, pAll);
        Res_Wait();

        Strm_CloseFile(RES_STREAM);
    } else {
        pAll = Res_LoadCrunched(pAddr, hostName, &len, fName);
    }

    if (pLen) {
        *pLen = len;
    }

    pAll->pFiles = (sResAllFile *) (pAll + 1);

    // the data of the files stands behind the list, each at a multiple of 32 bytes
    pData = (u8 *) pAll + (sizeof(sResAll) + pAll->numFiles * sizeof(sResAllFile) + 31) / 32 * 32;

    for (lp = 0; lp < pAll->numFiles; lp++) {
        pFileName = pAll->pFiles[lp].fName;

        bucket = Res_GetBucket(pFileName);

        pExisting = Res_GetExistingFileData(pFileName, bucket, NULL);

        if (!pExisting) {
            Res_StoreFileRef(pFileName, pAll->pFiles[lp].size, pData, bucket);
        }

        pData += pAll->pFiles[lp].size;
    }

    return pAll;
}

/*
================
Res_MakeHostName

The whole name of a file. The disc wants it in capitals and with a version behind it
================
*/
static void Res_MakeHostName(char *pDest, char *fileName)
{
    strcpy(pDest, gaResFileRoot);
    strcat(pDest, fileName);

    if (strncmp(gaResFileRoot, "cdrom", 5) == 0) {
        strcat(pDest, ";1");
        strupr(&pDest[5]);
    }
}

/*
================
Res_LoadCrunched

Loads a packed file and unpacks it where it lies. With NULL for `pAddr` it gets memory of its own. The name asks for "file.ext.cr", but the
file on the disc is called "file.cr"
================
*/
static void *Res_LoadCrunched(void *pAddr, char *hostName, u32 *pLen, char *typeStr)
{
    s32 fileLen;
    void *pData;
    char hostName2[1024];
    s32 error;

    strcpy(hostName2, hostName);
    strcpy(&hostName2[strlen(hostName2) - 6], "cr");

    Strm_OpenFile(RES_STREAM, hostName2);
    error = Strm_GetState(RES_STREAM, TRUE, NULL);
    if (error != STRM_IDLE) {
        printf("Error = %d\n", error);
        return NULL;
    }

    fileLen = Strm_GetFileSize(RES_STREAM);

    Strm_ReadFile(RES_STREAM, 0, sizeof(sCrunch), &gResCrunch);
    Res_Wait();

    if (pAddr) {
        pData = pAddr;
    } else {
        pData = Mem_Malloc(gResCrunch.oldlen, typeStr);
    }

    Strm_ReadFile(RES_STREAM, sizeof(sCrunch), fileLen - sizeof(sCrunch), pData);
    Res_Wait();

    Strm_CloseFile(RES_STREAM);

    Cr_DeCrunchInPlace(&gResCrunch, pData);

    if (pLen) {
        *pLen = gResCrunch.oldlen;
    }

    return pData;
}
