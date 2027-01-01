/* t_snd.c -- пример модуля SND на Си (x80cc): тот же, что tmpl/t_snd.asm.
 * Мелодия demo -- по кругу; пробел -- выстрел, ВК -- подбор, Z -- взрыв; АР2 -- выход.
 * Ноты и эффекты -- tmpl/demo.mus (rke.mjs сам переводит его в demo.h).
 *
 * Build the SD example with tools/build.mjs.
 */
#include "rke.h"
#include "demo.h"

static void print(uint8_t px, uint8_t py, const char *s)
{
    while (*s) rke_put(px++, py, (uint8_t)*s++);
}

static int example(void)
{
    rke_screen(RKE_G64);
    print(2, 0, "RKE ЗВУК: ПРОБЕЛ, ВК, Z - ЭФФЕКТЫ, АР2 - ВЫХОД");
    rke_play(demo);                           /* после rke_screen: высота нот -- под этот экран */
    for (;;) {
        rke_mus();                            /* кадр мелодии: звук до конца кадра */
        uint8_t hit = rke_input();
        if (hit & RKE_ESC) break;
        if (hit & RKE_A) rke_sfx(laser);      /* эффект: мелодия на это время стоит */
        if (hit & RKE_ENTER) rke_sfx(coin);
        if (hit & RKE_B) rke_sfx(boom);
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
