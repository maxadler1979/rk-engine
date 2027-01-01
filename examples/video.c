/* t_view.c -- пример двух страниц экрана на Си (x80cc): тот же, что tmpl/t_view.asm.
 * rke_page -- куда рисовать, rke_view -- что показывать. Страница 1 -- основной экран, по нему бегает
 * звезда; страница 2 -- в памяти программы, на ней текст. Пробел -- показать другую страницу; звезда бегает
 * и тогда, когда видна страница 2. АР2 -- выход.
 *
 * Build the SD example with tools/build.mjs.
 */
#include "rke.h"

static uint8_t pg[RKE_PSIZE];                 /* страница 2 */
static int8_t sx = 10, sy = 5, dx = 1, dy = 1;  /* звезда */
static uint8_t vw;                            /* 1 -- видна страница 2 */

static void print(uint8_t x, uint8_t y, const char *s)
{
    while (*s) rke_put(x++, y, *s++);
}

static int example(void)
{
    uint8_t k;
    rke_screen(RKE_G64);
    rke_page(pg);                             /* рисуем в страницу 2 */
    rke_cls();
    print(4, 4, "СТРАНИЦА 2 - В ПАМЯТИ ПРОГРАММЫ");
    print(4, 7, "ПОКАЗ - RKE_VIEW, РИСОВАНИЕ - RKE_PAGE");
    print(4, 9, "ЗВЕЗДА ТЕМ ВРЕМЕНЕМ БЕГАЕТ НА СТРАНИЦЕ 1");
    print(4, 12, "ПРОБЕЛ - НАЗАД, АР2 - ВЫХОД");
    rke_page(0);                              /* дальше -- в основной экран */
    print(0, 0, "СТРАНИЦА 1: ПРОБЕЛ - СТРАНИЦА 2, АР2 - ВЫХОД");
    for (;;) {
        rke_tick(2);
        k = rke_input();
        if (k & RKE_ESC) break;
        if (k & RKE_A) {                      /* показать другую страницу (ждёт конец кадра) */
            vw ^= 1;
            rke_view(vw ? pg : 0);
        }
        rke_put(sx, sy, 0);                   /* звезда: стереть, шаг, отскок, нарисовать */
        sx += dx;
        if (sx == 0 || sx == 63) dx = -dx;
        sy += dy;
        if (sy == 2 || sy == 31) dy = -dy;
        rke_put(sx, sy, '*');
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
