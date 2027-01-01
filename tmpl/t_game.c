/* t_game.c -- шаблон игры на Си (x80cc) с библиотекой RKE: тот же, что tmpl/t_rk.asm.
 * Игровой экран 64x32, по нему ездит знак: стрелки -- двигать, пробел -- сменить знак, АР2 -- выход.
 *
 * Сборка (out/x80cc -- после node tools/rke.mjs gen):
 *   для PeaceDOS:  node C:/pease_dos_hdd/ch32f203_spiffs_disc/x80/build.mjs -Iout/x80cc tmpl/t_game.c out/x80cc/plat.asm -o T_GAME.RKR
 *   для Монитора:  x80cc --target=rk86 -Iout/x80cc tmpl/t_game.c out/x80cc/plat.asm -o T_GAME.RKR
 * или одной командой: node tools/rke.mjs cc tmpl/t_game.c [--mon]
 */
#include "rke.h"

static uint8_t x = 32, y = 16, ch = '*';

static void print(uint8_t px, uint8_t py, const char *s)
{
    while (*s) rke_put(px++, py, (uint8_t)*s++);
}

int main(void)
{
    rke_screen(RKE_G64);
    print(2, 0, "RKE НА СИ: СТРЕЛКИ, ПРОБЕЛ, АР2 - ВЫХОД");
    for (;;) {
        rke_tick(2);                          /* 25 тиков в секунду */
        uint8_t hit = rke_input();            /* нажатые с прошлого тика */
        if (hit & RKE_ESC) break;
        if (hit & RKE_A) ch = (ch + 1) & 0x7F;
        rke_put(x, y, 0);
        uint8_t k = rke_held;                 /* держат -- едет */
        if ((k & RKE_LEFT) && x > 0) x--;
        if ((k & RKE_RIGHT) && x < 63) x++;
        if ((k & RKE_UP) && y > 2) y--;
        if ((k & RKE_DOWN) && y < 31) y++;
        rke_put(x, y, ch);
    }
    rke_done();
    return 0;                                 /* x80cc: в ОС (PeaceDOS) или в Монитор */
}
