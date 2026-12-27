// natives.c -- the functions of the game that a script can call, and a hash table that finds one by its name

#include "common.h"
#include "Core/game/maths/inc/ps2_vecmat.h"

static PtrHashElement CreateHashElement(void);
static PtrHashElement CreateHashArray(u32 iSize);
static s32 StringHash(char *pString);
static u32 GetNextPrime(u32 iNumber);
static PtrHashElement GetNextSlot(PtrHashElement pElement);
static PtrHashElement FindStringInHashTable(char *pString);

static s32 giCurrentElement = 0;
static s32 giHashSize = 0;
static PtrHashElement gpHashTable = NULL;
static sCompiledFunc gNativeFunctions[] = {
    { "Obj_ScriptGetX", 1, { Obj_ScriptGetX } },
    { "Obj_ScriptGetY", 1, { Obj_ScriptGetY } },
    { "Obj_ScriptGetZ", 1, { Obj_ScriptGetZ } },
    { "Obj_ScriptSetCoordinates", 1, { Obj_ScriptSetCoordinates } },
    { "Obj_ScriptPointAtPosition", 1, { Obj_ScriptPointAtPosition } },
    { "Obj_ScriptPointAtObject", 1, { Obj_ScriptPointAtObject } },
    { "Obj_ScriptSetRotationX", 1, { Obj_ScriptSetRotationX } },
    { "Obj_ScriptSetRotationY", 1, { Obj_ScriptSetRotationY } },
    { "Obj_ScriptSetRotationZ", 1, { Obj_ScriptSetRotationZ } },
    { "Obj_ScriptCheckDistance", 1, { Obj_ScriptCheckDistance } },
    { "Obj_ScriptCheckDistance2D", 1, { Obj_ScriptCheckDistance2D } },
    { "Obj_ScriptGetClosestObject", 1, { Obj_ScriptGetClosestObject } },
    { "Obj_ScriptTriggerObject", 1, { Obj_ScriptTriggerObject } },
    { "Obj_ScriptHideObjObject", 1, { Obj_ScriptHideObjObject } },
    { "Obj_ScriptUnhideObjObject", 1, { Obj_ScriptUnhideObjObject } },
    { "Obj_ScriptSetCell", 1, { Obj_ScriptSetCell } },
    { "Obj_ScriptSendDestroyMessage", 1, { Obj_ScriptSendDestroyMessage } },
    { "Obj_ScriptGetMessage", 1, { Obj_ScriptGetMessage } },
    { "Obj_ScriptGetMessageParam", 1, { Obj_ScriptGetMessageParam } },
    { "Obj_ScriptGetHealth", 1, { Obj_ScriptGetHealth } },
    { "Obj_ScriptSetHealth", 1, { Obj_ScriptSetHealth } },
    { "Obj_ScriptGetObjectByName", 1, { Obj_ScriptGetObjectByName } },
    { "Obj_ScriptTempMissionComplete", 1, { Obj_ScriptTempMissionComplete } },
    { "Obj_ScriptGetTotalMessagesOfType", 1, { Obj_ScriptGetTotalMessagesOfType } },
    { "Obj_ScriptGetMessageOfType", 1, { Obj_ScriptGetMessageOfType } },
    { "Obj_ScriptSetUsable", 1, { Obj_ScriptSetUsable } },
    { "ObjVolume_ScriptIsInside", 1, { ObjVolume_ScriptIsInside } },
    { "ObjVolume_ScriptDraw", 1, { ObjVolume_ScriptDraw } },
    { "ObjVolume_ScriptShowInGameText", 1, { ObjVolume_ScriptShowInGameText } },
    { "ObjCharacter_ScriptGetClosestCharacter", 1, { ObjCharacter_ScriptGetClosestCharacter } },
    { "ObjCharacter_ScriptSetCombatTarget", 1, { ObjCharacter_ScriptSetCombatTarget } },
    { "ObjPlayer_ScriptGetPlayerCharacter", 1, { ObjPlayer_ScriptGetPlayerCharacter } },
    { "ObjCharacterNPC_ScriptIsNPC", 1, { ObjCharacterNPC_ScriptIsNPC } },
    { "ObjCharacterNPC_ScriptMoveToPosition", 1, { ObjCharacterNPC_ScriptMoveToPosition } },
    { "ObjCharacterNPC_ScriptMoveToObject", 1, { ObjCharacterNPC_ScriptMoveToObject } },
    { "ObjCharacterNPC_ScriptSetScriptControl", 1, { ObjCharacterNPC_ScriptSetScriptControl } },
    { "ObjCharacterNPC_ScriptIsDead", 1, { ObjCharacterNPC_ScriptIsDead } },
    { "ObjCharacterNPC_ScriptIsUnconscious", 1, { ObjCharacterNPC_ScriptIsUnconscious } },
    { "ObjCharacterNPC_ScriptSensedTarget", 1, { ObjCharacterNPC_ScriptSensedTarget } },
    { "ObjCharacterNPC_ScriptSpottedTarget", 1, { ObjCharacterNPC_ScriptSpottedTarget } },
    { "ObjCharacterNPC_ScriptHeardTarget", 1, { ObjCharacterNPC_ScriptHeardTarget } },
    { "ObjCharacterNPC_ScriptSensedTarget", 1, { ObjCharacterNPC_ScriptSensedTarget } },
    { "ObjCharacterNPC_ScriptTargetDistance", 1, { ObjCharacterNPC_ScriptTargetDistance } },
    { "ObjCharacterNPC_ScriptSetHealth", 1, { ObjCharacterNPC_ScriptSetHealth } },
    { "ObjCharacterNPC_ScriptSetStamina", 1, { ObjCharacterNPC_ScriptSetStamina } },
    { "ObjCharacterNPC_ScriptIsAtMovePoint", 1, { ObjCharacterNPC_ScriptIsAtMovePoint } },
    { "ObjSquad_ScriptCreateThugSquad", 1, { ObjSquad_ScriptCreateThugSquad } },
    { "ObjSquad_ScriptCreateMasterSquad", 1, { ObjSquad_ScriptCreateMasterSquad } },
    { "ObjSquad_ScriptAddAgent", 1, { ObjSquad_ScriptAddAgent } },
    { "VirtualMachine_ScriptTimerStart", 1, { VirtualMachine_ScriptTimerStart } },
    { "VirtualMachine_ScriptTimerCheck", 1, { VirtualMachine_ScriptTimerCheck } },
    { "VirtualMachine_ScriptTimerEnd", 1, { VirtualMachine_ScriptTimerEnd } },
    { "VirtualMachine_ScriptTimerElapsedTime", 1, { VirtualMachine_ScriptTimerElapsedTime } },
    { "SimpleCamera_ScriptSetInitialPosition", 1, { ObjSimpleCamera_ScriptSetInitialPosition } },
    { "SimpleCamera_ScriptSetInitialOrientation", 1, { ObjSimpleCamera_ScriptSetInitialOrientation } },
    { "SimpleCamera_ScriptCheckTarget", 1, { ObjSimpleCamera_ScriptCheckTarget } },
    { "SimpleCamera_ScriptSetTarget", 1, { ObjSimpleCamera_ScriptSetTarget } },
    { "SimpleCamera_ScriptGetOrientation", 1, { ObjSimpleCamera_ScriptGetOrientation } },
    { "SimpleCamera_ScriptSetRotationY", 1, { ObjSimpleCamera_ScriptSetRotationY } },
    { "SimpleCamera_ScriptGetLimit", 1, { ObjSimpleCamera_ScriptGetLimit } },
    { "SimpleCamera_ScriptCheckLimits", 1, { ObjSimpleCamera_ScriptCheckLimits } },
    { "ObjCamera_ScriptGetPlayerDistance", 1, { ObjCamera_ScriptGetPlayerDistance } },
    { "GamePlayPlayer_HealthyRule", 1, { GamePlayPlayer_HealthyRule } },
    { "GamePlayEmbassy_ScriptRule1", 1, { GamePlayEmbassy_ScriptRule1 } },
    { "GamePlayEmbassy_ScriptRestart", 1, { GamePlayEmbassy_ScriptRestart } },
    { "Sound_ScriptPlaySound", 1, { Sound_ScriptPlaySound } },
    { "ObjObject_ScriptUpdateDynobAnim", 1, { ObjObject_ScriptUpdateDynobAnim } },
    { "ObjObject_ScriptGetIntegerParameter", 1, { ObjObject_ScriptGetIntegerParameter } },
    { "ObjObject_ScriptGetRealParameter", 1, { ObjObject_ScriptGetRealParameter } },
    { "Master_ScriptAddCombatMove", 1, { Master_ScriptAddCombatMove } },
    { "Master_ScriptCreateMaster", 1, { Master_ScriptCreateMaster } },
    { "Thug_ScriptAddStandardCombatMove", 1, { Thug_ScriptAddStandardCombatMove } },
    { "Thug_ScriptAddBatonCombatMove", 1, { Thug_ScriptAddBatonCombatMove } },
    { "Thug_ScriptCreateStandardThug", 1, { Thug_ScriptCreateStandardThug } },
    { "Thug_ScriptCreateGunman", 1, { Thug_ScriptCreateGunman } },
    { "Thug_ScriptCreateBatonThug", 1, { Thug_ScriptCreateBatonThug } },
    { "ObjInstanceManager_DeleteObj", 1, { ObjInstanceManager_DeleteObj } },
    { "ObjObjectProjectile_GetFuseTime", 1, { ObjObjectProjectile_GetFuseTime } },
    { "ObjObjectProjectile_GetDamage", 1, { ObjObjectProjectile_GetDamage } },
    { "ObjObjectProjectile_GetRange", 1, { ObjObjectProjectile_GetRange } },
    { "ObjActive_ScriptBroadcastRangedMessage", 1, { ObjActive_ScriptBroadcastRangedMessage } },
    { "Script_GetClosestPortal", 1, { Script_GetClosestPortal } },
    { "Script_SetPortalActive", 1, { Script_SetPortalActive } },
    { "Script_UpdateCellFromPortal", 1, { Script_UpdateCellFromPortal } },
    { "TestScript_StartFire", 1, { TestScript_StartFire } }
};
static s32 giSizeNatives = sizeof(gNativeFunctions) / sizeof(gNativeFunctions[0]);
static sHashElement gStaticTableMem[256];

/*
================
NativeTable_CreateHash
================
*/
void NativeTable_CreateHash(void)
{
    PtrHashElement pElement;
    s32 i;
    u32 iHash; // our name

    giHashSize = GetNextPrime(giSizeNatives);

    gpHashTable = CreateHashArray(giHashSize);

    for (i = 0; i < giSizeNatives; i++) {
        iHash = StringHash(gNativeFunctions[i].pName) % giHashSize;

        if (gpHashTable[iHash].pElement) {
            pElement = GetNextSlot(&gpHashTable[iHash]);
            pElement->pNext = CreateHashElement();
            pElement = pElement->pNext;
            pElement->pElement = &gNativeFunctions[i];
        } else {
            gpHashTable[iHash].pElement = &gNativeFunctions[i];
        }
    }
}

/*
================
NativeTable_DeleteHash
================
*/
void NativeTable_DeleteHash(void)
{
    giCurrentElement = 0;
    giHashSize = 0;
    gpHashTable = NULL;
}

/*
================
NativeTable_Get

Returns NULL if there is no function of this name
================
*/
NativeFunc *NativeTable_Get(char *pName)
{
    PtrHashElement pElement;

    pElement = FindStringInHashTable(pName);

    if (pElement) {
        return pElement->pElement->func.pFnNative;
    }

    return NULL;
}

/*
================
CreateHashElement

Takes the next free one of the elements
================
*/
static PtrHashElement CreateHashElement(void)
{
    PtrHashElement pElement;

    pElement = &gStaticTableMem[giCurrentElement++];

    pElement->pElement = NULL;
    pElement->pNext = NULL;

    return pElement;
}

/*
================
CreateHashArray

Takes `iSize` elements for the table
================
*/
static PtrHashElement CreateHashArray(u32 iSize)
{
    u32 iIndex;

    iIndex = giCurrentElement;

    giCurrentElement += iSize;

    memset(&gStaticTableMem[iIndex], 0, iSize * sizeof(sHashElement));

    return &gStaticTableMem[iIndex];
}

/*
================
StringHash

The usual hash for the names of an ELF file
================
*/
static s32 StringHash(char *pString)
{
    char *pChar;
    u32 hash = 0;
    u32 test;

    for (pChar = pString; *pChar != '\0'; pChar++) {
        hash = (hash << 4) + *pChar;

        test = hash & 0xF0000000;
        if (test != 0) {
            hash ^= test >> 24;
            hash ^= test;
        }
    }

    return hash;
}

/*
================
GetNextPrime

The first prime number above `iNumber`, up to 1009
================
*/
static u32 GetNextPrime(u32 iNumber)
{
    u32 iPrimes[] = {
        2, 3, 5, 7, 11, 13, 17, 19, 23, 29, 31, 37, 41, 43, 47, 53, 59, 61, 67, 71, 73, 79, 83, 89, 97, 101, 103, 107, 109, 113, 127, 131, 137, 139,
        149, 151, 157, 163, 167, 173, 179, 181, 191, 193, 197, 199, 211, 223, 227, 229, 233, 239, 241, 251, 257, 263, 269, 271, 277, 281, 283, 293,
        307, 311, 313, 317, 331, 337, 347, 349, 353, 359, 367, 373, 379, 383, 389, 397, 401, 409, 419, 421, 431, 433, 439, 443, 449, 457, 461, 463,
        467, 479, 487, 491, 499, 503, 509, 521, 523, 541, 547, 557, 563, 569, 571, 577, 587, 593, 599, 601, 607, 613, 617, 619, 631, 641, 643, 647,
        653, 659, 661, 673, 677, 683, 691, 701, 709, 719, 727, 733, 739, 743, 751, 757, 761, 769, 773, 787, 797, 809, 811, 821, 823, 827, 829, 839,
        853, 857, 859, 863, 877, 881, 883, 887, 907, 911, 919, 929, 937, 941, 947, 953, 967, 971, 977, 983, 991, 997, 1009
    };
    u32 i;

    for (i = 0; i < sizeof(iPrimes) / sizeof(iPrimes[0]); i++) {
        if (iPrimes[i] > iNumber) {
            return iPrimes[i];
        }
    }

    return 1009;
}

/*
================
GetNextSlot

The last element of a chain
================
*/
static PtrHashElement GetNextSlot(PtrHashElement pElement)
{
    while (pElement->pNext) {
        pElement = pElement->pNext;
    }

    return pElement;
}

/*
================
FindStringInHashTable
================
*/
static PtrHashElement FindStringInHashTable(char *pString)
{
    PtrHashElement pElement;
    u32 iHash; // our name

    iHash = StringHash(pString) % giHashSize;

    pElement = &gpHashTable[iHash];

    while (pElement) {
        if (strcmp(pElement->pElement->pName, pString) == 0) {    // BUG: an empty place in the table has no pElement
            return pElement;
        }
        pElement = pElement->pNext;
    }

    return NULL;
}
