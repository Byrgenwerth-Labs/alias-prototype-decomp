// ps2_snd_EE_source.c -- the sounds that play at the moment. A source is one of them: what it plays, how loud and from where. The functions here only change
// gSource; Snd_UpdateSources tells the driver on the I/O processor about it once a frame

#include "common.h"
#include "Core/game/maths/inc/ps2_vecmat.h"

#define SND_MAX_SOURCES 256

#define SND_PROC_LOOPS 1    // in sSndSource::info.proc: the driver has said that this sample doesn't end by itself

static s32 Snd_GetFreeSource(void);

u32 gNumSources = 0;
sSndSource gSource[SND_MAX_SOURCES];

/*
================
Snd_AddSource

Lets a sample play from the next Snd_UpdateSources on, with the usual volume, pan and pitch. The caller changes these in the source that it gets,
and flags them in `update`. Returns NULL if there is no such sample or no free source
================
*/
sSndSource *Snd_AddSource(s32 sampleID)
{
    s32 sourceID;
    sSndSource *pSource;

    if (sampleID < 0) {
        return NULL;
    }

    if (gNumSources >= SND_MAX_SOURCES) {
        return NULL;
    }

    sourceID = Snd_GetFreeSource();
    if (sourceID < 0) {
        return NULL;
    }

    pSource = &gSource[sourceID];

    *pSource = gpSndGlobal->defaultSrc;
    pSource->info.sample = sampleID;
    pSource->active = sourceID;

    gNumSources++;

    return pSource;
}

/*
================
Snd_RemoveSource

Lets the next Snd_UpdateSources stop a source. Returns -1 if it doesn't play
================
*/
u32 Snd_RemoveSource(sSndSource *pSource)
{
    if (!pSource) {
        return -1;
    }

    if (pSource->active == -1) {
        return -1;
    }

    pSource->update |= SND_FLAG_STOP;

    return 1;
}

/*
================
Snd_UpdateSources

Starts the new sources, removes those that have ended or have to stop, and tells the driver what has changed in the others
================
*/
void Snd_UpdateSources(void)
{
    sSndSource *pSource;
    u32 numSources;
    u32 oldNumSources;
    u32 ended;

    pSource = gSource;
    numSources = gNumSources;
    oldNumSources = numSources;

    while (pSource < &gSource[SND_MAX_SOURCES]) {
        if (pSource->active >= 0) {
            if (pSource->playing == -1) {
                pSource->playing = Snd_SendRPCMessage(SND_CMD_SOURCE_PLAY, (s32) &pSource->info);

                if (pSource->playing == -1) {
                    pSource->active = -1;
                    gNumSources--;    // BUG: this is lost when another source ends in the same call, because numSources is written back
                } else {
                    if (pSource->playing < 0) {
                        pSource->info.proc |= SND_PROC_LOOPS;
                        pSource->playing &= 0x7FFFFFFF;
                    }

                    pSource->update &= ~(SND_FLAG_VOLUME | SND_FLAG_PAN | SND_FLAG_PITCH);
                }
            } else {
                ended = Snd_SendRPCMessage(pSource->playing | SND_CMD_SOURCE_HAS_ENDED, 0);

                if (pSource->update & SND_FLAG_STOP || (ended && !(pSource->info.proc & SND_PROC_LOOPS))) {
                    Snd_SendRPCMessage(pSource->playing | SND_CMD_SOURCE_STOP, 0);
                    gSource[pSource->active].active = -1;
                    numSources--;
                } else {
                    if (pSource->update & SND_FLAG_VOLUME) {
                        Snd_SendRPCMessage(pSource->playing | SND_CMD_SOURCE_SET_VOLUME, pSource->info.volume);
                    }
                    if (pSource->update & SND_FLAG_PAN) {
                        Snd_SendRPCMessage(pSource->playing | SND_CMD_SOURCE_SET_PAN, pSource->info.pan);
                    }
                    if (pSource->update & SND_FLAG_PITCH) {
                        Snd_SendRPCMessage(pSource->playing | SND_CMD_SOURCE_SET_PITCH, pSource->info.pitch);
                    }

                    pSource->update &= ~(SND_FLAG_VOLUME | SND_FLAG_PAN | SND_FLAG_PITCH);
                }
            }
        }
        pSource++;
    }

    if (numSources != oldNumSources) {
        gNumSources = numSources;
    }
}

/*
================
Snd_RemoveAllSources

Stops all sounds at once
================
*/
void Snd_RemoveAllSources(void)
{
    sSndSource *pSource;
    u32 numSources;

    pSource = gSource;
    numSources = gNumSources;

    while (pSource < &gSource[SND_MAX_SOURCES]) {
        if (pSource->active >= 0) {
            if (pSource->playing >= 0) {
                Snd_SendRPCMessage(pSource->playing | SND_CMD_SOURCE_STOP, 0);
                gSource[pSource->active].active = -1;
                numSources--;
            }
        }
        pSource++;
    }

    Snd_SendRPCMessage(SND_CMD_SOURCE_STOP_ALL, 0);

    gNumSources = numSources;
}

/*
================
Snd_RemoveGroupSources

Stops the sounds of one group at once
================
*/
void Snd_RemoveGroupSources(u32 group)
{
    sSndSource *pSource;
    u32 numSources;

    pSource = gSource;
    numSources = gNumSources;

    while (pSource < &gSource[SND_MAX_SOURCES]) {
        if (pSource->active >= 0) {
            if (pSource->info.group == group && pSource->playing >= 0) {
                Snd_SendRPCMessage(pSource->playing | SND_CMD_SOURCE_STOP, 0);
                gSource[pSource->active].active = -1;
                numSources--;
            }
        }
        pSource++;
    }

    gNumSources = numSources;
}

/*
================
Snd_SetSourceMode
================
*/
void Snd_SetSourceMode(sSndSource *source, u32 mode)
{
    source->info.mode = mode;
}

/*
================
Snd_FlagAllSources

Lets the next Snd_UpdateSources do something (SND_FLAG_...) with all sources that play
================
*/
void Snd_FlagAllSources(u32 flag)
{
    sSndSource *pSource;

    pSource = gSource;

    while (pSource < &gSource[SND_MAX_SOURCES]) {
        if (pSource->active >= 0) {
            if (pSource->playing >= 0) {
                pSource->update |= flag;
            }
        }
        pSource++;
    }
}

/*
================
Snd_FlagGroupSources

The same for one group
================
*/
void Snd_FlagGroupSources(u32 group, u32 flag)
{
    sSndSource *pSource;

    pSource = gSource;

    while (pSource < &gSource[SND_MAX_SOURCES]) {
        if (pSource->active >= 0) {
            if (pSource->info.group == group && pSource->playing >= 0) {
                pSource->update |= flag;
            }
        }
        pSource++;
    }
}

/*
================
Snd_GetFreeSource

Returns the number of a source that isn't in use, or -1
================
*/
static s32 Snd_GetFreeSource(void)
{
    u32 i;

    for (i = 0; i < SND_MAX_SOURCES; i++) {
        if (gSource[i].active == -1) {
            return i;
        }
    }

    return -1;
}
