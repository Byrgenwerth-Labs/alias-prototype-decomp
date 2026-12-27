// Col_RayCylinderIntersect (Core/game/collision/src/Collision.c, 1012 bytes): 3 of 253 instructions differ, only by the division
//
// OPEN: only the division. The original has the div.s in front of the jump and a nop in its slot (16A870); ours has the div.s in the slot. The
// source is taken for right.
/*
================
Col_RayCylinderIntersect
================
*/
BOOL Col_RayCylinderIntersect(sColRay *pRay, sColCylinder *pCyl, f32 *t)
{
    sVec3 rayStart;
    sVec3 rayN;
    sVec3 v;
    f32 a;
    f32 b;
    f32 c;
    f32 rSq;
    f32 s3;
    f32 s4;
    f32 tt;

    Vec3_Sub(&v, &pRay->o, &pCyl->pos);
    Vec3_MulMatTransp(&rayStart, &v, &pCyl->axes);
    Vec3_MulMatTransp(&rayN, &pRay->n, &pCyl->axes);

    rSq = pCyl->r * pCyl->r;

    if (Math_Fabs(rayN.z) <= 0.001f) {
        if (rayStart.z < 0.0f || rayStart.z > pCyl->h) {
            return FALSE;
        }

        a = rayStart.x * rayStart.x + rayStart.y * rayStart.y;
        b = -rayStart.x * rayN.x - rayStart.y * rayN.y;

        if (a <= rSq) {
            tt = rSq - (a - b * b);
        } else {
            if (b < 0.0f) {
                return FALSE;
            }

            tt = rSq - (a - b * b);
            if (tt < 0.0f) {
                return FALSE;
            }
        }
        *t = b - Math_Sqrt(tt);
        return TRUE;
    }

    if (rayN.z > 0.0f) {
        s3 = -rayStart.z / rayN.z;
        s4 = (pCyl->h - rayStart.z) / rayN.z;
    } else {
        s4 = -rayStart.z / rayN.z;
        s3 = (pCyl->h - rayStart.z) / rayN.z;
    }

    if (s4 < 0.0f) {
        return FALSE;
    }
    b = rayN.x * rayN.x + rayN.y * rayN.y;

    if (b <= 0.001f) {
        if (pRay->o.x * pRay->o.x + pRay->o.y * pRay->o.y <= rSq) {
            *t = s3;
            return TRUE;
        }

        return FALSE;
    }

    a = -rayStart.x * rayN.x - rayStart.y * rayN.y;
    tt = a / b;
    c = MIN(s4, MAX(s3, tt));

    v.x = rayStart.x + c * rayN.x;
    v.y = rayStart.y + c * rayN.y;
    if (v.x * v.x + v.y * v.y > rSq) {
        return FALSE;
    }

    a = rayStart.y * rayN.x - rayStart.x * rayN.y;

    b = Math_Sqrt(rSq - a * a / b) / Math_Sqrt(b);

    *t = MAX(s3, tt - b);

    return TRUE;
}
