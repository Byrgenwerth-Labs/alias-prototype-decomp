// ps2_snd_EE_stream.c -- music and speech that play from the disc while they load. Each function sends a command to the sound driver on the I/O processor

#include "common.h"
#include "Core/game/maths/inc/ps2_vecmat.h"

/*
================
Snd_StreamInit

Opens a stream. Returns its number, or -1 if the driver has no free one
================
*/
s32 Snd_StreamInit(s32 dataStream, u32 numChannels, u32 flag)
{
    s32 stream;

    stream = Snd_SendRPCMessage(SND_CMD_STREAM_OPEN | dataStream, flag);

    if (stream < 0) {
        return -1;
    }

    Snd_SendRPCMessage(SND_CMD_STREAM_SET_CHANNELS, numChannels);

    return stream;
}

/*
================
Snd_StreamPlay

Returns 0, or -1 if it can't be played
================
*/
s32 Snd_StreamPlay(s32 streamID, char *fileName, u32 repeat)
{
    sSndStreamInfo streamInfo;

    if (streamID < 0) {
        return -1;
    }

    strcpy(streamInfo.fileName, fileName);
    streamInfo.repeat = repeat;

    if (Snd_SendRPCMessage(SND_CMD_STREAM_PLAY | streamID, (s32) &streamInfo) < 0) {
        return -1;
    }

    return 0;
}

/*
================
Snd_StreamStop
================
*/
void Snd_StreamStop(s32 streamID)
{
    if (streamID < 0) {
        return;
    }

    Snd_SendRPCMessage(SND_CMD_STREAM_STOP | streamID, 0);
}

/*
================
Snd_StreamStopAll
================
*/
void Snd_StreamStopAll(void)
{
    Snd_SendRPCMessage(SND_CMD_STREAM_STOP_ALL, 0);
}

/*
================
Snd_StreamPause
================
*/
void Snd_StreamPause(s32 streamID)
{
    if (streamID < 0) {
        return;
    }

    Snd_SendRPCMessage(SND_CMD_STREAM_PAUSE | streamID, 0);
}

/*
================
Snd_StreamPauseAll
================
*/
void Snd_StreamPauseAll(void)
{
    Snd_SendRPCMessage(SND_CMD_STREAM_PAUSE_ALL, 0);
}

/*
================
Snd_StreamUnpause
================
*/
void Snd_StreamUnpause(s32 streamID)
{
    if (streamID < 0) {
        return;
    }

    Snd_SendRPCMessage(SND_CMD_STREAM_UNPAUSE | streamID, 0);
}

/*
================
Snd_StreamUnpauseAll
================
*/
void Snd_StreamUnpauseAll(void)
{
    Snd_SendRPCMessage(SND_CMD_STREAM_UNPAUSE_ALL, 0);
}

/*
================
Snd_StreamSetVolume
================
*/
void Snd_StreamSetVolume(s32 streamID, u32 volume)
{
    if (streamID < 0) {
        return;
    }

    Snd_SendRPCMessage(SND_CMD_STREAM_SET_VOLUME | streamID, volume);
}

/*
================
Snd_StreamSetPan
================
*/
void Snd_StreamSetPan(s32 streamID, u32 pan)
{
    if (streamID < 0) {
        return;
    }

    Snd_SendRPCMessage(SND_CMD_STREAM_SET_PAN | streamID, pan);
}

/*
================
Snd_StreamSetPitch
================
*/
void Snd_StreamSetPitch(s32 streamID, u32 pitch)
{
    if (streamID < 0) {
        return;
    }

    Snd_SendRPCMessage(SND_CMD_STREAM_SET_PITCH | streamID, pitch);
}

/*
================
Snd_StreamSetMute
================
*/
void Snd_StreamSetMute(s32 streamID, u32 mute)
{
    if (streamID < 0) {
        return;
    }

    Snd_SendRPCMessage(SND_CMD_STREAM_SET_MUTE | streamID, mute);
}

/*
================
Snd_StreamGetMode

What the stream is doing
================
*/
u32 Snd_StreamGetMode(s32 streamID)
{
    u32 mode; // our name

    if (streamID < 0) {
        return 0xC0000;
    }

    mode = Snd_SendRPCMessage(SND_CMD_STREAM_GET_MODE | streamID, 0);

    return mode;
}

/*
================
Snd_StreamGetTime
================
*/
u32 Snd_StreamGetTime(s32 streamID)
{
    u32 time; // our name

    if (streamID < 0) {
        return 0;
    }

    time = Snd_SendRPCMessage(SND_CMD_STREAM_GET_TIME | streamID, 0);

    return time;
}

/*
================
Snd_StreamGetTimeRemaining
================
*/
u32 Snd_StreamGetTimeRemaining(s32 streamID)
{
    u32 time; // our name

    if (streamID < 0) {
        return 0;
    }

    time = Snd_SendRPCMessage(SND_CMD_STREAM_GET_TIME_REMAINING | streamID, 0);

    return time;
}
