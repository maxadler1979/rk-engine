; TEXT.INC -- RKE, модуль "текст": печать с курсора, числа, рамки и окна, меню, ввод строки.
; Нужен PLAT.INC. Версия 1 (2026-11-10). Описание: doc/02_TEXT.md.
;
; Курсор текста -- клетка окна текущего режима (rke_tx, rke_ty). rke_locate ставит его и запоминает x
; как левое поле: перевод строки (коды 10 и 13) идёт в начало следующего ряда, к полю. Что выходит
; за окно (x >= rke_w или y >= rke_h), не рисуется, но курсор движется. Прокрутки нет.
; После rke_screen курсор не сбрасывается -- сначала rke_locate (или rke_print, rke_win).
;
; Прямоугольник (rke_rect) -- одна общая запись для rke_fill, rke_box, rke_win; ширина и высота
; с рамкой, не меньше 2. Края окна не проверяются.
; Рамка -- знаки мозаики 2x2 шрифта ПЗУ (как у шелла): линия в полклетки по краю, вплотную к
; содержимому. В цвете это группы 0 и 1 палитры, пробелы внутри окна -- группа 2.

RKE_KBS          equ 8           ;# rke_key: стрелка влево
RKE_KDEL         equ $7F         ;# rke_key: ЗБ
RKE_KENTER       equ 13          ;# rke_key: ВК
RKE_KESC         equ 27          ;# rke_key: АР2

; ------------------------------------------------------------------------------------- курсор

;@ void rke_locate(uint8_t x, uint8_t y)
; Курсор в клетку (x, y) окна; x -- и левое поле для перевода строки.
rke_locate:      sta rket_lm
; A = x, L = y: курсор без смены поля
rket_go:         sta rke_tx
                mov a,l \\ sta rke_ty
                lda rke_tx
                call rke_at
                shld rket_p
                ret

;@ void rke_putc(uint8_t c)
; Знак c в клетку курсора, курсор -- вправо. 10 и 13 -- в начало следующего ряда (к полю).
; HL сохраняется, портит A, BC, DE.
rke_putc:        cpi 10 \\ jz rket_nl
                cpi 13 \\ jz rket_nl
                push h
                mov c,a
                lhld rket_p
                lda rke_h \\ mov b,a \\ lda rke_ty \\ cmp b \\ jnc rkpc1
                lda rke_w \\ mov b,a \\ lda rke_tx \\ cmp b \\ jnc rkpc1
                mov a,c \\ call rket_xl \\ mov m,a
rkpc1:           inx h \\ shld rket_p
                lxi h,rke_tx \\ inr m
                pop h
                ret
rket_nl:         push h
                lda rke_ty \\ inr a \\ mov l,a
                lda rket_lm
                call rket_go
                pop h
                ret

;@ void rke_tmap(const uint8_t *tab)
; Таблица знаков для печати: tab -- 96 байт, коды для знаков $20..$7F (пробел .. КОИ-7 «Ъ»). Дальше
; rke_putc (и всё, что печатает через неё: строки, числа, меню, ввод) и пробелы в rke_win кладут на
; экран tab[c - $20]; знаки ниже $20 и от $80 -- как есть. 0 -- без таблицы (шрифт ПЗУ).
; Нужна, когда у игры свой шрифт и буквы с цифрами стоят на других кодах.
rke_tmap:        shld rket_tm
                ret

; знак A -> код на экране через rke_tmap. Сохраняет HL, портит DE
rket_xl:         cpi $20 \\ rc
                cpi $80 \\ rnc
                push h
                sui $20 \\ mov e,a
                lhld rket_tm
                mov a,h \\ ora l \\ jz rkxl1
                mvi d,0 \\ dad d
                mov a,m
                pop h
                ret
rkxl1:           mov a,e \\ adi $20
                pop h
                ret

;@ void rke_puts(const char *s)
; Строка s (кончается 0) с курсора.
rke_puts:        mov a,m \\ ora a \\ rz
                call rke_putc
                inx h \\ jmp rke_puts

;@ void rke_print(uint8_t x, uint8_t y, const char *s)
; rke_locate(x, y) и rke_puts(s).
rke_print:       push d
                call rke_locate
                pop h
                jmp rke_puts

;@ void rke_center(uint8_t y, const char *s)
; Строка s (одна, без перевода строки) в ряд y, по середине окна.
rke_center:      push h \\ mov c,a
                mvi b,0
rkect1:          mov a,m \\ ora a \\ jz rkect2
                inx h \\ inr b \\ jmp rkect1
rkect2:          lda rke_w \\ sub b \\ jnc rkect3
                xra a
rkect3:          ora a \\ rar
                mov l,c
                call rke_locate
                pop h
                jmp rke_puts

;@ void rke_rep(uint8_t c, uint8_t n)
; Знак c n раз с курсора (линии, стирание куска ряда).
rke_rep:         inr l
rkerp1:          dcr l \\ rz
                push psw
                call rke_putc
                pop psw
                jmp rkerp1

; ------------------------------------------------------------------------------------- числа

;@ void rke_putu(uint16_t n)
; Число n (0..65535) десятичное, без ведущих нулей.
rke_putu:        xra a

;@ void rke_putn(uint16_t n, uint8_t w)
; Число n в поле из w знаков, прижато вправо, слева пробелы (цифр больше w -- печатаются все).
rke_putn:        mvi c,' '
rkepn:           mov b,a
                push b
                call rket_dec
                pop b
                mov a,b \\ sub e \\ jc rke_puts \\ jz rke_puts
                mov b,a
rkepn1:          push b \\ mov a,c \\ call rke_putc \\ pop b
                dcr b \\ jnz rkepn1
                jmp rke_puts

;@ void rke_putz(uint16_t n, uint8_t w)
; То же, слева нули: rke_putz(7, 3) -- "007" (счёт, время).
rke_putz:        mvi c,'0' \\ jmp rkepn

;@ void rke_puti(int16_t n, uint8_t w)
; Число со знаком (-32768..32767) в поле из w знаков, прижато вправо: rke_puti(-5, 4) -- "  -5".
rke_puti:        mov b,a
                mov a,h \\ ora a \\ mov a,b \\ jp rke_putn
                xra a \\ sub l \\ mov l,a
                mvi a,0 \\ sbb h \\ mov h,a                     ; HL = -n
                push b
                call rket_dec
                pop b
                inr e                                           ; с минусом
                mov a,b \\ sub e \\ jc rkpi2 \\ jz rkpi2
                mov b,a
rkpi1:           push b \\ mvi a,' ' \\ call rke_putc \\ pop b
                dcr b \\ jnz rkpi1
rkpi2:           mvi a,'-' \\ call rke_putc
                jmp rke_puts

;@ void rke_puth(uint8_t b)
; Байт b двумя шестнадцатеричными цифрами.
rke_puth:        push psw
                rrc \\ rrc \\ rrc \\ rrc \\ call rkeh1
                pop psw
rkeh1:           ani $0F \\ adi '0' \\ cpi '9' + 1 \\ jc rke_putc
                adi 7 \\ jmp rke_putc

; HL -> цифры в rket_nb (без ведущих нулей, 0 в конце): HL -- первая, E -- сколько
rket_dec:        lxi d,rket_nb + 5 \\ xra a \\ stax d \\ mov c,a
rkd1:            push d \\ call rket_d10 \\ pop d
                adi '0' \\ dcx d \\ stax d \\ inr c
                mov a,h \\ ora l \\ jnz rkd1
                xchg \\ mov e,c
                ret
; HL = HL / 10, A = остаток (портит B)
rket_d10:        mvi b,16 \\ xra a
rkd2:            dad h \\ ral
                cpi 10 \\ jc rkd3
                sui 10 \\ inr l
rkd3:            dcr b \\ jnz rkd2
                ret

; ------------------------------------------------------------------------------ прямоугольники

;@ void rke_rect(uint8_t x, uint8_t y, uint8_t w, uint8_t h)
; Прямоугольник для rke_fill, rke_box, rke_win: угол (x, y), ширина w, высота h (с рамкой).
rke_rect:        sta rket_rx
                mov a,l \\ sta rket_ry
                mov a,e \\ sta rket_rw
                mov a,c \\ sta rket_rh
                ret

;@ void rke_fill(uint8_t c)
; Залить прямоугольник знаком c (0 -- стереть, ' ' -- фон текста).
rke_fill:        sta rket_c
                call rket_org
                lda rket_rh \\ mov b,a \\ inr b
rkef1:           dcr b \\ rz
                push h
                lda rket_rw \\ mov c,a \\ inr c
                lda rket_c
                jmp rkef3
rkef2:           mov m,a \\ inx h
rkef3:           dcr c \\ jnz rkef2
                pop h \\ dad d
                jmp rkef1

;@ void rke_win(void)
; Окно: рамка, внутри пробелы, курсор (и поле) -- в первую клетку внутри.
rke_win:         mvi a,' ' \\ call rket_xl \\ call rkeb0
                lda rket_ry \\ inr a \\ mov l,a
                lda rket_rx \\ inr a
                jmp rke_locate

;@ void rke_box(void)
; Рамка по краю прямоугольника, внутри ничего не трогается.
rke_box:         xra a
rkeb0:           sta rket_c
                call rket_org
                lxi b,$0414 \\ mvi e,$10 \\ call rket_ln         ; верх
                lda rket_rh \\ sui 2 \\ jz rkeb2
rkeb1:           push psw
                lda rket_c \\ mov c,a \\ mvi b,$06 \\ mvi e,$11
                call rket_ln                                    ; бока
                pop psw \\ dcr a \\ jnz rkeb1
rkeb2:           lxi b,$0203 \\ mvi e,$01                       ; низ
; ряд прямоугольника: HL -- его начало, B -- левый знак, C -- середина (0 -- не трогать),
; E -- правый. Выход: HL -- ряд ниже, DE = rke_bpl
rket_ln:         push h
                mov m,b \\ inx h
                lda rket_rw \\ sui 2 \\ mov d,a \\ jz rkl3
rkl1:            mov a,c \\ ora a \\ jz rkl2
                mov m,c
rkl2:            inx h \\ dcr d \\ jnz rkl1
rkl3:            mov m,e
                pop h
                lda rke_bpl \\ mov e,a \\ mvi d,0 \\ dad d
                ret
; HL -- угол прямоугольника, DE = rke_bpl
rket_org:        lda rket_ry \\ mov l,a
                lda rket_rx \\ call rke_at
                lda rke_bpl \\ mov e,a \\ mvi d,0
                ret

; ----------------------------------------------------------------------------------- меню

;@ uint8_t rke_menu(const char *items, uint8_t n, uint8_t sel)
; Меню с курсора: n строк (n >= 1) из items -- подряд, каждая кончается 0. Строки -- с клетки
; правее курсора, в колонке курсора -- знак rke_mark у выбранной (сначала sel).
; Стрелки вверх/вниз, ВК или пробел -- выбрать (A = номер с 0), АР2 -- A = 255.
; Клавиши -- через rke_input раз в кадр: крючок кадра (звук) работает, держать клавишу -- не повтор.
rke_menu:        shld rkem_it \\ sta rkem_n
                mov a,e \\ sta rkem_s
                lda rke_tx \\ sta rkem_x
                lda rke_ty \\ sta rkem_y \\ mov l,a
                lda rkem_x \\ inr a \\ call rke_locate
                lhld rkem_it
                lda rkem_n
rkm1:            push psw
                call rke_puts \\ inx h
                mvi a,10 \\ call rke_putc
                pop psw \\ dcr a \\ jnz rkm1
                call rke_input                                  ; что держат сейчас -- не нажатие
rkm2:            call rkem_mk
rkm3:            mvi a,1 \\ call rke_wait
                call rke_input \\ mov b,a
                lxi h,rkem_s
                ani RKE_A | RKE_ENTER \\ jnz rkm6
                mov a,b \\ ani RKE_ESC \\ jnz rkm7
                mov a,b \\ ani RKE_UP \\ jz rkm4
                mov a,m \\ ora a \\ jz rkm3
                dcr m \\ jmp rkm2
rkm4:            mov a,b \\ ani RKE_DOWN \\ jz rkm3
                lda rkem_n \\ dcr a \\ cmp m \\ jz rkm3 \\ jc rkm3
                inr m \\ jmp rkm2
rkm6:            mov a,m \\ ret
rkm7:            mvi a,255 \\ ret
; знак выбора у строки rkem_s, у остальных -- пробел
rkem_mk:         mvi d,0
rkmm1:           lda rkem_y \\ add d \\ mov l,a
                mvi e,' '
                lda rkem_s \\ cmp d \\ jnz rkmm2
                lda rke_mark \\ mov e,a
rkmm2:           lda rkem_x \\ call rke_put                     ; rke_put сохраняет D
                inr d \\ lda rkem_n \\ cmp d \\ jnz rkmm1
                ret

; ------------------------------------------------------------------------------- ввод строки

;@ uint8_t rke_gets(char *buf, uint8_t max)
; Ввод строки с курсора (курсор -- знак _): не больше max знаков, buf -- на max + 1 байт.
; ЗБ или стрелка влево -- стереть, ВК -- готово: A = длина, buf кончается 0; АР2 -- A = 255, buf пуст.
; Клавиши -- через rke_key (Монитор $F803): с автоповтором, крючок кадра на это время стоит.
rke_gets:        shld rktg_b \\ sta rktg_mx
                xra a \\ sta rktg_n
rkg1:            mvi a,'_' \\ call rke_putc \\ call rket_bk
                call rket_key
                cpi RKE_KENTER \\ jz rkg8
                cpi RKE_KESC \\ jz rkg7
                cpi RKE_KBS \\ jz rkg5
                cpi RKE_KDEL \\ jz rkg5
                cpi ' ' \\ jc rkg1
                mov c,a
                lda rktg_mx \\ mov b,a
                lda rktg_n \\ cmp b \\ jnc rkg1
                mov e,a \\ mvi d,0 \\ lhld rktg_b \\ dad d \\ mov m,c
                inr a \\ sta rktg_n
                mov a,c \\ call rke_putc
                jmp rkg1
rkg5:            lda rktg_n \\ ora a \\ jz rkg1
                dcr a \\ sta rktg_n
                mvi a,' ' \\ call rke_putc \\ call rket_bk \\ call rket_bk
                jmp rkg1
rkg7:            xra a \\ sta rktg_n \\ mvi b,255 \\ jmp rkg9
rkg8:            lda rktg_n \\ mov b,a
rkg9:            push b
                mvi a,' ' \\ call rke_putc \\ call rket_bk
                lda rktg_n \\ mov e,a \\ mvi d,0 \\ lhld rktg_b \\ dad d \\ mvi m,0
                pop b \\ mov a,b
                ret
; клавиша для ввода: отпустить все, ждать нажатия -- код rke_inkey (кадры идут). Не $F803: у BIOS своё
; состояние клавиатуры, после опроса программой (rke_input) он отдавал ВК, которую уже отпустили.
; РУС/ЛАТ -- переключить раскладку BIOS ($7606) и ждать дальше.
rket_key:        call rke_poll \\ call rke_anykey \\ jnz rket_key
rktk1:           call rke_poll \\ call rke_inkey
                ora a \\ jz rktk1
                cpi $FE \\ rnz
                lda $7606 \\ cma \\ sta $7606
rktk2:           call rke_poll \\ lda $8002 \\ ani $80 \\ jz rktk2
                jmp rket_key
; курсор на клетку влево (портит HL)
rket_bk:         lhld rket_p \\ dcx h \\ shld rket_p
                lxi h,rke_tx \\ dcr m
                ret

; ----------------------------------------------------------------------------------- переменные

;@ extern uint8_t rke_tx;
rke_tx:          db 0                                    ; курсор: только читать, ставить -- rke_locate
;@ extern uint8_t rke_ty;
rke_ty:          db 0
;@ extern uint8_t rke_mark;
rke_mark:        db '>'                                  ; знак выбора в rke_menu
rket_lm:         db 0
rket_tm:         dw 0                                    ; rke_tmap: таблица знаков, 0 -- нет
rket_p:          dw $76D0 + 3 * 78 + 8
rket_rx:         db 0
rket_ry:         db 0
rket_rw:         db 2
rket_rh:         db 2
rket_c:          db 0
rket_nb:         db 0, 0, 0, 0, 0, 0
rkem_it:         dw 0
rkem_n:          db 0
rkem_s:          db 0
rkem_x:          db 0
rkem_y:          db 0
rktg_b:          dw 0
rktg_mx:         db 0
rktg_n:          db 0
