; T_TEXT.ASM -- пример модуля TEXT (RKE): окна, числа, меню, ввод строки. Экран 78x30 (окно 64x25).
; Собрать: на РК -- ВК на файле в шелле; на ПК -- node tools/rke.mjs asm tmpl/t_text.asm -o T_TEXT.RKR

                org 0
                jmp start

start:          lxi h,0 \\ dad sp \\ shld os_sp
                mvi a,RKE_TXT \\ call rke_screen
                lxi h,title \\ xra a \\ call rke_center

                mvi a,1 \\ mvi l,2 \\ mvi e,30 \\ mvi c,7 \\ call rke_rect
                call rke_win
                lxi h,s_num \\ call rke_puts
                lxi h,65535 \\ call rke_putu
                mvi a,10 \\ call rke_putc
                lxi h,42 \\ mvi a,6 \\ call rke_putn
                lxi h,7 \\ mvi a,3 \\ call rke_putz
                mvi a,' ' \\ call rke_putc
                mvi a,$A5 \\ call rke_puth
                mvi a,10 \\ call rke_putc
                mvi a,'-' \\ mvi l,20 \\ call rke_rep

                mvi a,34 \\ mvi l,2 \\ mvi e,20 \\ mvi c,5 \\ call rke_rect
                call rke_win
                lxi h,items \\ mvi a,3 \\ mvi e,1 \\ call rke_menu
                sta choice
                mvi a,1 \\ mvi l,10 \\ lxi d,s_menu \\ call rke_print
                lda choice \\ mov l,a \\ mvi h,0 \\ call rke_putu

                mvi a,1 \\ mvi l,12 \\ lxi d,s_name \\ call rke_print
                lxi h,buf \\ mvi a,10 \\ call rke_gets
                sta len
                mvi a,1 \\ mvi l,13 \\ lxi d,s_hi \\ call rke_print
                lxi h,buf \\ call rke_puts
                lxi h,s_len \\ call rke_puts
                lda len \\ mov l,a \\ mvi h,0 \\ call rke_putu

                call rke_waitkey
                call rke_done
                lhld os_sp \\ sphl
                call rke_os \\ ora a \\ rnz
                jmp $F86C

title:          db "RKE: МОДУЛЬ TEXT", 0
s_num:          db "ЧИСЛА: ", 0
items:          db "НОВАЯ ИГРА", 0, "РЕКОРДЫ", 0, "ВЫХОД", 0
s_menu:         db "ВЫБРАНО: ", 0
s_name:         db "ИМЯ: ", 0
s_hi:           db "ПРИВЕТ, ", 0
s_len:          db "! ДЛИНА ", 0
os_sp:          dw 0
choice:         db 0
len:            db 0
buf:            ds 11

                .include /RKE/PLAT/PLAT.INC
                .include /RKE/TEXT/TEXT.INC
