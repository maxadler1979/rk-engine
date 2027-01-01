/* t_gfx.c -- пример модуля GFX на Си (x80cc): тот же, что tmpl/t_gfx.asm. Мозаика 128x64 в буфере
 * клеток: рамка, диагонали, прямоугольники (один -- XOR), точка, блок клеток, мяч (спрайт с маской)
 * и корабль (XOR), который ездит по стрелкам на точку. АР2 -- выход.
 *
 * Build the SD example with tools/build.mjs.
 */
#include "rke.h"

/* спрайты: ширина, высота в клетках, клетки маска << 4 | узор
 * (узор: 1 -- левая верхняя точка, 2 -- правая верхняя, 4 -- левая нижняя, 8 -- правая нижняя) */
static const uint8_t ball[] = { 3, 3, 0xEE, 0xFF, 0xDD, 0xFF, 0xF6, 0xFF, 0xBB, 0xFF, 0x77 };
static const uint8_t shipimg[] = { 4, 2, 0x88, 0xEE, 0xDD, 0x44, 0xFF, 0x33, 0x33, 0xFF };
/* блок: клетки как есть (группа << 4 | узор) -- рамка 8x8 точек с квадратиком 2x2 в середине */
static const uint8_t tile[] = { 4, 4, 0x07, 0x03, 0x03, 0x0B, 0x05, 0x08, 0x04, 0x0A,
                                0x05, 0x02, 0x01, 0x0A, 0x0D, 0x0C, 0x0C, 0x0E };

static uint8_t gbuf[RKE_GSIZE];
static int8_t sx = 40, sy = 41;

static void ship(void) { rke_spr(sx, sy, shipimg); }

static int example(void)
{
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
    rke_gop(RKE_XOR);                         /* корабль -- XOR: второй раз стирает его, фон цел */
    ship();
    for (;;) {
        rke_gshow();                          /* на экран -- только изменённые ряды */
        rke_tick(2);
        if (rke_input() & RKE_ESC) break;
        uint8_t k = rke_held & (RKE_LEFT | RKE_RIGHT | RKE_UP | RKE_DOWN);
        if (!k) continue;
        ship();
        if (k & RKE_LEFT) sx--;
        if (k & RKE_RIGHT) sx++;
        if (k & RKE_UP) sy--;
        if (k & RKE_DOWN) sy++;
        ship();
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
