// res.c -- remembers which files of the game are in memory, so that each is loaded only once

#include "common.h"

#define RES_MAX_REFS 4096
#define RES_NUM_BUCKETS 67

sResFileRef *gpResEmptyRefs = NULL;
sResFileRef *gpResAllRefs = NULL;
char gaResFileRoot[64] = "\\res\\";
sResFileRef *gpResBuckets[RES_NUM_BUCKETS];
u8 *gpResCrData;

/*
================
Res_SetRoot

Sets the folder in which all files are
================
*/
void Res_SetRoot(char *root)
{
    strcpy(gaResFileRoot, root);
}

/*
================
Res_GetRoot
================
*/
char *Res_GetRoot(void)
{
    return gaResFileRoot;
}

/*
================
Res_Init

Puts all entries on the list of empty ones. They stand in the buffer, or in memory of their own if it is NULL
================
*/
void Res_Init(void *pBuffer)
{
    s32 i;

    if (pBuffer) {
        gpResAllRefs = pBuffer;
    } else {
        gpResAllRefs = Mem_Malloc(RES_MAX_REFS * sizeof(sResFileRef), "sResFileRef");
    }

    for (i = 0; i < RES_MAX_REFS - 1; i++) {
        gpResAllRefs[i].pNext = &gpResAllRefs[i + 1];
    }
    gpResAllRefs[RES_MAX_REFS - 1].pNext = NULL;

    gpResEmptyRefs = gpResAllRefs;

    for (i = 0; i < RES_NUM_BUCKETS; i++) {
        gpResBuckets[i] = NULL;
    }

    PlatformRes_Init();
}

/*
================
Res_Term
================
*/
void Res_Term(void)
{
}

/*
================
Res_Unload

Forgets a file and frees its memory, however many times it was asked for
================
*/
void Res_Unload(char *fileName)
{
    sResFileRef *pRef;
    s32 bucket; // our name

    bucket = Res_GetBucket(fileName);
    pRef = Res_FindAndRemoveRef(bucket, fileName);

    if (pRef) {
        Mem_Free(pRef->pData);
        Res_AddRefToEmpty(pRef);
    }
}

/*
================
Res_PureUnload

Forgets a file, but leaves its memory to the caller: for files that were loaded with Res_PureLoad
================
*/
void Res_PureUnload(char *fileName)
{
    sResFileRef *pRef;
    s32 bucket; // our name

    bucket = Res_GetBucket(fileName);
    pRef = Res_FindAndRemoveRef(bucket, fileName);

    if (pRef) {
        Res_AddRefToEmpty(pRef);
    }
}

/*
================
Res_UnloadAll

Does Res_Unload for each file of a collection that Res_LoadAll has loaded
================
*/
void Res_UnloadAll(void *pAddr)
{
    u32 lp;
    sResFileRef *pRef;
    sResAll *pAll = pAddr;
    char *pFileName;
    s32 bucket; // our name

    for (lp = 0; lp < pAll->numFiles; lp++) {
        pFileName = pAll->pFiles[lp].fName;

        bucket = Res_GetBucket(pFileName);
        pRef = Res_FindAndRemoveRef(bucket, pFileName);

        if (pRef) {
            Mem_Free(pRef->pData);
            Res_AddRefToEmpty(pRef);
        }
    }
}

/*
================
Res_PureUnloadAll

Forgets each file of a collection, but leaves the memory to the caller
================
*/
void Res_PureUnloadAll(void *pAddr)
{
    u32 lp;
    sResFileRef *pRef;
    sResAll *pAll = pAddr;
    char *pFileName;
    s32 bucket; // our name

    for (lp = 0; lp < pAll->numFiles; lp++) {
        pFileName = pAll->pFiles[lp].fName;

        bucket = Res_GetBucket(pFileName);
        pRef = Res_FindAndRemoveRef(bucket, pFileName);

        if (pRef) {
            Res_AddRefToEmpty(pRef);
        }
    }
}

/*
================
Res_GetBucket

Which list a file belongs to: a sum over the first 16 letters of its name. Turns the name into small letters
================
*/
s32 Res_GetBucket(char *fileName)
{
    s32 count;
    char *pc;
    s32 bucket = 0;

    strlwr(fileName);
    count = strlen(fileName);
    count = MIN(count, 16);

    for (pc = fileName; count; count--) {
        bucket += *pc++;
    }

    bucket %= RES_NUM_BUCKETS;

    return bucket;
}

/*
================
Res_GetExistingFileData

Returns the data of a file that is in memory already and counts one more use of it, or returns NULL. `pLen` may be NULL
================
*/
void *Res_GetExistingFileData(char *fileName, s32 bucket, s32 *pLen)
{
    sResFileRef *pRef;

    pRef = gpResBuckets[bucket];
    while (pRef) {
        if (strcmp(fileName, pRef->filename) == 0) {
            if (pLen) {
                *pLen = pRef->len;
            }
            pRef->refCount++;
            return pRef->pData;
        }
        pRef = pRef->pNext;
    }

    return NULL;
}

/*
================
Res_StoreFileRef

Remembers a file that has just been loaded
================
*/
void Res_StoreFileRef(char *fileName, u32 len, void *pData, s32 bucket)
{
    sResFileRef *pRef;

    pRef = gpResEmptyRefs;
    if (!pRef) {
        printf("Could not store a reference to the resource just loaded.\n");
        return;
    }

    gpResEmptyRefs = pRef->pNext;

    strcpy(pRef->filename, fileName);
    pRef->len = len;
    pRef->pData = pData;
    pRef->refCount = 1;

    pRef->pNext = gpResBuckets[bucket];
    gpResBuckets[bucket] = pRef;
}

/*
================
Res_AddRefToEmpty

Puts an entry that is free again behind the first empty one. With none left it writes through a NULL pointer
================
*/
void Res_AddRefToEmpty(sResFileRef *pRef)
{
    pRef->filename[0] = '\0';
    pRef->len = 0;
    pRef->pData = NULL;
    pRef->refCount = 0;

    pRef->pNext = gpResEmptyRefs->pNext;    // BUG: gpResEmptyRefs is NULL when all entries were in use
    gpResEmptyRefs->pNext = pRef;
}

/*
================
Res_FindAndRemoveRef

Takes a file out of its list. Returns its entry, or NULL if it isn't there
================
*/
sResFileRef *Res_FindAndRemoveRef(s32 bucket, char *fileName)
{
    sResFileRef *pRef;
    sResFileRef *pRefPrev;

    pRef = gpResBuckets[bucket];
    pRefPrev = NULL;

    while (pRef) {
        if (strcmp(fileName, pRef->filename) == 0) {
            if (pRefPrev) {
                pRefPrev->pNext = pRef->pNext;
            } else {
                gpResBuckets[bucket] = pRef->pNext;
            }
            return pRef;
        }
        pRefPrev = pRef;
        pRef = pRef->pNext;
    }

    return NULL;
}

/*
================
Res_IsCrunched

Whether the name says that the file is packed
================
*/
int Res_IsCrunched(char *hostName)
{
    char *pExtension; // our name
    int isCrunched; // our name

    if (strlen(hostName) < 3) {
        return FALSE;
    }

    pExtension = &hostName[strlen(hostName) - 3];

    isCrunched = strcasecmp(pExtension, ".cr") == 0;

    return isCrunched;
}
