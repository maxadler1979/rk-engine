; SND.INC -- RKE, модуль "звук": динамик РК на выходе INTE процессора (EI -- 1, DI -- 0). Нужен PLAT.INC.
; Версия 1 (2026-11-11). Описание: doc/03_SND.md.
;
; Таймера нет: тон держит процессор. Поэтому два вида звука:
;   эффект (rke_sfx) -- короткий, игра на это время стоит (как в BD и цветном Dropzone);
;   мелодия (rke_play + rke_mus) -- по кадрам: rke_mus звучит до конца кадра, как rke_wait(1) со звуком.
;     Для заставки, паузы, конца уровня: между вызовами -- только короткая работа.
; Кадры считаются и во время звука (rke_poll в каждой полуволне): rke_frames, rke_tick, крючок кадра.
; Прерываний на РК нет, EI/DI -- просто бит динамика; после звука всегда DI.
; Данные эффектов и мелодий делает tools/rke.mjs snd из текста нот (ФАЙЛ.mus).

RKES_FIX         equ 203             ; такты полуволны мелодии сверх 24 на шаг (см. rke_mus)

; ------------------------------------------------------------------------------------- эффект

;@ void rke_sfx(const uint8_t *s)
; Эффект s: куски по 4 байта {шаги, прибавка (слово, 8.8 со знаком), полуволн}, в конце 0.
; Полуволна -- 170 + 15 * шаги тактов (шаги 1..255, 0 -- это 256); после каждой полуволны
; шаги += прибавка: тон скользит; нечётная большая прибавка (97.0) -- шум.
; Процессор занят на всё время звука.
rke_sfx:         mvi b,0                                 ; фаза динамика
rkesf1:          mov a,m \\ ora a \\ jz rkesf9
                mov c,a \\ inx h                         ; C -- шаги
                mov a,m \\ sta rkes_dl \\ inx h          ; прибавка: доля
                mov a,m \\ sta rkes_dh \\ inx h          ;           целое
                mov e,m \\ inx h                         ; E -- полуволн
                push h
                mvi d,$80                               ; D -- доля шагов
rkesf2:          call rkes_tg
                mov a,c
rkesf3:          dcr a \\ jnz rkesf3
                lda rkes_dl \\ add d \\ mov d,a
                lda rkes_dh \\ adc c \\ mov c,a
                dcr e \\ jnz rkesf2
                pop h
                jmp rkesf1
rkesf9:          di
                ret

; полуволна эффекта: опросить кадр и сменить уровень динамика (B -- фаза). С вызовом -- 106 тактов.
rkes_tg:         call rke_poll
                mov a,b \\ xri 1 \\ mov b,a \\ jz rkestg1
                ei \\ ret
rkestg1:         di \\ ret

; полуволна мелодии: был конец кадра -- уровень не трогать, A = 1 (NZ); иначе сменить, A = 0 (Z).
; С вызовом -- 119 тактов.
rkes_tm:         call rke_poll \\ ora a \\ rnz
                mov a,b \\ xri 1 \\ mov b,a \\ jz rkestm1
                ei \\ xra a \\ ret
rkestm1:         di \\ xra a \\ ret

; ------------------------------------------------------------------------------------- мелодия

;@ void rke_play(const uint8_t *song)
; Завести мелодию song с начала (0 -- стоп). Меряет кадр (до 4 кадров) и подстраивает высоту нот под
; текущий экран: звать после rke_screen. Дальше -- rke_mus раз в кадр.
rke_play:        push h
                lxi h,0 \\ shld rkes_p
                xra a \\ sta rkes_left
                pop h
                mov a,h \\ ora l \\ rz
                push h
                call rkes_cal
                pop h
                mov b,m \\ inx h                         ; B -- нот в таблице
                lxi d,rkes_nt
rkepl1:          mov a,b \\ ora a \\ jz rkepl2
                push b \\ push d
                mov e,m \\ inx h \\ mov d,m \\ inx h
                push h
                call rkes_note
                pop h \\ pop d \\ pop b
                lda rkes_v+1 \\ stax d \\ inx d          ; шаги
                lda rkes_v+2 \\ stax d \\ inx d
                lda rkes_v \\ stax d \\ inx d            ; доля шага / 256
                dcr b \\ jmp rkepl1
rkepl2:          shld rkes_ev
                shld rkes_p
                ret

;@ uint8_t rke_mus(void)
; Один кадр мелодии: звук до конца кадра (первый -- с места, где позвали). A = 1 -- играет,
; 0 -- мелодии нет или кончилась (тогда просто ждёт кадр). Два голоса -- по очереди через кадр.
rke_mus:         lda rkes_left \\ ora a \\ jnz rkemu3
                lhld rkes_p \\ mov a,h \\ ora l \\ jz rkemu8
rkemu1:          mov a,m \\ inx h
                cpi $FE \\ jc rkemu2
                jnz rkemu7                              ; $FF -- конец
                mov e,m \\ inx h \\ mov d,m              ; $FE -- петля: смещение от начала событий
                lhld rkes_ev \\ dad d
                jmp rkemu1
rkemu2:          sta rkes_cur \\ sta rkes_cur2
                ani $40 \\ jz rkemu2a                   ; $40 + нота, нота 2 -- два голоса через кадр
                lda rkes_cur \\ ani $3F \\ sta rkes_cur
                mov a,m \\ inx h \\ sta rkes_cur2
rkemu2a:         mov a,m \\ inx h \\ shld rkes_p          ; кадров
rkemu3:          dcr a \\ sta rkes_left
                rrc \\ lda rkes_cur \\ jc rkemu3a        ; осталось нечётно -- нота 1, чётно -- нота 2
                lda rkes_cur2
rkemu3a:         ora a \\ jz rkemu6
                dcr a \\ mov e,a \\ add a \\ add e \\ mov e,a \\ mvi d,0
                lxi h,rkes_nt \\ dad d
                mov e,m \\ inx h \\ mov d,m \\ inx h \\ mov c,m   ; DE -- шаги, C -- доля
                mvi b,0
; полуволна: 203 + 24 * (шаги + перенос доли) тактов
rkemu4:          call rkes_tm \\ jnz rkemu5
                lda rkes_acc \\ add c \\ sta rkes_acc
                mov a,e \\ aci 0 \\ mov l,a
                mov a,d \\ aci 0 \\ mov h,a
rkemu9:          dcx h \\ mov a,h \\ ora l \\ jnz rkemu9
                jmp rkemu4
rkemu5:          di
                mvi a,1 \\ ret
rkemu6:          mvi a,1 \\ call rke_wait                ; пауза
                mvi a,1 \\ ret
rkemu7:          lxi h,0 \\ shld rkes_p
rkemu8:          mvi a,1 \\ call rke_wait
                xra a \\ ret

; ---------------------------------------------------------------------------------- внутреннее

; rkes_k = проходов по 139 тактов за 2 кадра: 512 -- процессору достаётся весь кадр (35 540 тактов),
; меньше -- такты отнимает ПДП экрана.
; Сначала ждём 2 кадра: флаг ВГ75 помнит старый кадр, и первый может кончиться сразу, посреди кадра.
rkes_cal:        mvi a,2 \\ call rke_wait
                lxi h,1 \\ mvi c,2                      ; 1 -- за неполный проход и проходы с концом кадра
rkesc1:          inx h                                   ; 5
                call rke_poll                           ; 48 (без кадра)
                ora a \\ jz rkesc3                      ; 14
                dcr c \\ jnz rkesc1
                shld rkes_k
                ret
rkesc3:          xthl \\ xthl                            ; 36
                push h \\ pop h \\ mov a,a              ; 26
                jmp rkesc1                              ; 10

; DE = полуволна ноты в тактах при полном кадре -> rkes_v: доля, шаги (младший, старший).
; шаги = (DE * rkes_k / 512 - RKES_FIX) / 24, не меньше 1 (DE до 30000)
rkes_note:       lhld rkes_k \\ mov b,h \\ mov c,l
                call rkes_mul                           ; A:HL = DE * BC
                ora a \\ rar \\ mov c,a                  ; / 2
                mov a,h \\ rar \\ mov h,a
                mov a,l \\ rar \\ mov l,a
                mov a,h \\ sui RKES_FIX \\ mov h,a
                mov a,c \\ sbi 0 \\ jnc rkesn1
                lxi h,0 \\ xra a
rkesn1:          shld rkes_v \\ sta rkes_v+2
                call rkes_d24
                lhld rkes_v+1 \\ mov a,h \\ ora l \\ rnz
                inr l \\ shld rkes_v+1                  ; 0 -- нельзя (65536 шагов)
                xra a \\ sta rkes_v
                ret

; A:HL = DE * BC (24 бита)
rkes_mul:        lxi h,0
                xra a \\ sta rkes_hi
                mvi a,16 \\ sta rkes_cnt
rkesm1:          dad h
                lda rkes_hi \\ ral \\ sta rkes_hi
                mov a,c \\ add a \\ mov c,a
                mov a,b \\ ral \\ mov b,a
                jnc rkesm2
                dad d \\ jnc rkesm2
                lda rkes_hi \\ inr a \\ sta rkes_hi
rkesm2:          lda rkes_cnt \\ dcr a \\ sta rkes_cnt \\ jnz rkesm1
                lda rkes_hi
                ret

; rkes_v (3 байта) = rkes_v / 24
rkes_d24:        mvi b,24 \\ mvi c,0
rkesd1:          lxi h,rkes_v
                mov a,m \\ add a \\ mov m,a \\ inx h
                mov a,m \\ ral \\ mov m,a \\ inx h
                mov a,m \\ ral \\ mov m,a
                mov a,c \\ ral
                sui 24 \\ jc rkesd2
                mov c,a
                lxi h,rkes_v \\ inr m
                jmp rkesd3
rkesd2:          adi 24 \\ mov c,a
rkesd3:          dcr b \\ jnz rkesd1
                ret

; ----------------------------------------------------------------------------------- переменные

rkes_p:          dw 0                                    ; следующее событие мелодии (0 -- нет)
rkes_ev:         dw 0                                    ; начало событий
rkes_dl:         db 0                                    ; прибавка эффекта
rkes_dh:         db 0
rkes_left:       db 0                                    ; кадров осталось у ноты
rkes_cur:        db 0
rkes_cur2:       db 0
rkes_acc:        db 0
rkes_k:          dw 512
rkes_hi:         db 0
rkes_cnt:        db 0
rkes_v:          db 0, 0, 0
rkes_nt:         ds 96                                   ; до 32 нот: шаги (слово), доля
