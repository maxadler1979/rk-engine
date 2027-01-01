; T_SND.ASM -- пример модуля SND (RKE): мелодия по кадрам и эффекты на динамике РК.
; Игровой экран 64x32. Мелодия demo -- по кругу; пробел -- выстрел, ВК -- подбор, Z -- взрыв; АР2 -- выход.
; Ноты и эффекты -- DEMO.INC (на ПК: node tools/rke.mjs snd tmpl/demo.mus).
; Собрать: на РК -- ВК на файле в шелле (DEMO.INC -- в той же папке); на ПК -- node tools/rke.mjs asm tmpl/t_snd.asm

                org 0
                jmp start

start:          lxi h,0 \\ dad sp \\ shld os_sp
                mvi a,RKE_G64 \\ call rke_screen
                lxi h,msg \\ mvi a,2 \\ mvi e,0 \\ call print
                lxi h,demo \\ call rke_play              ; после rke_screen: высота нот -- под этот экран

loop:           call rke_mus                            ; кадр мелодии (звук до конца кадра)
                call rke_input
                mov b,a
                ani RKE_ESC \\ jnz quit
                mov a,b \\ ani RKE_A \\ jz l1
                lxi h,laser \\ call rke_sfx              ; эффект: мелодия на это время стоит
l1:             lda rke_hit \\ ani RKE_ENTER \\ jz l2
                lxi h,coin \\ call rke_sfx
l2:             lda rke_hit \\ ani RKE_B \\ jz loop
                lxi h,boom \\ call rke_sfx
                jmp loop

quit:           call rke_done
                lhld os_sp \\ sphl
                call rke_os \\ ora a \\ rnz
                jmp $F86C

; строка HL (кончается 0) с клетки (A, E)
print:          mov c,a \\ mov b,e
pr1:            mov a,m \\ ora a \\ rz
                push h \\ push b
                mov e,a \\ mov l,b \\ mov a,c
                call rke_put
                pop b \\ pop h
                inx h \\ inr c \\ jmp pr1

msg:            db "RKE ЗВУК: ПРОБЕЛ, ВК, Z - ЭФФЕКТЫ, АР2 - ВЫХОД", 0
os_sp:          dw 0

                .include DEMO.INC
                .include /RKE/PLAT/PLAT.INC
                .include /RKE/SND/SND.INC
