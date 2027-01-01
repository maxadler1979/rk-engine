/* SC_MAP.C - пример модуля MAP на Small C (CC на РК): как T_MAP.ASM. Карта больше экрана: прокрутка на 1, 2, 4
   знака (Z - скорость),
   ВК - окно 64x30 (шаг - клетка), пробел - цветок в клетке по центру, АР2 - выход.
   На РК: Ф4 на SC_MAP.C, потом Ф5 (нужны /CC/CLIB.BIN, /RKE/PLAT/ и /RKE/MAP/). */
#include "/RKE/PLAT/PLAT.H"
#include "/RKE/MAP/MAP.H"

#define GRASS 0
#define FLOWER 5

extern char world[], world_t[];     /* карта: WORLD.INC (из world.map) */
char sbuf[RKE_MSIZE];
int win, speed;

print(x, y, s) int x, y; char *s; {
    while (*s) rke_put(x++, y, *s++);
}
lim(room) int room; {
    if (room < speed) return room;
    return speed;
}
sgn(v) int v; {
    if (v > 0) return 1;
    if (v < 0) return -1;
    return 0;
}

main() {
    int k, t, tx, ty, dx, dy;
    win = 0; speed = 1;
    rke_screen(RKE_G64);
    rke_mmap(world, world_t);
    rke_mbuf(sbuf, RKE_MSIZE);
    rke_mscroll(16, 8);
    while (1) {
        rke_tick(2);
        k = rke_input();
        if (k & RKE_ESC) break;
        if (k & RKE_A) {
            tx = (rke_mx + 32) >> 1; ty = (rke_my + 16) >> 1;
            t = rke_mtile(tx, ty);
            if (t == FLOWER) rke_mset(tx, ty, GRASS);
            else if (t == GRASS) rke_mset(tx, ty, FLOWER);
        }
        if (rke_hit & RKE_ENTER) {
            win = win ^ 1;
            if (win) {
                rke_page(0); rke_view(0); rke_cls();
                rke_mwin(0, 0, 64, 30);
                print(0, 31, "ОКНО RKE_MDRAW: ВК - ПРОКРУТКА, ПРОБЕЛ - ЦВЕТОК, АР2 - ВЫХОД");
                rke_mdraw(rke_mx & 0xFE, rke_my & 0xFE);
            } else rke_mscroll(rke_mx, rke_my);
        }
        if (rke_hit & RKE_B) {
            speed = speed + speed;
            if (speed == 8) speed = 1;
        }
        k = rke_held; dx = 0; dy = 0;
        if (k & RKE_LEFT) dx = -lim(rke_mx);
        if (k & RKE_RIGHT) dx = lim(32 - rke_mx);
        if (k & RKE_UP) dy = -lim(rke_my);
        if (k & RKE_DOWN) dy = lim(16 - rke_my);
        if (dx | dy) {
            if (win) rke_mdraw(rke_mx + 2 * sgn(dx), rke_my + 2 * sgn(dy));
            else rke_mstep(dx, dy);
        }
    }
    rke_done();
    return 0;
}

#asm
	.include WORLD.INC
	.include /RKE/PLAT/SCPLAT.INC
	.include /RKE/MAP/SCMAP.INC
#endasm
