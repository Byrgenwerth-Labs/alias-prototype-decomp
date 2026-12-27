// sfx_coronas.h -- which coronas have been drawn

#ifndef SFX_CORONAS_H
#define SFX_CORONAS_H

/*
================
Sfx_CoronaIsDrawn

A corona can belong to more than one cell, but it is drawn only once for a picture
================
*/
static inline BOOL Sfx_CoronaIsDrawn(sSfxCorona *pCorona) // our name
{
    return pCorona->drawFrameNumber == gRdr.frameNumber;
}

/*
================
Sfx_CoronaSetDrawn
================
*/
static inline void Sfx_CoronaSetDrawn(sSfxCorona *pCorona) // our name
{
    pCorona->drawFrameNumber = gRdr.frameNumber;
}

#endif
