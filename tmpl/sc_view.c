/* SC_VIEW.C - пример двух страниц экрана на Small C (CC на РК): как T_VIEW.ASM. Звезда бегает по
   странице 1, на странице 2 - текст; пробел - другая страница, АР2 - выход.
   На РК: Ф4 на SC_VIEW.C, потом Ф5 (нужны /CC/CLIB.BIN и /RKE/PLAT/). */
#include "/RKE/PLAT/PLAT.H"

char pg[RKE_PSIZE];     /* страница 2 */
int sx, sy, dx, dy, vw;

print(x, y, s) int x, y; char *s; {
    while (*s) rke_put(x++, y, *s++);
}

main() {
    int k;
    sx = 10; sy = 5; dx = 1; dy = 1; vw = 0;
    rke_screen(RKE_G64);
    rke_page(pg);
    rke_cls();
    print(4, 4, "СТРАНИЦА 2 - В ПАМЯТИ ПРОГРАММЫ");
    print(4, 7, "ПОКАЗ - RKE_VIEW, РИСОВАНИЕ - RKE_PAGE");
    print(4, 9, "ЗВЕЗДА ТЕМ ВРЕМЕНЕМ БЕГАЕТ НА СТРАНИЦЕ 1");
    print(4, 12, "ПРОБЕЛ - НАЗАД, АР2 - ВЫХОД");
    rke_page(0);
    print(0, 0, "СТРАНИЦА 1: ПРОБЕЛ - СТРАНИЦА 2, АР2 - ВЫХОД");
    while (1) {
        rke_tick(2);
        k = rke_input();
        if (k & RKE_ESC) break;
        if (k & RKE_A) {
            vw = vw ^ 1;
            if (vw) rke_view(pg);
            else rke_view(0);
        }
        rke_put(sx, sy, 0);
        sx = sx + dx;
        if (sx == 0 | sx == 63) dx = -dx;
        sy = sy + dy;
        if (sy == 2 | sy == 31) dy = -dy;
        rke_put(sx, sy, '*');
    }
    rke_done();
    return 0;
}

#asm
	.include /RKE/PLAT/SCPLAT.INC
#endasm
