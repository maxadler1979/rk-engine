; PLAT.INC -- RKE, модуль "платформа": экран, кадры, клавиатура. Радио-86РК и РК+PeaceDOS.
; Версия 1 (2026-11-08). Описание: doc/01_PLATFORM.md.
;
; Подключение (ассемблер РК или ПК):   .include /RKE/PLAT.INC     -- в конце программы
; Си x80cc: rke.h + plat.asm (tools/rke.mjs делает их из этого файла); Small C на РК: SCPLAT.INC.
;
; Соглашение (одно на всю библиотеку, как у x80cc): аргументы слева направо; слово -- в HL, потом
; DE, потом BC; байт -- в A, потом в младший регистр свободной пары (L, E, C). Результат: байт -- в A,
; слово -- в HL. Процедура вправе портить любые регистры, если в карточке не сказано иначе.
; Строка ";@ ..." -- прототип для Си, ";#" в конце EQU -- константа для Си. Не удалять: по ним
; собираются rke.h и переходники Small C.
;
; Железо: ВГ75 $C000/$C001, ВТ57 $E000-$E008, клавиатура ВВ55 $8000-$8002.

RKEP_VG          equ $C000
RKEP_DMA         equ $E000
RKEP_KBD         equ $8000

RKE_TXT          equ 0           ;# режим: штатный экран 78x30 ($76D0), окно 64x25
RKE_G64          equ 1           ;# режим: игровой 64x32 ($76E8, ряд 73), мозаика 2x2 = 128x64 точек
RKE_C30          equ 2           ;# режим: развёртка ОС (ряд 78) знаками по 8 строк, 30 рядов ($76D0), окно 64x28
RKE_NMODES       equ 3
RKEP_CTOP        equ 4           ; RKE_C30: пустых рядов над окном (по байту $F1), 1..7
RKE_PSIZE        equ 2340        ;# байт на страницу экрана (rke_page, rke_view) -- хватит любому режиму

RKE_LEFT         equ 1           ;# стрелка влево
RKE_UP           equ 2           ;# стрелка вверх
RKE_RIGHT        equ 4           ;# стрелка вправо
RKE_DOWN         equ 8           ;# стрелка вниз
RKE_A            equ 16          ;# пробел (кнопка A)
RKE_ENTER        equ 32          ;# ВК
RKE_ESC          equ 64          ;# АР2
RKE_B            equ 128         ;# Z (кнопка B)

RKE_F1           equ 1           ;# Ф1 (rke_fkeys)
RKE_F2           equ 2           ;# Ф2
RKE_F3           equ 4           ;# Ф3
RKE_F4           equ 8           ;# Ф4
RKE_F5           equ 16          ;# Ф5

RKE_SS           equ $20         ;# СС (rke_mods)
RKE_US           equ $40         ;# УС
RKE_RUS          equ $80         ;# РУС/ЛАТ

; ---------------------------------------------------------------------------------------- экран

;@ void rke_screen(uint8_t mode)
; Включить режим экрана (RKE_TXT, RKE_G64) и стереть его. Заполняет rke_vram, rke_bpl, rke_w, rke_h.
rke_screen:      cpi RKE_NMODES \\ rnc
                sta rke_mode
                call rkep_mrec
                lxi d,rke_vram
                mvi c,9
rkes1:           mov a,m \\ stax d \\ inx h \\ inx d \\ dcr c \\ jnz rkes1
                lhld rke_buf \\ shld rke_shown                ; показывать и рисовать -- основной экран
                call rke_cls
                jmp rke_video

;@ void rke_page(uint8_t *buf)
; Рисовать (rke_put, rke_cls, TEXT, rke_gshow) в страницу buf: rke_size байт ОЗУ (не больше RKE_PSIZE),
; та же раскладка, что у экрана режима. 0 -- в основной экран. Показ не меняется (rke_view).
rke_page:        mov a,h \\ ora l \\ jnz rkepg1
                call rkep_main
rkepg1:          shld rke_buf
                push h
                call rkep_mrec                           ; окно = страница + (окно - начало) режима
                mov e,m \\ inx h \\ mov d,m \\ inx h
                mov a,m \\ inx h \\ mov h,m \\ mov l,a
                mov a,e \\ sub l \\ mov e,a \\ mov a,d \\ sbb h \\ mov d,a
                pop h \\ dad d \\ shld rke_vram
                ret

;@ void rke_view(uint8_t *buf)
; Показывать страницу buf (0 -- основной экран) с ближайшего конца кадра: ждёт его (кадр считается,
; как в rke_poll) и переставляет ПДП. Картинка меняется целиком, без полос. Рисовать -- rke_page.
rke_view:        mov a,h \\ ora l \\ jnz rkev1
                call rkep_main
rkev1:           shld rke_shown
                call rke_poll                            ; старый флаг конца кадра -- сбросить
rkev2:           call rke_poll \\ ora a \\ jz rkev2       ; свежий конец кадра
                jmp rkep_dv

;@ void rke_cls(void)
; Стереть весь экран текущего режима (кодом 0), включая поля за краем.
rke_cls:         lhld rke_size
                mov a,h \\ ora a \\ rar \\ mov b,a
                mov a,l \\ rar \\ mov c,a               ; BC = слов
                xchg
                lhld rke_buf \\ dad d \\ xchg            ; DE = конец экрана
                lxi h,0 \\ dad sp \\ shld rkep_sp
                xchg \\ sphl
                lxi d,0
rkec1:           push d \\ dcx b \\ mov a,b \\ ora c \\ jnz rkec1
                lhld rkep_sp \\ sphl
                lda rke_mode \\ cpi RKE_C30 \\ rnz             ; RKE_C30: пустые ряды сверху -- $F1,
                lhld rke_buf \\ mvi b,RKEP_CTOP                ; после окна -- $F3
rkec2:           mvi m,$F1 \\ inx h \\ dcr b \\ jnz rkec2
                lxi d,28 * 78 \\ dad d
                mvi m,$F3
                ret

;@ void rke_video(void)
; Заново настроить ВГ75 и ПДП на текущий режим, экран не трогая (после чужой настройки экрана).
; Порядок проверен на живом РК: конец кадра, стоп ПДП, ВГ75, ещё конец кадра, ПДП.
rke_video:       call rkep_mrec
                lxi d,9 \\ dad d
                push h
                call rkep_ir
                mvi a,$80 \\ sta RKEP_DMA+8
                pop h
                lxi d,RKEP_VG+1
                xra a \\ stax d                         ; сброс ВГ75 и 4 параметра
                mov a,m \\ sta RKEP_VG \\ inx h
                mov a,m \\ sta RKEP_VG \\ inx h
                mov a,m \\ sta RKEP_VG \\ inx h
                mov a,m \\ sta RKEP_VG \\ inx h
                mov a,m \\ stax d                       ; старт
                mvi a,$80 \\ stax d                     ; курсор -- за экран
                mvi a,$7F \\ sta RKEP_VG \\ sta RKEP_VG
                call rkep_ir
rkep_dv:         mvi a,$80 \\ sta RKEP_DMA+8              ; ПДП: стоп, начало rke_shown, rke_size байт, пуск
                lhld rke_shown
                mov a,l \\ sta RKEP_DMA+4 \\ mov a,h \\ sta RKEP_DMA+4
                lhld rke_size \\ dcx h
                mov a,l \\ sta RKEP_DMA+5 \\ mov a,h \\ ori $40 \\ sta RKEP_DMA+5
                mvi a,$A4 \\ sta RKEP_DMA+8
                ret

;@ uint8_t *rke_at(uint8_t x, uint8_t y)
; Адрес клетки (x, y) окна текущего режима. Портит A, BC, DE.
rke_at:          mov c,a
                mov b,l
                lhld rke_vram
                lda rke_bpl \\ mov e,a \\ mvi d,0
                inr b
rkea1:           dcr b \\ jz rkea2
                dad d \\ jmp rkea1
rkea2:           mov e,c \\ dad d
                ret

;@ void rke_put(uint8_t x, uint8_t y, uint8_t c)
; Знак c в клетку (x, y). Портит A, BC, HL.
rke_put:         push d
                call rke_at
                pop d
                mov m,e
                ret

;@ void rke_done(void)
; Перед выходом из программы: штатный экран 78x30, стёртый.
rke_done:        mvi a,RKE_TXT
                jmp rke_screen

; ---------------------------------------------------------------------------------------- кадры

;@ uint8_t rke_poll(void)
; Опрос конца кадра ВГ75 (50 Гц): был -- rke_frames + 1, вызов крючка (rke_set_hook), A = 1; нет -- A = 0.
; Флаг ВГ75 сбрасывается чтением и помнит только один кадр: звать часто (в циклах ожидания и рисования).
; Портит только A и флаги.
rke_poll:        lda RKEP_VG+1 \\ ani $20 \\ rz
                push h
                lhld rke_frames \\ inx h \\ shld rke_frames
                lxi h,rkep_fcnt \\ inr m \\ jnz rkep1 \\ dcr m
rkep1:           push b \\ push d
                call rkep_hook
                pop d \\ pop b \\ pop h
                mvi a,1
                ret
rkep_hook:       jmp rkep_ret                             ; адрес меняет rke_set_hook
rkep_ret:        ret

;@ void rke_set_hook(void (*fn)(void))
; Крючок кадра: fn зовётся из rke_poll раз в кадр (звук, счёт времени). 0 -- снять.
; fn вправе портить любые регистры, но не должна звать rke_poll.
rke_set_hook:    mov a,h \\ ora l \\ jnz rkesh1
                lxi h,rkep_ret
rkesh1:          shld rkep_hook+1
                ret

;@ void rke_wait(uint8_t n)
; Ждать n кадров (по 20 мс; первый может быть неполным).
rke_wait:        ora a \\ rz
                mov c,a
rkew1:           call rke_poll \\ ora a \\ jz rkew1
                dcr c \\ jnz rkew1
                ret

;@ void rke_tick(uint8_t n)
; Темп игры: ждать, пока с прошлого rke_tick пройдёт n кадров. Опоздали -- догоняем не больше кадра.
rke_tick:        mov c,a
rket1:           lda rkep_fcnt \\ cmp c \\ jnc rket2
                call rke_poll \\ jmp rket1
rket2:           sub c \\ cpi 2 \\ jc rket3
                mvi a,1
rket3:           sta rkep_fcnt
                ret

; ------------------------------------------------------------------------------------ клавиатура

;@ uint8_t rke_joy(void)
; Игровые клавиши сейчас: биты RKE_LEFT RKE_UP RKE_RIGHT RKE_DOWN RKE_A RKE_ENTER RKE_ESC RKE_B.
rke_joy:         lxi h,RKEP_KBD+1
                mvi a,$FD \\ sta RKEP_KBD \\ mov a,m \\ cma \\ mov b,a   ; ТАБ ПС ВК ЗБ <- ^ -> v
                mvi a,$FE \\ sta RKEP_KBD \\ mov a,m \\ cma \\ mov c,a   ; \ СТР АР2 Ф1..Ф5
                mvi a,$7F \\ sta RKEP_KBD \\ mov a,m \\ cma \\ mov d,a   ; X Y Z [ \ ] ^ пробел
                mvi a,$FF \\ sta RKEP_KBD
                mov a,b \\ rrc \\ rrc \\ rrc \\ rrc \\ ani $0F \\ mov e,a
                mov a,d \\ ani $80 \\ jz rkej1
                mov a,e \\ ori RKE_A \\ mov e,a
rkej1:           mov a,b \\ ani $04 \\ jz rkej2
                mov a,e \\ ori RKE_ENTER \\ mov e,a
rkej2:           mov a,c \\ ani $04 \\ jz rkej3
                mov a,e \\ ori RKE_ESC \\ mov e,a
rkej3:           mov a,d \\ ani $04 \\ jz rkej4
                mov a,e \\ ori RKE_B \\ mov e,a
rkej4:           mov a,e
                ret

;@ uint8_t rke_input(void)
; Раз в тик: rke_held -- что держат, rke_hit -- что нажали с прошлого вызова (оно же в A).
rke_input:       call rke_joy
                mov b,a
                lda rke_held \\ cma \\ ana b \\ mov c,a
                mov a,b \\ sta rke_held
                mov a,c \\ sta rke_hit
                ret

;@ uint8_t rke_row(uint8_t col)
; Сырой столбец матрицы клавиатуры 0..7: бит = 1 -- клавиша нажата (таблица в doc/01_PLATFORM.md).
rke_row:         mov c,a \\ inr c
                mvi a,$7F
rker1:           rlc \\ dcr c \\ jnz rker1
                sta RKEP_KBD
                lda RKEP_KBD+1 \\ cma
                push psw
                mvi a,$FF \\ sta RKEP_KBD
                pop psw
                ret

;@ uint8_t rke_mods(void)
; Клавиши-модификаторы: биты RKE_SS, RKE_US, RKE_RUS (1 -- нажата).
rke_mods:        lda RKEP_KBD+2 \\ cma \\ ani $E0
                ret

;@ uint8_t rke_key(void)
; Ждать клавишу, её код (как у Монитора: ВК 13, АР2 27, стрелки 8 24 25 26). Через Монитор $F803.
rke_key:         jmp $F803

;@ uint8_t rke_inkey(void)
; Код клавиши, если нажата, иначе 0. Через Монитор $F81B.
rke_inkey:       call $F81B
                cpi $FF \\ rnz
                xra a
                ret

;@ uint8_t rke_fkeys(void)
; Ф1..Ф5 сейчас: биты RKE_F1 .. RKE_F5 (1 -- нажата).
rke_fkeys:       xra a \\ call rke_row
                rrc \\ rrc \\ rrc \\ ani $1F
                ret

;@ uint8_t rke_anykey(void)
; Нажата ли сейчас хоть одна клавиша матрицы (СС, УС, РУС/ЛАТ не в счёт): A = 0 -- нет.
rke_anykey:      xra a \\ sta RKEP_KBD                  ; все столбцы разом
                lda RKEP_KBD+1 \\ cma \\ mov b,a
                mvi a,$FF \\ sta RKEP_KBD
                mov a,b \\ ora a
                ret

;@ void rke_waitkey(void)
; «Нажми любую клавишу»: дождаться, пока отпустят, нажмут и снова отпустят. Кадры идут (rke_poll):
; крючок (звук) работает, rke_frames считается.
rke_waitkey:     call rkep_kup
rkwk1:           call rke_poll \\ call rke_anykey \\ jz rkwk1
rkep_kup:        call rke_poll \\ call rke_anykey \\ jnz rkep_kup
                ret

;@ uint8_t rke_os(void)
; 1 -- ПЗУ PeaceDOS (по $F86C стоит JMP $E000), 0 -- Монитор. Выход из программы: PeaceDOS -- RET
; со стеком, с которым её позвали; Монитор -- JMP $F86C.
rke_os:          lxi h,$F86C
                mov a,m \\ cpi $C3 \\ jnz rkeo0
                inx h \\ mov a,m \\ ora a \\ jnz rkeo0
                inx h \\ mov a,m \\ cpi $E0 \\ jnz rkeo0
                mvi a,1 \\ ret
rkeo0:           xra a \\ ret

; ---------------------------------------------------------------------------------- внутреннее

; HL = запись режима rke_mode
rkep_mrec:       lxi h,rkep_modes \\ lxi d,14
                lda rke_mode \\ inr a
rkem1:           dcr a \\ rz
                dad d \\ jmp rkem1

; HL = начало основного экрана режима
rkep_main:       call rkep_mrec \\ inx h \\ inx h
                mov a,m \\ inx h \\ mov h,m \\ mov l,a
                ret

; ждать свежий конец кадра (старый флаг -- сбросить)
rkep_ir:         lda RKEP_VG+1
rkeir1:          lda RKEP_VG+1 \\ ani $20 \\ jz rkeir1
                ret

; Режимы: окно (клетка 0,0), начало ПДП, байт (чётно), байт на ряд, ширина и высота окна,
;         4 параметра ВГ75, команда старта
rkep_modes:      dw $76D0 + 3 * 78 + 8, $76D0, 78 * 30   ; RKE_TXT -- как у ОС и Монитора
                db 78, 64, 25, $4D, $1D, $99, $C3, $25
                dw $76E0 + 8, $76E0, 73 * 32            ; RKE_G64: ряд 73 знака: 8 -- бордюр слева (как окно
                db 73, 64, 32, $48, $DF, $77, $56, $27  ; RKE_TXT), 64, 1 справа (последний гаснет); ход 14
                dw $76D0 + RKEP_CTOP + 8, $76D0, 2200   ; RKE_C30: по строке -- как ОС (ряд 78, ход 8), окно
                db 78, 64, 28, $4D, $E2, $77, $53, $25  ; с 8-го знака; 35 рядов по 8 строк + ход 4 ряда = 312
                                                        ; строк, как у ОС. В ОЗУ: RKEP_CTOP байт $F1 (пустые
                                                        ; ряды сверху, по байту), 28 рядов по 78, $F3 (конец
                                                        ; экрана, стоп ПДП). $F1 и $F3 ставит rke_cls

; ----------------------------------------------------------------------------------- переменные

;@ extern uint8_t rke_mode;
rke_mode:        db 0
;@ extern uint8_t *rke_vram;
rke_vram:        dw $76D0 + 3 * 78 + 8                   ; клетка (0, 0) окна
;@ extern uint8_t *rke_buf;
rke_buf:         dw $76D0                                ; начало экрана, куда рисуем (rke_page)
rke_size:        dw 78 * 30
;@ extern uint8_t rke_bpl;
rke_bpl:         db 78                                   ; байт на ряд экрана
;@ extern uint8_t rke_w;
rke_w:           db 64
;@ extern uint8_t rke_h;
rke_h:           db 25                                   ; (rke_vram..rke_h -- подряд: их пишет rke_screen)
;@ extern uint8_t *rke_shown;
rke_shown:       dw $76D0                                ; начало экрана, который показан (rke_view)
;@ extern volatile uint16_t rke_frames;
rke_frames:      dw 0                                    ; кадров с запуска (rke_poll)
;@ extern uint8_t rke_held;
rke_held:        db 0
;@ extern uint8_t rke_hit;
rke_hit:         db 0
rkep_fcnt:       db 0
rkep_sp:         dw 0
