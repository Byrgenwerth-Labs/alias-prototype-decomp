// Hud_Update (Arden/game/menu/src/hud.c, 416 bytes): 8 of 104 instructions differ, only by the division
//
// OPEN: only the division, in two places. At 0x153B3C and 0x153B84 the original has the `div.s` in front of the call and `li a1,378` (`move
// s2,zero` in the second) in the slot behind it; ours has the `div.s` in the slot and the other one in front. It is the second form of NOTES.md,
// "The division".
/*
================
Hud_Update

Draws the bars for health and stamina and what the player carries. Nothing while the logo is on the screen
================
*/
void Hud_Update(void)
{
    u32 lp;
    sObjGame *pInventoryObj;
    sObjCharacter *pObjChar;

    if (!gpPlayerCharacter) {
        return;
    }

    pObjChar = ((sObjInteractive *) gpPlayerCharacter->pInfo)->pInfo;

    if (gHud.bIsFadeIn) {
        return;
    }

    Hud_DrawPowerBar(25, 378);
    Hud_DrawInvBar(96, 378);
    Hud_DrawHealthBar(25, 378, pObjChar->health / pObjChar->startHealth);
    Hud_DrawStaminaBar(25, 378, pObjChar->Stamina / pObjChar->startStamina);

    for (lp = 0; lp < pObjChar->nInventoryItems; lp++) {
        pInventoryObj = pObjChar->apObjInventory[lp];

        if (strncmp(pInventoryObj->name, "Obj_Explos", 10) == 0) {
            Hud_DrawInvExplosive(206 + lp * 55, 388);
        } else if (strncmp(pInventoryObj->name, "Obj_EmKey", 9) == 0) {
            Hud_DrawInvKey(206 + lp * 55, 388);
        }
    }
}
