// ps2_rdr.h -- the size of the picture

#ifndef PS2_RDR_H
#define PS2_RDR_H

/*
================
Rdr_GetDrawWd
================
*/
static inline u32 Rdr_GetDrawWd(void) // our name
{
    return gRdr.drawWd;
}

/*
================
Rdr_GetDrawHt
================
*/
static inline u32 Rdr_GetDrawHt(void) // our name
{
    return gRdr.drawHt;
}

#endif
