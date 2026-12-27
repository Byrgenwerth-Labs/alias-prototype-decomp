// ps2_inp.c -- the controllers. A member of sInput::state belongs to each button and to each half of a stick's axis: its low byte has INP_DOWN or INP_UP in
// the frame in which it changes, the bits above how hard it is pressed, up to 0x10000

#include "common.h"
#include "Core/game/maths/inc/ps2_vecmat.h"

#define INP_NUM_PORTS 2
#define INP_NUM_SLOTS 4
#define INP_NUM_STATES 24
#define INP_NUM_BUTTONS 16      // the first ones of the states; the others are the sticks

#define INP_DOWN 1
#define INP_UP 2

#define INP_REPEAT_DELAY 16
#define INP_REPEAT_RATE 2

// what a controller is, in sInput::type
#define PAD_TYPE_DIGITAL 4
#define PAD_TYPE_ANALOG 7       // with motors

// what Pad_Update does next with a controller, in sInput::phase. The steps have the numbers of Sony's example program
#define PAD_PHASE_START 0
#define PAD_PHASE_SET_MODE 40           // a digital one: can it be switched to analog?
#define PAD_PHASE_SET_MODE_SEND 41
#define PAD_PHASE_SET_MODE_WAIT 42
#define PAD_PHASE_SET_ALIGN 70          // an analog one: tell it which motor is which
#define PAD_PHASE_SET_ALIGN_WAIT 71
#define PAD_PHASE_SET_PRESS 72          // and whether its buttons can say how hard they are pressed
#define PAD_PHASE_SET_PRESS_SEND 76
#define PAD_PHASE_SET_PRESS_WAIT 77
#define PAD_PHASE_READY 99

static u32 Pad_Update(sInput *pPad, u32 usec);
static void Inp_InitDpad(sInput **pDeviceList, u8 port, u8 slot);

static u8 inpDeviceLstID = 0;
u32 gInp_PadData;
sInput *gpMemDeviceList;
sInput *gpMemPad[INP_NUM_PORTS][INP_NUM_SLOTS];
sInputKey *gpMemKey1;
sInput *gpMemMouse1;
static u_long128 pad_dma_buf[INP_NUM_PORTS][16];

/*
================
Inp_Init

Opens both controllers
================
*/
void Inp_Init(void)
{
    sInput **pDeviceList;

    memset(gInpEx, 0, sizeof(sInpEx));
    Inp_SetAllAutoRepeat(INP_REPEAT_DELAY, INP_REPEAT_RATE);
    Inp_SetFXMode(0, INP_FXMODE_NONE, 255);

    scePadInit(0);
    scePadPortOpen(0, 0, pad_dma_buf[0]);
    scePadPortOpen(1, 0, pad_dma_buf[1]);

    pDeviceList = Mem_Malloc(4 * sizeof(sInput *), "pDeviceList");
    if (!pDeviceList) {
        return;
    }

    gpMemDeviceList = (sInput *) pDeviceList;

    Inp_InitDpad(pDeviceList, 0, 0);
    Inp_InitDpad(pDeviceList, 1, 0);
}

/*
================
Inp_FrameUpdate

Reads all controllers. The time isn't used, and the callers don't give one
================
*/
void Inp_FrameUpdate(u32 usec)
{
    sInput **pDeviceList;
    u32 cn;
    u32 elements;

    pDeviceList = (sInput **) gpMemDeviceList;
    elements = inpDeviceLstID;

    cn = 0;
    while (cn < elements) {
        u32 state;
        sInput *pPad;

        state = 0;
        pPad = pDeviceList[cn];
        if (pPad && pPad->port < INP_NUM_PORTS) {
            state = Pad_Update(pPad, usec);
        }

        if (cn == 0) {
            gInp_PadData = state;
        }

        cn++;
    }
}

/*
================
Inp_EffectUpdate

Goes on with the pattern in which a controller shakes
================
*/
void Inp_EffectUpdate(sInput *pPad)
{
    if (gRdr.frameNumber % 10 == 1) {
        Inp_PadSetMotors(pPad, 0, gInpEx[pPad->port].effectProgram[gInpEx[pPad->port].effectIntival]);
    }
    gInpEx[pPad->port].effectIntival++;

    if (gInpEx[pPad->port].effectIntival > 255) {
        gInpEx[pPad->port].effectIntival = 0;
    }
}

/*
================
Inp_Term

Frees the memory
================
*/
void Inp_Term(void)
{
    u8 lp;
    u8 lx;

    if (gpMemDeviceList) {
        Mem_Free(gpMemDeviceList);
    }

    if (gpMemKey1) {
        Mem_Free(gpMemKey1);
    }

    for (lx = 0; lp < INP_NUM_SLOTS; lx++) {    // BUG: it means lx. lp has no value yet at first, and later it is 2, so the loop never ends
        for (lp = 0; lp < INP_NUM_PORTS; lp++) {
            if (gpMemPad[lp][lx]) {
                Mem_Free(gpMemPad[lp][lx]);
            }
        }
    }
}

/*
================
Inp_Pressed

Whether a button is held. A light touch doesn't count
================
*/
u32 Inp_Pressed(u32 padNum, u32 button)
{
    sInput *pInp;

    pInp = Inp_GetDevice(padNum & 1, padNum >> 1);

    if (!pInp) {
        return 0;
    }

    if (pInp->states > button && (pInp->state[button] >> 8) & 0xFFFFFF00) {
        return TRUE;
    }

    return FALSE;
}

/*
================
Inp_PressedSens

How hard a button is pressed, up to 0x10000
================
*/
u32 Inp_PressedSens(u32 padNum, u32 button)
{
    sInput *pInp;

    pInp = Inp_GetDevice(padNum & 1, padNum >> 1);

    if (!pInp) {
        return 0;
    }

    return pInp->states > button ? pInp->state[button] >> 8 : 0;
}

/*
================
Inp_KeyDown

Not zero in the frame in which a button goes down
================
*/
u32 Inp_KeyDown(u32 padNum, u32 button)
{
    sInput *pInp;

    pInp = Inp_GetDevice(padNum & 1, padNum >> 1);

    if (!pInp) {
        return 0;
    }

    return pInp->states > button ? pInp->state[button] & INP_DOWN : 0;
}

/*
================
Inp_KeyUp

Not zero in the frame in which a button goes up
================
*/
u32 Inp_KeyUp(u32 padNum, u32 button)
{
    sInput *pInp;

    pInp = Inp_GetDevice(padNum & 1, padNum >> 1);

    if (!pInp) {
        return 0;
    }

    return pInp->states > button ? pInp->state[button] & INP_UP : 0;
}

/*
================
Inp_AxisPos

Where a stick stands, from -0x7FFF to 0x7FFF; right and up are positive. Two of the axes are the upper buttons of one side: both together give
up to 0xFFFE. Any other number gives 0
================
*/
s32 Inp_AxisPos(u32 padNum, u32 axis)
{
    sInput *pInp;

    pInp = Inp_GetDevice(padNum & 1, padNum >> 1);

    if (!pInp) {
        return 0;
    }

    switch (axis) {
    case INP_AXIS_LEFT_X:
        return (pInp->states > 19 ? pInp->state[19] >> 17 : 0) - (pInp->states > 18 ? pInp->state[18] >> 17 : 0);
    case INP_AXIS_LEFT_Y:
        return (pInp->states > 16 ? pInp->state[16] >> 17 : 0) - (pInp->states > 17 ? pInp->state[17] >> 17 : 0);
    case INP_AXIS_RIGHT_X:
        return (pInp->states > 23 ? pInp->state[23] >> 17 : 0) - (pInp->states > 22 ? pInp->state[22] >> 17 : 0);
    case INP_AXIS_RIGHT_Y:
        return (pInp->states > 20 ? pInp->state[20] >> 17 : 0) - (pInp->states > 21 ? pInp->state[21] >> 17 : 0);
    case INP_AXIS_L1_L2:
        return (pInp->states > 2 ? pInp->state[2] >> 17 : 0) + (pInp->states > 0 ? pInp->state[0] >> 17 : 0);
    case INP_AXIS_R1_R2:
        return (pInp->states > 3 ? pInp->state[3] >> 17 : 0) + (pInp->states > 1 ? pInp->state[1] >> 17 : 0);
    }

    return 0;
}

/*
================
Inp_PadConnected

Whether there is memory for a controller, which holds for both. Nothing asks whether one is plugged in
================
*/
u32 Inp_PadConnected(u32 padNum)
{
    sInput *pInp; // our name

    pInp = Inp_GetDevice(padNum & 1, padNum >> 1);

    return pInp != NULL;
}

/*
================
Inp_GetDevice

What is known about a controller, or NULL
================
*/
inline void *Inp_GetDevice(u32 port, u32 slot)
{
    if (port >= INP_NUM_PORTS || slot >= INP_NUM_SLOTS) {
        return NULL;
    }

    return gpMemPad[port][slot];
}

/*
================
Inp_PadSetMotors

Lets a controller shake. The first motor can only be on or off, the second has a strength up to 255
================
*/
void Inp_PadSetMotors(sInput *pInp, s32 motor0, s32 motor1)
{
    pInp->act_direct[0] = motor0 > 0;
    pInp->act_direct[1] = motor1;

    scePadSetActDirect(pInp->port, pInp->slot, pInp->act_direct);
}

// where each state stands in the data of the controller. 0: this button only knows up and down
static const u8 ch_trans[INP_NUM_STATES] = { 18, 19, 16, 17, 12, 13, 14, 15, 0, 0, 0, 0, 10, 8, 11, 9, 7, 7, 6, 6, 5, 5, 4, 4 };

/*
================
Pad_Update

Goes one step on in finding out what a controller can do, or reads its buttons and sticks. Returns the buttons that are down, one bit for each
================
*/
static u32 Pad_Update(sInput *pPad, u32 usec)
{
    int cn;
    int port;
    int slot;
    u32 pad_onoff;
    u8 *rdata;
    u8 adata[32];
    int state;

    port = pPad->port;
    slot = pPad->slot;
    pad_onoff = 0;
    rdata = NULL;

    state = scePadGetState(port, slot);
    if (state == scePadStateDiscon) {
        pPad->phase = PAD_PHASE_START;
    }

    switch (pPad->phase) {
    case PAD_PHASE_START: {
        int id;
        int exid;

        if (state != scePadStateStable && state != scePadStateFindCTP1) {
            pPad->type = -1;
            break;
        }

        id = scePadInfoMode(port, slot, InfoModeCurID, -1);
        if (id == 0) {
            pPad->type = -1;
            break;
        }

        exid = scePadInfoMode(port, slot, InfoModeCurExID, 0);
        if (exid > 0) {
            id = exid;
        }

        switch (id) {
        case PAD_TYPE_DIGITAL:
            pPad->phase = PAD_PHASE_SET_MODE;
            pPad->type = id;
            break;

        case PAD_TYPE_ANALOG:
            pPad->phase = PAD_PHASE_SET_ALIGN;
            pPad->type = id;
            break;

        default:
            pPad->phase = PAD_PHASE_READY;
            pPad->type = -1;
            break;
        }
        break;
    }

    case PAD_PHASE_SET_MODE:
        if (scePadInfoMode(port, slot, InfoModeIdTable, -1) == 0) {
            pPad->phase = PAD_PHASE_READY;
            break;
        }
        pPad->phase++;

    case PAD_PHASE_SET_MODE_SEND:
        if (scePadSetMainMode(port, slot, 1, 3) == 1) {
            pPad->phase++;
        }
        break;

    case PAD_PHASE_SET_MODE_WAIT:
        if (scePadGetReqState(port, slot) == scePadReqStateFaild) {
            pPad->phase--;
        }
        if (scePadGetReqState(port, slot) == scePadReqStateComplete) {
            pPad->phase = PAD_PHASE_START;
        }
        break;

    case PAD_PHASE_SET_ALIGN:
        if (scePadInfoAct(port, slot, -1, 0) == 0) {
            pPad->phase = PAD_PHASE_READY;
            break;
        }
        if (scePadSetActAlign(port, slot, pPad->act_align) != 0) {
            pPad->phase++;
        }
        break;

    case PAD_PHASE_SET_ALIGN_WAIT:
        if (scePadGetReqState(port, slot) == scePadReqStateFaild) {
            pPad->phase--;
        }
        if (scePadGetReqState(port, slot) == scePadReqStateComplete) {
            pPad->phase++;
        }
        break;

    case PAD_PHASE_SET_PRESS:
        if (scePadInfoPressMode(port, slot) == 1) {
            pPad->phase = PAD_PHASE_SET_PRESS_SEND;
            break;
        }
        pPad->phase = PAD_PHASE_READY;
        break;

    case PAD_PHASE_SET_PRESS_SEND:
        if (scePadEnterPressMode(port, slot) == 1) {
            pPad->phase++;
        }
        break;

    case PAD_PHASE_SET_PRESS_WAIT:
        if (scePadGetReqState(port, slot) == scePadReqStateFaild) {
            pPad->phase--;
        }
        if (scePadGetReqState(port, slot) == scePadReqStateComplete) {
            pPad->phase = PAD_PHASE_READY;
        }
        break;

    default:
        if (state == scePadStateStable || state == scePadStateFindCTP1) {
            int size = scePadRead(port, slot, adata); // our name

            if (size != 0) {
                if (adata[0] == 0) {
                    rdata = adata;

                    // another controller has been plugged in
                    if (pPad->dev_id != 0 && rdata[1] != pPad->dev_id) {
                        pPad->phase = PAD_PHASE_START;
                    }
                    pPad->dev_id = rdata[1];
                }
            }
        }
        break;
    }

    if (rdata) {
        pad_onoff = 0xFFFF ^ ((rdata[2] << 8) | rdata[3]);
    }

    for (cn = 0; cn < INP_NUM_STATES; cn++) {
        u32 last_press = pPad->state[cn] >> 8;
        u32 press = 0;

        if (rdata && cn < INP_NUM_BUTTONS) {
            press = pad_onoff & (1 << cn) ? 0x8000 : 0;
            if (pPad->dev_id >= 0x79 && pPad->dev_id <= 0x7F && press != 0) {
                int ch = ch_trans[cn];

                if (ch != 0) {
                    press = ((u32) rdata[ch] << 16) / 255;
                }
            }
        }

        if (rdata && cn >= INP_NUM_BUTTONS && ((pPad->dev_id & 0xF0) == 0x70 || (pPad->dev_id & 0xF0) == 0x50)) {
            int value = rdata[ch_trans[cn]];
            s32 state = 0;

            // the middle of the stick counts as zero
            if (value > 160) {
                state = ((value - 160) << 16) / 95;
            }
            if (value < 96) {
                state = -(((96 - value) << 16) / 96);
            }

            if (cn & 1) {
                press = MAX(state, 0);
            } else {
                press = state < 0 ? -state : 0;
            }
        }

        pPad->state[cn] = press << 8;
        if (last_press == 0 && press != 0) {
            pPad->state[cn] |= INP_DOWN;
        } else if (last_press != 0 && press == 0) {
            pPad->state[cn] |= INP_UP;
        }

        if ((press << 8) != 0) {
            if (gInpEx[port].repeatTime[cn] < gInpEx[port].repeatDelay[cn]) {
                gInpEx[port].repeatTime[cn]++;
            }
        } else {
            gInpEx[port].repeatTime[cn] = 0;
        }
    }

    if (pPad->type == PAD_TYPE_ANALOG) {
        Inp_EffectUpdate(pPad);
    }

    return pad_onoff;
}

/*
================
Inp_InitDpad

Adds a controller to the list of devices
================
*/
static void Inp_InitDpad(sInput **pDeviceList, u8 port, u8 slot)
{
    sInput *pPad;
    u8 lp;

    pPad = Mem_Malloc(sizeof(sInput), "sInput");
    if (!pPad) {
        return;
    }

    pDeviceList[inpDeviceLstID] = pPad;
    gpMemPad[port][slot] = pPad;
    pPad->port = port;
    pPad->slot = slot;
    pPad->states = INP_NUM_STATES;

    for (lp = 0; lp < 6; lp++) {
        pPad->act_direct[lp] = 0;
        pPad->act_align[lp] = 255;
    }

    pPad->act_align[0] = 0;
    pPad->act_align[1] = 1;

    pPad->sensitivity = 1;

    inpDeviceLstID++;
}
