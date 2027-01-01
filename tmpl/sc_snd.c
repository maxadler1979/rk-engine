/* SC_SND.C - пример модуля SND на Small C (CC на РК): как T_SND.ASM.
   Мелодия по кругу; пробел, ВК, Z - эффекты; АР2 - выход.
   Ноты и эффекты - DEMO.INC (в той же папке). На РК: Ф4 на SC_SND.C, потом Ф5. */
#include "/RKE/PLAT/PLAT.H"
#include "/RKE/SND/SND.H"

extern char demo[], laser[], coin[], boom[];

print(px, py, s) int px, py; char *s; {
    while (*s) rke_put(px++, py, *s++);
}

main() {
    int hit;
    rke_screen(RKE_G64);
    print(2, 0, "RKE ЗВУК: ПРОБЕЛ, ВК, Z - ЭФФЕКТЫ, АР2 - ВЫХОД");
    rke_play(demo);
    while (1) {
        rke_mus();
        hit = rke_input();
        if (hit & RKE_ESC) break;
        if (hit & RKE_A) rke_sfx(laser);
        if (hit & RKE_ENTER) rke_sfx(coin);
        if (hit & RKE_B) rke_sfx(boom);
    }
    rke_done();
    return 0;
}

#asm
	.include DEMO.INC
	.include /RKE/PLAT/SCPLAT.INC
	.include /RKE/SND/SCSND.INC
#endasm
