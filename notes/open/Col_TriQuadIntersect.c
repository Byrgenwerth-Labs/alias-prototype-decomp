// Col_TriQuadIntersect (Core/game/collision/src/Collision.c, 2164 bytes): 8 of 541 instructions differ, only by the division
//
// OPEN: only the division. The original has the `div.s` in front of the jump and the `lwc1` before it in the jump's slot; ours has the `div.s` in the
// slot. Two places: the `div.s` at 165B3C and at 165C7C, lines 894 and 918, in front of the jumps at 165B40 and 165C80. The source is taken for
// right: NOTES.md, "The division".
/*
================
Col_TriQuadIntersect
================
*/
BOOL Col_TriQuadIntersect(sColTri *pTri, sColQuad *pQuad)
{
    u32 i;
    u32 a0;
    u32 a1;
    u32 a2;    // our name: XGRA has it
    f32 du[3];
    f32 dv[4];
    f32 du01;
    f32 du02;
    f32 dv01;
    f32 dv02;
    f32 dv03;
    sVec3 u[2];
    sVec3 v;
    sVec2 tri2D[3];
    sVec2 lineSeg2D[2];
    sVec2 quad2D[4];

    for (i = 0; i < 3; i++) {
        du[i] = Vec3_Dot(&pQuad->n, &pTri->v[i]) + pQuad->d;
        if (Math_Fabs(du[i]) <= 0.001f) {
            du[i] = 0.0f;
        }
    }
    du01 = du[0] * du[1];
    du02 = du[0] * du[2];

    if (du01 > 0.0f && du02 > 0.0f) {
        return FALSE;
    }
    for (i = 0; i < 4; i++) {
        dv[i] = Vec3_Dot(&pTri->n, &pQuad->v[i]) + pTri->d;
        if (Math_Fabs(dv[i]) <= 0.001f) {
            dv[i] = 0.0f;
        }
    }
    dv01 = dv[0] * dv[1];
    dv02 = dv[0] * dv[2];
    dv03 = dv[0] * dv[3];

    if (dv01 > 0.0f && dv02 > 0.0f && dv03 > 0.0f) {
        return FALSE;
    }

    // both lie in one plane
    if (Vec3_Dot((sVec3 *) du, (sVec3 *) du) <= 0.001f) {
        Col_GetNormPrincipalPlane(&pTri->n, &a0, &a1, &a2);
        Col_ProjectTriOnPrincipalPlane(pTri->v, a0, a1, tri2D);
        _Col_ProjectQuadOnPrincipalPlane(pQuad->v, a0, a1, quad2D);

        return Col_TriQuad2DIntersect(tri2D, quad2D);
    }

    // u are the two points in which the triangle's edges cross the quad's plane
    if (du01 > 0.0f) {
        Vec3_Sub(&v, &pTri->v[2], &pTri->v[0]);
        Vec3_Scale(&v, du[0] / (du[0] - du[2]));
        Vec3_Add(&u[0], &pTri->v[0], &v);

        Vec3_Sub(&v, &pTri->v[2], &pTri->v[1]);
        Vec3_Scale(&v, du[1] / (du[1] - du[2]));
        Vec3_Add(&u[1], &pTri->v[1], &v);
    } else {
        if (du02 > 0.0f) {
            Vec3_Sub(&v, &pTri->v[1], &pTri->v[0]);
            Vec3_Scale(&v, du[0] / (du[0] - du[1]));
            Vec3_Add(&u[0], &pTri->v[0], &v);

            Vec3_Sub(&v, &pTri->v[1], &pTri->v[2]);
            Vec3_Scale(&v, du[2] / (du[2] - du[1]));
            Vec3_Add(&u[1], &pTri->v[2], &v);
        } else {
            if (du[1] * du[2] > 0.0f || du[0] != 0.0f) {
                Vec3_Sub(&v, &pTri->v[0], &pTri->v[1]);
                Vec3_Scale(&v, du[1] / (du[1] - du[0]));
                Vec3_Add(&u[0], &pTri->v[1], &v);

                Vec3_Sub(&v, &pTri->v[0], &pTri->v[2]);
                Vec3_Scale(&v, du[2] / (du[2] - du[0]));
                Vec3_Add(&u[1], &pTri->v[2], &v);
            } else {
                if (du[1] != 0.0f) {
                    Vec3_Sub(&v, &pTri->v[1], &pTri->v[0]);
                    Vec3_Scale(&v, du[0] / (du[0] - du[1]));
                    Vec3_Add(&u[0], &pTri->v[0], &v);

                    Vec3_Sub(&v, &pTri->v[1], &pTri->v[2]);
                    Vec3_Scale(&v, du[2] / (du[2] - du[1]));
                    Vec3_Add(&u[1], &pTri->v[2], &v);
                } else {
                    if (du[2] != 0.0f) {
                        Vec3_Sub(&v, &pTri->v[2], &pTri->v[0]);
                        Vec3_Scale(&v, du[0] / (du[0] - du[2]));
                        Vec3_Add(&u[0], &pTri->v[0], &v);

                        Vec3_Sub(&v, &pTri->v[2], &pTri->v[1]);
                        Vec3_Scale(&v, du[1] / (du[1] - du[2]));
                        Vec3_Add(&u[1], &pTri->v[1], &v);
                    }
                }
            }
        }
    }
    Col_GetNormPrincipalPlane(&pQuad->n, &a0, &a1, &a2);

    _Col_ProjectQuadOnPrincipalPlane(pQuad->v, a0, a1, quad2D);

    lineSeg2D[0].x = ((f32 *) &u[0])[a0];
    lineSeg2D[0].y = ((f32 *) &u[0])[a1];

    lineSeg2D[1].x = ((f32 *) &u[1])[a0];
    lineSeg2D[1].y = ((f32 *) &u[1])[a1];

    return Col_LineSegQuad2DIntersect(lineSeg2D, quad2D);
}
