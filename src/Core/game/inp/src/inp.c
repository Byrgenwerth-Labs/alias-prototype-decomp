// inp.c -- buttons that repeat while they are held, and the patterns in which the controllers shake

#include "common.h"
#include "Core/game/maths/inc/ps2_vecmat.h"

#define INP_NUM_BUTTONS 32
#define INP_EFFECT_LENGTH 256
#define INP_MIN_MOTOR 26    // the weakest step of a pattern

sInpEx gInpEx[4];

/*
================
Inp_SetAutoRepeat

How many frames one button has to be held on both controllers until it repeats, and how many frames lie between the repeats
================
*/
void Inp_SetAutoRepeat(u32 button, u16 repeatDelay, u8 repeatRate)
{
    if (repeatDelay > 255) {
        repeatDelay = 255;
    }

    gInpEx[0].repeatDelay[button] = repeatDelay;
    gInpEx[1].repeatDelay[button] = repeatDelay;
    gInpEx[0].repeatRate = repeatRate;
    gInpEx[1].repeatRate = repeatRate;
}

/*
================
Inp_SetAllAutoRepeat

The same for all buttons
================
*/
void Inp_SetAllAutoRepeat(u16 repeatDelay, u8 repeatRate)
{
    u8 lp;

    if (repeatDelay > 255) {
        repeatDelay = 255;
    }

    gInpEx[0].repeatRate = repeatRate;
    gInpEx[1].repeatRate = repeatRate;

    for (lp = 0; lp < INP_NUM_BUTTONS; lp++) {
        gInpEx[0].repeatDelay[lp] = repeatDelay;
        gInpEx[1].repeatDelay[lp] = repeatDelay;
    }
}

/*
================
Inp_IsButtonHeld

TRUE in the first frame in which a button is down, and again for each repeat while it is held
================
*/
u8 Inp_IsButtonHeld(u16 padID, u32 button)
{
    if (gInpEx[padID].repeatTime[button] == 1 || gInpEx[padID].repeatTime[button] >= gInpEx[padID].repeatDelay[button]) {
        if (gInpEx[padID].repeatTime[button] > gInpEx[padID].repeatRate) {
            gInpEx[padID].repeatTime[button] -= gInpEx[padID].repeatRate;
        }
        return TRUE;
    }

    return FALSE;
}

/*
================
Inp_SetFXMode

Fills the pattern in which a controller shakes. `volume` is the strength, up to 255
================
*/
void Inp_SetFXMode(u16 padID, eInpFXMode fxMode, u8 volume)
{
    s32 lp;

    memset(gInpEx[padID].effectProgram, INP_MIN_MOTOR, INP_EFFECT_LENGTH);

    volume = volume * ((255.0f - INP_MIN_MOTOR) / 255.0f);
    volume += INP_MIN_MOTOR;

    switch (fxMode) {
    case INP_FXMODE_NONE:
        break;

    case INP_FXMODE_SQUARE:
        for (lp = 10; lp < 245; lp++) {
            gInpEx[padID].effectProgram[lp] = volume;
        }
        break;

    case INP_FXMODE_SINWAVE:
        for (lp = 0; lp < 255; lp++) {
            gInpEx[padID].effectProgram[lp] = (sin(lp) + 1.0) / 2.0 * (f32) volume;
        }
        break;

    case INP_FXMODE_HIDROP:
        gInpEx[padID].effectProgram[0] = volume;
        gInpEx[padID].effectProgram[1] = volume;
        gInpEx[padID].effectProgram[2] = volume;
        gInpEx[padID].effectProgram[3] = volume;
        gInpEx[padID].effectProgram[4] = volume;
        for (lp = 5; lp < 255; lp++) {
            gInpEx[padID].effectProgram[lp] = 1.0f / (lp / 5.0f) * volume;
            if (gInpEx[padID].effectProgram[lp] < INP_MIN_MOTOR) {
                gInpEx[padID].effectProgram[lp] = INP_MIN_MOTOR;
            }
        }
        break;

    case INP_FXMODE_LODROP:
        for (lp = 5; lp < 255; lp++) {
            gInpEx[padID].effectProgram[lp] = volume - (u8) (volume * (1.0f / (255.0f - lp)));
            if (gInpEx[padID].effectProgram[lp] < INP_MIN_MOTOR) {
                gInpEx[padID].effectProgram[lp] = INP_MIN_MOTOR;
            }
        }
        break;

    case INP_FXMODE_HIRISE:
        for (lp = 5; lp < 255; lp++) {
            gInpEx[padID].effectProgram[lp] = volume - (u8) (volume * (1.0f / lp));
            if (gInpEx[padID].effectProgram[lp] < INP_MIN_MOTOR) {
                gInpEx[padID].effectProgram[lp] = INP_MIN_MOTOR;
            }
        }
        break;

    case INP_FXMODE_LORISE:
        for (lp = 5; lp < 256; lp++) {
            gInpEx[padID].effectProgram[255 - lp] = 1.0f / (lp / 5.0f) * volume;
            if (gInpEx[padID].effectProgram[255 - lp] < INP_MIN_MOTOR) {
                gInpEx[padID].effectProgram[255 - lp] = INP_MIN_MOTOR;
            }
        }
        gInpEx[padID].effectProgram[251] = volume;
        gInpEx[padID].effectProgram[252] = volume;
        gInpEx[padID].effectProgram[253] = volume;
        gInpEx[padID].effectProgram[254] = volume;
        gInpEx[padID].effectProgram[255] = volume;
        break;

    case INP_FXMODE_PEAK:
        for (lp = 0; lp < 128; lp++) {
            gInpEx[padID].effectProgram[lp] = volume * (lp / 128.0f);
            gInpEx[padID].effectProgram[255 - lp] = volume * (lp / 128.0f);
        }
        break;
    }

    gInpEx[padID].effectMode = fxMode;
}
