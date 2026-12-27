// bcworld.h -- finds the parts of a loaded level. Each table starts with how many there are; behind a second word follow the addresses

#ifndef BCWORLD_H
#define BCWORLD_H

/*
================
BCWorld_GetNumRdrShapes
================
*/
static inline u32 BCWorld_GetNumRdrShapes(sBCWorld *pWorld) // our name
{
    return pWorld->pRdrShapeData ? pWorld->pRdrShapeData[0] : 0;
}

/*
================
BCWorld_GetNumSkins
================
*/
static inline u32 BCWorld_GetNumSkins(sBCWorld *pWorld) // our name
{
    return pWorld->pSkinData ? pWorld->pSkinData[0] : 0;
}

/*
================
BCWorld_GetNumAnimSets
================
*/
static inline u32 BCWorld_GetNumAnimSets(sBCWorld *pWorld) // our name
{
    return pWorld->pAnimSetData ? pWorld->pAnimSetData[0] : 0;
}

/*
================
BCWorld_GetNumDynobs
================
*/
static inline u32 BCWorld_GetNumDynobs(sBCWorld *pWorld) // our name
{
    return pWorld->pDynobData ? pWorld->pDynobData[0] : 0;
}

/*
================
BCWorld_GetNumDynobAnims
================
*/
static inline u32 BCWorld_GetNumDynobAnims(sBCWorld *pWorld) // our name
{
    return pWorld->pDynobAnimData ? pWorld->pDynobAnimData[0] : 0;
}

/*
================
BCWorld_GetNumDynobCols
================
*/
static inline u32 BCWorld_GetNumDynobCols(sBCWorld *pWorld) // our name
{
    return pWorld->pDynobColData ? pWorld->pDynobColData[0] : 0;
}

/*
================
BCWorld_GetNumDynobShapes

Of how many shapes a dynamic object consists
================
*/
static inline u32 BCWorld_GetNumDynobShapes(u32 *pDynob) // our name
{
    return pDynob ? pDynob[0] : 0;
}

/*
================
BCWorld_GetBCShape
================
*/
static inline sBCShape *BCWorld_GetBCShape(sBCWorld *pWorld, u32 i) // our name
{
    return (sBCShape *) pWorld->pBCShapeData[i + 2];
}

/*
================
BCWorld_GetSkin
================
*/
static inline sRdrSkin *BCWorld_GetSkin(sBCWorld *pWorld, u32 i) // our name
{
    return (sRdrSkin *) pWorld->pSkinData[i + 2];
}

/*
================
BCWorld_GetAnimSet
================
*/
static inline sAnimSet *BCWorld_GetAnimSet(sBCWorld *pWorld, u32 i) // our name
{
    return (sAnimSet *) pWorld->pAnimSetData[i + 2];
}

/*
================
BCWorld_GetDynob
================
*/
static inline u32 *BCWorld_GetDynob(sBCWorld *pWorld, u32 i) // our name
{
    return (u32 *) pWorld->pDynobData[i + 2];
}

/*
================
BCWorld_GetDynobShape
================
*/
static inline sRdrShape *BCWorld_GetDynobShape(u32 *pDynob, u32 i) // our name
{
    return (sRdrShape *) pDynob[i + 2];
}

/*
================
BCWorld_GetDynobAnim
================
*/
static inline sDynobAnim *BCWorld_GetDynobAnim(sBCWorld *pWorld, u32 i) // our name
{
    return (sDynobAnim *) pWorld->pDynobAnimData[i + 2];
}

/*
================
BCWorld_GetDynobCol
================
*/
static inline sColDynobInfo *BCWorld_GetDynobCol(sBCWorld *pWorld, u32 i) // our name
{
    return (sColDynobInfo *) pWorld->pDynobColData[i + 2];
}

/*
================
BCWorld_GetShadowSkin

The body whose shadow falls for the skin with the same number
================
*/
static inline sRdrDSV *BCWorld_GetShadowSkin(sBCWorld *pWorld, u32 i) // our name
{
    return (sRdrDSV *) pWorld->pShadowSkinData[i + 2];
}

/*
================
BCShape_IsDrawn

Has this frame drawn it already?
================
*/
static inline BOOL BCShape_IsDrawn(sBCShape *pBCShape) // our name
{
    return pBCShape->frameNumber == gRdr.frameNumber;
}

/*
================
BCShape_SetDrawn
================
*/
static inline void BCShape_SetDrawn(sBCShape *pBCShape) // our name
{
    pBCShape->frameNumber = gRdr.frameNumber;
}

#endif
