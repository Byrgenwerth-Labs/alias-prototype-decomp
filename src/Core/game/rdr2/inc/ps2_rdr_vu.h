// ps2_rdr_vu.h -- the programs of the two vector units, and where their memory has what
//
// The names are the game's symbols; what header had them isn't recorded.

#ifndef PS2_RDR_VU_H
#define PS2_RDR_VU_H

// The programs, each a list of DMA tags. They come from the assembler for the vector units and aren't part of this source.
// guess: what each does is taken from its name, and from what the game gives it and takes back
extern u32 Rdr_VUStartFrameProg[];      // vector unit 1: at the start of a frame
extern u32 Rdr_VUShapeProg[];           // vector unit 1: draws shapes and skins
extern u32 Rdr_VU0Mpg[];                // vector unit 0: light and bones
extern u32 Rdr_VU0ShadowMpg[];          // vector unit 0: the volumes of the shadows

// Where parts of the programs begin, in bytes from their start
extern u8 Rdr_PreLitEntry[];            // Rdr_VUShapeProg: shapes whose light is in their pictures or vertices
extern u8 Rdr_PreLitDummyEntry[];
extern u8 Rdr_LitEntry[];
extern u8 Rdr_SkinEntry[];
extern u8 Rdr_ShadowEntry[];

// Vector unit 1's memory, in units of 16 bytes. The constants for all shapes stand at its start, those of one shape or skin behind them
#define VUCONST_QW 80
#define VUPL_CAMPOS 80
#define VUPL_QW 6
#define VUSK_CAMPOS 80
#define VUSK_QW 258
#define VUSHADOWCONST_QW 83

// Two buffers fill the rest: one gets the next vertices while those in the other are drawn. BASE is the first one's place, OFFSET their size
#define VU1_SHAPE_BASE (VUPL_CAMPOS + VUPL_QW)                      // our name
#define VU1_SHAPE_OFFSET ((1024 - VU1_SHAPE_BASE) / 2)              // our name
#define VU1_SHADOW_BASE (VUSHADOWCONST_QW + VUSK_QW)                // our name
#define VU1_SHADOW_OFFSET ((1024 - VU1_SHADOW_BASE) / 2)            // our name

#endif
