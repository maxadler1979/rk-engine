; GFX.INC -- RKE, модуль "графика": мозаика 2x2 (128x64 точек) в буфере клеток, спрайты, вывод на экран.
; Нужен PLAT.INC. Версия 1 (2026-11-11). Описание: doc/04_GFX.md.
;
; Рисуем не в экран, а в буфер 64x32 клеток. Память даёт программа: RKE_GSIZE байт -- в ней таблица
; (256 байт с начала страницы) и клетки (2048). Клетка буфера:
; биты 0-3 -- узор 2x2 (1 -- левая верхняя точка, 2 -- правая верхняя, 4 -- левая нижняя, 8 -- правая
; нижняя), биты 4-6 -- группа палитры (цвет на РК+PeaceDOS). rke_gshow переносит на экран только
; изменённые ряды -- готовыми знаками, поэтому картинка не мерцает. Только режим RKE_G64.
; Клетка -> знак: шрифт ПЗУ (мозаика -- коды $00-$07 и $10-$17, группа не видна) -- по таблице;
; свой шрифт (rke_gfont) -- код знака = клетка, простая копия.
;
; Спрайт (как в Dazzle Dash): ширина и высота в клетках (ширина до 31), потом клетки по рядам,
; байт = маска << 4 | узор. Маска -- какие точки спрайт закрывает, узор -- какие из них горят.
; Координаты спрайта -- точки со знаком: спрайт может заходить за край. Сдвиг на точку -- на лету.
; Действие (rke_gop): RKE_SET -- рисовать (закрытые маской точки -- из узора; клетка берёт цвет),
; RKE_CLR -- стереть точки маски, RKE_XOR -- перевернуть точки узора (дважды -- как было).

RKE_SET          equ 0           ;# rke_gop: рисовать
RKE_CLR          equ 1           ;# rke_gop: стирать
RKE_XOR          equ 2           ;# rke_gop: переворачивать
RKE_ROMFONT      equ 0           ;# rke_ginit: мозаика шрифта ПЗУ (простой РК)
RKE_OWNFONT      equ 1           ;# rke_ginit: свой шрифт, код знака = клетка (rke_gfont + rke_font)
RKE_GSIZE        equ 2560        ;# память для rke_ginit: таблица (с начала страницы) + 2048 клеток

; -------------------------------------------------------------------------------- настройка

;@ void rke_ginit(uint8_t *buf, uint8_t font)
; Память buf (RKE_GSIZE байт, адрес любой) и шрифт (RKE_ROMFONT, RKE_OWNFONT). Таблица -- с первой
; страницы в buf, клетки -- за ней (rke_gbuf). Буфер стирается, цвет 0, действие RKE_SET.
rke_ginit:       sta rkeg_fnt
                lxi d,255 \\ dad d \\ mvi l,0          ; таблица: страница в buf
                mov a,h \\ sta rkeg_tab
rkgi1:           mov a,l \\ ani $0F \\ mov c,a           ; узор -> код $00-$07, $10-$17
                ani $03 \\ mov d,a
                mov a,c \\ ani $04 \\ jz rkgi3
                mov a,d \\ ori $10 \\ mov d,a
rkgi3:           mov a,c \\ ani $08 \\ jz rkgi4
                mov a,d \\ ori $04 \\ mov d,a
rkgi4:           mov m,d
                inr l \\ jnz rkgi1
                inr h \\ shld rke_gbuf                   ; клетки -- за таблицей
                xra a \\ sta rkeg_col
                call rke_gop
                jmp rke_gcls

;@ void rke_gcolor(uint8_t g)
; Цвет -- группа палитры 0..7 для того, что рисуется дальше (клетка целиком берёт цвет).
rke_gcolor:      ani 7
                rlc \\ rlc \\ rlc \\ rlc
                sta rkeg_col
                ret

;@ void rke_gop(uint8_t op)
; Действие для точек, линий, прямоугольников и спрайтов: RKE_SET, RKE_CLR, RKE_XOR.
rke_gop:         sta rkeg_opn
                lxi h,rkeg_set \\ lxi d,rkeg_qs
                ora a \\ jz rkgo1
                lxi h,rkeg_clr \\ lxi d,rkeg_qc
                dcr a \\ jz rkgo1
                lxi h,rkeg_xor \\ lxi d,rkeg_qx
rkgo1:           shld rkeg_do+1
                xchg \\ shld rkeg_pd+1
                ret

; ------------------------------------------------------------------------------ буфер и вывод

;@ void rke_gcls(void)
; Стереть буфер (все клетки 0). На экран -- при rke_gshow.
rke_gcls:        lhld rke_gbuf
                lxi d,2048 \\ dad d                     ; конец клеток
                xchg
                lxi h,0 \\ dad sp \\ shld rkeg_sp
                xchg \\ sphl
                lxi d,0
                mvi b,128
rkgc1:           push d \\ push d \\ push d \\ push d \\ push d \\ push d \\ push d \\ push d
                dcr b \\ jnz rkgc1
                lhld rkeg_sp \\ sphl

;@ void rke_gall(void)
; Отметить весь буфер изменённым: следующий rke_gshow выведет все ряды.
rke_gall:        lxi h,rkeg_dirty
                mvi b,32
rkga1:           mvi m,1 \\ inx h
                dcr b \\ jnz rkga1
                ret

;@ void rke_gshow(void)
; Изменённые ряды клеток -> экран (знаками). Ряд -- около 2500 тактов; между рядами -- rke_poll.
; Ничего не менялось -- около 1500 тактов.
rke_gshow:       lxi h,0 \\ dad sp \\ shld rkeg_sp
                lxi h,rkeg_dirty \\ mvi c,0
rkgs1:           mov a,m \\ ora a \\ jnz rkgs3                ; поиск изменённого ряда
                inx h \\ inr c
                mov a,c \\ cpi 32 \\ jnz rkgs1
                ret
rkgs3:           mvi m,0
                inx h \\ shld rkeg_dp                    ; откуда искать дальше
                mov a,c \\ sta rkeg_cy
                mov l,c \\ mvi h,0                       ; буфер: ряд * 64
                dad h \\ dad h \\ dad h \\ dad h \\ dad h \\ dad h
                xchg \\ lhld rke_gbuf \\ dad d \\ shld rkeg_src
                lda rke_bpl \\ mov e,a \\ mvi d,0         ; экран: ряд * rke_bpl
                lxi h,0
                mov a,c \\ rlc \\ rlc \\ rlc               ; 5 бит ряда -- в старшие
                dad h \\ add a \\ jnc rkgs7
                dad d
rkgs7:           dad h \\ add a \\ jnc rkgs8
                dad d
rkgs8:           dad h \\ add a \\ jnc rkgs9
                dad d
rkgs9:           dad h \\ add a \\ jnc rkgsa
                dad d
rkgsa:           dad h \\ add a \\ jnc rkgsb
                dad d
rkgsb:           xchg \\ lhld rke_vram \\ dad d \\ shld rkeg_dst
                mvi a,4 \\ sta rkeg_n                    ; 4 раза по 16 клеток
                lda rkeg_fnt \\ ora a \\ jnz rkgs4
                lhld rkeg_dst \\ mov b,h \\ mov c,l
                lhld rkeg_src \\ sphl
                lda rkeg_tab \\ mov h,a                 ; шрифт ПЗУ: знак = таблица[клетка]
rkgs2:           pop d \\ mov l,e \\ mov a,m \\ stax b \\ inx b
                mov l,d \\ mov a,m \\ stax b \\ inx b
                pop d \\ mov l,e \\ mov a,m \\ stax b \\ inx b
                mov l,d \\ mov a,m \\ stax b \\ inx b
                pop d \\ mov l,e \\ mov a,m \\ stax b \\ inx b
                mov l,d \\ mov a,m \\ stax b \\ inx b
                pop d \\ mov l,e \\ mov a,m \\ stax b \\ inx b
                mov l,d \\ mov a,m \\ stax b \\ inx b
                pop d \\ mov l,e \\ mov a,m \\ stax b \\ inx b
                mov l,d \\ mov a,m \\ stax b \\ inx b
                pop d \\ mov l,e \\ mov a,m \\ stax b \\ inx b
                mov l,d \\ mov a,m \\ stax b \\ inx b
                pop d \\ mov l,e \\ mov a,m \\ stax b \\ inx b
                mov l,d \\ mov a,m \\ stax b \\ inx b
                pop d \\ mov l,e \\ mov a,m \\ stax b \\ inx b
                mov l,d \\ mov a,m \\ stax b \\ inx b
                lda rkeg_n \\ dcr a \\ sta rkeg_n \\ jnz rkgs2
                jmp rkgs6
rkgs4:           lhld rkeg_src \\ sphl                   ; свой шрифт: знак = клетка, копия
                lhld rkeg_dst
rkgs5:           pop d \\ mov m,e \\ inx h \\ mov m,d \\ inx h \\ pop d \\ mov m,e \\ inx h \\ mov m,d \\ inx h
                pop d \\ mov m,e \\ inx h \\ mov m,d \\ inx h \\ pop d \\ mov m,e \\ inx h \\ mov m,d \\ inx h
                pop d \\ mov m,e \\ inx h \\ mov m,d \\ inx h \\ pop d \\ mov m,e \\ inx h \\ mov m,d \\ inx h
                pop d \\ mov m,e \\ inx h \\ mov m,d \\ inx h \\ pop d \\ mov m,e \\ inx h \\ mov m,d \\ inx h
                lda rkeg_n \\ dcr a \\ sta rkeg_n \\ jnz rkgs5
rkgs6:           lhld rkeg_sp \\ sphl
                call rke_poll
                lda rkeg_cy \\ inr a \\ mov c,a
                cpi 32 \\ rz
                lhld rkeg_dp
                jmp rkgs1

;@ void rke_gfont(uint8_t *font, uint8_t groups)
; Узоры мозаики в первые groups групп шрифта (1024 байта, формат rke_font): код g*16+p -- узор p.
; Остальные группы не трогаются (там может быть текст). Потом rke_font(font), rke_ginit(buf, RKE_OWNFONT).
rke_gfont:       ora a \\ rz
                rlc \\ rlc \\ rlc \\ rlc
                mov c,a
                mvi b,0
rkgn1:           mov a,b \\ call rkeg_fv
                mov m,a \\ inx h \\ mov m,a \\ inx h \\ mov m,a \\ inx h \\ mov m,a \\ inx h
                mov a,b \\ rrc \\ rrc \\ call rkeg_fv
                mov m,a \\ inx h \\ mov m,a \\ inx h \\ mov m,a \\ inx h \\ mov m,a \\ inx h
                inr b
                dcr c \\ jnz rkgn1
                ret
; A: бит 0 -- левая точка, бит 1 -- правая -> строка шрифта (0 -- горит). Портит D, E.
rkeg_fv:         mov d,a \\ mvi e,$3F
                ani 1 \\ jz rkgv1
                mvi e,$07
rkgv1:           mov a,d \\ ani 2 \\ mov a,e \\ rz
                ani $38
                ret

; ------------------------------------------------------------------------------- точки и линии

;@ void rke_gpoint(uint8_t x, uint8_t y)
; Точка (x 0..127, y 0..63; за краем -- ничего) по действию rke_gop.
rke_gpoint:      cpi 128 \\ rnc
                mov b,a
                mov a,l \\ cpi 64 \\ rnc
                mov a,b
                call rkeg_pt
                jmp rkeg_pd

;@ uint8_t rke_gget(uint8_t x, uint8_t y)
; 1 -- точка горит, 0 -- нет или за краем.
rke_gget:        cpi 128 \\ jnc rkgg1
                mov b,a
                mov a,l \\ cpi 64 \\ jnc rkgg1
                mov a,b
                call rkeg_pt
                mov a,m \\ ana c \\ rz
                mvi a,1 \\ ret
rkgg1:           xra a \\ ret

;@ void rke_gline(uint8_t x0, uint8_t y0, uint8_t x1, uint8_t y1)
; Линия (Брезенхем), концы включительно. Координаты -- байты; что за краем -- не рисуется.
; Шаг -- по адресу клетки и биту точки (без пересчёта точки). Около 250 тактов на точку.
rke_gline:       sta rkeg_x \\ mov a,l \\ sta rkeg_y
                mov a,e \\ lxi h,rkeg_x \\ call rkeg_d \\ shld rkeg_sx    ; шаг и длина по x
                mov a,c \\ lxi h,rkeg_y \\ call rkeg_d \\ shld rkeg_sy    ; по y
                lda rkeg_y \\ mov b,a \\ cmp c \\ jc rkgl1                ; ряды min(y)..max(y) -- изменены
                mov a,c \\ mov c,b \\ mov b,a
rkgl1:           mov a,b \\ cpi 64 \\ jnc rkgl8
                mov a,c \\ cpi 64 \\ jc rkgl2
                mvi c,63
rkgl2:           mov a,b \\ ora a \\ rar \\ mov e,a \\ mvi d,0
                mov a,c \\ ora a \\ rar \\ sub e \\ inr a \\ mov b,a
                lxi h,rkeg_dirty \\ dad d
rkgl9:           mvi m,1 \\ inx h \\ dcr b \\ jnz rkgl9
rkgl8:           lxi h,rkeg_stx \\ lxi d,rkeg_sty                         ; главная ось -- длиннее
                lda rkeg_lx \\ mov b,a \\ lda rkeg_ly \\ mov c,a
                cmp b \\ jc rkgla
                xchg \\ mov a,b \\ mov b,c \\ mov c,a
rkgla:           shld rkgl_m+1 \\ xchg \\ shld rkgl_n+1
                mov a,b \\ sta rkeg_mj \\ mov a,c \\ sta rkeg_mn          ; длины: главная, другая
                mov a,b \\ inr a \\ sta rkeg_n                            ; точек: длина + 1 (256 -- это 0)
                mov a,b \\ ora a \\ rar \\ sta rkeg_ac
                lda rkeg_y \\ mov l,a \\ lda rkeg_x \\ call rkeg_pa       ; HL -- клетка, C -- бит
rkgl3:           lda rkeg_x \\ cpi 128 \\ jnc rkgl4
                lda rkeg_y \\ cpi 64 \\ jnc rkgl4
                call rkeg_pd
rkgl4:           lda rkeg_n \\ dcr a \\ sta rkeg_n \\ rz
rkgl_m:          call rkeg_stx                                           ; шаг по главной (меняет rke_gline)
                lda rkeg_mn \\ mov b,a \\ lda rkeg_ac \\ sub b \\ jnc rkgl5
                mov b,a \\ lda rkeg_mj \\ add b \\ sta rkeg_ac
rkgl_n:          call rkeg_sty                                           ; по другой
                jmp rkgl3
rkgl5:           sta rkeg_ac
                jmp rkgl3
; шаг линии по x / по y: координата, бит точки в клетке (C) и адрес клетки (HL). Портят A, B, D, E.
rkeg_stx:        lda rkeg_sx \\ mov b,a \\ lda rkeg_x \\ add b \\ sta rkeg_x \\ mov d,a
                mov a,b \\ rlc \\ ani 1 \\ add d \\ jz rkgx2                 ; через 255/0 -- адрес заново
                mov a,c \\ ani 5 \\ add a \\ mov e,a \\ mov a,c \\ ani 10 \\ rrc \\ ora e \\ mov c,a
                mov a,b \\ ora a \\ jm rkgx1
                mov a,d \\ ani 1 \\ rnz \\ inx h \\ ret                     ; вправо -- на чётную: следующая клетка
rkgx1:           mov a,d \\ ani 1 \\ rz \\ dcx h \\ ret
rkgx2:           lda rkeg_y \\ mov l,a \\ mov a,d \\ jmp rkeg_pa
rkeg_sty:        lda rkeg_sy \\ mov b,a \\ lda rkeg_y \\ add b \\ sta rkeg_y \\ mov d,a
                mov a,b \\ rlc \\ ani 1 \\ add d \\ jz rkgy2
                mov a,c \\ ani 3 \\ add a \\ add a \\ mov e,a \\ mov a,c \\ ani 12 \\ rrc \\ rrc \\ ora e \\ mov c,a
                mov a,b \\ ora a \\ jm rkgy1
                mov a,d \\ ani 1 \\ rnz \\ lxi d,64 \\ dad d \\ ret
rkgy1:           mov a,d \\ ani 1 \\ rz \\ lxi d,$FFC0 \\ dad d \\ ret
rkgy2:           mov l,d \\ lda rkeg_x \\ jmp rkeg_pa
; A = конец, HL -> начало: L = шаг (1 / $FF), H = длина
rkeg_d:          sub m \\ mvi l,1 \\ jnc rkgd1
                cma \\ inr a \\ mvi l,$FF
rkgd1:           mov h,a
                ret

; --------------------------------------------------------------------------- прямоугольники

;@ void rke_gfill(uint8_t x, uint8_t y, uint8_t w, uint8_t h)
; Залить прямоугольник w x h точек с угла (x, y) по действию rke_gop; за краем -- обрезается.
rke_gfill:       cpi 128 \\ rnc
                mov b,a \\ mov a,e \\ ora a \\ rz
                mov a,c \\ ora a \\ rz
                mov a,l \\ cpi 64 \\ rnc
                mov d,a                                         ; D = y
                mov a,b \\ add e \\ jc rkgf2
                cpi 129 \\ jc rkgf3
rkgf2:           mvi a,128
rkgf3:           mov e,a                                         ; E = x2 = min(x + w, 128)
                mov a,d \\ add c \\ jc rkgf4
                cpi 65 \\ jc rkgf5
rkgf4:           mvi a,64
rkgf5:           mov c,a                                         ; C = y2 = min(y + h, 64)
                ; столбцы клеток: маски крайних (x нечётный -- без левых точек, x2 нечётный -- без правых)
                mov a,b \\ ani 1 \\ mvi a,15 \\ jz rkgf6
                mvi a,10
rkgf6:           sta rkeg_hl
                mov a,e \\ ani 1 \\ mvi a,15 \\ jz rkgf7
                mvi a,5
rkgf7:           sta rkeg_hr
                mov a,b \\ ora a \\ rar \\ sta rkeg_x           ; cx0
                mov a,e \\ dcr a \\ ora a \\ rar                 ; cx1
                lxi h,rkeg_x \\ sub m \\ inr a \\ sta rkeg_dx    ; клеток в ряду
                dcr a \\ jnz rkgf8
                lda rkeg_hr \\ lxi h,rkeg_hl \\ ana m \\ mov m,a
rkgf8:           mov a,d \\ ani 1 \\ mvi a,15 \\ jz rkgf9
                mvi a,12
rkgf9:           sta rkeg_vt
                mov a,c \\ ani 1 \\ mvi a,15 \\ jz rkgfa
                mvi a,3
rkgfa:           sta rkeg_vb
                mov a,d \\ ora a \\ rar \\ sta rkeg_y           ; cy0
                sta rkeg_cy
                mov a,c \\ dcr a \\ ora a \\ rar \\ sta rkeg_dy  ; cy1
                lxi h,rkeg_y \\ cmp m \\ jnz rkgfb
                lda rkeg_vb \\ lxi h,rkeg_vt \\ ana m \\ mov m,a
rkgfb:           lda rkeg_cy \\ mov e,a                           ; ряд клеток
                lda rkeg_x \\ call rkeg_cell
                lda rkeg_cy \\ lxi d,rkeg_y \\ xchg \\ cmp m \\ xchg
                lda rkeg_vt \\ jz rkgfc
                lda rkeg_cy \\ lxi d,rkeg_dy \\ xchg \\ cmp m \\ xchg
                lda rkeg_vb \\ jz rkgfc
                mvi a,15
rkgfc:           mov d,a                                         ; D = маска ряда
                lda rkeg_hl \\ ana d \\ call rkeg_17 \\ call rkeg_do   ; первая клетка
                inx h
                lda rkeg_dx \\ dcr a \\ jz rkgfe
                dcr a \\ jz rkgfl
                mov e,a                                         ; E = клеток внутри
                mov a,d \\ cpi 15 \\ jnz rkgfm
                lda rkeg_opn \\ ora a \\ jz rkgfs                ; клетка целиком: без масок
                dcr a \\ jz rkgfk
                lda rkeg_col \\ mov b,a                           ; XOR
rkgfx:           mov a,m \\ cma \\ ani $0F \\ ora b \\ mov m,a \\ inx h
                dcr e \\ jnz rkgfx
                jmp rkgfl
rkgfs:           lda rkeg_col \\ ori $0F                           ; SET
rkgfg:           mov m,a \\ inx h \\ dcr e \\ jnz rkgfg
                jmp rkgfl
rkgfk:           mov a,m \\ ani $F0 \\ mov m,a \\ inx h            ; CLR
                dcr e \\ jnz rkgfk
                jmp rkgfl
rkgfm:           mov a,d \\ call rkeg_17 \\ mov c,a               ; полряда (верх или низ)
rkgfn:           mov a,c \\ call rkeg_do \\ inx h
                dcr e \\ jnz rkgfn
rkgfl:           lda rkeg_hr \\ ana d \\ call rkeg_17 \\ call rkeg_do   ; последняя
rkgfe:           lda rkeg_dy \\ mov b,a
                lda rkeg_cy \\ cmp b \\ rz
                inr a \\ sta rkeg_cy
                jmp rkgfb

;@ void rke_gbox(uint8_t x, uint8_t y, uint8_t w, uint8_t h)
; Рамка прямоугольника w x h точек (линия в одну точку) по действию rke_gop.
rke_gbox:        cpi 128 \\ rnc
                sta rkeg_bx \\ mov a,l \\ sta rkeg_by
                cpi 64 \\ rnc
                mov a,e \\ sta rkeg_bw \\ mov a,c \\ sta rkeg_bh
                ora a \\ rz
                mov a,e \\ ora a \\ rz
                mvi c,1 \\ lda rkeg_bx \\ call rke_gfill          ; верх
                lda rkeg_bh \\ dcr a \\ rz
                lxi h,rkeg_by \\ add m \\ jc rkgo2 \\ mov l,a       ; низ за 255 -- без низа
                lda rkeg_bw \\ mov e,a \\ mvi c,1
                lda rkeg_bx \\ call rke_gfill                     ; низ
rkgo2:           lda rkeg_bh \\ sui 2 \\ rz
                sta rkeg_bh
                lda rkeg_by \\ inr a \\ sta rkeg_by \\ mov l,a
                lda rkeg_bh \\ mov c,a \\ mvi e,1
                lda rkeg_bx \\ call rke_gfill                     ; левый край
                lda rkeg_bw \\ dcr a \\ rz
                lxi h,rkeg_bx \\ add m \\ rc
                push psw
                lda rkeg_by \\ mov l,a
                lda rkeg_bh \\ mov c,a \\ mvi e,1
                pop psw \\ jmp rke_gfill                         ; правый край

; ---------------------------------------------------------------------------------- спрайты

;@ void rke_spr(int8_t x, int8_t y, const uint8_t *img)
; Спрайт img (w, h, клетки маска << 4 | узор) в точку (x, y) по действию rke_gop. За краем -- обрезается.
rke_spr:         sta rkeg_x \\ mov a,l \\ sta rkeg_y
                xchg
                mov a,m \\ sta rkeg_sw \\ inx h
                mov a,m \\ sta rkeg_sh \\ inx h
                shld rkeg_src
                lda rkeg_sw \\ ora a \\ rz
                lda rkeg_sh \\ ora a \\ rz
                lda rkeg_x \\ ani 1 \\ sta rkeg_ssx
                mov b,a \\ lda rkeg_sw \\ add b \\ sta rkeg_dx     ; W = w + сдвиг
                lda rkeg_x \\ mov b,a \\ ral \\ mov a,b \\ rar \\ sta rkeg_x      ; клетка (со знаком)
                lda rkeg_y \\ ani 1 \\ sta rkeg_ssy
                mov b,a \\ lda rkeg_sh \\ add b \\ sta rkeg_dy     ; H = h + сдвиг
                lda rkeg_y \\ mov b,a \\ ral \\ mov a,b \\ rar \\ sta rkeg_y
                ; видимые столбцы: i0 и их число
                lda rkeg_x \\ ora a \\ jp rksp1
                cma \\ inr a \\ mov b,a                            ; i0 = -cx0
                lda rkeg_dx \\ cmp b \\ rc \\ rz
                sub b \\ sta rkeg_dn
                mov a,b \\ jmp rksp3
rksp1:           mvi a,64 \\ lxi h,rkeg_x \\ sub m \\ mov b,a    ; 64 - cx0
                lda rkeg_dx \\ cmp b \\ jc rksp2
                mov a,b
rksp2:           sta rkeg_dn
                xra a
rksp3:           sta rkeg_i0
                lda rkeg_y \\ ora a \\ jm rksp4
                cpi 32 \\ rnc
rksp4:           lda rkeg_ssx \\ mov b,a \\ lda rkeg_ssy \\ ora b \\ jz rksq     ; ровно в клетке -- быстрый путь
                lxi h,rkeg_ra \\ shld rkeg_pp                   ; прошлый ряд -- нули
                lxi h,rkeg_rb \\ shld rkeg_pc
                lxi h,rkeg_ra \\ lda rkeg_dx \\ call rkeg_zero
                xra a \\ sta rkeg_cy                             ; r
; ряд r: cur = сдвинутый по x ряд спрайта (или нули), со сдвигом по y -- в prev: SHD(cur) | SHU(prev)
rksp5:           lhld rkeg_pc \\ xchg
                lda rkeg_sh \\ mov b,a \\ lda rkeg_cy \\ cmp b \\ jc rksp6
                xchg \\ lda rkeg_dx \\ call rkeg_zero
                jmp rksp9
rksp6:           lhld rkeg_src
                lda rkeg_sw \\ mov c,a
                lda rkeg_ssx \\ ora a \\ jnz rksp7
rkspa:           mov a,m \\ stax d \\ inx h \\ inx d \\ dcr c \\ jnz rkspa
                jmp rksp8
rksp7:           mvi b,0
rkspb:           mov a,b \\ ani $AA \\ rrc \\ mov b,a
                mov a,m \\ ani $55 \\ add a \\ ora b \\ stax d
                mov b,m \\ inx h \\ inx d \\ dcr c \\ jnz rkspb
                mov a,b \\ ani $AA \\ rrc \\ stax d
rksp8:           shld rkeg_src
rksp9:           lhld rkeg_pc                                    ; ряд для вывода
                lda rkeg_ssy \\ ora a \\ jz rkspd
                xchg \\ lhld rkeg_pp
                lda rkeg_dx \\ mov c,a
                push h
rkspc:           ldax d \\ ani $33 \\ add a \\ add a \\ mov b,a
                mov a,m \\ ani $CC \\ rrc \\ rrc \\ ora b \\ mov m,a
                inx h \\ inx d \\ dcr c \\ jnz rkspc
                pop h
rkspd:           shld rkeg_po
                ; на экран, если ряд cy0 + r в 0..31
                lda rkeg_y \\ mov b,a \\ lda rkeg_cy \\ add b
                cpi 32 \\ jnc rkspf
                mov e,a
                lda rkeg_x \\ mov b,a \\ lda rkeg_i0 \\ add b
                call rkeg_cell
                lda rkeg_i0 \\ xchg \\ push d
                lhld rkeg_po \\ mov e,a \\ mvi d,0 \\ dad d \\ xchg \\ pop h
                lda rkeg_dn \\ mov c,a
rkspe:           ldax d \\ ora a \\ cnz rkeg_do
                inx h \\ inx d \\ dcr c \\ jnz rkspe
rkspf:           lhld rkeg_pp \\ xchg \\ lhld rkeg_pc             ; prev <-> cur
                shld rkeg_pp \\ xchg \\ shld rkeg_pc
                lda rkeg_dy \\ mov b,a
                lda rkeg_cy \\ inr a \\ sta rkeg_cy
                cmp b \\ jc rksp5
                ret
; x и y чётные: клетки спрайта -- прямо в буфер, ряд за рядом (RKE_SET -- без вызова на клетку)
rksq:            lda rkeg_y \\ ora a \\ jp rksq1
                cma \\ inr a \\ mov b,a                         ; верх за краем: пропустить -cy0 рядов
                lda rkeg_sh \\ sub b \\ rc \\ rz
                mov c,a \\ mov a,b \\ jmp rksq2
rksq1:           mov b,a \\ mvi a,32 \\ sub b \\ mov c,a          ; рядов до низа
                lda rkeg_sh \\ cmp c \\ jnc rksq3
                mov c,a
rksq3:           xra a
rksq2:           sta rkeg_cy \\ mov a,c \\ sta rkeg_n             ; первый ряд спрайта, рядов
                lhld rkeg_src                                   ; картинка: ряд cy, столбец i0
                lda rkeg_sw \\ mov e,a \\ mvi d,0
                lda rkeg_cy \\ ora a \\ jz rksq5
rksq4:           dad d \\ dcr a \\ jnz rksq4
rksq5:           lda rkeg_i0 \\ mov e,a \\ dad d \\ shld rkeg_src
                lda rkeg_y \\ mov b,a \\ lda rkeg_cy \\ add b \\ mov e,a   ; E = ряд буфера
                lxi h,rkeg_dirty \\ dad d                       ; D = 0: ряды изменены
                lda rkeg_n \\ mov b,a
rksq6:           mvi m,1 \\ inx h \\ dcr b \\ jnz rksq6
                lda rkeg_x \\ mov b,a \\ lda rkeg_i0 \\ add b
                call rkeg_cell
                xchg \\ lhld rkeg_src \\ xchg                   ; HL -- клетка, DE -- картинка
rksq7:           push h \\ push d
                lda rkeg_dn \\ mov c,a
                lda rkeg_col \\ mov b,a
                lda rkeg_opn \\ ora a \\ jnz rksqb
rksq8:           ldax d \\ ora a \\ jz rksq9                    ; SET
                rrc \\ rrc \\ rrc \\ rrc \\ ani $0F \\ cma \\ ana m \\ mov m,a
                ldax d \\ ani $0F \\ jz rksq9
                ora m \\ ani $0F \\ ora b \\ mov m,a
rksq9:           inx h \\ inx d \\ dcr c \\ jnz rksq8
                jmp rksqd
rksqb:           ldax d \\ ora a \\ cnz rkeg_do                 ; CLR, XOR
                inx h \\ inx d \\ dcr c \\ jnz rksqb
rksqd:           pop d \\ pop h
                lda rkeg_sw \\ add e \\ mov e,a \\ jnc rksqe
                inr d
rksqe:           lxi b,64 \\ dad b
                lda rkeg_n \\ dcr a \\ sta rkeg_n \\ jnz rksq7
                ret
; A байт нулей с HL
rkeg_zero:       mov b,a \\ xra a
rkgz1:           mov m,a \\ inx h \\ dcr b \\ jnz rkgz1
                ret

;@ void rke_gblit(uint8_t cx, uint8_t cy, const uint8_t *img)
; Блок клеток как есть (w, h, потом клетки по рядам: группа << 4 | узор) в клетку (cx, cy), через стек.
; Блок должен целиком лежать на экране -- не проверяется. Около 25 тактов на клетку.
rke_gblit:       sta rkeg_x \\ mov a,l \\ sta rkeg_y
                xchg
                mov a,m \\ sta rkeg_sw \\ inx h
                mov a,m \\ sta rkeg_sh \\ inx h
                shld rkeg_src
                ora a \\ rz
                lda rkeg_sw \\ ora a \\ rz
                lda rkeg_y \\ mov e,a \\ mvi d,0
                lxi h,rkeg_dirty \\ dad d
                lda rkeg_sh \\ mov b,a
rkgb1:           mvi m,1 \\ inx h \\ dcr b \\ jnz rkgb1
                lda rkeg_y \\ mov e,a
                lda rkeg_x \\ call rkeg_cell
                shld rkeg_dst
                lda rkeg_sw \\ mov b,a
                mvi a,64 \\ sub b \\ sta rkeg_dd                 ; шаг до следующего ряда
                mov a,b \\ ora a \\ rar \\ sta rkeg_dn            ; пар в ряду, CY -- нечётный
                mvi a,0 \\ rar \\ sta rkeg_ssx
                lxi h,0 \\ dad sp \\ shld rkeg_sp
                lhld rkeg_src \\ sphl                            ; SP -- указатель чтения
                lhld rkeg_dst
                lda rkeg_dd \\ mov d,a
rkgb2:           lda rkeg_dn \\ ora a \\ jz rkgb4
                mov e,a
rkgb3:           pop b \\ mov m,c \\ inx h \\ mov m,b \\ inx h
                dcr e \\ jnz rkgb3
rkgb4:           lda rkeg_ssx \\ ora a \\ jz rkgb5
                pop b \\ mov m,c \\ inx h \\ dcx sp
rkgb5:           mov a,l \\ add d \\ mov l,a \\ jnc rkgb6
                inr h
rkgb6:           lda rkeg_sh \\ dcr a \\ sta rkeg_sh \\ jnz rkgb2
                lhld rkeg_sp \\ sphl
                ret

; ---------------------------------------------------------------------------------- внутреннее

; A = x, L = y (любые байты) -> HL = клетка (за экраном -- не писать), C = бит точки. Портит A, B, D, E.
rkeg_pa:         mov b,a \\ mov e,l
                mvi c,1 \\ ani 1 \\ jz rkgq1
                mvi c,2
rkgq1:           mov a,e \\ ani 1 \\ jz rkgq2
                mov a,c \\ add a \\ add a \\ mov c,a
rkgq2:           mov a,e \\ ora a \\ rar \\ mov l,a \\ mvi h,0
                dad h \\ dad h \\ dad h \\ dad h \\ dad h \\ dad h
                mov a,b \\ ora a \\ rar \\ mov e,a \\ mvi d,0 \\ dad d
                xchg \\ lhld rke_gbuf \\ dad d
                ret

; A = x (0..127), L = y (0..63) -> HL = клетка, C = бит точки; ряд отмечен. Портит A, B, D, E.
rkeg_pt:         mov b,a \\ mov e,l
                mvi c,1 \\ ani 1 \\ jz rkgp1
                mvi c,2
rkgp1:           mov a,e \\ ani 1 \\ jz rkgp2
                mov a,c \\ add a \\ add a \\ mov c,a
rkgp2:           mov a,e \\ ora a \\ rar \\ mov e,a
                mov a,b \\ ora a \\ rar
; A = cx (0..63), E = cy (0..31) -> HL = клетка; ряд отмечен изменённым. Портит B, D, E.
rkeg_cell:       mov b,a
                mvi d,0 \\ lxi h,rkeg_dirty \\ dad d \\ mvi m,1
                mov l,e \\ mvi h,0
                dad h \\ dad h \\ dad h \\ dad h \\ dad h \\ dad h
                mov e,b \\ dad d
                xchg \\ lhld rke_gbuf \\ dad d
                ret

; Точка C (бит) в клетке HL по действию: ставит rke_gop. Портят A, B.
rkeg_pd:         jmp rkeg_qs
rkeg_qs:         mov a,m \\ ora c \\ ani $0F \\ mov b,a
                lda rkeg_col \\ ora b \\ mov m,a
                ret
rkeg_qc:         mov a,c \\ cma \\ ana m \\ mov m,a
                ret
rkeg_qx:         mov a,m \\ xra c \\ ani $0F \\ mov b,a
                lda rkeg_col \\ ora b \\ mov m,a
                ret

; A = точки 0..15 -> A = они же маской и узором (* 17). Портит B.
rkeg_17:         mov b,a \\ rlc \\ rlc \\ rlc \\ rlc \\ ora b
                ret

; Действие над клеткой (HL): A = маска << 4 | узор. Портят только A, B.
rkeg_do:         jmp rkeg_set                                    ; меняет rke_gop
rkeg_set:        mov b,a
                rrc \\ rrc \\ rrc \\ rrc \\ ani $0F \\ cma
                ana m \\ mov m,a                                ; старое без точек маски
                mov a,b \\ ani $0F \\ rz                         ; узор пустой -- цвет старый
                ora m \\ ani $0F \\ mov b,a
                lda rkeg_col \\ ora b \\ mov m,a
                ret
rkeg_clr:        rrc \\ rrc \\ rrc \\ rrc \\ ani $0F \\ cma
                ana m \\ mov m,a
                ret
rkeg_xor:        ani $0F \\ rz
                xra m \\ ani $0F \\ mov b,a
                lda rkeg_col \\ ora b \\ mov m,a
                ret

; ----------------------------------------------------------------------------------- переменные

;@ extern uint8_t *rke_gbuf;
rke_gbuf:        dw 0
rkeg_col:        db 0
rkeg_fnt:        db 0
rkeg_tab:        db 0                                            ; страница таблицы клетка -> знак ПЗУ
rkeg_dp:         dw 0
rkeg_opn:        db 0
rkeg_sp:         dw 0
rkeg_src:        dw 0
rkeg_dst:        dw 0
rkeg_cy:         db 0
rkeg_n:          db 0
rkeg_x:          db 0
rkeg_y:          db 0
rkeg_dx:         db 0
rkeg_dy:         db 0
rkeg_sx:         db 0                                            ; линия: шаг по x (1 / $FF)
rkeg_lx:         db 0                                            ;   и длина
rkeg_sy:         db 0
rkeg_ly:         db 0
rkeg_mj:         db 0                                            ; линия: длина по главной оси
rkeg_mn:         db 0                                            ;   и по другой
rkeg_dn:         db 0
rkeg_dd:         db 0
rkeg_ac:         db 0
rkeg_hl:         db 0
rkeg_hr:         db 0
rkeg_vt:         db 0
rkeg_vb:         db 0
rkeg_bx:         db 0
rkeg_by:         db 0
rkeg_bw:         db 0
rkeg_bh:         db 0
rkeg_sw:         db 0
rkeg_sh:         db 0
rkeg_ssx:        db 0
rkeg_ssy:        db 0
rkeg_i0:         db 0
rkeg_pp:         dw 0
rkeg_pc:         dw 0
rkeg_po:         dw 0
rkeg_ra:         ds 32
rkeg_rb:         ds 32
rkeg_dirty:      ds 32
