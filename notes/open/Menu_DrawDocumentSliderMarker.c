// Menu_DrawDocumentSliderMarker (Arden/game/menu/src/menu_draw.c, 744 bytes): 6 of 186 instructions differ, only by the division
//
// OPEN: only the division, in its third form. At 0x1515C8 and 0x151690 the original has the jump over the second half of the conversion to f32 with
// a `nop` in its slot and the `div.s` where that jump goes to; ours has the `div.s` in the slot. The line whose result nothing reads (original line
// 294) is in the original: without it 54 of 186 instructions differ, and with calc_pos in place of sy in the two calls behind it the records have a
// parameter y more than the original.
/*
================
Menu_DrawDocumentSliderMarker

The bar of a document with its marker, which is as large as the part of the document that can be seen. Nothing if all of it can be seen
================
*/
void Menu_DrawDocumentSliderMarker(s32 sx, s32 sy, s32 len, s32 xDirection, u32 curPos, u32 endLine, s32 visLines)
{
    f32 calc;
    f32 calc_pos;

    if (visLines < endLine && endLine != 0) {
        Menu_DrawDocumentSlider(sx, sy, len, xDirection);

        calc = (f32) visLines / endLine * len;

        Rdr_PrimInitSpriteOrtho(&gPrim);
        Rdr_PrimSetSpriteColour(gaSpriteVert, 166, 170, 160, 255);
        gPrim.prim.pTexObj[0] = gpWhiteTexture;
        gPrim.basicPrimType = RDR_BASICPRIMSHADER_ALPHABLEND_NOZ;

        if (xDirection) {
            calc_pos = sx + (f32) curPos / endLine * len;
            if (calc > 5.0f) {
                Rdr_PrimSetSpritePos(gaSpriteVert, calc_pos, sy, calc, 8.0f);
            } else {
                Rdr_PrimSetSpritePos(gaSpriteVert, calc_pos, sy, 5.0f, 8.0f);
            }
        } else {
            // BUG: nothing reads this place, so the marker of an upright bar never leaves its upper end.
            calc_pos = sy + (f32) curPos / endLine * len;
            if (calc > 5.0f) {
                Rdr_PrimSetSpritePos(gaSpriteVert, sx, sy, 8.0f, calc);
            } else {
                Rdr_PrimSetSpritePos(gaSpriteVert, sx, sy, 8.0f, 5.0f);
            }
        }

        Rdr_PrimSetSpriteUV(gaSpriteVert, 0.0f, 0.0f, 1.0f, 1.0f);
        Rdr_PrimAddSprite(RDR_PRIMBUF_SPRITE, &gPrim, gaSpriteVert);
    }
}
