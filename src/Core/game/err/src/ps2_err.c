// ps2_err.c -- what the game does when something has gone wrong: it stops, or shows a message on a screen of its own

#include "common.h"

/*
================
Err_AssertFail

Prints where a check in the source has failed, and stops the program in the debugger
================
*/
BOOL Err_AssertFail(char *FileName, int Line)
{
    printf("Assert fired in %s, line %d\n", FileName, Line);

    BREAKPOINT();

    return FALSE;
}

/*
================
Err_Message

Starts the drawing anew and shows a message until X is pressed on the first controller
================
*/
void Err_Message(char *message)
{
    sInput *pPad = Inp_GetDevice(0, 0);

    Rdr_Init(640, 448, 448, 3);

    while (1) {
        Inp_FrameUpdate();
        Rdr_StartFrame();

        Rdr_FntPrintf(40, 100, message);
        Rdr_FntPrintf(40, 156, "Press X to continue");

        Rdr_EndFrame();

        if (pPad->states > INP_BUTTON_CROSS && pPad->state[INP_BUTTON_CROSS] >> 8 != 0) {
            return;
        }
    }
}

/*
================
Err_Fatal

Starts the drawing anew and shows a message for ever: the game can't go on
================
*/
void Err_Fatal(char *message)
{
    Rdr_Init(640, 448, 448, 3);

    while (1) {
        Rdr_StartFrame();

        Rdr_FntPrintf(40, 100, message);

        Rdr_EndFrame();
    }
}
