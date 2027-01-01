/* SC_TEXT.C - пример модуля TEXT на Small C (CC на РК): как T_TEXT.ASM.
   Экран 78x30: окна, числа, меню, ввод строки; любая клавиша в конце - выход.
   На РК: Ф4 на SC_TEXT.C, потом Ф5 (нужны /CC/CLIB.BIN, /RKE/PLAT/ и /RKE/TEXT/). */
#include "/RKE/PLAT/PLAT.H"
#include "/RKE/TEXT/TEXT.H"

char buf[11];
char items[] = "НОВАЯ ИГРА\0РЕКОРДЫ\0ВЫХОД";

main() {
    int choice, len;
    rke_screen(RKE_TXT);
    rke_center(0, "RKE: МОДУЛЬ TEXT");

    rke_rect(1, 2, 30, 7);
    rke_win();
    rke_puts("ЧИСЛА: ");
    rke_putu(65535);
    rke_putc(10);
    rke_putn(42, 6);
    rke_putz(7, 3);
    rke_putc(' ');
    rke_puth(0xA5);
    rke_putc(10);
    rke_rep('-', 20);

    rke_rect(34, 2, 20, 5);
    rke_win();
    choice = rke_menu(items, 3, 1);
    rke_print(1, 10, "ВЫБРАНО: ");
    rke_putu(choice);

    rke_print(1, 12, "ИМЯ: ");
    len = rke_gets(buf, 10);
    rke_print(1, 13, "ПРИВЕТ, ");
    rke_puts(buf);
    rke_puts("! ДЛИНА ");
    rke_putu(len);

    rke_waitkey();
    rke_done();
    return 0;
}

#asm
	.include /RKE/PLAT/SCPLAT.INC
	.include /RKE/TEXT/SCTEXT.INC
#endasm
