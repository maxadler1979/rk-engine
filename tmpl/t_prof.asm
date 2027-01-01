; T_PROF.ASM -- пример модуля PROF (RKE): общий профиль игрока /PROFILE/PLAYERS.DAT. Экран 78x30.
; Последний игрок -- сразу, иначе экран «КТО ИГРАЕТ». Запись игры "DEMO": игр и рекорд; сохранение
; /PROFILE/DEMOn.SAV -- последний счёт. Пробел -- сыграть, Ф2 -- сменить игрока, АР2 -- выход.
; Собрать: на РК -- ВК на файле в шелле; на ПК -- node tools/rke.mjs asm tmpl/t_prof.asm -o T_PROF.RKR

                org 0
                jmp start

start:          lxi h,0 \\ dad sp \\ shld os_sp
                call rke_finit                          ; диск: PeaceDOS или SD BIOS (РК-86)
                mvi a,RKE_TXT \\ call rke_screen
                lxi h,prof \\ call rke_pfload
                call rke_pfwho                          ; кто играл последним
                cpi 255 \\ cz rke_pfmenu
show:           sta pl
                cpi 255 \\ jz quit
                lxi h,id \\ call rke_pfrec              ; 11 байт: [0..1] игр, [2..3] рекорд
                shld rec
                call rke_cls
                lxi h,title \\ xra a \\ call rke_center
                mvi a,0 \\ mvi l,2 \\ lxi d,s_pl \\ call rke_print
                lda pl \\ call rke_pfname \\ call rke_puts
                mvi a,0 \\ mvi l,4 \\ lxi d,s_n \\ call rke_print
                lhld rec \\ mov e,m \\ inx h \\ mov d,m \\ xchg \\ call rke_putu
                mvi a,0 \\ mvi l,5 \\ lxi d,s_best \\ call rke_print
                lhld rec \\ inx h \\ inx h \\ mov e,m \\ inx h \\ mov d,m \\ xchg \\ call rke_putu
                mvi a,0 \\ mvi l,6 \\ lxi d,s_last \\ call rke_print
                lxi h,id \\ lxi d,last \\ lxi b,2 \\ call rke_pfsget
                mov a,h \\ ora a \\ jnz nosave
                mov a,l \\ cpi 2 \\ jnz nosave
                lhld last \\ call rke_putu
                jmp keys
nosave:         lxi h,s_no \\ call rke_puts
keys:           mvi a,0 \\ mvi l,8 \\ lxi d,s_keys \\ call rke_print
wait:           mvi a,1 \\ call rke_tick
                call rke_input
                ani RKE_ESC \\ jnz quit
                call rke_fkeys
                ani RKE_F2 \\ jz wait1
                call rke_pfmenu \\ jmp show
wait1:          lda rke_hit \\ ani RKE_A \\ jz wait
                lhld rke_frames                         ; счёт = кадры mod 1000
                lxi d,1000
mod1:           mov a,l \\ sub e \\ mov c,a \\ mov a,h \\ sbb d \\ jc mod2
                mov h,a \\ mov l,c \\ jmp mod1
mod2:           shld score
                lhld rec \\ mov e,m \\ inx h \\ mov d,m \\ inx d     ; игр + 1
                mov m,d \\ dcx h \\ mov m,e
                inx h \\ inx h \\ mov e,m \\ inx h \\ mov d,m        ; DE = рекорд, HL -> его старший
                push h
                lhld score
                mov a,e \\ sub l \\ mov a,d \\ sbb h \\ pop d \\ jnc save   ; рекорд >= счёта
                xchg \\ mov m,d \\ dcx h \\ mov m,e                  ; HL было на старшем байте рекорда
save:           call rke_pfsave
                lxi h,id \\ lxi d,score \\ lxi b,2 \\ call rke_pfsput
                lda pl \\ jmp show

quit:           call rke_done
                lhld os_sp \\ sphl
                call rke_os \\ ora a \\ rnz
                jmp $F86C

title:          db "RKE: МОДУЛЬ PROF", 0
id:             db "DEMO"
s_pl:           db "ИГРОК: ", 0
s_n:            db "ИГР: ", 0
s_best:         db "РЕКОРД: ", 0
s_last:         db "ПОСЛЕДНИЙ СЧЕТ: ", 0
s_no:           db "НЕТ", 0
s_keys:         db "ПРОБЕЛ - СЫГРАТЬ, Ф2 - СМЕНИТЬ ИГРОКА, АР2 - ВЫХОД", 0
os_sp:          dw 0
rec:            dw 0
last:           dw 0
score:          dw 0
pl:             db 0

                .include /RKE/PLAT/PLAT.INC
                .include /RKE/TEXT/TEXT.INC
                .include /RKE/FILE/FILE.INC
                .include /RKE/PROF/PROF.INC

prof:                                                   ; буфер профиля (RKE_PFSIZE байт) -- сразу за программой
