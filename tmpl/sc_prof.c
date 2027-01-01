/* SC_PROF.C - пример модуля PROF на Small C (CC на РК): как T_PROF.ASM.
   Профиль /PROFILE/PLAYERS.DAT: последний игрок - сразу, иначе "КТО ИГРАЕТ". Запись "DEMO": игр и рекорд,
   сохранение - последний счёт. Пробел - сыграть, Ф2 - сменить игрока, АР2 - выход.
   На РК: Ф4 на SC_PROF.C, потом Ф5 (нужны /CC/CLIB.BIN и /RKE: PLAT, TEXT, FILE, PROF). */
#include "/RKE/PLAT/PLAT.H"
#include "/RKE/TEXT/TEXT.H"
#include "/RKE/PROF/PROF.H"

char prof[RKE_PFSIZE];
int last;

main() {
    int p, k, score;
    int *d;
    rke_finit();
    rke_screen(RKE_TXT);
    rke_pfload(prof);
    p = rke_pfwho();
    if (p == 255) p = rke_pfmenu();
    while (p != 255) {
        d = rke_pfrec("DEMO", p);
        rke_cls();
        rke_center(0, "RKE: МОДУЛЬ PROF");
        rke_print(0, 2, "ИГРОК: ");   rke_puts(rke_pfname(p));
        rke_print(0, 4, "ИГР: ");     rke_putu(d[0]);
        rke_print(0, 5, "РЕКОРД: ");  rke_putu(d[1]);
        rke_print(0, 6, "ПОСЛЕДНИЙ СЧЕТ: ");
        if (rke_pfsget("DEMO", &last, 2) == 2) rke_putu(last); else rke_puts("НЕТ");
        rke_print(0, 8, "ПРОБЕЛ - СЫГРАТЬ, Ф2 - СМЕНИТЬ ИГРОКА, АР2 - ВЫХОД");
        while (1) {
            rke_tick(1);
            k = rke_input();
            if (k & RKE_ESC) { p = 255; break; }
            if (rke_fkeys() & RKE_F2) { p = rke_pfmenu(); break; }
            if (k & RKE_A) {
                score = rke_frames % 1000;
                if (score < 0) score = -score;
                d[0]++;
                if (score > d[1]) d[1] = score;
                rke_pfsave();
                rke_pfsput("DEMO", &score, 2);
                break;
            }
        }
    }
    rke_done();
    return 0;
}

#asm
	.include /RKE/PLAT/SCPLAT.INC
	.include /RKE/TEXT/SCTEXT.INC
	.include /RKE/FILE/SCFILE.INC
	.include /RKE/PROF/SCPROF.INC
#endasm
