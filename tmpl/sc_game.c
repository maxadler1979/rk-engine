/* SC_GAME.C - shablon igry na Small C (CC na RK) s RKE: kak T_RK.ASM.
   strelki - dvigat, probel - smenit znak, AR2 - vyhod.
   na RK: CC SC_GAME.C, potom CALL SC_GAME.BIN (nuzhny /CC/CLIB.BIN i /RKE/PLAT/). */
#include "/RKE/PLAT/PLAT.H"

int x, y, ch;

print(px, py, s) int px, py; char *s; {
    while (*s) rke_put(px++, py, *s++);
}

main() {
    int hit, k;
    x = 32; y = 16; ch = 42;
    rke_screen(RKE_G64);
    print(2, 0, "RKE SMALL C: STRELKI, PROBEL, AR2 - VYHOD");
    while (1) {
        rke_tick(2);
        hit = rke_input();
        if (hit & RKE_ESC) break;
        if (hit & RKE_A) ch = (ch + 1) & 127;
        rke_put(x, y, 0);
        k = rke_held;
        if ((k & RKE_LEFT) && x > 0) x--;
        if ((k & RKE_RIGHT) && x < 63) x++;
        if ((k & RKE_UP) && y > 2) y--;
        if ((k & RKE_DOWN) && y < 31) y++;
        rke_put(x, y, ch);
    }
    rke_done();
    return 0;
}

#asm
	.include /RKE/PLAT/SCPLAT.INC
#endasm
