; T_RND.ASM -- пример модуля RND (RKE): кости, тасовка колоды, 600 бросков. Экран 78x30.
; Пробел -- новая затравка от счётчика кадров, АР2 -- выход.
; Собрать: на РК -- ВК на файле в шелле; на ПК -- node tools/rke.mjs asm tmpl/t_rnd.asm -o T_RND.RKR

                org 0
                jmp start

start:          lxi h,0 \\ dad sp \\ shld os_sp
                mvi a,RKE_TXT \\ call rke_screen
                lxi h,title \\ xra a \\ call rke_center
again:          mvi a,0 \\ mvi l,2 \\ lxi d,s_dice \\ call rke_print
                mvi b,10                                ; 10 бросков кости
dice1:          push b
                mvi a,6 \\ call rke_rndn
                adi '1' \\ call rke_putc
                pop b \\ dcr b \\ jnz dice1

                lxi h,deck \\ lxi d,deck0 \\ mvi b,10    ; колода "0123456789" -- заново и перемешать
deck1:          ldax d \\ mov m,a \\ inx h \\ inx d \\ dcr b \\ jnz deck1
                lxi h,deck \\ mvi a,10 \\ call rke_shuffle
                mvi a,0 \\ mvi l,3 \\ lxi d,s_deck \\ call rke_print
                lxi h,deck \\ call rke_puts

                lxi h,cnt \\ mvi b,12                   ; 600 бросков: сколько раз выпало 1..6
cnt0:           mvi m,0 \\ inx h \\ dcr b \\ jnz cnt0
                lxi b,600
cnt1:           push b
                mvi a,6 \\ call rke_rndn
                add a \\ mov e,a \\ mvi d,0
                lxi h,cnt \\ dad d
                mov e,m \\ inx h \\ mov d,m \\ inx d \\ mov m,d \\ dcx h \\ mov m,e
                pop b \\ dcx b \\ mov a,b \\ ora c \\ jnz cnt1
                mvi a,0 \\ mvi l,4 \\ lxi d,s_cnt \\ call rke_print
                lxi h,cnt \\ mvi b,6
cnt2:           push b \\ push h
                mov e,m \\ inx h \\ mov d,m \\ xchg
                mvi a,5 \\ call rke_putn
                pop h \\ inx h \\ inx h \\ pop b
                dcr b \\ jnz cnt2

                mvi a,0 \\ mvi l,6 \\ lxi d,s_keys \\ call rke_print
wait:           mvi a,1 \\ call rke_tick
                call rke_input
                mov b,a \\ ani RKE_ESC \\ jnz quit
                mov a,b \\ ani RKE_A \\ jz wait
                lxi h,0 \\ call rke_seed                ; затравка -- от rke_frames
                jmp again

quit:           call rke_done
                lhld os_sp \\ sphl
                call rke_os \\ ora a \\ rnz
                jmp $F86C

title:          db "RKE: МОДУЛЬ RND", 0
s_dice:         db "КОСТИ:  ", 0
s_deck:         db "КОЛОДА: ", 0
s_cnt:          db "600 БРОСКОВ:", 0
s_keys:         db "ПРОБЕЛ -- ЕЩЕ (НОВАЯ ЗАТРАВКА), АР2 -- ВЫХОД", 0
deck0:          db "0123456789"
deck:           ds 10
                db 0
cnt:            ds 12
os_sp:          dw 0

                .include /RKE/PLAT/PLAT.INC
                .include /RKE/TEXT/TEXT.INC
                .include /RKE/RND/RND.INC
