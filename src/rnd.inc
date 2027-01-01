; RND.INC -- RKE, модуль "случайные числа": генератор, число в диапазоне без перекоса, тасовка.
; Нужен PLAT.INC (rke_frames для затравки). Версия 1 (2026-11-20). Описание: doc/07_RND.md.
; Простой РК и PeaceDOS.

;@ void rke_seed(uint16_t s)
; Затравка генератора. 0 -- от счётчика кадров (rke_frames): звать после первого нажатия
; клавиши -- каждая партия своя.
rke_seed:        mov a,h \\ ora l \\ jnz rksd1
                lhld rke_frames
                mov a,h \\ xri $AC \\ mov h,a
                mov a,l \\ xri $E1 \\ mov l,a
                ora h \\ jnz rksd1
                inr l                                    ; 0 генератору нельзя
rksd1:           shld rkrn_s
                ret

;@ uint8_t rke_rnd(void)
; Случайный байт 0..255 (xorshift 16: s ^= s<<7, s ^= s>>9, s ^= s<<8; период 65535). Портит A, HL.
rke_rnd:         lhld rkrn_s
                mov a,h \\ rar \\ mov a,l \\ rar                ; старший байт s<<7 = h0<<7 | l>>1
                xra h \\ mov h,a
                mov a,l \\ rar \\ mvi a,0 \\ rar                ; младший байт s<<7 = l0<<7
                xra l \\ mov l,a
                mov a,h \\ ora a \\ rar \\ xra l \\ mov l,a      ; s ^= s >> 9: l ^= h >> 1
                xra h \\ mov h,a                                ; s ^= s << 8: h ^= l
                shld rkrn_s
                mov a,l
                ret

;@ uint8_t rke_rndn(uint8_t n)
; Случайное 0..n-1 без перекоса (лишнее сверху отбрасывается и тянется заново). n = 0 -- A = 0.
; Портит A, BC, HL.
rke_rndn:        ora a \\ rz
                mov c,a
                xra a \\ sub c                                  ; A = 256 - n
rkrn1:           sub c \\ jnc rkrn1
                add c \\ mov b,a                                ; B = 256 mod n -- столько верхних отбросить
rkrn2:           call rke_rnd
                mov a,b \\ ora a \\ jz rkrn3
                mov a,l \\ cma \\ cmp b \\ jc rkrn2             ; 255 - v < B -- хвост, заново
rkrn3:           mov a,l
rkrn4:           sub c \\ jnc rkrn4
                add c
                ret

;@ void rke_shuffle(uint8_t *buf, uint8_t n)
; Перемешать n байт buf (тасовка Фишера -- Йетса на rke_rndn): колода, порядок уровней.
rke_shuffle:     cpi 2 \\ rc
                dcr a \\ mov e,a                                ; E = i = n-1 .. 1
                shld rkrn_b
rksh1:           push d
                mov a,e \\ inr a \\ call rke_rndn               ; j = 0..i
                pop d
                lhld rkrn_b \\ mov c,a \\ mvi b,0 \\ dad b      ; HL = buf + j
                push h
                lhld rkrn_b \\ mov c,e \\ dad b                 ; HL = buf + i
                pop b                                           ; BC = buf + j
                ldax b \\ mov d,m \\ mov m,a \\ mov a,d \\ stax b
                dcr e \\ jnz rksh1
                ret

rkrn_s:          dw $1234                                ; состояние генератора (не 0)
rkrn_b:          dw 0
