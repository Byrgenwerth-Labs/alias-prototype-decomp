// cameras.h -- questions about the camera that is in use

#ifndef CAMERAS_H
#define CAMERAS_H

/*
================
Cam_GetMode

One of eCamMode
================
*/
static inline u32 Cam_GetMode(void) // our name
{
    return gCamMode;
}

/*
================
Cam_IsTransActive

guess: was to tell whether the camera is on its way from one mode to the next
================
*/
static inline u32 Cam_IsTransActive(void) // our name
{
    u32 gbCamTransActive;

    // BUG: has no value. guess: an `extern` is missing, for a variable of another file
    return gbCamTransActive;
}

#endif
