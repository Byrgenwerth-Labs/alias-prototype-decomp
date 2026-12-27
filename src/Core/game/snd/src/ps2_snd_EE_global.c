// ps2_snd_EE_global.c -- settings that all sounds share: volumes and the sound chip's effect. All but Snd_SetGlobalParams send them to the driver at once

#include "common.h"
#include "Core/game/maths/inc/ps2_vecmat.h"

/*
================
Snd_SetGlobalParams
================
*/
u32 Snd_SetGlobalParams(sSndGlobal *pGlobal)
{
    *gpSndGlobal = *pGlobal;

    return 1;
}

/*
================
Snd_SetGlobalMode
================
*/
u32 Snd_SetGlobalMode(u32 mode)
{
    gpSndGlobal->mode = mode;
    Snd_SendRPCMessage(SND_CMD_SET_MODE, mode);

    return 1;
}

/*
================
Snd_SetGlobalVolume

The sources have to send their own volume again, because it depends on this one
================
*/
u32 Snd_SetGlobalVolume(u32 volume)
{
    gpSndGlobal->masterVolume = volume;
    Snd_SendRPCMessage(SND_CMD_SET_MASTER_VOLUME, volume);
    Snd_FlagAllSources(SND_FLAG_VOLUME);

    return 1;
}

/*
================
Snd_SetGlobalGroupVolume
================
*/
u32 Snd_SetGlobalGroupVolume(u32 group, u32 volume)
{
    gpSndGlobal->groupVolume[group] = volume;
    Snd_SendRPCMessage(SND_CMD_SET_GROUP_VOLUME | group, volume);
    Snd_FlagGroupSources(group, SND_FLAG_VOLUME);

    return 1;
}

/*
================
Snd_SetEffectType

The effect, such as an echo, is one for each of the sound chip's two cores
================
*/
u32 Snd_SetEffectType(s32 core, s32 type)
{
    gpSndGlobal->effects.type = type;
    Snd_SendRPCMessage(SND_CMD_SET_EFFECT_TYPE | core, type);

    return 1;
}

/*
================
Snd_SetEffectVolume
================
*/
u32 Snd_SetEffectVolume(s32 core, u32 volume)
{
    gpSndGlobal->effects.volume = volume;
    Snd_SendRPCMessage(SND_CMD_SET_EFFECT_VOLUME | core, volume);

    return 1;
}

/*
================
Snd_SetEffectPan

Only remembered: the driver isn't told
================
*/
u32 Snd_SetEffectPan(s32 core, u32 pan)
{
    gpSndGlobal->effects.pan = pan;

    return 1;
}
