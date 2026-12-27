// snd.c -- sound, the part that is the same on every console. The work is done in ps2_snd_*.c

#include "common.h"
#include "Core/game/maths/inc/ps2_vecmat.h"

/*
================
Snd_LoadSamplesInit

Loads the game's sounds. gSampleID gets the number of each one
================
*/
s32 Snd_LoadSamplesInit(void)
{
    s32 *pSampleID = gSampleID; // our name

    Platform_LoadSamplesInit(pSampleID);

    return 1;
}

/*
================
Snd_Play
================
*/
void Snd_Play(s32 sampleID)
{
    Platform_Play(sampleID);
}

/*
================
Snd_Stop
================
*/
void Snd_Stop(s32 sampleID)
{
    Platform_Stop(sampleID);
}
