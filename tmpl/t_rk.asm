; T_RK.ASM -- шаблон игры на ассемблере (RKE, модуль PLAT): простой РК или PeaceDOS, без цвета.
; Игровой экран 64x32, по нему ездит знак: стрелки -- двигать (держать -- едет), пробел -- сменить
; знак, АР2 -- выход.
; Собрать: на РК -- ВК на файле в шелле; на ПК -- node tools/rke.mjs asm tmpl/t_rk.asm -o T_RK.RKR
; Запуск: из шелла PeaceDOS (выход -- обратно в ОС) или в Мониторе с ленты, G0 (выход -- в Монитор).

                org 0
                jmp start

TICK            equ 2                   ; кадров на тик: 25 тиков в секунду

start:          lxi h,0 \\ dad sp \\ shld os_sp     ; стек запустившего: выход -- из любого места
                mvi a,RKE_G64 \\ call rke_screen
                lxi h,msg \\ mvi a,2 \\ mvi e,0 \\ call print

loop:           mvi a,TICK \\ call rke_tick       ; ждать начала тика
                call rke_input                   ; A = нажатые с прошлого тика
                ani RKE_ESC \\ jnz quit
                lda rke_hit \\ ani RKE_A \\ jz l1
                lda chr \\ inr a \\ ani $7F \\ sta chr
l1:             lda y \\ mov l,a \\ lda x \\ mvi e,0
                call rke_put                     ; стереть знак
                lda rke_held \\ mov b,a          ; сдвинуть
                lda x \\ mov c,a
                mov a,b \\ ani RKE_LEFT \\ jz l2
                mov a,c \\ ora a \\ jz l2 \\ dcr c
l2:             mov a,b \\ ani RKE_RIGHT \\ jz l3
                mov a,c \\ cpi 63 \\ jz l3 \\ inr c
l3:             mov a,c \\ sta x
                lda y \\ mov c,a
                mov a,b \\ ani RKE_UP \\ jz l4
                mov a,c \\ cpi 2 \\ jz l4 \\ dcr c
l4:             mov a,b \\ ani RKE_DOWN \\ jz l5
                mov a,c \\ cpi 31 \\ jz l5 \\ inr c
l5:             mov a,c \\ sta y
                lda y \\ mov l,a \\ lda chr \\ mov e,a \\ lda x
                call rke_put                     ; нарисовать
                jmp loop

quit:           call rke_done
                lhld os_sp \\ sphl
                call rke_os \\ ora a \\ rnz      ; PeaceDOS: RET в ОС
                jmp $F86C                       ; Монитор: его тёплый старт

; строка HL (кончается 0) с клетки (A, E). Простейшая: модуль текста будет на этапе 2.
print:          mov c,a \\ mov b,e
pr1:            mov a,m \\ ora a \\ rz
                push h \\ push b
                mov e,a \\ mov l,b \\ mov a,c
                call rke_put
                pop b \\ pop h
                inx h \\ inr c \\ jmp pr1

msg:            db "RKE: СТРЕЛКИ, ПРОБЕЛ, АР2 - ВЫХОД", 0
os_sp:          dw 0
x:              db 32
y:              db 16
chr:            db $2A

                .include /RKE/PLAT/PLAT.INC
