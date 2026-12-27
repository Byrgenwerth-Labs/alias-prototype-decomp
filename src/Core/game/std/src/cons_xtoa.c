// cons_xtoa.c -- writes whole numbers as text, to any base

#include "common.h"

static void xtoa(u64 val, u8 *buf, u32 radix, s32 is_neg);

/*
================
itoa

Writes a number of 32 bits. Only the decimal form has a minus sign: to any other base a negative number counts as unsigned
================
*/
u8 *itoa(s32 val, u8 *buf, s32 radix)
{
    if (radix == 10 && val < 0) {
        xtoa(val, buf, radix, TRUE);
    } else {
        xtoa((u32) val, buf, radix, FALSE);
    }
    return buf;
}

/*
================
ltoa

Writes a number of 64 bits. Only the decimal form has a minus sign
================
*/
u8 *ltoa(s64 val, u8 *buf, s32 radix)
{
    xtoa(val, buf, radix, radix == 10 && val < 0);
    return buf;
}

/*
================
ultoa

Writes an unsigned number of 64 bits
================
*/
u8 *ultoa(u64 val, u8 *buf, s32 radix)
{
    xtoa(val, buf, radix, FALSE);
    return buf;
}

/*
================
xtoa

Writes the digits from the last to the first and then turns them round
================
*/
static void xtoa(u64 val, u8 *buf, u32 radix, s32 is_neg)
{
    u8 *p;
    u8 *firstdig;
    u8 temp; // our name
    u32 digval;

    p = buf;

    if (is_neg) {
        *p++ = '-';
        val = -(s64) val;
    }

    firstdig = p;

    do {
        digval = val % radix;
        val /= radix;

        if (digval > 9) {
            *p++ = digval - 10 + 'a';
        } else {
            *p++ = digval + '0';
        }
    } while (val != 0);

    *p-- = '\0';

    do {
        temp = *p;
        *p = *firstdig;
        *firstdig = temp;
        p--;
        firstdig++;
    } while (firstdig < p);
}
