// ps2_main.c -- what the main loop needs of the PlayStation 2: starting the hardware and the libraries, and the frame around the game

#include "common.h"
#include "Core/game/maths/inc/ps2_vecmat.h"

static void Debug_SetLinGrad(void);
static s32 Main_LoadIrxMod(void);

// for the I/O processor: "+" loads a module from the disc, "-" from the programmer's computer
static char *irx_list[] = { "+SIO2MAN", "+USBD", "+PADMAN", "+LIBSD", "+SDRDRV", "+MCMAN", "+MCSERV", "+MAIN_PS2" };
static float CameraSpeed = 10.0f;
u32 gUpdateCamera = 1;
sRdrTexture *gpWhiteTexture;
sRdrTexture *gpLinGrad;
s32 gStream[10];

/*
================
Platform_UpdateBegin

Everything that has to happen in front of a frame of the game
================
*/
void Platform_UpdateBegin(void)
{
    Rdr_StartFrame();
    Timer_StartFrame();
    Inp_FrameUpdate();
    Snd_Update();
}

/*
================
Platform_UpdateEnd
================
*/
void Platform_UpdateEnd(void)
{
    Timer_StopFrame();
    Rdr_EndFrame();
}

/*
================
Platform_ProcessInput

Nothing to do on this machine
================
*/
void Platform_ProcessInput(void)
{
}

/*
================
Platform_Term
================
*/
void Platform_Term(void)
{
    Inp_Term();
    Rdr_Term();
    Math_Term();
    Res_Term();
    Timer_Term();
    Mem_Term();
}

/*
================
Platform_Init

Starts the machine and all libraries, shows the picture with the notes on rights while main.all loads, and makes the textures
that everything shares
================
*/
void Platform_Init(void)
{
    Main_LoadIrxMod();
    Mem_Init(0x2000000, 32);
    Timer_Init(SCE_GS_NTSC);
    Rdr_Init(640, 448, 448, SCE_GS_NTSC);
    Res_Init(NULL);

    // guess: an empty frame for each of the two picture buffers
    Rdr_StartFrame();
    Rdr_EndFrame();
    Rdr_StartFrame();
    Rdr_EndFrame();

    LegalScr_Init();
    LegalScreen(FALSE);

    Math_Init();
    Inp_Init();
    Snd_Init(0, 4);

    Strm_Init(8, 4, STRM_CD);
    Strm_CreateStream(5, 0, 0x10000, STRM_FILE);
    Strm_CreateStream(0, 0, 0x40000, STRM_AUDIO_BANK);
    Strm_OpenSource(0, "\\res\\music.str");
    gStream[0] = Snd_StreamInit(0, 2, 0);

    Res_LoadAll("main.all", NULL);
    gpWhiteTexture = Res_Load("white.tex", NULL, "sGfxTexture");
    Rdr_TextureConstruct(gpWhiteTexture);
    gpLinGrad = Res_Load("ps2lingrad.tex", NULL, "sGfxTexture");
    Rdr_TextureConstruct(gpLinGrad);
    Debug_SetLinGrad();
    gRdr.pLinGrad = Res_Load("lingradpal.bin", NULL, "LinGradPal");

    Rdr_FntInit();
    Rdr_TransformsInit();
    Rdr_ViewportInit();
    Rdr_TransformsSetView();
    Sfx_Init();
    Mem_Log();
}

/*
================
Debug_SetLinGrad

Gives each colour of gpLinGrad its blue part as the alpha, too
================
*/
static void Debug_SetLinGrad(void)
{
    u32 i;

    for (i = 0; i < 256; i++) {
        gpLinGrad->pClut[i * 4 + 3] = gpLinGrad->pClut[i * 4 + 2];
    }
}

/*
================
Main_LoadIrxMod

Starts the I/O processor anew with Sony's modules from the disc and loads those of irx_list. Returns FALSE if one can't be
loaded
================
*/
static s32 Main_LoadIrxMod(void)
{
    char irx_name[256];
    u32 cn;

    sceSifInitRpc(0);
    sceCdInit(SCECdINIT);
    sceCdMmode(SCECdCD);

    while (!sceSifRebootIop("cdrom0:\\IOPRP241.IMG;1")) {
    }
    while (!sceSifSyncIop()) {
    }

    sceSifInitRpc(0);
    sceCdInit(SCECdINIT);
    sceCdMmode(SCECdCD);
    sceFsReset();

    for (cn = 0; cn < sizeof(irx_list) / sizeof(irx_list[0]); cn++) {
        char *irx = irx_list[cn];

        irx_name[0] = '\0';

        if (*irx == '+') {
            strcpy(irx_name, "cdrom0:\\");
            irx++;
        } else if (*irx == '-') {
            strcpy(irx_name, "host0:/code/arden/game/shell/");
            irx++;
        }

        strcat(irx_name, irx);
        strcat(irx_name, ".IRX");
        strcat(irx_name, ";1");

        if (sceSifLoadModule(irx_name, 0, NULL) < 0) {
            printf("loading %s.irx failed\n", irx);
            return FALSE;
        }
    }

    sceCdDiskReady(0);

    return TRUE;
}
