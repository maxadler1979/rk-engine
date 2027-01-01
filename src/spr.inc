; SPR.INC -- RKE, модуль "список спрайтов": спрайты над фоном в буфере GFX, фон под ними запоминается.
; Нужны PLAT.INC и GFX.INC. Версия 1 (2026-11-12). Описание: doc/04_GFX.md.
;
; Спрайты над фоном: rke_sdraw рисует их в буфер, запоминая клетки под каждым, а когда спрайт сдвинулся,
; сменил картинку или цвет -- возвращает фон и рисует заново. Не изменившиеся спрайты не трогаются, кроме
; тех, что пересекаются с изменёнными. Порядок -- номер: больший рисуется поверх. Действие -- RKE_SET.
; Объект в таблице (RKE_SOBJ байт): 0 x, 1 y, 2 картинка (0 -- нет), 4 цвет << 4, 5 метка прохода,
; 6 место под фон, 8 x, 9 y, 10 картинка, 12 цвет -- как нарисован; 13 клетки под ним (есть, x0, y0, x1, y1),
; 18 клетки нового места (так же).

RKE_SOBJ         equ 24          ;# rke_slist: байт на спрайт в таблице (и ещё (w+1)*(h+1) -- место под фон)

;@ void rke_slist(uint8_t *tab, uint8_t n, uint8_t w, uint8_t h)
; Список из n спрайтов (1..255) размером до w x h клеток. Память tab: n * (RKE_SOBJ + (w+1)*(h+1)) байт.
; Все спрайты -- без картинки, цвет 0.
rke_slist:       shld rkel_tab
                sta rkel_n \\ ora a \\ rz
                mov a,e \\ sta rkel_mw
                mov a,c \\ sta rkel_mh
                inr e \\ inr c \\ mvi d,0 \\ lxi h,0
rkw1:            dad d \\ dcr c \\ jnz rkw1               ; место под фон: (w+1)*(h+1)
                shld rkel_ss
                lda rkel_n \\ call rkel_ent \\ xchg        ; DE -- места под фон, за таблицей
                lhld rkel_tab
                lda rkel_n \\ mov c,a
rkw2:            mvi b,24 \\ push h
rkw3:            mvi m,0 \\ inx h \\ dcr b \\ jnz rkw3
                pop h \\ push h
                mvi a,6 \\ add l \\ mov l,a \\ jnc rkw4
                inr h
rkw4:            mov m,e \\ inx h \\ mov m,d
                lhld rkel_ss \\ dad d \\ xchg
                pop h
                mvi a,24 \\ add l \\ mov l,a \\ jnc rkw5
                inr h
rkw5:            dcr c \\ jnz rkw2
                ret

;@ void rke_sput(uint8_t n, int8_t x, int8_t y, const uint8_t *img)
; Спрайт n: точка (x, y) со знаком, картинка img (как у rke_spr; 0 -- спрятать). На экране -- после rke_sdraw.
rke_sput:        mov d,l \\ push d
                lxi h,rkel_n \\ cmp m \\ pop d \\ rnc
                push d \\ call rkel_ent \\ pop d
                mov m,d \\ inx h \\ mov m,e \\ inx h \\ mov m,c \\ inx h \\ mov m,b
                ret

;@ void rke_sputc(uint8_t n, int8_t cx, int8_t cy, const uint8_t *img)
; То же, координаты -- в клетках (-64..63, -64..63): x = cx*2, y = cy*2. Ровно в клетке спрайт рисуется быстрее.
rke_sputc:       mov d,a
                mov a,l \\ add a \\ mov l,a
                mov a,e \\ add a \\ mov e,a
                mov a,d \\ jmp rke_sput

;@ void rke_scolor(uint8_t n, uint8_t g)
; Цвет спрайта n -- группа палитры 0..7.
rke_scolor:      mov c,l
                lxi h,rkel_n \\ cmp m \\ rnc
                call rkel_ent
                lxi d,4 \\ dad d
                mov a,c \\ ani 7 \\ rlc \\ rlc \\ rlc \\ rlc \\ mov m,a
                ret

;@ void rke_sdraw(void)
; Изменения спрайтов -> буфер: фон под изменёнными (и задетыми ими) вернуть, их нарисовать заново.
; Потом rke_gshow. Действие и цвет rke_gop / rke_gcolor не меняются.
rke_sdraw:       lda rkel_n \\ ora a \\ rz
                mvi a,1 \\ sta rkel_ue                    ; U -- область изменений, пока пусто
                xra a \\ sta rkel_nf                       ; отмеченных нет
                lhld rkel_tab \\ shld rkel_p               ; 1: кого перерисовать
                lda rkel_n \\ sta rkel_i
rkw6:            call rkel_chg \\ jz rkw7
                call rkel_gold \\ cnc rkel_join            ; изменился: старое и новое место -- в U
                call rkel_new \\ call rkel_pnew \\ cnc rkel_join
                jmp rkw8
rkw7:            lda rkel_ue \\ ora a \\ jnz rkw9           ; не изменился: перерисовать, если задет U
                call rkel_gold \\ jc rkw9
                call rkel_hit \\ jz rkw9
                call rkel_join
                lxi d,13 \\ lxi b,18 \\ call rkel_cp      ; новое место = старое
rkw8:            mvi a,1 \\ sta rkel_nf \\ jmp rkwa
rkw9:            xra a
rkwa:            lhld rkel_p \\ lxi d,5 \\ dad d \\ mov m,a
                call rkel_nx
                jnz rkw6
                lda rkel_nf \\ ora a \\ rz                ; ничего не менялось
                lda rkeg_col \\ sta rkel_oc
                lda rkeg_opn \\ sta rkel_oo
                xra a \\ call rke_gop
                lda rkel_n \\ dcr a \\ call rkel_ent \\ shld rkel_p    ; 2: с конца -- вернуть фон
                lda rkel_n \\ sta rkel_i
rkwb:            call rkel_flg \\ jz rkwc
                call rkel_gold \\ jc rkwc
                call rkel_sv \\ call rkel_back
rkwc:            call rkel_pv
                jnz rkwb
                lhld rkel_tab \\ shld rkel_p               ; 3: по порядку -- запомнить фон и нарисовать
                lda rkel_n \\ sta rkel_i
rkwd:            call rkel_flg \\ jz rkwh
                call rkel_gnew \\ jc rkwf                 ; нет картинки, весь за краем или больше w x h
                call rkel_sv \\ call rkel_save
                lhld rkel_p \\ lxi d,4 \\ dad d \\ mov a,m \\ sta rkeg_col
                lhld rkel_p
                mov a,m \\ inx h \\ mov b,m \\ inx h \\ mov e,m \\ inx h \\ mov d,m
                mov l,b \\ call rke_spr
rkwf:            lxi d,0 \\ lxi b,8 \\ call rkel_cp        ; как нарисован = как задан
                lxi d,18 \\ lxi b,13 \\ call rkel_cp      ; клетки под ним = новое место
rkwh:            call rkel_nx
                jnz rkwd
                lda rkel_oc \\ sta rkeg_col
                lda rkel_oo \\ jmp rke_gop

;@ void rke_shide(void)
; Убрать все спрайты из буфера (вернуть фон). Чтобы менять фон под ними; rke_sdraw нарисует их снова.
rke_shide:       lda rkel_n \\ ora a \\ rz
                dcr a \\ call rkel_ent \\ shld rkel_p
                lda rkel_n \\ sta rkel_i
rkwi:            call rkel_gold \\ jc rkwj
                call rkel_sv \\ call rkel_back
rkwj:            call rkel_lost
                call rkel_pv
                jnz rkwi
                ret

;@ void rke_sreset(void)
; Забыть нарисованное, фон не возвращать: после rke_gcls или нового фона во весь буфер.
rke_sreset:      lda rkel_n \\ ora a \\ rz
                sta rkel_i
                lhld rkel_tab \\ shld rkel_p
rkwk:            call rkel_lost
                call rkel_nx
                jnz rkwk
                ret

; A = номер -> HL = объект (* 24). Портит D, E.
rkel_ent:        mov l,a \\ mvi h,0
                dad h \\ dad h \\ dad h \\ mov d,h \\ mov e,l \\ dad h \\ dad d
                xchg \\ lhld rkel_tab \\ dad d
                ret
; следующий / предыдущий объект; Z -- кончились
rkel_nx:         lxi d,24 \\ jmp rkw0
rkel_pv:         lxi d,$FFE8
rkw0:            lhld rkel_p \\ dad d \\ shld rkel_p
                lxi h,rkel_i \\ dcr m
                ret
; объект не нарисован: картинки нет, клеток под ним нет
rkel_lost:       lhld rkel_p \\ lxi d,10 \\ dad d
                xra a \\ mov m,a \\ inx h \\ mov m,a \\ inx h \\ inx h \\ mov m,a
                ret
; 5 байт объекта: со смещения DE на смещение BC. Портит всё.
rkel_cp:         lhld rkel_p \\ dad b \\ push h
                lhld rkel_p \\ dad d \\ pop d
                mvi c,5
rkw10:           mov a,m \\ stax d \\ inx h \\ inx d \\ dcr c \\ jnz rkw10
                ret
; NZ -- объект отмечен в проходе 1
rkel_flg:        lhld rkel_p \\ lxi d,5 \\ dad d
                mov a,m \\ ora a
                ret
; DE = место под фон объекта
rkel_sv:         lhld rkel_p \\ lxi d,6 \\ dad d
                mov e,m \\ inx h \\ mov d,m
                ret
; Z -- объект не менялся (x, y, картинка, цвет -- как нарисован)
rkel_chg:        lhld rkel_p \\ mov d,h \\ mov e,l
                lxi b,8 \\ dad b \\ mvi c,5
rkw11:           ldax d \\ cmp m \\ rnz
                inx h \\ inx d \\ dcr c \\ jnz rkw11
                ret
; клетки под объектом (rkel_gold) / нового места (rkel_gnew) -> rkel_x0..y1; CY -- нет
rkel_gold:       lxi d,13 \\ jmp rkw12
rkel_gnew:       lxi d,18
rkw12:           lhld rkel_p \\ dad d
                mov a,m \\ ora a \\ stc \\ rz
                inx h \\ lxi d,rkel_x0 \\ mvi c,4
rkw13:           mov a,m \\ stax d \\ inx h \\ inx d \\ dcr c \\ jnz rkw13
                ora a \\ ret
; rkel_x0..y1 и CY (нет) -> клетки нового места объекта. CY не меняется.
rkel_pnew:       push psw
                lhld rkel_p \\ lxi d,18 \\ dad d
                pop psw \\ push psw
                mvi a,0 \\ jc rkw14
                inr a
rkw14:           mov m,a \\ inx h
                lxi d,rkel_x0 \\ mvi c,4
rkw15:           ldax d \\ mov m,a \\ inx h \\ inx d \\ dcr c \\ jnz rkw15
                pop psw \\ ret
; клетки объекта как задан -> rkel_x0..y1; CY -- нет (без картинки или за краем)
rkel_new:        lhld rkel_p
                mov b,m \\ inx h \\ mov c,m \\ inx h
                mov a,m \\ inx h \\ mov h,m \\ mov l,a
                ora h \\ stc \\ rz
; B = x, C = y, HL = картинка -> клетки rkel_x0, y0, x1, y1 (обрезаны по экрану); CY -- пусто. Портит A, D, E, H, L.
; Клетки со сдвигом 64, чтобы сравнивать без знака.
rkel_rect:       mov a,m \\ ora a \\ stc \\ rz
                mov d,a
                lda rkel_mw \\ cmp d \\ rc                 ; больше заказанного -- как нет
                inx h \\ mov a,m \\ ora a \\ stc \\ rz
                mov e,a
                lda rkel_mh \\ cmp e \\ rc
                mov a,b \\ ral \\ mov a,b \\ rar \\ adi 64 \\ mov l,a    ; x0 + 64
                mov a,b \\ ani 1 \\ add d \\ dcr a \\ add l              ; x1 + 64
                cpi 64 \\ rc
                sui 64 \\ cpi 64 \\ jc rkw16
                mvi a,63
rkw16:           sta rkel_x1
                mov a,l \\ sui 64 \\ jnc rkw17
                xra a
rkw17:           sta rkel_x0
                mov a,c \\ ral \\ mov a,c \\ rar \\ adi 64 \\ mov l,a    ; y0 + 64
                cpi 96 \\ cmc \\ rc
                mov a,c \\ ani 1 \\ add e \\ dcr a \\ add l
                cpi 64 \\ rc
                sui 64 \\ cpi 32 \\ jc rkw18
                mvi a,31
rkw18:           sta rkel_y1
                mov a,l \\ sui 64 \\ jnc rkw19
                xra a
rkw19:           sta rkel_y0
                ora a
                ret
; U = U + прямоугольник rkel_x0..y1
rkel_join:       lxi h,rkel_ue \\ mov a,m \\ ora a \\ jz rkw1a
                mvi m,0
                lhld rkel_x0 \\ shld rkel_ux0
                lhld rkel_x1 \\ shld rkel_ux1
                ret
rkw1a:           lxi h,rkel_x0 \\ lxi d,rkel_ux0
                call rkw1b \\ call rkw1b \\ call rkw1c
rkw1c:           ldax d \\ cmp m \\ jnc rkw1d                ; max
                mov a,m \\ stax d
rkw1d:           inx h \\ inx d \\ ret
rkw1b:           ldax d \\ cmp m \\ jc rkw1e                 ; min
                mov a,m \\ stax d
rkw1e:           inx h \\ inx d \\ ret
; NZ -- прямоугольник rkel_x0..y1 задевает U
rkel_hit:        lda rkel_ue \\ ora a \\ jnz rkw1f
                lda rkel_ux1 \\ lxi h,rkel_x0 \\ cmp m \\ jc rkw1f
                lda rkel_x1 \\ lxi h,rkel_ux0 \\ cmp m \\ jc rkw1f
                lda rkel_uy1 \\ lxi h,rkel_y0 \\ cmp m \\ jc rkw1f
                lda rkel_y1 \\ lxi h,rkel_uy0 \\ cmp m \\ jc rkw1f
                ori 1 \\ ret
rkw1f:           xra a \\ ret
; клетки rkel_x0..y1 -> место DE (rkel_save) / обратно (rkel_back, ряды отмечаются изменёнными)
rkel_save:       xra a \\ jmp rkw1g
rkel_back:       lda rkel_y0 \\ mov c,a \\ mvi b,0 \\ lxi h,rkeg_dirty \\ dad b
                lda rkel_y1 \\ sub c \\ inr a \\ mov c,a
rkw1h:           mvi m,1 \\ inx h \\ dcr c \\ jnz rkw1h
                mvi a,1
rkw1g:           sta rkel_md
                lda rkel_x0 \\ mov b,a \\ lda rkel_x1 \\ sub b \\ inr a \\ sta rkel_cw
                lda rkel_y0 \\ mov b,a \\ lda rkel_y1 \\ sub b \\ inr a \\ sta rkel_cy   ; рядов
                push d
                lda rkel_y0 \\ mov e,a \\ lda rkel_x0 \\ call rkeg_cell
                pop d
rkw1i:           lda rkel_cw \\ mov c,a \\ push h
                lda rkel_md \\ ora a \\ jnz rkw1k
rkw1j:           mov a,m \\ stax d \\ inx h \\ inx d \\ dcr c \\ jnz rkw1j
                jmp rkw1l
rkw1k:           ldax d \\ mov m,a \\ inx h \\ inx d \\ dcr c \\ jnz rkw1k
rkw1l:           pop h \\ lxi b,64 \\ dad b
                lda rkel_cy \\ dcr a \\ sta rkel_cy \\ jnz rkw1i
                ret

; ----------------------------------------------------------------------------------- коллизии
; По тому, как спрайты заданы (rke_sput), а не нарисованы -- проверять можно до rke_sdraw. Спрайт без картинки
; или больше заказанного w x h ни с чем не сталкивается.

;@ uint8_t rke_scoll(uint8_t a, uint8_t b)
; 1 -- рамки спрайтов a и b (ширина*2 x высота*2 точек) пересекаются. Быстро, но углы рамок пустые не бывают.
rke_scoll:       call rkel_ab \\ jc rkw2z
                mvi a,1 \\ ret
rkw2z:           xra a \\ ret

;@ uint8_t rke_spix(uint8_t a, uint8_t b)
; 1 -- у спрайтов a и b есть общая точка маски (силуэта). Точно; сначала проверяет рамки.
rke_spix:        call rkel_ab \\ jc rkw2z
                lhld rkel_ba+2 \\ shld rkel_t0 \\ lhld rkel_ba+4 \\ shld rkel_t1
                lhld rkel_bb+2 \\ shld rkel_t2 \\ lhld rkel_bb+4 \\ shld rkel_t3
                call rkel_is
                sta rkel_wx \\ mov a,b \\ sta rkel_xa \\ mov a,c \\ sta rkel_xb
                lhld rkel_ba+6 \\ shld rkel_t0 \\ lhld rkel_ba+8 \\ shld rkel_t1
                lhld rkel_bb+6 \\ shld rkel_t2 \\ lhld rkel_bb+8 \\ shld rkel_t3
                call rkel_is
                sta rkel_wy \\ mov a,b \\ sta rkel_ya \\ mov a,c \\ sta rkel_yb
rkw33:           lda rkel_xa \\ sta rkel_ca \\ lda rkel_xb \\ sta rkel_cb
                lda rkel_wx \\ sta rkel_cn
rkw34:           lhld rkel_ba \\ lda rkel_ca \\ mov b,a \\ lda rkel_ya \\ mov c,a
                call rkel_mb \\ jz rkw35
                lhld rkel_bb \\ lda rkel_cb \\ mov b,a \\ lda rkel_yb \\ mov c,a
                call rkel_mb \\ jz rkw35
                mvi a,1 \\ ret
rkw35:           lxi h,rkel_ca \\ inr m \\ lxi h,rkel_cb \\ inr m
                lxi h,rkel_cn \\ dcr m \\ jnz rkw34
                lxi h,rkel_ya \\ inr m \\ lxi h,rkel_yb \\ inr m
                lxi h,rkel_wy \\ dcr m \\ jnz rkw33
                xra a \\ ret

;@ uint8_t rke_sfind(uint8_t n, uint8_t from, uint8_t exact)
; Первый спрайт с номером from и дальше (не n), с которым сталкивается n: rke_scoll (exact = 0) или
; rke_spix (exact = 1). 255 -- ни с кем. Все: i = rke_sfind(n, 0, e); дальше rke_sfind(n, i + 1, e).
rke_sfind:       sta rkel_fn \\ mov a,e \\ sta rkel_fx \\ mov a,l
rkw36:           lxi h,rkel_n \\ cmp m \\ jnc rkw37
                sta rkel_fi \\ mov l,a
                lda rkel_fx \\ ora a \\ lda rkel_fn \\ jz rkw38
                call rke_spix \\ jmp rkw39
rkw38:           call rke_scoll
rkw39:           ora a \\ lda rkel_fi \\ rnz
                inr a \\ jnz rkw36
rkw37:           mvi a,255 \\ ret

;@ uint8_t rke_sbg(uint8_t n)
; 1 -- маска спрайта n задевает горящую точку под ним: фон или спрайт с меньшим номером. По тому, как
; нарисован (после rke_sdraw); не нарисован -- 0. Стены, пол, препятствия -- без своей карты.
rke_sbg:         lxi h,rkel_n \\ cmp m \\ jnc rkw2z
                call rkel_ent \\ shld rkel_p
                call rkel_gold \\ jc rkw2z
                lda rkel_x0 \\ mov b,a \\ lda rkel_x1 \\ sub b \\ inr a \\ sta rkel_cw
                call rkel_sv \\ xchg \\ shld rkel_sv2
                lhld rkel_p \\ lxi d,8 \\ dad d
                mov a,m \\ xri $80 \\ sta rkel_sx \\ inx h        ; x + 128
                mov a,m \\ xri $80 \\ sta rkel_sy \\ inx h
                mov a,m \\ inx h \\ mov h,m \\ mov l,a \\ shld rkel_ia
                mov a,m \\ add a \\ sta rkel_w2 \\ inx h
                mov a,m \\ add a \\ sta rkel_h2
                lda rkel_sx \\ mov b,a \\ lda rkel_sy \\ ora b \\ ani 1 \\ jnz rkw56
                lda rkel_sx \\ xri $80 \\ mov b,a \\ ral \\ mov a,b \\ rar \\ mov b,a    ; ровно в клетке:
                lda rkel_x0 \\ sub b \\ mov e,a                               ; маска клеток против места
                lda rkel_sy \\ xri $80 \\ mov c,a \\ ral \\ mov a,c \\ rar \\ mov c,a
                lda rkel_y0 \\ sub c                                          ; ряд и столбец картинки
                lhld rkel_ia \\ mov c,m \\ inx h \\ inx h \\ mvi b,0
                ora a \\ jz rkw50
rkw51:           dad b \\ dcr a \\ jnz rkw51
rkw50:           mvi d,0 \\ dad d \\ xchg                                     ; DE -- картинка
                lhld rkel_sv2                                                 ; HL -- место
                lda rkel_y0 \\ mov b,a \\ lda rkel_y1 \\ sub b \\ inr a \\ sta rkel_qy
rkw52:           push d
                lda rkel_cw \\ mov b,a
rkw53:           ldax d \\ rrc \\ rrc \\ rrc \\ rrc \\ ana m \\ ani $0F \\ jnz rkw55
                inx h \\ inx d \\ dcr b \\ jnz rkw53
                pop d
                lda rkel_w2 \\ rrc \\ add e \\ mov e,a \\ jnc rkw54
                inr d
rkw54:           lda rkel_qy \\ dcr a \\ sta rkel_qy \\ jnz rkw52
                xra a \\ ret
rkw55:           pop d \\ mvi a,1 \\ ret
rkw56:           lhld rkel_sv2 \\ mvi d,0                                      ; со сдвигом: под ним пусто -- 0
                lda rkel_y0 \\ mov b,a \\ lda rkel_y1 \\ sub b \\ inr a \\ mov b,a
rkw57:           lda rkel_cw \\ mov c,a
rkw58:           mov a,m \\ ani $0F \\ ora d \\ mov d,a \\ inx h \\ dcr c \\ jnz rkw58
                dcr b \\ jnz rkw57
                mov a,d \\ ora a \\ rz
                xra a \\ sta rkel_qy                                          ; по точкам
rkw44:           lda rkel_qy \\ mov c,a                                           ; ряд точек спрайта
                lda rkel_sy \\ add c \\ mov l,a \\ mvi a,0 \\ aci 0 \\ mov h,a
                mov a,l \\ sui 128 \\ mov l,a \\ mov a,h \\ sbi 0 \\ jc rkw47     ; выше экрана
                mov a,l \\ ora a \\ rar \\ mov e,a                                ; E = ряд клеток, CY = нижняя точка
                mvi a,1 \\ jnc rkw48
                mvi a,4
rkw48:           sta rkel_sq                                                     ; бит левой точки в месте
                lda rkel_y0 \\ mov d,a \\ mov a,e \\ sub d \\ jc rkw47
                mov e,a                                                         ; ряд в месте
                lda rkel_y1 \\ sub d \\ cmp e \\ jc rkw47
                lhld rkel_sv2 \\ lda rkel_cw \\ mov c,a \\ mvi b,0
                mov a,e \\ ora a \\ jz rkw4a
rkw49:           dad b \\ dcr a \\ jnz rkw49
rkw4a:           shld rkel_sr                                                    ; ряд места
                lhld rkel_ia \\ mov c,m \\ inx h \\ inx h                     ; C = ширина, B = 0
                lda rkel_qy \\ ora a \\ rar \\ push psw                      ; CY = нижняя точка клетки спрайта
                ora a \\ jz rkw4c
rkw4b:           dad b \\ dcr a \\ jnz rkw4b
rkw4c:           shld rkel_ir                                                    ; ряд картинки
                pop psw \\ mvi a,$10 \\ jnc rkw4d
                mvi a,$40
rkw4d:           sta rkel_mq                                                     ; бит маски левой точки
                xra a \\ sta rkel_qx
rkw45:           lda rkel_qx \\ mov c,a
                ora a \\ rar \\ mov e,a \\ mvi d,0                              ; клетка картинки, CY = правая точка
                lda rkel_mq \\ jnc rkw4e
                add a
rkw4e:           lhld rkel_ir \\ dad d \\ ana m \\ jz rkw46                      ; точка не в маске
                lda rkel_sx \\ add c \\ mov l,a \\ mvi a,0 \\ aci 0 \\ mov h,a
                mov a,l \\ sui 128 \\ mov l,a \\ mov a,h \\ sbi 0 \\ jc rkw46     ; левее экрана
                mov a,l \\ ora a \\ rar \\ mov e,a                                ; E = столбец клеток, CY = правая
                lda rkel_sq \\ jnc rkw4f
                add a
rkw4f:           mov b,a
                lda rkel_x0 \\ mov d,a \\ mov a,e \\ sub d \\ jc rkw46
                mov e,a \\ lda rkel_cw \\ dcr a \\ cmp e \\ jc rkw46
                mvi d,0 \\ lhld rkel_sr \\ dad d
                mov a,m \\ ana b \\ jz rkw46
                mvi a,1 \\ ret
rkw46:           lda rkel_qx \\ inr a \\ sta rkel_qx
                lxi h,rkel_w2 \\ cmp m \\ jc rkw45
rkw47:           lda rkel_qy \\ inr a \\ sta rkel_qy
                lxi h,rkel_h2 \\ cmp m \\ jc rkw44
                xra a \\ ret

; A = a, L = b -> рамки rkel_ba, rkel_bb; CY -- не пересекаются (нет картинки, a = b, номер за списком)
rkel_ab:         mov c,l
                lxi h,rkel_n \\ cmp m \\ cmc \\ rc
                mov b,a \\ mov a,c \\ cmp m \\ cmc \\ rc
                cmp b \\ stc \\ rz
                push b \\ mov a,b \\ lxi d,rkel_ba \\ call rkel_bx \\ pop b \\ rc
                mov a,c \\ lxi d,rkel_bb \\ call rkel_bx \\ rc
                call rkel_ov \\ cmc \\ ret
; A = номер, DE -> 10 байт: картинка, x0, x1, y0, y1 (слова; точки + 128, конец не входит). CY -- нет картинки
rkel_bx:         push d \\ call rkel_ent \\ pop d
                mov b,m \\ inx h \\ mov c,m \\ inx h
                mov a,m \\ inx h \\ mov h,m \\ mov l,a
                ora h \\ stc \\ rz
                mov a,l \\ stax d \\ inx d \\ mov a,h \\ stax d \\ inx d
                mov a,m \\ ora a \\ stc \\ rz
                lda rkel_mw \\ cmp m \\ rc
                mov a,b \\ call rkw2a
                inx h
                mov a,m \\ ora a \\ stc \\ rz
                lda rkel_mh \\ cmp m \\ rc
                mov a,c \\ call rkw2a
                ora a \\ ret
; A = координата, M = размер в клетках -> (DE) слова A+128 и A+128 + 2*размер; DE += 4
rkw2a:           xri $80 \\ stax d \\ inx d
                push b \\ mov b,a
                xra a \\ stax d \\ inx d
                mov a,m \\ add a \\ add b \\ stax d \\ inx d
                mvi a,0 \\ aci 0 \\ stax d \\ inx d
                pop b \\ ret
; CY -- рамки rkel_ba и rkel_bb пересекаются
rkel_ov:         lhld rkel_ba+2 \\ xchg \\ lhld rkel_bb+4 \\ call rkw2b \\ rnc
                lhld rkel_bb+2 \\ xchg \\ lhld rkel_ba+4 \\ call rkw2b \\ rnc
                lhld rkel_ba+6 \\ xchg \\ lhld rkel_bb+8 \\ call rkw2b \\ rnc
                lhld rkel_bb+6 \\ xchg \\ lhld rkel_ba+8
rkw2b:           mov a,e \\ sub l \\ mov a,d \\ sbb h \\ ret       ; CY: DE < HL
; HL = большее из DE, HL / меньшее
rkw31:           mov a,e \\ sub l \\ mov a,d \\ sbb h \\ rc \\ xchg \\ ret
rkw32:           mov a,e \\ sub l \\ mov a,d \\ sbb h \\ rnc \\ xchg \\ ret
; отрезки [t0, t1) и [t2, t3) -> A = общих точек, B = начало общего от t0, C = от t2
rkel_is:         lhld rkel_t0 \\ xchg \\ lhld rkel_t2 \\ call rkw31
                mov a,l \\ sta rkel_lo
                lhld rkel_t1 \\ xchg \\ lhld rkel_t3 \\ call rkw32
                lda rkel_lo \\ mov b,a \\ mov a,l \\ sub b \\ push psw
                lda rkel_t0 \\ mov c,a \\ mov a,b \\ sub c \\ mov d,a
                lda rkel_t2 \\ mov c,a \\ mov a,b \\ sub c \\ mov c,a
                mov b,d
                pop psw \\ ret
; HL = картинка, B = x, C = y (точка в ней) -> NZ -- точка в маске. Портит A, D, E, H, L.
rkel_mb:         mov e,m \\ mvi d,0 \\ inx h \\ inx h
                mov a,c \\ ora a \\ rar \\ ora a \\ jz rkw2d
rkw2c:           dad d \\ dcr a \\ jnz rkw2c
rkw2d:           mov a,b \\ ora a \\ rar \\ mov e,a \\ dad d
                mov a,b \\ ani 1 \\ mvi a,$10 \\ jz rkw2e
                mvi a,$20
rkw2e:           mov e,a \\ mov a,c \\ ani 1 \\ mov a,e \\ jz rkw2f
                rlc \\ rlc
rkw2f:           ana m \\ ret

; ----------------------------------------------------------------------------------- переменные

rkel_tab:        dw 0                                            ; список спрайтов
rkel_p:          dw 0
rkel_ss:         dw 0                                            ; место под фон одного
rkel_n:          db 0
rkel_i:          db 0
rkel_mw:         db 0
rkel_mh:         db 0
rkel_oc:         db 0
rkel_oo:         db 0
rkel_md:         db 0
rkel_cw:         db 0
rkel_cy:         db 0
rkel_x0:         db 0                                            ; x0, y0, x1, y1 -- подряд
rkel_y0:         db 0
rkel_x1:         db 0
rkel_y1:         db 0
rkel_ux0:        db 0                                            ; U -- подряд
rkel_uy0:        db 0
rkel_ux1:        db 0
rkel_uy1:        db 0
rkel_ue:         db 0                                            ; 1 -- U пусто
rkel_nf:         db 0                                            ; есть отмеченные
rkel_ba:         ds 10                                           ; коллизии: рамки a и b
rkel_bb:         ds 10
rkel_t0:         dw 0
rkel_t1:         dw 0
rkel_t2:         dw 0
rkel_t3:         dw 0
rkel_ia:         dw 0
rkel_sv2:        dw 0
rkel_lo:         db 0
rkel_xa:         db 0
rkel_xb:         db 0
rkel_wx:         db 0
rkel_ya:         db 0
rkel_yb:         db 0
rkel_wy:         db 0
rkel_ca:         db 0
rkel_cb:         db 0
rkel_cn:         db 0
rkel_fn:         db 0
rkel_fx:         db 0
rkel_fi:         db 0
rkel_sx:         db 0
rkel_sy:         db 0
rkel_w2:         db 0
rkel_h2:         db 0
rkel_qx:         db 0
rkel_qy:         db 0
rkel_sr:         dw 0                                            ; rke_sbg: ряд места, ряд картинки
rkel_ir:         dw 0
rkel_mq:         db 0
rkel_sq:         db 0
