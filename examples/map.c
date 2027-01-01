/* t_map.c -- пример модуля MAP на Си (x80cc): тот же, что tmpl/t_map.asm. Карта 48x24 клетки по 2x2 знака
 * (world.map) больше экрана. Сначала -- аппаратная прокрутка (rke_mscroll, rke_mstep): стрелки -- на 1, 2 или 4
 * знака за шаг (Z -- скорость: медленно -- камера за героем, быстро -- осмотреть карту).
 * ВК -- окно 64x30 (rke_mdraw) со строкой внизу: стрелки -- на клетку; ВК ещё раз -- снова прокрутка.
 * Пробел -- цветок в клетке по центру: посадить / сорвать (rke_mtile, rke_mset). АР2 -- выход.
 *
 * Build the SD example with tools/build.mjs.
 */
#include "rke.h"
#include "world.h"                            /* карта: world.map рядом (world, world_t) */

#define GRASS  0                              /* номера тайлов -- порядок в world.map */
#define FLOWER 5

static uint8_t sbuf[RKE_MSIZE];               /* буфер прокрутки */
static uint8_t win;                           /* 1 -- окно, 0 -- прокрутка */
static uint8_t speed = 1;                     /* знаков за шаг прокрутки (Z: 1, 2, 4) */

static uint8_t lim(uint16_t room) { return room < speed ? (uint8_t)room : speed; }
static int8_t sgn(int8_t v) { return v > 0 ? 1 : v < 0 ? -1 : 0; }

static void print(uint8_t x, uint8_t y, const char *s)
{
    while (*s) rke_put(x++, y, *s++);
}

static int example(void)
{
    uint8_t k, t, tx, ty;
    int8_t dx, dy;
    rke_screen(RKE_G64);
    rke_mmap(world, world_t);
    rke_mbuf(sbuf, RKE_MSIZE);
    rke_mscroll(16, 8);                       /* камера (16, 8) знаков */
    for (;;) {
        rke_tick(2);
        k = rke_input();
        if (k & RKE_ESC) break;
        if (k & RKE_A) {                      /* клетка по центру экрана: трава <-> цветок */
            tx = (rke_mx + 32) >> 1; ty = (rke_my + 16) >> 1;
            t = rke_mtile(tx, ty);
            if (t == FLOWER) rke_mset(tx, ty, GRASS);
            else if (t == GRASS) rke_mset(tx, ty, FLOWER);
        }
        if (rke_hit & RKE_ENTER) {            /* прокрутка <-> окно */
            win ^= 1;
            if (win) {
                rke_page(0); rke_view(0); rke_cls();
                rke_mwin(0, 0, 64, 30);
                print(0, 31, "ОКНО RKE_MDRAW: ВК - ПРОКРУТКА, ПРОБЕЛ - ЦВЕТОК, АР2 - ВЫХОД");
                rke_mdraw(rke_mx & 0xFE, rke_my & 0xFE);
            } else rke_mscroll(rke_mx, rke_my);
        }
        if (rke_hit & RKE_B) {                /* Z: скорость прокрутки 1 -> 2 -> 4 знака за шаг */
            speed <<= 1;
            if (speed == 8) speed = 1;
        }
        /* по speed знаков, но камера -- в пределах карты: x 0..32, y 0..16 */
        k = rke_held; dx = 0; dy = 0;
        if (k & RKE_LEFT) dx = -(int8_t)lim(rke_mx);
        if (k & RKE_RIGHT) dx = lim(32 - rke_mx);
        if (k & RKE_UP) dy = -(int8_t)lim(rke_my);
        if (k & RKE_DOWN) dy = lim(16 - rke_my);
        if (dx || dy) {
            if (win) rke_mdraw(rke_mx + 2 * sgn(dx), rke_my + 2 * sgn(dy));   /* на клетку, заново */
            else rke_mstep(dx, dy);                                          /* ждёт конец кадра */
        }
    }
    rke_done();
    return 0;
}

int main(void)
{
    rke_finit();
    example();
    while (rke_anykey()) rke_poll();
    rke_fexit();
    return 0;
}
