; MAP.INC -- RKE, модуль "карта": тайловая карта в окне экрана и аппаратная прокрутка через ПДП.
; Нужен PLAT.INC. Версия 2 (2026-11-12). Описание: doc/05_MAP.md.
;
; Карта: ширина W, высота H (в клетках, 1..255), ширина TW и высота TH клетки в знаках экрана (1..8: 2x2 --
; мозаика 4x4 точки, 4x4 -- как SimCity, 6x4 -- как Boulder Dash), потом W*H номеров тайлов (0..255) по рядам.
; Тайлы -- отдельно: у каждого TW*TH кодов знаков по рядам. Координаты -- в знаках карты (слово); за картой -- 0.
; Два показа: rke_mdraw -- карта в окно текущей страницы (весь экран или часть); rke_mscroll + rke_mstep --
; экран в своём буфере (RKE_MSIZE байт), прокрутка на 1..4 знака сдвигом начала ПДП, дорисовывается только край.

RKE_MSIZE        equ 5264        ;# буфер прокрутки (rke_mbuf), меньше нельзя: 2 экрана RKE_G64 + запас на шаг 4

; ---------------------------------------------------------------------------------------- карта

;@ void rke_mmap(const uint8_t *map, const uint8_t *tiles)
; Карта map (W, H, TW, TH, потом W*H клеток) и тайлы tiles (по TW*TH кодов знаков). Окно -- весь экран.
; TW, TH -- 1..8 (0 -- как 1, больше 8 -- как 8). Таблица адресов тайлов -- ~10 тыс. тактов.
rke_mmap:        xchg \\ shld rkq_tl \\ xchg
                mov a,m \\ sta rkq_w \\ inx h
                mov a,m \\ sta rkq_h \\ inx h
                mov a,m \\ call rkq_18 \\ sta rkq_tw \\ inx h
                mov a,m \\ call rkq_18 \\ sta rkq_th \\ inx h
                shld rkq_cl
                lda rkq_w \\ mov e,a \\ lda rkq_tw \\ call rkq_mul \\ shld rkq_wc   ; карта в знаках
                lda rkq_h \\ mov e,a \\ lda rkq_th \\ call rkq_mul \\ shld rkq_hc
                lda rkq_tw \\ mov e,a \\ lda rkq_th \\ call rkq_mul             ; знаков в тайле
                mov e,l \\ mvi d,0
                lxi b,rkq_pt \\ lhld rkq_tl                                     ; таблица: адрес тайла N
                xra a \\ sta rkq_r                                              ; 256 раз
rkq0:            mov a,l \\ stax b \\ inx b \\ mov a,h \\ stax b \\ inx b
                dad d
                push h \\ lxi h,rkq_r \\ dcr m \\ pop h \\ jnz rkq0
                lxi h,rkq_pt \\ mov a,l \\ sta rkq_pl+1 \\ mov a,h \\ sta rkq_ph+1
                lda rkq_tw \\ add a \\ add a
                lxi h,rkq_c0 \\ call rkq_sub \\ shld rkq_cj+1                  ; быстрый ряд: копия TW знаков
                xra a \\ sta rkq_wx \\ sta rkq_wy \\ sta rkq_sc
                lda rke_w \\ sta rkq_ww \\ lda rke_h \\ sta rkq_wh
                ret

;@ void rke_mwin(uint8_t x, uint8_t y, uint8_t w, uint8_t h)
; Окно для rke_mdraw: w x h знаков с клетки (x, y) окна экрана. Остальное (счёт, рамка) карта не трогает.
rke_mwin:        sta rkq_wx \\ mov a,l \\ sta rkq_wy
                mov a,e \\ sta rkq_ww \\ mov a,c \\ sta rkq_wh
                ret

;@ void rke_mdraw(uint16_t x, uint16_t y)
; Карта с её знака (x, y) -- в окно (текущая страница rke_page). Камера rke_mx, rke_my = x, y.
rke_mdraw:       shld rke_mx \\ xchg \\ shld rke_my
                xra a \\ sta rkq_sc \\ sta rkq_r
rkq1:            lda rkq_r \\ lxi h,rkq_wh \\ cmp m \\ rnc
                lhld rke_mx \\ shld rkq_x
                lda rkq_r \\ mov e,a \\ mvi d,0 \\ lhld rke_my \\ dad d \\ shld rkq_y
                lda rkq_r \\ mov b,a \\ lda rkq_wy \\ add b \\ mov l,a
                lda rkq_wx \\ call rke_at
                lda rkq_ww \\ call rkq_hrun
                call rke_poll
                lxi h,rkq_r \\ inr m
                jmp rkq1

;@ uint8_t rke_mtile(uint8_t tx, uint8_t ty)
; Номер тайла в клетке (tx, ty) карты; за картой -- 0.
rke_mtile:       call rkq_cell \\ rc
                mov a,m \\ ret

;@ void rke_mset(uint8_t tx, uint8_t ty, uint8_t t)
; Клетка (tx, ty) карты = тайл t (карта -- в ОЗУ) и сразу на экран, если видна (окно или прокрутка).
rke_mset:        push d \\ call rkq_cell \\ pop d \\ rc
                mov m,e                                          ; знаки клетки: x = tx*TW + i, y = ty*TH + j
                lda rkq_cx \\ mov e,a \\ lda rkq_tw \\ call rkq_mul \\ shld rkq_ux
                lda rkq_cy \\ mov e,a \\ lda rkq_th \\ call rkq_mul \\ shld rkq_uy
                lda rkq_th \\ sta rkq_j
rkq2:            lda rkq_tw \\ sta rkq_i
                lhld rkq_ux \\ shld rkq_vx
rkq3:            call rkq_pch
                lhld rkq_vx \\ inx h \\ shld rkq_vx
                lxi h,rkq_i \\ dcr m \\ jnz rkq3
                lhld rkq_uy \\ inx h \\ shld rkq_uy
                lxi h,rkq_j \\ dcr m \\ jnz rkq2
                ret
; знак карты (rkq_vx, rkq_uy) -- на экран, если виден
rkq_pch:         lda rkq_sc \\ ora a \\ jnz rkq4
                lhld rke_mx \\ shld rkq_ox                         ; окно: с камеры, rkq_ww x rkq_wh
                lda rkq_ww \\ mov b,a \\ lda rkq_wh \\ mov c,a
                jmp rkq5
rkq4:            lhld rke_mx \\ lxi d,-8 \\ dad d \\ shld rkq_ox     ; прокрутка: с камеры - 8, 73 x 32
                mvi b,73 \\ mvi c,32
rkq5:            lhld rkq_ox \\ xchg \\ lhld rkq_vx \\ call rkq_dif \\ rnz   ; dx = x - ox, < 256
                mov a,l \\ cmp b \\ rnc \\ sta rkq_i2
                lhld rke_my \\ xchg \\ lhld rkq_uy \\ call rkq_dif \\ rnz
                mov a,l \\ cmp c \\ rnc \\ sta rkq_j2
                lda rkq_sc \\ ora a \\ jnz rkq6
                lda rkq_j2 \\ mov b,a \\ lda rkq_wy \\ add b \\ mov l,a        ; окно: rke_at
                lda rkq_i2 \\ mov b,a \\ lda rkq_wx \\ add b
                call rke_at \\ jmp rkq7
rkq6:            lda rkq_j2 \\ call rkq_r73                             ; прокрутка: S + j*73 + i
                lda rkq_i2 \\ mov e,a \\ mvi d,0 \\ dad d
rkq7:            push h
                lhld rkq_vx \\ shld rkq_x \\ lhld rkq_uy \\ shld rkq_y
                pop h \\ mvi a,1 \\ jmp rkq_vrun
; A = tx, L = ty -> HL = клетка карты, rkq_cx, rkq_cy; CY и A = 0 -- за картой
rkq_cell:        sta rkq_cx \\ mov e,l \\ mov a,l \\ sta rkq_cy
                lda rkq_h \\ dcr a \\ cmp e \\ jc rkq8
                lda rkq_w \\ dcr a \\ mov b,a \\ lda rkq_cx \\ cmp b \\ jz rkq9 \\ jnc rkq8
rkq9:            lda rkq_w \\ call rkq_mul                          ; ty * W + tx
                lda rkq_cx \\ mov e,a \\ mvi d,0 \\ dad d
                xchg \\ lhld rkq_cl \\ dad d
                ora a \\ ret
rkq8:            xra a \\ stc \\ ret

; ------------------------------------------------------------------------------------- прокрутка

;@ void rke_mbuf(uint8_t *buf, uint16_t size)
; Буфер прокрутки: size байт (не меньше RKE_MSIZE; больше -- реже перенос экрана в другой конец буфера).
rke_mbuf:        shld rkq_sb
                xchg \\ lxi d,-2336 \\ dad d                    ; size - экран
                push h
                lxi d,-296 \\ dad d \\ shld rkq_hi               ; верхний край начала (запас -- шаг 4x4)
                pop h
                mov a,h \\ ora a \\ rar \\ mov h,a \\ mov a,l \\ rar \\ mov l,a
                shld rkq_mid                                    ; середина
                ret

;@ void rke_mscroll(uint16_t x, uint16_t y)
; Прокрутка (только RKE_G64; буфер -- rke_mbuf): камера (x, y). Рисует весь экран: 32 ряда по 73 знака --
; с x - 8 (8 знаков бордюра слева -- тоже карта), показывает с конца кадра.
; Рисовать поверх (rke_put) -- в показанный экран: rke_page переставлен на него.
rke_mscroll:     shld rke_mx \\ xchg \\ shld rke_my
                lda rke_mode \\ cpi RKE_G64 \\ rnz
                lhld rkq_sb \\ mov a,h \\ ora l \\ rz
                mvi a,1 \\ sta rkq_sc
                lhld rkq_mid \\ xchg \\ lhld rkq_sb \\ dad d \\ shld rkq_s     ; начало -- в середине буфера
                xra a \\ sta rkq_r
rkqa:            lda rkq_r \\ cpi 32 \\ jnc rkqb
                lhld rke_my \\ mov e,a \\ mvi d,0 \\ dad d \\ shld rkq_y
                lda rkq_r \\ call rkq_row
                call rke_poll
                lxi h,rkq_r \\ inr m
                jmp rkqa
rkqb:            jmp rkq_show

;@ void rke_mstep(int8_t dx, int8_t dy)
; Прокрутка: dx -- на сколько знаков (-4..4; минус -- камера влево), dy -- так же по y (минус -- вверх).
; Рисует только новые столбцы (по 32 знака) и ряды (по 73), начало ПДП -- с ближайшего конца кадра (ждёт
; его, кадр считается). Больше 4 -- как 4.
rke_mstep:       call rkq_c4 \\ sta rkq_dx
                mov a,l \\ call rkq_c4 \\ sta rkq_dy
                lda rkq_sc \\ ora a \\ rz
                call rkq_reb
rkqst:           lda rkq_dx \\ ora a \\ jz rkqd \\ jm rkqc
                lhld rke_mx \\ inx h \\ shld rke_mx                 ; вправо: x + 1, S + 1
                lhld rkq_s \\ inx h \\ shld rkq_s
                lhld rke_mx \\ lxi d,64 \\ dad d \\ shld rkq_x       ; новый столбец 72 -- знак x + 64
                lhld rkq_s \\ lxi d,72 \\ dad d
                call rkq_col
                lxi h,rkq_dx \\ dcr m \\ jmp rkqst
rkqc:            lhld rke_mx \\ dcx h \\ shld rke_mx                 ; влево: x - 1, S - 1
                lhld rkq_s \\ dcx h \\ shld rkq_s
                lhld rke_mx \\ lxi d,-8 \\ dad d \\ shld rkq_x       ; новый столбец 0 -- знак x - 8
                lhld rkq_s
                call rkq_col
                lxi h,rkq_dx \\ inr m \\ jmp rkqst
rkqd:            lda rkq_dy \\ ora a \\ jz rkq_show \\ jm rkqe
                lhld rke_my \\ inx h \\ shld rke_my                 ; вниз: y + 1, S + 73, новый ряд 31
                lhld rkq_s \\ lxi d,73 \\ dad d \\ shld rkq_s
                lhld rke_my \\ lxi d,31 \\ dad d \\ shld rkq_y
                mvi a,31 \\ call rkq_row
                lxi h,rkq_dy \\ dcr m \\ jmp rkqd
rkqe:            lhld rke_my \\ dcx h \\ shld rke_my                 ; вверх: y - 1, S - 73, новый ряд 0
                lhld rkq_s \\ lxi d,-73 \\ dad d \\ shld rkq_s
                lhld rke_my \\ shld rkq_y
                xra a \\ call rkq_row
                lxi h,rkq_dy \\ inr m \\ jmp rkqd
; A -> -4..4
rkq_c4:          cpi 5 \\ rc
                cpi $FC \\ rnc
                ora a \\ mvi a,4 \\ rp
                mvi a,$FC \\ ret
rkq_show:        lhld rkq_s \\ call rke_page                        ; рисовать -- в показанный
                lhld rkq_s \\ jmp rke_view

; столбец: HL -- его знак в ряду 0, 32 знака с шагом 73; карта: столбец rkq_x, ряды с rke_my
rkq_col:         push h \\ lhld rke_my \\ shld rkq_y \\ pop h
                mvi a,32 \\ jmp rkq_vrun
; ряд A экрана прокрутки = ряд rkq_y карты, 73 знака с x - 8
rkq_row:         call rkq_r73 \\ push h
                lhld rke_mx \\ lxi d,-8 \\ dad d \\ shld rkq_x
                pop h \\ mvi a,73 \\ jmp rkq_hrun
; A = ряд -> HL = S + ряд * 73
rkq_r73:         mov e,a \\ mvi a,73 \\ call rkq_mul
                xchg \\ lhld rkq_s \\ dad d
                ret
; начало S близко к краю буфера (меньше 296 -- шаг 4 знака и 4 ряда -- или больше rkq_hi от начала) -- экран
; копируется в другой конец (места не пересекаются: показ не портится), S -- туда. Копия -- по 8 слов,
; rke_poll -- через 16 таких групп.
rkq_reb:         lhld rkq_sb \\ xchg \\ lhld rkq_s \\ call rkq_dif          ; HL = S - буфер
                push h \\ lxi d,296 \\ xchg \\ call rkq_lt \\ pop h           ; S - буфер < 296?
                xchg \\ lhld rkq_hi \\ xchg \\ jc rkqf                     ; -> к верхнему краю
                push h \\ call rkq_lt \\ pop h \\ rnc                        ; rkq_hi < S - буфер?
                lxi d,296                                                   ; -> к нижнему
rkqf:            lhld rkq_sb \\ dad d \\ shld rkq_cd                         ; куда
                lhld rkq_s \\ shld rkq_cs
                lhld rkq_cd \\ shld rkq_s
                mvi a,146 \\ sta rkq_r                                      ; 2336 байт = 146 групп по 8 слов
rkqg:            lxi h,0 \\ dad sp \\ shld rkq_sp
                lhld rkq_cs \\ sphl
                lhld rkq_cd
                mvi c,16
rkqh:            pop d \\ mov m,e \\ inx h \\ mov m,d \\ inx h \\ pop d \\ mov m,e \\ inx h \\ mov m,d \\ inx h
                pop d \\ mov m,e \\ inx h \\ mov m,d \\ inx h \\ pop d \\ mov m,e \\ inx h \\ mov m,d \\ inx h
                pop d \\ mov m,e \\ inx h \\ mov m,d \\ inx h \\ pop d \\ mov m,e \\ inx h \\ mov m,d \\ inx h
                pop d \\ mov m,e \\ inx h \\ mov m,d \\ inx h \\ pop d \\ mov m,e \\ inx h \\ mov m,d \\ inx h
                lda rkq_r \\ dcr a \\ sta rkq_r \\ jz rkqj2
                dcr c \\ jnz rkqh
rkqj2:           shld rkq_cd
                lxi h,0 \\ dad sp \\ shld rkq_cs
                lhld rkq_sp \\ sphl
                call rke_poll
                lda rkq_r \\ ora a \\ jnz rkqg
                ret

; --------------------------------------------------------------------------------- рисование
; Ряд: HL = куда (подряд), A = знаков; карта: ряд rkq_y, знаки с rkq_x (rkq_x сдвигается). Портит всё.
; За картой -- нули по знаку; внутри карты -- кусок до её края: начало клетки, целые клетки быстрым циклом, хвост.
rkq_hrun:        sta rkq_n \\ shld rkq_d
                lhld rkq_y \\ xchg \\ lhld rkq_hc \\ call rkq_lt \\ jnc rkqz    ; ряд за картой -- нули
                lhld rkq_y \\ lda rkq_th \\ mov c,a \\ call rkq_div          ; HL = ряд клеток, A = ряд в клетке
                push psw
                mov e,l \\ lda rkq_w \\ call rkq_mul
                xchg \\ lhld rkq_cl \\ dad d \\ shld rkq_rp                  ; начало ряда клеток
                pop psw \\ mov e,a \\ lda rkq_tw \\ call rkq_mul             ; смещение ряда в тайле (< 64)
                mov a,l \\ sta rkq_rl+1
rkqi:            lda rkq_n \\ ora a \\ rz
                lhld rkq_x \\ xchg \\ lhld rkq_wc \\ call rkq_lt \\ jc rkqj    ; x в карте
                lhld rkq_d \\ mvi m,0 \\ inx h \\ shld rkq_d                 ; за картой -- 0
                lhld rkq_x \\ inx h \\ shld rkq_x
                lxi h,rkq_n \\ dcr m \\ jmp rkqi
rkqj:            lhld rkq_x \\ xchg \\ lhld rkq_wc \\ call rkq_dif             ; m = min(n, до края карты)
                lda rkq_n \\ jnz rkqj1
                cmp l \\ jc rkqj1
                mov a,l
rkqj1:           sta rkq_m
                mov e,a \\ mvi d,0 \\ lhld rkq_x \\ push h \\ dad d \\ shld rkq_x   ; x += m (старый -- в стек)
                lda rkq_n \\ sub e \\ sta rkq_n
                pop h \\ lda rkq_tw \\ mov c,a \\ call rkq_div               ; HL = столбец клеток, A = в клетке
                push psw
                xchg \\ lhld rkq_rp \\ dad d \\ mov b,h \\ mov c,l              ; BC -- клетка
                lhld rkq_d \\ xchg                                           ; DE -- куда
                pop psw \\ ora a \\ cnz rkq_part                              ; начало клетки с середины
                lda rkq_tw \\ mov l,a \\ mvi h,0 \\ lda rkq_m                ; целых клеток: m / TW
rkqk:            cmp l \\ jc rkqk1
                sub l \\ inr h \\ jmp rkqk
rkqk1:           sta rkq_m                                                   ; хвост
                mov a,h \\ ora a \\ jz rkqk2
                sta rkq_k
                call rkq_t1                                                  ; BC, DE -- дальше
rkqk2:           lda rkq_m \\ ora a \\ jz rkqk3
                xra a \\ call rkq_part                                       ; хвост: с начала клетки
rkqk3:           xchg \\ shld rkq_d
                jmp rkqi
rkqz:            lhld rkq_d \\ lda rkq_n \\ ora a \\ rz
                mov b,a \\ xra a
rkql:            mov m,a \\ inx h \\ dcr b \\ jnz rkql
                ret
; кусок клетки: BC -- клетка (BC + 1), DE -- куда (сдвигается), A -- столбец в клетке;
; знаков -- min(TW - A, rkq_m), rkq_m уменьшается. Портит A, HL.
rkq_part:        sta rkq_t
                lda rkq_tw \\ lxi h,rkq_t \\ sub m \\ mov l,a                 ; TW - столбец
                lda rkq_m \\ cmp l \\ jnc rkqp1
                mov l,a
rkqp1:           lda rkq_m \\ sub l \\ sta rkq_m
                mov a,l \\ sta rkq_t2
                ldax b \\ inx b \\ push b
                mov l,a \\ mvi h,0 \\ dad h \\ lxi b,rkq_pt \\ dad b           ; адрес тайла -- из таблицы
                mov a,m \\ inx h \\ mov h,m \\ mov l,a
                lda rkq_rl+1 \\ mov c,a \\ mvi b,0 \\ dad b                    ; + ряд в тайле
                lda rkq_t \\ mov c,a \\ dad b                                 ; + столбец
                lda rkq_t2 \\ mov b,a
rkqp2:           mov a,m \\ stax d \\ inx h \\ inx d \\ dcr b \\ jnz rkqp2
                pop b \\ ret
; быстрый ряд: rkq_k клеток с BC, знаки -- в DE. rkq_pl, rkq_ph, rkq_cj -- от rke_mmap, rkq_rl -- от rkq_hrun.
rkq_t1:          ldax b \\ inx b
                mov l,a \\ mvi h,0 \\ dad h \\ mov a,l
rkq_pl:          adi 0 \\ mov l,a \\ mov a,h                   ; + таблица адресов тайлов
rkq_ph:          aci 0 \\ mov h,a
                mov a,m \\ inx h \\ mov h,m \\ mov l,a        ; адрес тайла
                mov a,l
rkq_rl:          adi 0 \\ mov l,a \\ jnc rkq_cj                ; + ряд в тайле
                inr h
rkq_cj:          jmp rkq_c0                                   ; TW знаков (вход -- rke_mmap)
                mov a,m \\ stax d \\ inx h \\ inx d \\ mov a,m \\ stax d \\ inx h \\ inx d
                mov a,m \\ stax d \\ inx h \\ inx d \\ mov a,m \\ stax d \\ inx h \\ inx d
                mov a,m \\ stax d \\ inx h \\ inx d \\ mov a,m \\ stax d \\ inx h \\ inx d
                mov a,m \\ stax d \\ inx h \\ inx d \\ mov a,m \\ stax d \\ inx h \\ inx d
rkq_c0:          lxi h,rkq_k \\ dcr m \\ jnz rkq_t1
                ret

; Столбец: HL = куда, A = знаков, шаг -- 73; карта: столбец rkq_x, ряды с rkq_y (rkq_y сдвигается). Портит всё.
; Ряды подряд внутри карты -- по клеткам: адрес тайла -- раз на клетку, её знаки -- коротким циклом.
rkq_vrun:        sta rkq_n \\ shld rkq_d
                lhld rkq_x \\ xchg \\ lhld rkq_wc \\ call rkq_lt \\ jnc rkqq    ; столбец за картой -- нули
                lhld rkq_x \\ lda rkq_tw \\ mov c,a \\ call rkq_div
                sta rkq_sx \\ mov a,l \\ sta rkq_tx
rkqm:            lda rkq_n \\ ora a \\ rz
                lhld rkq_y \\ xchg \\ lhld rkq_hc \\ call rkq_lt \\ jc rkqn0     ; ряд в карте -- быстро
                lhld rkq_d \\ mvi m,0 \\ lxi d,73 \\ dad d \\ shld rkq_d       ; за картой -- 0
                lhld rkq_y \\ inx h \\ shld rkq_y
                lxi h,rkq_n \\ dcr m \\ jmp rkqm
rkqn0:           lhld rkq_y \\ xchg \\ lhld rkq_hc \\ call rkq_dif              ; рядов до низа карты
                lda rkq_n \\ jnz rkqn1                                        ; 256 и больше -- все n
                cmp l \\ jc rkqn1
                mov a,l
rkqn1:           sta rkq_m                                                    ; m рядов подряд в карте
                call rkq_vin                                                 ; клетка, ряд в ней -- для rkq_y
                lda rkq_m \\ mov e,a \\ mvi d,0 \\ lhld rkq_y \\ dad d \\ shld rkq_y
                lda rkq_n \\ sub e \\ sta rkq_n
                lhld rkq_d                                                   ; HL -- куда
rkqn2:           push h
                lhld rkq_cp \\ mov l,m \\ mvi h,0 \\ dad h \\ lxi d,rkq_pt \\ dad d
                mov a,m \\ inx h \\ mov h,m \\ mov l,a                        ; адрес тайла
                lda rkq_ro \\ add l \\ mov e,a \\ mvi a,0 \\ adc h \\ mov d,a    ; DE -- знак тайла
                lda rkq_sy \\ mov b,a \\ lda rkq_th \\ sub b \\ mov b,a        ; B = min(TH - sy, m)
                lda rkq_m \\ cmp b \\ jnc rkqn3
                mov b,a
rkqn3:           sub b \\ sta rkq_m
                pop h
rkqn4:           ldax d \\ mov m,a
                mov a,l \\ adi 73 \\ mov l,a \\ jnc rkqn5
                inr h
rkqn5:           lda rkq_tw \\ add e \\ mov e,a \\ jnc rkqn6
                inr d
rkqn6:           dcr b \\ jnz rkqn4
                lda rkq_m \\ ora a \\ jz rkqn8
                push h                                                       ; дальше -- клетка ниже, с её ряда 0
                lhld rkq_cp \\ lda rkq_w \\ add l \\ mov l,a \\ jnc rkqn7
                inr h
rkqn7:           shld rkq_cp
                lda rkq_sx \\ sta rkq_ro \\ xra a \\ sta rkq_sy
                pop h \\ jmp rkqn2
rkqn8:           shld rkq_d
                jmp rkqm
rkqq:            lhld rkq_d \\ lxi d,73 \\ lda rkq_n                 ; столбец за картой
rkqt:            mvi m,0 \\ dad d \\ dcr a \\ jnz rkqt
                ret
; для ряда rkq_y: клетка карты (rkq_cp), ряд в клетке (rkq_sy), смещение в тайле (rkq_ro = sy*TW + sx)
rkq_vin:         lhld rkq_y \\ lda rkq_th \\ mov c,a \\ call rkq_div
                sta rkq_sy
                mov e,l \\ lda rkq_w \\ call rkq_mul
                lda rkq_tx \\ mov e,a \\ mvi d,0 \\ dad d
                xchg \\ lhld rkq_cl \\ dad d \\ shld rkq_cp
                lda rkq_sy \\ mov e,a \\ lda rkq_tw \\ call rkq_mul
                lda rkq_sx \\ add l \\ sta rkq_ro
                ret

; ---------------------------------------------------------------------------------- арифметика
; CY -- DE < HL (без знака)
rkq_lt:          mov a,e \\ sub l \\ mov a,d \\ sbb h \\ ret
; HL = HL - DE; Z -- старший байт 0 (результат < 256)
rkq_dif:         mov a,l \\ sub e \\ mov l,a \\ mov a,h \\ sbb d \\ mov h,a
                ora a \\ ret
; HL = HL - A
rkq_sub:         mov e,a \\ mov a,l \\ sub e \\ mov l,a \\ mov a,h \\ sbi 0 \\ mov h,a
                ret
; HL = A * E. Портит B, D.
rkq_mul:         lxi h,0 \\ mvi d,0 \\ mvi b,8
rkqw:            dad h \\ ral \\ jnc rkqx
                dad d
rkqx:            dcr b \\ jnz rkqw
                ret
; HL = HL / C, A = остаток (C = 1..8). Портит B.
rkq_div:         xra a \\ mvi b,16
rkqy:            dad h \\ ral \\ cmp c \\ jc rkqy1
                sub c \\ inr l
rkqy1:           dcr b \\ jnz rkqy
                ret
; A -> 1..8
rkq_18:          ora a \\ jnz rkqv
                inr a
rkqv:            cpi 9 \\ rc
                mvi a,8 \\ ret

; ----------------------------------------------------------------------------------- переменные

;@ extern uint16_t rke_mx;
rke_mx:          dw 0                                            ; камера: знак карты в левом верхнем углу
;@ extern uint16_t rke_my;
rke_my:          dw 0
rkq_tl:          dw 0                                            ; тайлы
rkq_cl:          dw 0                                            ; клетки карты
rkq_wc:          dw 0                                            ; карта в знаках: ширина, высота
rkq_hc:          dw 0
rkq_w:           db 0
rkq_h:           db 0
rkq_tw:          db 0                                            ; клетка в знаках
rkq_th:          db 0
rkq_wx:          db 0                                            ; окно rke_mdraw
rkq_wy:          db 0
rkq_ww:          db 0
rkq_wh:          db 0
rkq_sc:          db 0                                            ; 1 -- прокрутка
rkq_sb:          dw 0                                            ; буфер прокрутки
rkq_s:           dw 0                                            ; начало показанного экрана в нём
rkq_hi:          dw 0                                            ; от начала буфера: верхний край S
rkq_mid:         dw 0                                            ;   и середина
rkq_x:           dw 0
rkq_y:           dw 0
rkq_d:           dw 0
rkq_rp:          dw 0
rkq_cp:          dw 0
rkq_ox:          dw 0
rkq_ux:          dw 0
rkq_uy:          dw 0
rkq_vx:          dw 0
rkq_cs:          dw 0
rkq_cd:          dw 0
rkq_sp:          dw 0
rkq_n:           db 0
rkq_k:           db 0
rkq_r:           db 0
rkq_m:           db 0
rkq_t:           db 0
rkq_t2:          db 0
rkq_tx:          db 0
rkq_sx:          db 0
rkq_sy:          db 0
rkq_ro:          db 0
rkq_dx:          db 0
rkq_dy:          db 0
rkq_cx:          db 0
rkq_cy:          db 0
rkq_i:           db 0
rkq_j:           db 0
rkq_i2:          db 0
rkq_j2:          db 0
rkq_pt:          ds 512                                          ; адреса тайлов 0..255
rkq_pte:
