; T_SPR.ASM -- пример списка спрайтов SPR (RKE): 4 мяча летят по точке над фоном, корабль ходит по клеткам.
; Фон под спрайтами запоминается и возвращается сам (rke_sdraw), спрайт с большим номером -- поверх.
; Коллизии: мяч, задевший корабль, отскакивает (rke_spix); корабль, задевший фон или мяч, -- "подбит" (rke_sbg).
; АР2 -- выход. Собрать: на РК -- ВК на файле в шелле; на ПК -- node tools/rke.mjs asm tmpl/t_spr.asm -o T_SPR.RKR

                org 0
                jmp start

start:          lxi h,0 \\ dad sp \\ shld os_sp
                mvi a,RKE_G64 \\ call rke_screen
                lxi h,gbuf \\ mvi a,RKE_ROMFONT \\ call rke_ginit
                xra a \\ mvi l,0 \\ mvi e,128 \\ mvi c,64 \\ call rke_gbox       ; фон
                xra a \\ mvi l,0 \\ mvi e,127 \\ mvi c,63 \\ call rke_gline
                mvi a,127 \\ mvi l,0 \\ mvi e,0 \\ mvi c,63 \\ call rke_gline
                mvi a,48 \\ mvi l,24 \\ mvi e,32 \\ mvi c,16 \\ call rke_gfill
                lxi h,stab \\ mvi a,5 \\ mvi e,4 \\ mvi c,3 \\ call rke_slist     ; 5 спрайтов до 4x3 клеток
                mvi b,0                                  ; цвет мяча n -- группа n+1 (виден со своим шрифтом)
col:            push b \\ mov a,b \\ inr a \\ mov l,a \\ mov a,b \\ call rke_scolor \\ pop b
                inr b \\ mov a,b \\ cpi 4 \\ jnz col
loop:           call rke_input \\ ani RKE_ESC \\ jnz quit
                call balls
                call pilot
                call rke_sdraw                           ; изменения -- в буфер
                mvi a,4 \\ call rke_sbg \\ sta crash     ; под кораблём что-то горит -- в следующем шаге "подбит"
                call rke_gshow                           ; изменённые ряды -- на экран
                mvi a,2 \\ call rke_tick
                jmp loop

; мячи 0..3: задел корабль -- отскок; шаг, отскок от стенок, rke_sput
balls:          mvi b,0 \\ lxi h,bt
bl1:            push b \\ push h
                mvi a,4 \\ mov l,b \\ call rke_spix      ; общая точка с кораблём (спрайт 4)?
                pop h \\ push h
                ora a \\ jz bl2
                inx h \\ inx h \\ call neg \\ inx h \\ call neg
                dcx h \\ dcx h \\ dcx h
bl2:            mvi c,121 \\ call bstep                  ; x
                inx h \\ mvi c,57 \\ call bstep          ; y
                pop h \\ pop b \\ push b \\ push h
                mov a,m \\ inx h \\ mov e,m \\ mov l,a
                mov a,b \\ lxi b,ball \\ call rke_sput
                pop h \\ lxi d,4 \\ dad d
                pop b \\ inr b \\ mov a,b \\ cpi 4 \\ jnz bl1
                ret
; HL -> координата (через байт за ней -- скорость), C -- предел: шаг; у 1 и у предела -- скорость наоборот
bstep:          inx h \\ inx h \\ mov a,m \\ dcx h \\ dcx h
                add m \\ mov m,a
                cpi 2 \\ jc bs1
                cmp c \\ rc
bs1:            inx h \\ inx h \\ call neg \\ dcx h \\ dcx h
                ret
neg:            mov a,m \\ cma \\ inr a \\ mov m,a \\ ret

; корабль -- спрайт 4 (поверх мячей), по стрелкам на клетку (rke_sputc); может заезжать за край
pilot:          lda rke_held \\ mov b,a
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
m4:             lda crash \\ ora a \\ lxi b,ship \\ jz m5
                lxi b,boom
m5:             lda sy \\ mov e,a \\ lda sx \\ mov l,a
                mvi a,4 \\ jmp rke_sputc

quit:           call rke_done
                lhld os_sp \\ sphl
                call rke_os \\ ora a \\ rnz
                jmp $F86C

bt:             db 10, 10, 1, 1, 40, 30, $FF, 1          ; мячи: x, y, шаг по x, по y
                db 70, 20, 1, $FF, 100, 45, $FF, $FF
os_sp:          dw 0
sx:             db 30                                    ; корабль: клетка x, y
sy:             db 25
crash:          db 0
stab:           ds 220                                   ; 5 * (RKE_SOBJ + (4+1)*(3+1))

                .include SPRITES.INC                     ; картинки: sprites.spr (рядом), rke.mjs переводит сам
                .include /RKE/PLAT/PLAT.INC
                .include /RKE/GFX/GFX.INC
                .include /RKE/SPR/SPR.INC
gbuf:                                                    ; RKE_GSIZE (2560) байт свободной памяти за программой
