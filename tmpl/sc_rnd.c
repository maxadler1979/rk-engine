/* SC_RND.C - пример модуля RND на Small C (CC на РК): как T_RND.ASM.
   Кости, тасовка колоды, 600 бросков. Пробел - новая затравка, АР2 - выход.
   На РК: Ф4 на SC_RND.C, потом Ф5 (нужны /CC/CLIB.BIN, /RKE/PLAT/, /RKE/TEXT/, /RKE/RND/). */
#include "/RKE/PLAT/PLAT.H"
#include "/RKE/TEXT/TEXT.H"
#include "/RKE/RND/RND.H"

char deck[11];
int cnt[6];

main() {
    int i, n, k;
    rke_screen(RKE_TXT);
    rke_center(0, "RKE: МОДУЛЬ RND");
    while (1) {
        rke_print(0, 2, "КОСТИ:  ");
        for (i = 0; i < 10; i++) rke_putc('1' + rke_rndn(6));

        for (i = 0; i < 10; i++) deck[i] = '0' + i;
        rke_shuffle(deck, 10);
        rke_print(0, 3, "КОЛОДА: ");
        rke_puts(deck);

        for (i = 0; i < 6; i++) cnt[i] = 0;
        for (n = 0; n < 600; n++) cnt[rke_rndn(6)]++;
        rke_print(0, 4, "600 БРОСКОВ:");
        for (i = 0; i < 6; i++) rke_putn(cnt[i], 5);

        rke_print(0, 6, "ПРОБЕЛ -- ЕЩЕ (НОВАЯ ЗАТРАВКА), АР2 -- ВЫХОД");
        while (1) {
            rke_tick(1);
            k = rke_input();
            if (k & RKE_ESC) { rke_done(); return 0; }
            if (k & RKE_A) break;
        }
        rke_seed(0);
    }
}

#asm
	.include /RKE/PLAT/SCPLAT.INC
	.include /RKE/TEXT/SCTEXT.INC
	.include /RKE/RND/SCRND.INC
#endasm
