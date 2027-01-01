/* t_text.c -- пример модуля TEXT на Си (x80cc): тот же, что tmpl/t_text.asm.
 * Экран 78x30 (окно 64x25): окна, числа, меню, ввод строки; любая клавиша в конце -- выход.
 *
 * Сборка: node tools/rke.mjs cc tmpl/t_text.c [--mon]   (PeaceDOS / Монитор)
 */
#include "rke.h"

static char buf[11];                          /* имя: до 10 знаков и 0 */

int main(void)
{
    uint8_t choice, len;
    rke_screen(RKE_TXT);
    rke_center(0, "RKE: МОДУЛЬ TEXT");

    rke_rect(1, 2, 30, 7);                    /* окно 30x7 в (1,2) */
    rke_win();                                /* курсор -- внутри */
    rke_puts("ЧИСЛА: ");
    rke_putu(65535);
    rke_putc(10);                             /* перевод строки -- к левому полю окна */
    rke_putn(42, 6);                          /* "    42" */
    rke_putz(7, 3);                           /* "007" */
    rke_putc(' ');
    rke_puth(0xA5);                           /* "A5" */
    rke_putc(10);
    rke_rep('-', 20);

    rke_rect(34, 2, 20, 5);
    rke_win();
    /* строки меню -- подряд, каждая кончается 0 */
    choice = rke_menu("НОВАЯ ИГРА\0РЕКОРДЫ\0ВЫХОД", 3, 1);
    rke_print(1, 10, "ВЫБРАНО: ");
    rke_putu(choice);                         /* 255 -- АР2 */

    rke_print(1, 12, "ИМЯ: ");
    len = rke_gets(buf, 10);
    rke_print(1, 13, "ПРИВЕТ, ");
    rke_puts(buf);
    rke_puts("! ДЛИНА ");
    rke_putu(len);

    rke_waitkey();
    rke_done();
    return 0;                                 /* x80cc: в ОС (PeaceDOS) или в Монитор */
}
