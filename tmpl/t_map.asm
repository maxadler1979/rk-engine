; T_MAP.ASM -- пример модуля MAP (RKE): карта 48x24 клетки по 2x2 знака (world.map) больше экрана.
; Сначала -- аппаратная прокрутка (rke_mscroll, rke_mstep): стрелки -- на 1, 2 или 4 знака за шаг (Z -- скорость:
; медленно -- камера за героем, быстро -- осмотреть карту). ВК -- окно 64x30 (rke_mdraw)
; со строкой внизу: стрелки -- на клетку, экран рисуется заново; ВК ещё раз -- снова прокрутка.
; Пробел -- цветок в клетке по центру экрана: посадить / сорвать (rke_mtile, rke_mset). АР2 -- выход.
; Простой РК и PeaceDOS. Собрать: на РК -- ВК на файле в шелле; на ПК -- node tools/rke.mjs asm tmpl/t_map.asm -o T_MAP.RKR

TGRASS          equ 0                                   ; номера тайлов -- порядок в world.map
TFLOWER         equ 5

                org 0
                jmp start

start:          lxi h,0 \\ dad sp \\ shld os_sp
                mvi a,RKE_G64 \\ call rke_screen
                lxi h,world \\ lxi d,world_t \\ call rke_mmap   ; карта и тайлы
                lxi h,sbuf \\ lxi d,RKE_MSIZE \\ call rke_mbuf  ; буфер прокрутки
                lxi h,16 \\ lxi d,8 \\ call rke_mscroll          ; камера (16, 8) знаков
loop:           mvi a,2 \\ call rke_tick
                call rke_input \\ mov b,a
                ani RKE_ESC \\ jnz quit
                mov a,b \\ ani RKE_A \\ cnz flower
                lda rke_hit \\ ani RKE_ENTER \\ cnz mode
                lda rke_hit \\ ani RKE_B \\ cnz fast
                call move
                jmp loop

; стрелки -> C = dx, D = dy: по speed знаков, но камера -- в пределах карты (x 0..32, y 0..16 знаков)
move:           lda rke_held \\ mov b,a \\ mvi c,0 \\ mvi d,0
                mov a,b \\ ani RKE_LEFT \\ jz mv1
                lda rke_mx \\ call lim \\ cma \\ inr a \\ mov c,a   ; -min(speed, x)
mv1:            mov a,b \\ ani RKE_RIGHT \\ jz mv2
                lda rke_mx \\ cma \\ adi 33 \\ call lim \\ mov c,a  ; min(speed, 32 - x)
mv2:            mov a,b \\ ani RKE_UP \\ jz mv3
                lda rke_my \\ call lim \\ cma \\ inr a \\ mov d,a
mv3:            mov a,b \\ ani RKE_DOWN \\ jz mv4
                lda rke_my \\ cma \\ adi 17 \\ call lim \\ mov d,a  ; min(speed, 16 - y)
mv4:            mov a,c \\ ora d \\ rz                   ; стоим
                lda win \\ ora a \\ jnz mv5
                mov l,d \\ mov a,c \\ jmp rke_mstep      ; прокрутка: на dx, dy знаков (ждёт конец кадра)
mv5:            mov a,c \\ call sgn \\ mov c,a           ; окно: на клетку (2 знака) и заново
                mov a,d \\ call sgn \\ mov d,a
                mov a,c \\ add a \\ mov b,a
                lda rke_mx \\ add b \\ mov l,a \\ mvi h,0
                mov a,d \\ add a \\ mov b,a
                lda rke_my \\ add b \\ mov e,a \\ mvi d,0
                jmp rke_mdraw
; A = сколько можно -> min(A, speed). Портит E.
lim:            mov e,a \\ lda speed \\ cmp e \\ rc
                mov a,e \\ ret
; A -> -1, 0, 1
sgn:            ora a \\ rz
                mvi a,1 \\ rp
                mvi a,$FF \\ ret

; Z: скорость прокрутки 1 -> 2 -> 4 -> 1 знак за шаг
fast:           lda speed \\ add a \\ cpi 8 \\ jc fs1
                mvi a,1
fs1:            sta speed \\ ret

; ВК: прокрутка <-> окно
mode:           lda win \\ xri 1 \\ sta win \\ jz mo1
                lxi h,0 \\ call rke_page                ; окно: основной экран, карта -- 64x30,
                lxi h,0 \\ call rke_view                ; внизу -- строка
                call rke_cls
                xra a \\ mvi l,0 \\ mvi e,64 \\ mvi c,30 \\ call rke_mwin
                lxi h,t1 \\ mvi a,0 \\ mvi e,31 \\ call print
                lda rke_mx \\ ani $FE \\ mov l,a \\ mvi h,0      ; камера -- на начало клетки
                lda rke_my \\ ani $FE \\ mov e,a \\ mvi d,0
                jmp rke_mdraw
mo1:            lhld rke_my \\ xchg \\ lhld rke_mx \\ jmp rke_mscroll

; пробел: клетка по центру экрана -- трава <-> цветок
flower:         lda rke_mx \\ adi 32 \\ ora a \\ rar \\ mov b,a      ; tx = (x + 32) / 2
                lda rke_my \\ adi 16 \\ ora a \\ rar \\ mov c,a      ; ty = (y + 16) / 2
                push b \\ mov l,c \\ mov a,b \\ call rke_mtile \\ pop b
                cpi TFLOWER \\ mvi e,TGRASS \\ jz fl1
                cpi TGRASS \\ rnz                                    ; не трава -- не трогать
                mvi e,TFLOWER
fl1:            mov l,c \\ mov a,b \\ jmp rke_mset                ; и сразу на экран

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

t1:             db "ОКНО RKE_MDRAW: ВК - ПРОКРУТКА, ПРОБЕЛ - ЦВЕТОК, АР2 - ВЫХОД", 0
win:            db 0                                    ; 1 -- окно, 0 -- прокрутка
speed:          db 1                                    ; знаков за шаг прокрутки (Z: 1, 2, 4)
os_sp:          dw 0

                .include WORLD.INC                      ; карта: world.map (рядом), rke.mjs переводит сам
                .include /RKE/PLAT/PLAT.INC
                .include /RKE/MAP/MAP.INC
sbuf:                                                   ; буфер прокрутки: RKE_MSIZE (4820) байт за программой
