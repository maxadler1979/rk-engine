/* t_spr.c -- пример списка спрайтов SPR на Си (x80cc): тот же, что tmpl/t_spr.asm. 4 мяча летят по точке
 * над фоном, корабль ходит по клеткам. Фон под спрайтами запоминается и возвращается сам (rke_sdraw),
 * спрайт с большим номером -- поверх. Коллизии: мяч, задевший корабль, отскакивает (rke_spix); корабль,
 * задевший фон или мяч, -- "подбит" (rke_sbg). АР2 -- выход.
 *
 * Build the SD example with tools/build.mjs.
 */
#include "rke.h"
#include "sprites.h"                     /* картинки: sprites.spr рядом (ball, ship, boom) */

static uint8_t gbuf[RKE_GSIZE];
static uint8_t stab[5 * (RKE_SOBJ + (4 + 1) * (3 + 1))];   /* 5 спрайтов до 4x3 клеток */
static int8_t bx[4] = { 10, 40, 70, 100 }, by[4] = { 10, 30, 20, 45 };
static int8_t bdx[4] = { 1, -1, 1, -1 }, bdy[4] = { 1, 1, -1, -1 };
static int8_t sx = 30, sy = 25;                           /* корабль: клетка */
static uint8_t crash;

static int example(void)
{
    uint8_t i, k;
    rke_screen(RKE_G64);
    rke_ginit(gbuf, RKE_ROMFONT);
    rke_gbox(0, 0, 128, 64);                  /* фон */
    rke_gline(0, 0, 127, 63);
    rke_gline(127, 0, 0, 63);
    rke_gfill(48, 24, 32, 16);
    rke_slist(stab, 5, 4, 3);
    for (i = 0; i < 4; i++) rke_scolor(i, i + 1);   /* цвет виден со своим шрифтом */
    for (;;) {
        if (rke_input() & RKE_ESC) break;
        for (i = 0; i < 4; i++) {             /* мячи 0..3 */
            if (rke_spix(4, i)) { bdx[i] = -bdx[i]; bdy[i] = -bdy[i]; }   /* задел корабль -- отскок */
            bx[i] += bdx[i];
            if (bx[i] <= 1 || bx[i] >= 121) bdx[i] = -bdx[i];
            by[i] += bdy[i];
            if (by[i] <= 1 || by[i] >= 57) bdy[i] = -bdy[i];
            rke_sput(i, bx[i], by[i], ball);
        }
        k = rke_held;                         /* корабль -- спрайт 4, поверх мячей, по клеткам */
        if (k & RKE_LEFT) sx--;
        if (k & RKE_RIGHT) sx++;
        if (k & RKE_UP) sy--;
        if (k & RKE_DOWN) sy++;
        rke_sputc(4, sx, sy, crash ? boom : ship);
        rke_sdraw();                          /* изменения -- в буфер */
        crash = rke_sbg(4);                   /* под кораблём что-то горит -- в следующем шаге "подбит" */
        rke_gshow();                          /* изменённые ряды -- на экран */
        rke_tick(2);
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
