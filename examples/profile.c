/* t_prof.c -- пример модуля PROF на Си (x80cc): тот же, что tmpl/t_prof.asm.
 * Профиль /PROFILE/PLAYERS.DAT: последний игрок -- сразу, иначе экран «КТО ИГРАЕТ». Запись игры "DEMO":
 * сколько сыграно и рекорд; сохранение /PROFILE/DEMOn.SAV -- последний счёт.
 * Пробел -- «сыграть» (счёт -- от счётчика кадров), Ф2 -- сменить игрока, АР2 -- выход.
 *
 * Сборка: node tools/rke.mjs cc tmpl/t_prof.c   (только PeaceDOS)
 */
#include "rke.h"

static uint8_t prof[RKE_PFSIZE];
static uint16_t last;

int main(void)
{
    uint8_t p, *d;
    uint16_t score;
    rke_finit();                                /* диск: PeaceDOS или SD BIOS (РК-86) -- первым делом */
    rke_screen(RKE_TXT);
    rke_pfload(prof);
    p = rke_pfwho();                            /* кто играл последним */
    if (p == 255) p = rke_pfmenu();
    while (p != 255) {
        d = rke_pfrec("DEMO", p);               /* 11 байт: [0..1] игр, [2..3] рекорд */
        rke_cls();
        rke_center(0, "RKE: МОДУЛЬ PROF");
        rke_print(0, 2, "ИГРОК: ");   rke_puts(rke_pfname(p));
        rke_print(0, 4, "ИГР: ");     rke_putu(*(uint16_t *)d);
        rke_print(0, 5, "РЕКОРД: ");  rke_putu(*(uint16_t *)(d + 2));
        rke_print(0, 6, "ПОСЛЕДНИЙ СЧЕТ: ");
        if (rke_pfsget("DEMO", (uint8_t *)&last, 2) == 2) rke_putu(last); else rke_puts("НЕТ");
        rke_print(0, 8, "ПРОБЕЛ - СЫГРАТЬ, Ф2 - СМЕНИТЬ ИГРОКА, АР2 - ВЫХОД");
        for (;;) {
            rke_tick(1);
            if (rke_input() & RKE_ESC) { p = 255; break; }
            if (rke_fkeys() & RKE_F2) { p = rke_pfmenu(); break; }
            if (rke_hit & RKE_A) {
                score = rke_frames % 1000;
                (*(uint16_t *)d)++;
                if (score > *(uint16_t *)(d + 2)) *(uint16_t *)(d + 2) = score;
                rke_pfsave();
                rke_pfsput("DEMO", (uint8_t *)&score, 2);
                break;
            }
        }
    }
    rke_done();
    while (rke_anykey()) rke_poll();
    rke_fexit();
    return 0;
}
