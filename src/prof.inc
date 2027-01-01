; PROF.INC -- RKE, модуль "профиль игрока": один файл на диск для всех программ -- /PROFILE/PLAYERS.DAT.
; Игроки (до 16 имён), кто играл последним, записи игр (код игры из 4 знаков + 11 байт: счёт, рейтинг,
; рекорд...), сохранения -- отдельные файлы /PROFILE/ИГРАn.SAV (n -- номер игрока 0..F).
; Нужны PLAT.INC, FILE.INC (только РК+PeaceDOS); для rke_pfmenu -- ещё TEXT.INC.
; Версия 1 (2026-11-20). Описание: doc/08_PROF.md.
;
; Буфер профиля (RKE_PFSIZE байт) даёт программа, он же -- образ файла:
;   0  "RKP1"   4  запас   5  последний игрок (255 -- нет)   6  записей   7..15  запас
;   16 имена: 16 по 12 байт (до 10 знаков, дальше нули; пустое -- место свободно)
;   208 записи: до 96 по 16 байт -- код игры 4, игрок 1, данные 11
;   1744 -- 200 байт под список rke_pfmenu (в файл не идут)

RKE_PFSIZE       equ 1944        ;# байт буфера профиля (rke_pfload)
RKE_PFMAX        equ 16          ;# игроков
RKE_PFNLEN       equ 10          ;# знаков в имени
RKE_PFDATA       equ 11          ;# байт данных записи игры
RKEPF_RMAX       equ 96

; данные -- в шапке (она остаётся всегда): куски x80cc с процедурами режутся без них
rkpf_fn:         db "/PROFILE/PLAYERS.DAT", 0
rkpf_dir:        db "/PROFILE", 0
rkpf_path:       db "/PROFILE/"
                ds 10
rkpf_sig:        db "RKP1"
rkpf_nul:        db 0
rkpf_b:          dw 0
rkpf_id:         dw 0
rkpf_s:          dw 0
rkpf_d:          dw 0
rkpf_p:          db 0
rkpf_nm:         ds 12
rkpf_map:        ds 16

;@ uint8_t rke_pfload(uint8_t *buf)
; Прочитать профиль в buf (RKE_PFSIZE байт). A = 0 -- прочитан; 1 -- файла нет (или ошибка диска):
; профиль пустой; 2 -- файл чужой или испорчен: профиль пустой.
rke_pfload:      shld rkpf_b
                xchg
                lxi h,rkpf_fn
                lxi b,RKE_PFSIZE
                call rke_fload
                mov a,h \\ ana l \\ inr a \\ jz rkpl8            ; $FFFF -- нет файла
                mov a,h \\ ora a \\ jnz rkpl1
                mov a,l \\ cpi 208 \\ jc rkpl9                   ; короче заголовка и имён
rkpl1:           push h
                lhld rkpf_b \\ lxi d,rkpf_sig \\ mvi c,4
rkpl2:           ldax d \\ cmp m \\ jnz rkpl7
                inx h \\ inx d \\ dcr c \\ jnz rkpl2
                pop h                                            ; записей не больше, чем в файле
                mov a,l \\ sui 208 \\ mov l,a \\ mov a,h \\ sbi 0 \\ mov h,a
                mvi c,4
rkpl3:           mov a,h \\ ora a \\ rar \\ mov h,a \\ mov a,l \\ rar \\ mov l,a
                dcr c \\ jnz rkpl3
                mov c,l                                          ; C = (n - 208) / 16
                lhld rkpf_b \\ lxi d,6 \\ dad d
                mov a,m \\ cpi RKEPF_RMAX + 1 \\ jnc rkpl9 \\ cmp c \\ jc rkpl4
                mov m,c
rkpl4:           xra a
                ret
rkpl7:           pop h
rkpl9:           call rkpf_clr \\ mvi a,2
                ret
rkpl8:           call rkpf_clr \\ mvi a,1
                ret
; пустой профиль: заголовок, имена -- нули
rkpf_clr:        lhld rkpf_b \\ mvi c,208 \\ xra a
rkpz1:           mov m,a \\ inx h \\ dcr c \\ jnz rkpz1
                lhld rkpf_b \\ lxi d,rkpf_sig \\ mvi c,4
rkpz2:           ldax d \\ mov m,a \\ inx h \\ inx d \\ dcr c \\ jnz rkpz2
                inx h \\ mvi m,255
                ret

;@ uint8_t rke_pfsave(void)
; Записать профиль. Папки /PROFILE нет -- создаётся. A = 0 -- записан.
rke_pfsave:      call rkpf_len
                lhld rkpf_b \\ xchg
                lxi h,rkpf_fn
; файл HL, буфер DE, длина BC; не записался -- создать /PROFILE и ещё раз
rkpf_put:        push h \\ push d \\ push b
                call rke_fsave
                pop b \\ pop d \\ pop h
                ora a \\ rz
                push h \\ push d \\ push b
                lxi h,rkpf_dir \\ call rke_fmkdir
                pop b \\ pop d \\ pop h
                jmp rke_fsave
; BC = 208 + записей * 16 (длина файла, оно же -- место новой записи)
rkpf_len:        lhld rkpf_b \\ lxi d,6 \\ dad d
                mov l,m \\ mvi h,0
                dad h \\ dad h \\ dad h \\ dad h
                lxi d,208 \\ dad d
                mov b,h \\ mov c,l
                ret

;@ char *rke_pfname(uint8_t p)
; Имя игрока p (0..15); "" -- место свободно. Портит A, DE.
rke_pfname:      cpi RKE_PFMAX \\ jnc rkpn9
                mov l,a \\ mvi h,0
                dad h \\ dad h \\ mov d,h \\ mov e,l \\ dad h \\ dad d      ; p * 12
                lxi d,16 \\ dad d
                xchg \\ lhld rkpf_b \\ dad d
                ret
rkpn9:           lxi h,rkpf_nul
                ret

;@ uint8_t rke_pfnext(uint8_t p)
; Первый занятый номер, начиная с p; 255 -- больше нет. Обход: for (p = rke_pfnext(0); p < 16; p = rke_pfnext(p + 1)).
rke_pfnext:      cpi RKE_PFMAX \\ jnc rkpx9
                mov b,a
                call rke_pfname
                mov a,m \\ ora a \\ mov a,b \\ rnz
                inr a \\ jmp rke_pfnext
rkpx9:           mvi a,255
                ret

;@ uint8_t rke_pfwho(void)
; Кто играл последним (rke_pfset); 255 -- никто (или его удалили).
rke_pfwho:       lhld rkpf_b \\ lxi d,5 \\ dad d \\ mov a,m
                cpi RKE_PFMAX \\ jnc rkpx9
                mov b,a
                call rke_pfname
                mov a,m \\ ora a \\ mov a,b \\ rnz
                jmp rkpx9

;@ void rke_pfset(uint8_t p)
; Запомнить игрока p как текущего (в файл -- с rke_pfsave).
rke_pfset:       mov c,a
                lhld rkpf_b \\ lxi d,5 \\ dad d \\ mov m,c
                ret

;@ uint8_t rke_pfadd(const char *name)
; Игрок по имени: есть -- его номер, нет -- занять свободное место. Латиница A-Z -> русские (КОИ-7, как
; клавиатура: A -> А), до 10 знаков. A = номер; 255 -- имя пустое или мест нет (освободить -- rke_pfdel).
rke_pfadd:       push h
                lxi h,rkpf_nm \\ mvi c,12 \\ xra a
rkpa0:           mov m,a \\ inx h \\ dcr c \\ jnz rkpa0
                pop h
                lxi d,rkpf_nm \\ mvi c,RKE_PFNLEN
rkpa1:           mov a,m \\ ora a \\ jz rkpa2
                cpi 'A' \\ jc rkpa3
                cpi 'Z' + 1 \\ jnc rkpa3
                ori $20
rkpa3:           stax d \\ inx h \\ inx d \\ dcr c \\ jnz rkpa1
rkpa2:           lda rkpf_nm \\ ora a \\ jz rkpx9
                mvi b,0                                          ; такое имя уже есть?
rkpa4:           mov a,b \\ call rke_pfname
                mov a,m \\ ora a \\ jz rkpa6
                lxi d,rkpf_nm
rkpa5:           ldax d \\ cmp m \\ jnz rkpa6
                ora a \\ jz rkpa9
                inx h \\ inx d \\ jmp rkpa5
rkpa6:           inr b \\ mov a,b \\ cpi RKE_PFMAX \\ jnz rkpa4
                mvi b,0                                          ; свободное место
rkpa7:           mov a,b \\ call rke_pfname
                mov a,m \\ ora a \\ jz rkpa8
                inr b \\ mov a,b \\ cpi RKE_PFMAX \\ jnz rkpa7
                jmp rkpx9
rkpa8:           lxi d,rkpf_nm \\ mvi c,12
rkpa10:          ldax d \\ mov m,a \\ inx h \\ inx d \\ dcr c \\ jnz rkpa10
rkpa9:           mov a,b
                ret

;@ void rke_pfdel(uint8_t p)
; Удалить игрока p: имя, его записи игр и файлы сохранений. Был текущим -- текущего нет.
rke_pfdel:       sta rkpf_p
                call rke_pfname
                mvi c,12 \\ xra a
rkpd1:           mov m,a \\ inx h \\ dcr c \\ jnz rkpd1
                lhld rkpf_b \\ lxi d,5 \\ dad d
                lda rkpf_p \\ cmp m \\ jnz rkpd2
                mvi m,255
rkpd2:           lhld rkpf_b \\ lxi d,6 \\ dad d
                mov b,m \\ mvi m,0                               ; B -- было записей, считаем заново
                lhld rkpf_b \\ lxi d,208 \\ dad d
                shld rkpf_s \\ shld rkpf_d
                inr b
rkpd3:           dcr b \\ rz
                lhld rkpf_s \\ lxi d,4 \\ dad d
                lda rkpf_p \\ cmp m \\ jz rkpd5
                lhld rkpf_s \\ xchg \\ lhld rkpf_d               ; оставить: сдвинуть к началу
                mvi c,16
rkpd4:           ldax d \\ mov m,a \\ inx h \\ inx d \\ dcr c \\ jnz rkpd4
                shld rkpf_d
                lhld rkpf_b \\ lxi d,6 \\ dad d \\ inr m
                jmp rkpd6
rkpd5:           push b                                          ; его запись: стереть файл сохранения
                lhld rkpf_s \\ call rkpf_spath
                call rke_fdel
                pop b
rkpd6:           lhld rkpf_s \\ lxi d,16 \\ dad d \\ shld rkpf_s
                jmp rkpd3

;@ uint8_t *rke_pfget(const char *id, uint8_t p)
; Данные записи игры id (4 знака, A-Z 0-9) игрока p: 11 байт; 0 -- записи нет.
rke_pfget:       sta rkpf_p \\ shld rkpf_id
                lhld rkpf_b \\ lxi d,6 \\ dad d \\ mov c,m
                lhld rkpf_b \\ lxi d,208 \\ dad d
                inr c
rkpg1:           dcr c \\ jz rkpg9
                push h
                xchg \\ lhld rkpf_id \\ xchg
                mvi b,4
rkpg2:           ldax d \\ cmp m \\ jnz rkpg3
                inx h \\ inx d \\ dcr b \\ jnz rkpg2
                lda rkpf_p \\ cmp m \\ jnz rkpg3
                inx h
                pop d
                ret
rkpg3:           pop h
                lxi d,16 \\ dad d
                jmp rkpg1
rkpg9:           lxi h,0
                ret

;@ uint8_t *rke_pfrec(const char *id, uint8_t p)
; То же, но записи нет -- заводится (данные -- нули). 0 -- записей уже 96. В файл -- с rke_pfsave.
rke_pfrec:       call rke_pfget
                mov a,h \\ ora l \\ rnz
                lhld rkpf_b \\ lxi d,6 \\ dad d \\ mov a,m
                cpi RKEPF_RMAX \\ jnc rkpg9
                call rkpf_len
                lhld rkpf_b \\ lxi d,6 \\ dad d \\ inr m
                lhld rkpf_b \\ dad b
                xchg \\ lhld rkpf_id \\ xchg
                mvi c,4
rkpr1:           ldax d \\ mov m,a \\ inx h \\ inx d \\ dcr c \\ jnz rkpr1
                lda rkpf_p \\ mov m,a \\ inx h
                push h
                mvi c,RKE_PFDATA \\ xra a
rkpr2:           mov m,a \\ inx h \\ dcr c \\ jnz rkpr2
                pop h
                ret

;@ uint8_t rke_pfsput(const char *id, const uint8_t *buf, uint16_t len)
; Сохранение игры id текущего игрока: len байт buf -> /PROFILE/ИГРАn.SAV. A = 0 -- записано,
; иначе ошибка (или текущего игрока нет).
rke_pfsput:      push d \\ push b
                call rkpf_cpath
                pop b \\ pop d
                jnc rkpf_put
                mvi a,1
                ret

;@ uint16_t rke_pfsget(const char *id, uint8_t *buf, uint16_t max)
; Прочитать сохранение игры id текущего игрока. HL = байт; $FFFF -- нет сохранения.
rke_pfsget:      push d \\ push b
                call rkpf_cpath
                pop b \\ pop d
                jnc rke_fload
                lxi h,$FFFF
                ret

;@ void rke_pfsdel(const char *id)
; Стереть сохранение игры id текущего игрока (игра пройдена или проиграна).
rke_pfsdel:      call rkpf_cpath
                rc
                jmp rke_fdel

; путь сохранения игры HL для текущего игрока -> HL; CY -- текущего нет
rkpf_cpath:      push h
                call rke_pfwho
                pop h
                cpi 255 \\ stc \\ rz
                sta rkpf_p
; путь сохранения: код игры HL (4 знака), игрок rkpf_p -> HL = "/PROFILE/ИГРАn.SAV"; CY = 0
rkpf_spath:      xchg
                lxi h,rkpf_path + 9
                mvi c,4
rkps1:           ldax d \\ mov m,a \\ inx h \\ inx d \\ dcr c \\ jnz rkps1
                lda rkpf_p \\ ani $0F \\ adi '0'
                cpi '9' + 1 \\ jc rkps2
                adi 7
rkps2:           mov m,a \\ inx h
                mvi m,'.' \\ inx h \\ mvi m,'S' \\ inx h \\ mvi m,'A' \\ inx h \\ mvi m,'V' \\ inx h \\ mvi m,0
                lxi h,rkpf_path
                ora a
                ret

;@ uint8_t rke_pfmenu(void)
; Экран «КТО ИГРАЕТ» (TEXT, текущий режим и шрифт; rke_tmap -- если свой): имена и «НОВЫЙ ИГРОК» --
; ввод имени. Выбранный становится текущим, профиль записывается. A = номер; 255 -- АР2.
rke_pfmenu:      call rke_cls
                lxi h,rkpf_s1 \\ xra a \\ call rke_center
                lda rke_h \\ dcr a \\ lxi h,rkpf_s4 \\ call rke_center
                call rkpf_scr \\ shld rkpf_d
                lxi b,0                                          ; B -- место, C -- сколько в списке
rkpm1:           mov a,b \\ call rke_pfname
                mov a,m \\ ora a \\ jz rkpm3
                push h
                lxi h,rkpf_map \\ mov e,c \\ mvi d,0 \\ dad d \\ mov m,b
                pop h
                xchg \\ lhld rkpf_d \\ xchg
rkpm2:           mov a,m \\ stax d \\ inx h \\ inx d \\ ora a \\ jnz rkpm2
                xchg \\ shld rkpf_d
                inr c
rkpm3:           inr b \\ mov a,b \\ cpi RKE_PFMAX \\ jnz rkpm1
                lhld rkpf_d \\ lxi d,rkpf_s2
rkpm4:           ldax d \\ mov m,a \\ inx h \\ inx d \\ ora a \\ jnz rkpm4
                push b
                mvi a,20 \\ mvi l,3 \\ call rke_locate
                pop b \\ push b
                call rkpf_scr \\ push h
                call rkpf_seli                                   ; E -- строка текущего игрока
                pop h
                mov a,c \\ inr a
                call rke_menu
                pop b
                cpi 255 \\ rz
                cmp c \\ jz rkpm6
                mov e,a \\ mvi d,0 \\ lxi h,rkpf_map \\ dad d \\ mov a,m
rkpm5:           push psw
                call rke_pfset
                call rke_pfsave
                pop psw
                ret
rkpm6:           mov a,c \\ adi 3 \\ mov l,a                     ; новый: строка «НОВЫЙ ИГРОК» -> ввод
                push h
                mvi a,21 \\ lxi d,rkpf_s3 \\ call rke_print
                pop h
                mvi a,26 \\ call rke_locate
                call rkpf_scr
                push h
                mvi a,RKE_PFNLEN \\ call rke_gets
                pop h
                inr a \\ cpi 2 \\ jc rke_pfmenu                  ; 255 (АР2) или пусто -- к списку
                call rke_pfadd
                cpi 255 \\ jnz rkpm5
                lda rke_h \\ sui 3 \\ lxi h,rkpf_s5 \\ call rke_center    ; мест нет
                call rke_waitkey
                jmp rke_pfmenu
; E = строка текущего игрока в списке (rkpf_map, C строк), иначе 0
rkpf_seli:       push b \\ call rke_pfwho \\ pop b
                mov d,a \\ mvi e,0
                mov a,c \\ ora a \\ rz
                lxi h,rkpf_map \\ mov b,c
rkpsl1:          mov a,m \\ cmp d \\ rz
                inx h \\ inr e \\ dcr b \\ jnz rkpsl1
                mvi e,0
                ret
; HL = место под список в буфере (после 96 записей)
rkpf_scr:        lhld rkpf_b \\ lxi d,1744 \\ dad d
                ret

rkpf_s1:         db "КТО ИГРАЕТ", 0
rkpf_s2:         db "НОВЫЙ ИГРОК", 0
rkpf_s3:         db "ИМЯ:            ", 0
rkpf_s4:         db "ВК - ВЫБРАТЬ, АР2 - ВЫХОД", 0
rkpf_s5:         db "16 ИГРОКОВ - МЕСТ НЕТ", 0

