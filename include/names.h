// names.h -- names of ours for numbers that the source uses in more than one file. The debug info has names for the values of its enums (types.h) only

#ifndef HH_NAMES_H
#define HH_NAMES_H

// Commands to the sound driver on the I/O processor, for Snd_SendRPCMessage. Each is named after the function that sends it. The lowest byte has the
// number of the source, stream, group or core that it is for
#define SND_CMD_SET_MASTER_VOLUME 0x200
#define SND_CMD_SET_EFFECT_VOLUME 0x400
#define SND_CMD_SET_EFFECT_TYPE 0x500
#define SND_CMD_SET_MODE 0x900
#define SND_CMD_SET_GROUP_VOLUME 0xA00
#define SND_CMD_SHOW_INFO 0xB00
#define SND_CMD_GET_MESSAGES 0xC00
#define SND_CMD_GET_KEY_END 0xD00
#define SND_CMD_GET_KEY_ON 0xE00
#define SND_CMD_GET_KEY_OFF 0xF00
#define SND_CMD_STREAM_OPEN 0x10100
#define SND_CMD_STREAM_PLAY 0x10300
#define SND_CMD_STREAM_STOP 0x10400
#define SND_CMD_STREAM_SET_CHANNELS 0x10500
#define SND_CMD_STREAM_SET_VOLUME 0x10600
#define SND_CMD_STREAM_SET_PAN 0x10700
#define SND_CMD_STREAM_SET_PITCH 0x10800
#define SND_CMD_STREAM_SET_MUTE 0x10900
#define SND_CMD_STREAM_GET_MODE 0x10A00
#define SND_CMD_STREAM_GET_TIME 0x10B00
#define SND_CMD_STREAM_GET_TIME_REMAINING 0x10C00
#define SND_CMD_STREAM_STOP_ALL 0x10D00
#define SND_CMD_STREAM_PAUSE 0x10E00
#define SND_CMD_STREAM_UNPAUSE 0x10F00
#define SND_CMD_STREAM_PAUSE_ALL 0x11000
#define SND_CMD_STREAM_UNPAUSE_ALL 0x11100
#define SND_CMD_SOURCE_PLAY 0x20200
#define SND_CMD_SOURCE_STOP 0x20300
#define SND_CMD_SOURCE_HAS_ENDED 0x20400
#define SND_CMD_SOURCE_SET_VOLUME 0x20500
#define SND_CMD_SOURCE_SET_PAN 0x20600
#define SND_CMD_SOURCE_SET_PITCH 0x20700
#define SND_CMD_SOURCE_STOP_ALL 0x20800

// What Snd_UpdateSources has to do with a source: its member `update`, and the flags of Snd_FlagAllSources and Snd_FlagGroupSources
#define SND_FLAG_STOP 1
#define SND_FLAG_VOLUME 2
#define SND_FLAG_PAN 4
#define SND_FLAG_PITCH 8

#define SND_MAX_VOLUME 0x3FFF
#define SND_PAN_CENTRE 0x1FFF
#define SND_PITCH_NORMAL 0x100

#define RES_STREAM 5                    // the stream that all files are loaded through. Platform_Init makes it

// The buttons, for Inp_Pressed, Inp_KeyDown, Inp_KeyUp and the like, and the places in sInput::state
#define INP_BUTTON_L2 0
#define INP_BUTTON_R2 1
#define INP_BUTTON_L1 2
#define INP_BUTTON_R1 3
#define INP_BUTTON_TRIANGLE 4
#define INP_BUTTON_CIRCLE 5
#define INP_BUTTON_CROSS 6
#define INP_BUTTON_SQUARE 7
#define INP_BUTTON_SELECT 8
#define INP_BUTTON_L3 9
#define INP_BUTTON_R3 10
#define INP_BUTTON_START 11
#define INP_BUTTON_UP 12
#define INP_BUTTON_RIGHT 13
#define INP_BUTTON_DOWN 14
#define INP_BUTTON_LEFT 15
// and the axes, for Inp_AxisPos. The last two are the sums of two buttons
#define INP_AXIS_LEFT_X 0x200000
#define INP_AXIS_LEFT_Y 0x400000
#define INP_AXIS_RIGHT_X 0x800000
#define INP_AXIS_RIGHT_Y 0x1000000
#define INP_AXIS_L1_L2 0x2000000
#define INP_AXIS_R1_R2 0x4000000

// Bits of what stands in a level
#define OBJ_STATUS_ACTIVE 1             // sObjGame::status: it is in the lists of active objects
#define OBJECT_IS_OFF 2                 // sObjObject::properties. guess: the object isn't drawn and gets no messages
#define CAMERA_IS_FIXED 0x10            // sObjCamera...::properties: the camera doesn't turn
// what Obj_GetFixedPointInBox and ObjOld_HelperGetFixedPointInBox return
#define FIXED_POINT_FOUND 0x1
#define FIXED_POINT_INSIDE_X 0x10
#define FIXED_POINT_INSIDE_Z 0x100

// sObjCharacterPlayer::nState: what the player presses, and whether there is an edge to climb on or to drop from
#define PLAYER_STATE_USE 0x1            // the square button went down
#define PLAYER_STATE_DEFEND 0x2         // the triangle button went down
#define PLAYER_STATE_ATTACK 0x4         // the cross button went down
#define PLAYER_STATE_CROUCH 0x8         // the circle button is held
#define PLAYER_STATE_USE_HELD 0x10
#define PLAYER_STATE_DEFEND_HELD 0x20
#define PLAYER_STATE_DROP_EDGE 0x40     // Col_FindPlayerDropEdge has found an edge: dropEdge, fDropEdgeDist and fClimbHeight

// The state of a film: Mpeg_SetMovieStatus, Mpeg_GetMovieStatus, sIdec_Movie::status
#define MOVIE_PLAY 1                    // is to begin from the start
#define MOVIE_STOPPED 2
#define MOVIE_LOOP 4                    // begins again at the end
#define MOVIE_NO_LOOP 8                 // for Mpeg_SetMovieStatus only

// sRdrTexture::tex0, a register of the graphics chip with 64 bits, which the game reads and changes by halves
#define TEX0_LOW(tex0) (((u32 *) &(tex0))[0])
#define TEX0_HIGH(tex0) (((u32 *) &(tex0))[1])
#define TEX0_LOW_TBP 0x3FFF             // in the lower half: where the picture is
#define TEX0_HIGH_CBP (0x3FFF << 5)     // in the upper half: where its palette is

#endif
