/* SC_SPR.C - пример списка спрайтов SPR на Small C (CC на РК): как T_SPR.ASM. 4 мяча над фоном, корабль
   по клеткам; мяч, задевший корабль, отскакивает, корабль, задевший фон или мяч, - "подбит". АР2 - выход.
   На РК: Ф4 на SC_SPR.C, потом Ф5 (нужны /CC/CLIB.BIN, /RKE/PLAT/, /RKE/GFX/ и /RKE/SPR/). */
#include "/RKE/PLAT/PLAT.H"
#include "/RKE/GFX/GFX.H"
#include "/RKE/SPR/SPR.H"

extern char ball[], ship[], boom[];      /* картинки: SPRITES.INC (из sprites.spr) */
char gbuf[RKE_GSIZE];
char stab[220];         /* 5 * (RKE_SOBJ + (4+1)*(3+1)): 5 спрайтов до 4x3 клеток */
int bx[4], by[4], bdx[4], bdy[4];
int sx, sy, crash;

main() {
    int i, k;
    bx[0] = 10; by[0] = 10; bdx[0] = 1; bdy[0] = 1;
    bx[1] = 40; by[1] = 30; bdx[1] = -1; bdy[1] = 1;
    bx[2] = 70; by[2] = 20; bdx[2] = 1; bdy[2] = -1;
    bx[3] = 100; by[3] = 45; bdx[3] = -1; bdy[3] = -1;
    sx = 30; sy = 25; crash = 0;
    rke_screen(RKE_G64);
    rke_ginit(gbuf, RKE_ROMFONT);
    rke_gbox(0, 0, 128, 64);
    rke_gline(0, 0, 127, 63);
    rke_gline(127, 0, 0, 63);
    rke_gfill(48, 24, 32, 16);
    rke_slist(stab, 5, 4, 3);
    for (i = 0; i < 4; i++) rke_scolor(i, i + 1);
    while (1) {
        if (rke_input() & RKE_ESC) break;
        for (i = 0; i < 4; i++) {
            if (rke_spix(4, i)) { bdx[i] = -bdx[i]; bdy[i] = -bdy[i]; }
            bx[i] = bx[i] + bdx[i];
            if (bx[i] <= 1 | bx[i] >= 121) bdx[i] = -bdx[i];
            by[i] = by[i] + bdy[i];
            if (by[i] <= 1 | by[i] >= 57) bdy[i] = -bdy[i];
            rke_sput(i, bx[i], by[i], ball);
        }
        k = rke_held;
        if (k & RKE_LEFT) sx--;
        if (k & RKE_RIGHT) sx++;
        if (k & RKE_UP) sy--;
        if (k & RKE_DOWN) sy++;
        if (crash) rke_sputc(4, sx, sy, boom);
        else rke_sputc(4, sx, sy, ship);
        rke_sdraw();
        crash = rke_sbg(4);
        rke_gshow();
        rke_tick(2);
    }
    rke_done();
    return 0;
}

#asm
	.include SPRITES.INC
	.include /RKE/PLAT/SCPLAT.INC
	.include /RKE/GFX/SCGFX.INC
	.include /RKE/SPR/SCSPR.INC
#endasm
