; T_GFX.ASM -- пример модуля GFX (RKE): линии, прямоугольники, спрайты в буфере клеток, вывод без мерцания.
; Корабль (XOR) ездит по стрелкам на точку, мяч (маска) стоит. АР2 -- выход.
; Собрать: на РК -- ВК на файле в шелле; на ПК -- node tools/rke.mjs asm tmpl/t_gfx.asm -o T_GFX.RKR

                org 0
                jmp start

start:          lxi h,0 \\ dad sp \\ shld os_sp
                mvi a,RKE_G64 \\ call rke_screen
                lxi h,gbuf \\ mvi a,RKE_ROMFONT \\ call rke_ginit
                xra a \\ mvi l,0 \\ mvi e,128 \\ mvi c,64 \\ call rke_gbox
                xra a \\ mvi l,0 \\ mvi e,127 \\ mvi c,63 \\ call rke_gline
                mvi a,127 \\ mvi l,0 \\ mvi e,0 \\ mvi c,63 \\ call rke_gline
                mvi a,10 \\ mvi l,10 \\ mvi e,21 \\ mvi c,13 \\ call rke_gfill
                mvi a,RKE_XOR \\ call rke_gop
                mvi a,40 \\ mvi l,20 \\ mvi e,30 \\ mvi c,16 \\ call rke_gfill
                mvi a,RKE_SET \\ call rke_gop
                mvi a,100 \\ mvi l,10 \\ call rke_gpoint
                mvi a,54 \\ mvi l,2 \\ lxi d,tile \\ call rke_gblit
                mvi a,85 \\ mvi l,41 \\ lxi d,ball \\ call rke_spr
                mvi a,RKE_XOR \\ call rke_gop
                call ship
loop:           call rke_gshow
                mvi a,2 \\ call rke_tick
                call rke_input
                ani RKE_ESC \\ jnz quit
                lda rke_held \\ ani RKE_LEFT+RKE_RIGHT+RKE_UP+RKE_DOWN \\ jz loop
                call ship                                ; XOR второй раз -- корабля нет
                lda rke_held \\ mov b,a
                lxi h,sx
                mov a,b \\ ani RKE_LEFT \\ jz m1
                dcr m
m1:             mov a,b \\ ani RKE_RIGHT \\ jz m2
                inr m
m2:             inx h
                mov a,b \\ ani RKE_UP \\ jz m3
                dcr m
m3:             mov a,b \\ ani RKE_DOWN \\ jz m4
                inr m
m4:             call ship
                jmp loop

ship:           lda sy \\ mov l,a \\ lda sx
                lxi d,shipimg \\ jmp rke_spr

quit:           call rke_done
                lhld os_sp \\ sphl
                call rke_os \\ ora a \\ rnz
                jmp $F86C

; спрайты: ширина, высота (клетки), клетки маска << 4 | узор (1 -- лев. верх, 2 -- прав. верх, 4 -- лев. низ, 8 -- прав. низ)
ball:           db 3, 3, $EE, $FF, $DD, $FF, $F6, $FF, $BB, $FF, $77
shipimg:        db 4, 2, $88, $EE, $DD, $44, $FF, $33, $33, $FF
tile:           db 4, 4, $07, $03, $03, $0B, $05, $08, $04, $0A ; блок (клетки как есть):
                db $05, $02, $01, $0A, $0D, $0C, $0C, $0E       ;   рамка 8x8 с квадратиком
os_sp:          dw 0
sx:             db 40
sy:             db 41

                .include /RKE/PLAT/PLAT.INC
                .include /RKE/GFX/GFX.INC
gbuf:                                                    ; RKE_GSIZE (2560) байт свободной памяти за программой
