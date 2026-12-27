// menu_fnt.c -- the font of the menus: where and how it is written, how long a text gets, and texts in 8 and 16 bits a letter

#include "common.h"
#include "Core/game/maths/inc/ps2_vecmat.h"

sMenuFnt_chr *gpFntCharData;
u16 *gpCharSupported;
sMenuFnt gMenuFnt;

/*
================
mFnt_SetClipRect

Letters are only drawn inside this part of the screen. A height and an x_pos of 0 take the limit away
================
*/
void mFnt_SetClipRect(u16 x_pos, u16 y_pos, u16 wd, u16 ht)
{
    gMenuFnt.clipRect.ht = ht;
    gMenuFnt.clipRect.wd = wd;
    gMenuFnt.clipRect.x_pos = x_pos;
    gMenuFnt.clipRect.y_pos = y_pos;
    gMenuFnt.clipRect.isCliped = TRUE;

    if (ht == 0 && x_pos == 0) {
        gMenuFnt.clipRect.isCliped = FALSE;
    }
}

/*
================
mFnt_Transparency

0 can't be seen, 1 covers what is behind it. Any other number is left out
================
*/
void mFnt_Transparency(float val)
{
    if (val >= 0.0f && val <= 1.0f) {
        gMenuFnt.trans = val;
    }
}

/*
================
mFnt_GetTransparency
================
*/
f32 mFnt_GetTransparency(void)
{
    return gMenuFnt.trans;
}

/*
================
mFnt_Locate

Where on the screen the next letter goes
================
*/
void mFnt_Locate(s32 xpos, s32 ypos)
{
    gMenuFnt.scr_xpos = xpos;
    gMenuFnt.scr_ypos = ypos;
}

/*
================
mFnt_Scale
================
*/
void mFnt_Scale(f32 xscale, f32 yscale)
{
    gMenuFnt.scale_x = xscale;
    gMenuFnt.scale_y = yscale;
}

/*
================
mFnt_Colour
================
*/
void mFnt_Colour(u32 rgba)
{
    gMenuFnt.colour = rgba;
}

/*
================
mFnt_XSpacing

How many pixels are left free between two letters
================
*/
void mFnt_XSpacing(s32 x_space)
{
    gMenuFnt.x_space = x_space;
}

/*
================
mFnt_PutString

Writes a text and goes back to the column that it began in
================
*/
void mFnt_PutString(u8 *str)
{
    s32 xpos = gMenuFnt.scr_xpos;

    while (*str != '\0') {
        mFnt_Putc(*str++);
    }
    gMenuFnt.scr_xpos = xpos;
}

/*
================
mFnt_Strlen

How many pixels wide a text will be. It is given like that of printf
================
*/
s32 mFnt_Strlen(u8 *fmt, ...)
{
    s32 lp;
    s32 wd;
    s32 len = 0;
    u8 vstr[1024];

    // BUG: what comes after fmt is passed in registers and doesn't lie behind it, so the text gets none of it
    vsprintf((char *) vstr, (char *) fmt, (va_list) (&fmt + 1));

    for (lp = 0; lp < (s32) strlen((char *) vstr); lp++) {
        s32 charidx = vstr[lp];

        wd = gpFntCharData[charidx].wd;
        wd = (s32) (wd * gMenuFnt.scale_x);
        len += wd + gMenuFnt.x_space - 1;
    }

    return len;
}

/*
================
mFnt_StrUnicodeWordLen

How many pixels wide the next word is, with the space behind it. Letters that the font does not have are passed over. So is a quotation mark, unless
there are two in a row, which count as one
================
*/
s32 mFnt_StrUnicodeWordLen(u16 *fmt)
{
    u16 *pScan = fmt;
    s32 count = 0;
    s32 wd;

    while (*pScan > ' ') {
        if (!gpCharSupported[*pScan]) {
            pScan++;
            continue;
        }

        if (*pScan == '"') {
            if (pScan[1] != '"') {
                pScan++;
                continue;
            }
            pScan++;
        }

        wd = (s32) (gpFntCharData[gpCharSupported[*pScan]].wd * gMenuFnt.scale_x);
        pScan++;
        count += wd + gMenuFnt.x_space;
    }

    if (*pScan == ' ') {
        wd = (s32) (gpFntCharData[gpCharSupported[*pScan]].wd * gMenuFnt.scale_x);
        count += wd + gMenuFnt.x_space;
    }

    return count;
}

/*
================
mFnt_StrUnicodeWordCharCount

How many letters the next word has, with the space behind it. What is passed over is as in mFnt_StrUnicodeWordLen
================
*/
s32 mFnt_StrUnicodeWordCharCount(u16 *fmt)
{
    u16 *pScan = fmt;
    s32 count = 0;

    while (*pScan > ' ') {
        if (!gpCharSupported[*pScan]) {
            pScan++;
            continue;
        }

        if (*pScan == '"') {
            if (pScan[1] != '"') {
                pScan++;
                continue;
            }
            pScan++;
        }

        pScan++;
        count++;
    }

    if (*pScan == ' ') {
        pScan++; // nothing reads it any more
        count++;
    }

    return count;
}

/*
================
mFnt_StrUnicodeLen

The width of a whole text in pixels, up to the first letter with a number below that of the space
================
*/
s32 mFnt_StrUnicodeLen(u16 *fmt)
{
    u16 *pScan = fmt;
    s32 count = 0;
    s32 wd;

    while (*pScan >= ' ') {
        if (!gpCharSupported[*pScan]) {
            pScan++;
            continue;
        }

        if (*pScan == '"') {
            if (pScan[1] != '"') {
                pScan++;
                continue;
            }
            pScan++;
        }

        wd = (s32) (gpFntCharData[gpCharSupported[*pScan]].wd * gMenuFnt.scale_x);
        pScan++;
        count += wd + gMenuFnt.x_space + 1;
    }

    return count;
}

/*
================
mFnt_StrUnicodeCharCount

How many letters a whole text has
================
*/
s32 mFnt_StrUnicodeCharCount(u16 *fmt)
{
    u16 *pScan = fmt;
    s32 count = 0;

    while (*pScan >= ' ') {
        if (!gpCharSupported[*pScan]) {
            pScan++;
            continue;
        }

        if (*pScan == '"') {
            if (pScan[1] != '"') {
                pScan++;
                continue;
            }
            pScan++;
        }

        pScan++;
        count++;
    }

    return count;
}

/*
================
mFnt_PutUnicodeWord

Writes the next word and the space behind it
================
*/
void mFnt_PutUnicodeWord(u16 *uniChar)
{
    while (*uniChar > ' ') {
        mFnt_PutUnicodeChar(*uniChar++);
    }

    if (*uniChar == ' ') {
        mFnt_PutUnicodeChar(*uniChar);
    }

    gMenuFnt.isLastUnicodeAQuoteMark = FALSE;
}

/*
================
mFnt_PutUnicodeStr

Writes a text and goes back to the column that it began in. It ends at a letter below 26 or at the right edge of the screen
================
*/
void mFnt_PutUnicodeStr(u16 *uniChar)
{
    gMenuFnt.scr_xstart = gMenuFnt.scr_xpos;

    while (*uniChar >= 26) {
        if (gMenuFnt.scr_xpos < 640) {
            mFnt_PutUnicodeChar(*uniChar++);
        } else {
            break;
        }
    }

    gMenuFnt.scr_xpos = gMenuFnt.scr_xstart;
    gMenuFnt.isLastUnicodeAQuoteMark = FALSE;
}
