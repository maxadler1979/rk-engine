; T_VIEW.ASM -- пример двух страниц экрана (RKE PLAT): rke_page -- куда рисовать, rke_view -- что показывать.
; Страница 1 -- основной экран, по нему бегает звезда; страница 2 -- в памяти программы, на ней текст.
; Пробел -- показать другую страницу (сразу, целиком); звезда бегает и тогда, когда видна страница 2. АР2 -- выход.
; Простой РК и PeaceDOS. Собрать: на РК -- ВК на файле в шелле; на ПК -- node tools/rke.mjs asm tmpl/t_view.asm -o T_VIEW.RKR

                org 0
                jmp start

start:          lxi h,0 \\ dad sp \\ shld os_sp
                mvi a,RKE_G64 \\ call rke_screen
                lxi h,pg \\ call rke_page               ; рисуем в страницу 2
                call rke_cls
                lxi h,t2a \\ mvi a,4 \\ mvi e,4 \\ call print
                lxi h,t2b \\ mvi a,4 \\ mvi e,7 \\ call print
                lxi h,t2c \\ mvi a,4 \\ mvi e,9 \\ call print
                lxi h,t2d \\ mvi a,4 \\ mvi e,12 \\ call print
                lxi h,0 \\ call rke_page                ; дальше -- в основной экран
                lxi h,t1 \\ mvi a,0 \\ mvi e,0 \\ call print
loop:           mvi a,2 \\ call rke_tick
                call rke_input \\ mov b,a
                ani RKE_ESC \\ jnz quit
                mov a,b \\ ani RKE_A \\ cnz flip
                call star
                jmp loop

; пробел: показать другую страницу (rke_view ждёт конец кадра)
flip:           lda vw \\ xri 1 \\ sta vw
                lxi h,0 \\ jz fl1
                lxi h,pg
fl1:            jmp rke_view

; звезда по странице 1: стереть, шаг, отскок от краёв (x 0..63, y 2..31), нарисовать
star:           lda sy \\ mov l,a \\ lda sx \\ mvi e,0 \\ call rke_put
                lxi h,sx \\ mvi b,0 \\ mvi c,63 \\ call step
                lxi h,sy \\ mvi b,2 \\ mvi c,31 \\ call step
                lda sy \\ mov l,a \\ lda sx \\ mvi e,'*' \\ jmp rke_put
; HL -> координата (через 2 байта -- её скорость), B, C -- края: шаг; на краю -- скорость наоборот
step:           inx h \\ inx h \\ mov a,m \\ dcx h \\ dcx h
                add m \\ mov m,a
                cmp b \\ jz st1
                cmp c \\ rnz
st1:            inx h \\ inx h \\ mov a,m \\ cma \\ inr a \\ mov m,a
                ret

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

t1:             db "СТРАНИЦА 1: ПРОБЕЛ - СТРАНИЦА 2, АР2 - ВЫХОД", 0
t2a:            db "СТРАНИЦА 2 - В ПАМЯТИ ПРОГРАММЫ", 0
t2b:            db "ПОКАЗ - RKE_VIEW, РИСОВАНИЕ - RKE_PAGE", 0
t2c:            db "ЗВЕЗДА ТЕМ ВРЕМЕНЕМ БЕГАЕТ НА СТРАНИЦЕ 1", 0
t2d:            db "ПРОБЕЛ - НАЗАД, АР2 - ВЫХОД", 0
sx:             db 10                                   ; звезда: x, y, шаг по x, по y
sy:             db 5
                db 1, 1
vw:             db 0                                    ; 1 -- видна страница 2
os_sp:          dw 0

                .include /RKE/PLAT/PLAT.INC
pg:                                                     ; страница 2: RKE_PSIZE (2340) байт за программой
