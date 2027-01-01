/* t_rnd.c -- пример модуля RND на Си (x80cc): тот же, что tmpl/t_rnd.asm.
 * Кости, тасовка колоды, 600 бросков. Пробел -- новая затравка от счётчика кадров, АР2 -- выход.
 *
 * Build the SD example with tools/build.mjs.
 */
#include "rke.h"

static char deck[11];
static uint16_t cnt[6];

static int example(void)
{
    uint8_t i;
    uint16_t n;
    rke_screen(RKE_TXT);
    rke_center(0, "RKE: МОДУЛЬ RND");
    for (;;) {
        rke_print(0, 2, "КОСТИ:  ");
        for (i = 0; i < 10; i++) rke_putc('1' + rke_rndn(6));   /* 1..6 без перекоса */

        for (i = 0; i < 10; i++) deck[i] = '0' + i;
        rke_shuffle((uint8_t *)deck, 10);                        /* Фишер -- Йетс */
        rke_print(0, 3, "КОЛОДА: ");
        rke_puts(deck);

        for (i = 0; i < 6; i++) cnt[i] = 0;
        for (n = 0; n < 600; n++) cnt[rke_rndn(6)]++;
        rke_print(0, 4, "600 БРОСКОВ:");
        for (i = 0; i < 6; i++) rke_putn(cnt[i], 5);

        rke_print(0, 6, "ПРОБЕЛ -- ЕЩЕ (НОВАЯ ЗАТРАВКА), АР2 -- ВЫХОД");
        for (;;) {
            rke_tick(1);
            if (rke_input() & RKE_ESC) { rke_done(); return 0; }
            if (rke_hit & RKE_A) break;
        }
        rke_seed(0);                                             /* от rke_frames */
    }
}

int main(void)
{
    rke_finit();
    example();
    while (rke_anykey()) rke_poll();
    rke_fexit();
    return 0;
}
