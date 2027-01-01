/* SC_GFX.C - пример модуля GFX на Small C (CC на РК): как T_GFX.ASM. Корабль ездит по стрелкам, АР2 - выход.
   На РК: Ф4 на SC_GFX.C, потом Ф5 (нужны /CC/CLIB.BIN, /RKE/PLAT/ и /RKE/GFX/). */
#include "/RKE/PLAT/PLAT.H"
#include "/RKE/GFX/GFX.H"

/* спрайты: ширина, высота в клетках, клетки маска << 4 | узор */
char ball[11] = { 3, 3, 0xEE, 0xFF, 0xDD, 0xFF, 0xF6, 0xFF, 0xBB, 0xFF, 0x77 };
char shipimg[10] = { 4, 2, 0x88, 0xEE, 0xDD, 0x44, 0xFF, 0x33, 0x33, 0xFF };
char tile[18] = { 4, 4, 0x07, 0x03, 0x03, 0x0B, 0x05, 0x08, 0x04, 0x0A,
                  0x05, 0x02, 0x01, 0x0A, 0x0D, 0x0C, 0x0C, 0x0E };
char gbuf[RKE_GSIZE];   /* таблица + клетки */
int sx, sy;

ship() { rke_spr(sx, sy, shipimg); }

main() {
    int k;
    sx = 40; sy = 41;
    rke_screen(RKE_G64);
    rke_ginit(gbuf, RKE_ROMFONT);
    rke_gbox(0, 0, 128, 64);
    rke_gline(0, 0, 127, 63);
    rke_gline(127, 0, 0, 63);
    rke_gfill(10, 10, 21, 13);
    rke_gop(RKE_XOR);
    rke_gfill(40, 20, 30, 16);
    rke_gop(RKE_SET);
    rke_gpoint(100, 10);
    rke_gblit(54, 2, tile);
    rke_spr(85, 41, ball);
    rke_gop(RKE_XOR);
    ship();
    while (1) {
        rke_gshow();
        rke_tick(2);
        if (rke_input() & RKE_ESC) break;
        k = rke_held & (RKE_LEFT | RKE_RIGHT | RKE_UP | RKE_DOWN);
        if (k) {
            ship();
            if (k & RKE_LEFT) sx--;
            if (k & RKE_RIGHT) sx++;
            if (k & RKE_UP) sy--;
            if (k & RKE_DOWN) sy++;
            ship();
        }
    }
    rke_done();
    return 0;
}

#asm
	.include /RKE/PLAT/SCPLAT.INC
	.include /RKE/GFX/SCGFX.INC
#endasm
