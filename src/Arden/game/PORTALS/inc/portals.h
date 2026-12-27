// portals.h -- the portals between the rooms of a level

#ifndef PORTALS_H
#define PORTALS_H

/*
================
Ptl_SetActive

Whether one can see through a portal
================
*/
static inline void Ptl_SetActive(sPortal *pPortal, BOOL bActive) // our name
{
    pPortal->bActive = bActive;
}

#endif
