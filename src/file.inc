; FILE.INC -- RKE, модуль "файлы": загрузить и сохранить файл целиком, удалить, создать папку. Нужен PLAT.INC.
; Два устройства, выбираются сами (rke_finit): РК+PeaceDOS -- дисковые примитивы ПЗУ $E03F-$E048, текущий диск ОС
; (HDD, RK NET, USB, карта CF); простой РК-86 с SD BIOS (vinxru / А. Морозов) -- карта SD. Нет ни того, ни другого --
; ошибка. Версия 2 (2026-11-20). Описание: doc/06_FILE.md.
;
; У контроллера открыт один файл. Путь -- как в шелле (относительно текущей папки или от корня), до 30 знаков,
; имена 8.3 из A-Z и 0-9. Протокол -- как у CC (cc/rk/ccio.inc): $20 открыть на чтение, $22 создать заново и
; писать, $24 закрыть; DEV_READ кладёт в TMP: статус (0 -- ещё, 4 -- последний кусок), длину, данные.

RKEF_TMP         equ $7621
RKEF_PTR         equ $7604
RKEF_CWD         equ $75C0           ; BUFFER_PATH ОС: текущая папка от корня ("/" или "/GAMES/CARDS")
RKEF_DNAME       equ $E03F
RKEF_READ        equ $E042
RKEF_WRITE       equ $E045
RKEF_CMD1        equ $E048

;@ uint16_t rke_fload(const char *path, uint8_t *buf, uint16_t max)
; Прочитать файл path в buf, не больше max байт (лишнее отбрасывается). HL = прочитано байт,
; $FFFF -- нет файла или ошибка диска.
rke_fload:       push h
                xchg \\ shld rkef_buf
                mov h,b \\ mov l,c \\ shld rkef_max
                lxi h,0 \\ shld rkef_n \\ shld rkef_sk
                call rkef_dev
                pop h
                cpi 2 \\ jz rkef_jl
                cpi 1 \\ jnz rkefl9
rkefl0:          mvi a,$20 \\ call rkef_name
                jc rkefl9 \\ ora a \\ jnz rkefl9
rkefl1:          call RKEF_READ \\ jc rkefl8
                lda RKEF_TMP \\ mov b,a
                ora a \\ jz rkefl2
                cpi 4 \\ jnz rkefl8
rkefl2:          lda RKEF_TMP+1 \\ ora a \\ jz rkefl7
                mov c,a
                lxi d,RKEF_TMP+2
                push b
rkefl3:          lhld rkef_sk \\ mov a,h \\ ora l \\ jz rkefl5      ; rke_fread: сначала пропустить pos байт
                dcx h \\ shld rkef_sk \\ jmp rkefl4
rkefl5:          lhld rkef_max \\ mov a,h \\ ora l \\ jz rkefl4
                dcx h \\ shld rkef_max
                lhld rkef_buf \\ ldax d \\ mov m,a \\ inx h \\ shld rkef_buf
                lhld rkef_n \\ inx h \\ shld rkef_n
rkefl4:          inx d \\ dcr c \\ jnz rkefl3
                pop b
                mov a,b \\ ora a \\ jz rkefl1           ; статус 0 -- будут ещё куски
rkefl7:          mvi a,$24 \\ call RKEF_CMD1
                lhld rkef_n
                ret
rkefl8:          mvi a,$24 \\ call RKEF_CMD1
rkefl9:          lxi h,$FFFF
                ret

;@ void rke_fpos(uint16_t pos)
; С какого байта файла читать rke_fread (до 64 КБ).
rke_fpos:        shld rkef_ps
                ret

;@ uint16_t rke_fread(const char *path, uint8_t *buf, uint16_t len)
; Прочитать len байт файла path с позиции rke_fpos в buf. HL = прочитано (меньше len -- конец файла), $FFFF -- нет
; файла. SD BIOS -- переход на позицию; PeaceDOS -- чтение с начала, первые pos байт отбрасываются (медленнее).
rke_fread:       push h
                xchg \\ shld rkef_buf
                mov h,b \\ mov l,c \\ shld rkef_max
                lxi h,0 \\ shld rkef_n
                lhld rkef_ps \\ shld rkef_sk
                call rkef_dev
                pop h
                cpi 2 \\ jz rkef_jr
                cpi 1 \\ jz rkefl0
                jmp rkefl9

;@ uint8_t rke_fsave(const char *path, const uint8_t *buf, uint16_t len)
; Записать len байт из buf в файл path (создать заново). A = 0 -- записан, иначе ошибка.
rke_fsave:       push h
                xchg \\ shld rkef_buf
                mov h,b \\ mov l,c \\ shld rkef_max
                call rkef_dev
                pop h
                cpi 2 \\ jz rkef_js
                cpi 1 \\ jnz rkefs9
                mvi a,$22 \\ call rkef_name
                jc rkefs9 \\ ora a \\ jnz rkefs9
rkefs1:          lhld rkef_max \\ mov a,h \\ ora l \\ jz rkefs7
                mvi d,64                                 ; кусками по 64 байта
                mov a,h \\ ora a \\ jnz rkefs2
                mov a,l \\ cpi 64 \\ jnc rkefs2
                mov d,a
rkefs2:          mov a,l \\ sub d \\ mov l,a \\ mov a,h \\ sbi 0 \\ mov h,a \\ shld rkef_max
                lhld rkef_buf \\ shld RKEF_PTR
                push d
                call RKEF_WRITE
                pop d
                jc rkefs8 \\ ora a \\ jnz rkefs8
                lhld rkef_buf \\ mov e,d \\ mvi d,0 \\ dad d \\ shld rkef_buf
                jmp rkefs1
rkefs7:          mvi a,$24 \\ call RKEF_CMD1
                jc rkefs9
                ret                                      ; A -- статус закрытия, 0 -- хорошо
rkefs8:          mvi a,$24 \\ call RKEF_CMD1
rkefs9:          mvi a,1
                ret

;@ uint8_t rke_fdel(const char *path)
; Удалить файл path. A = 0 -- удалён, иначе код контроллера (3 -- нет файла) или 1.
rke_fdel:        mvi a,$25 \\ jmp rkef_cmd

;@ uint8_t rke_fmkdir(const char *path)
; Создать папку path (без '/' в конце). A = 0 -- создана, 6 -- уже есть, иначе ошибка. На HDD папки
; появляются сами с первым файлом (ответ 0), на NET -- настоящие.
rke_fmkdir:      mvi a,$29
rkef_cmd:        push psw \\ push h
                call rkef_dev \\ mov b,a
                pop h \\ pop psw
                dcr b \\ jz rkefc1
                dcr b \\ jz rkef_jc                              ; SD BIOS (rke_finit)
rkefc9:          mvi a,1
                ret
rkefc1:          call rkef_name
                rnc
                jmp rkefc9
; входы SD BIOS: ставит rke_finit (иначе SD-кода в программе нет -- x80cc берёт только нужные процедуры)
rkef_jl:         jmp rkefl9
rkef_jr:         jmp rkefl9
rkef_js:         jmp rkefs9
rkef_jc:         jmp rkefc9
; устройство (A = 1 ПЗУ PeaceDOS, 3 -- нет; 2 -- SD BIOS, если звали rke_finit)
rkef_dev:        lda rkef_md \\ ora a \\ rnz
                call rke_os \\ ora a \\ mvi a,1 \\ jnz rkefd1
                mvi a,3
rkefd1:          sta rkef_md
                ret
rkef_md:         db 0                                    ; устройство: 0 -- ещё не смотрели

; путь HL -> TMP+1 (не с '/' -- впереди текущая папка ОС, BUFFER_PATH $75C0, от корня), команда A ->
; DEV_NAMECMD: A статус, CY -- нет обмена. Контроллер сам текущую папку не знает (2026-11-19: "T.DAT" ложился в корень)
rkef_name:       push psw
                lxi d,RKEF_TMP+1
                mov a,m \\ cpi '/' \\ jz rkefn2
                push h
                lxi h,RKEF_CWD
rkefn0:          mov a,m \\ ora a \\ jz rkefn3
                stax d \\ inx h \\ inx d \\ jmp rkefn0
rkefn3:          dcx d \\ ldax d \\ inx d                ; папка кончается на '/' (корень) -- второй не нужен
                cpi '/' \\ jz rkefn4
                mvi a,'/' \\ stax d \\ inx d
rkefn4:          pop h
rkefn2:
rkefn1:          mov a,m \\ stax d \\ inx h \\ inx d \\ ora a \\ jnz rkefn1
                pop psw
                jmp RKEF_DNAME

rkef_buf:        dw 0
rkef_ps:         dw 0                                    ; rke_fpos
rkef_sk:         dw 0                                    ; пропустить байт (rke_fread)
rkef_max:        dw 0
rkef_n:          dw 0

;@ uint8_t rke_finit(void)
; Включить SD BIOS (простой РК-86 с SD-контроллером vinxru) и сказать, какое устройство: 1 -- ПЗУ PeaceDOS, 2 -- SD BIOS,
; 3 -- нет. Программа для РК-86 зовёт её первой: без вызова FILE знает только PeaceDOS (и SD-кода в программе нет);
; папка программы (для путей без '/') берётся из имени, которое SD BIOS держит в ОЗУ ($71F3 у версии для РК-86),
; а программа может его затереть. SD BIOS ищется по коду своего входа (PUSH H / LXI H,таблица / ADD L / MOV L,A /
; MOV L,M / XTHL / RET) в $7000-$75FF.
rke_finit:       call rke_os \\ ora a \\ mvi a,1 \\ jnz rkfi9
                lxi h,$7000
rkfi1:           mov a,m \\ cpi $E5 \\ jnz rkfi2
                push h
                inx h \\ mov a,m \\ cpi $21 \\ jnz rkfi3
                inx h \\ inx h \\ inx h
                lxi d,rkef_sig \\ mvi b,5
rkfi4:           ldax d \\ cmp m \\ jnz rkfi3
                inx h \\ inx d \\ dcr b \\ jnz rkfi4
                pop h \\ shld rkef_sd
                call rkef_self
                lxi h,rkefl_sd \\ shld rkef_jl+1                  ; входы FILE -> SD
                lxi h,rkefr_sd \\ shld rkef_jr+1
                lxi h,rkefs_sd \\ shld rkef_js+1
                lxi h,rkefc_sd \\ shld rkef_jc+1
                mvi a,2 \\ jmp rkfi9
rkfi3:           pop h
rkfi2:           inx h \\ mov a,h \\ cpi $76 \\ jnz rkfi1
                mvi a,3
rkfi9:           sta rkef_md
                ret
; SD: удалить (A=$25 -> 2, D=100) или папка (2, D=2); HL путь
rkefc_sd:        cpi $25 \\ mvi d,100 \\ jz rkfc2
                mvi d,2
rkfc2:           push d \\ call rkef_sdname \\ pop d \\ rc
                mvi a,2 \\ jmp rkef_call
; папка программы: SD BIOS пускает её с LXI B,вход / LXI D,имя -- ищем это место, имя до последнего '/' -> rkef_dir
rkef_self:       xra a \\ sta rkef_dir
                lhld rkef_sd \\ xchg
                lxi h,$7000
rksf1:           mov a,m \\ cpi $01 \\ jnz rksf2
                inx h \\ mov a,m \\ cmp e \\ jnz rksf3
                inx h \\ mov a,m \\ cmp d \\ jnz rksf4
                inx h \\ mov a,m \\ cpi $11 \\ jnz rksf5
                inx h \\ mov a,m \\ inx h \\ mov h,m \\ mov l,a ; HL = имя
                lxi d,rkef_dir \\ lxi b,0                        ; B -- длина, C -- длина до последнего '/'
rksf6:           mov a,m \\ ora a \\ jz rksf8
                cpi $20 \\ jc rksf9 \\ cpi $7F \\ jnc rksf9      ; не похоже на имя -- без папки
                stax d \\ inx d \\ inx h \\ inr b
                cpi '/' \\ jnz rksf7
                mov c,b
rksf7:           mov a,b \\ cpi 47 \\ jc rksf6
rksf9:           xra a \\ sta rkef_dir
                ret
rksf8:           lxi h,rkef_dir \\ mvi b,0 \\ dad b \\ mvi m,0
                ret
rksf5:           dcx h
rksf4:           dcx h
rksf3:           dcx h
rksf2:           inx h \\ mov a,h \\ cpi $76 \\ jnz rksf1
                ret
; имя для SD BIOS: HL путь -> HL = rkef_pb: с '/' -- от корня (без '/'), иначе папка программы + путь
rkef_sdname:     lxi d,rkef_pb \\ mvi b,63
                mov a,m \\ cpi '/' \\ jz rksn3
                push h
                lxi h,rkef_dir
                mov a,m \\ cpi '/' \\ jnz rksn1
                inx h
rksn1:           mov a,m \\ ora a \\ jz rksn2
                stax d \\ inx h \\ inx d \\ dcr b \\ jmp rksn1
rksn2:           pop h \\ jmp rksn4
rksn3:           inx h
rksn4:           mov a,m \\ ora a \\ jz rksn_end
                 inr b \\ dcr b \\ jz rksn_bad
                 stax d \\ inx h \\ inx d \\ dcr b \\ jmp rksn4
rksn_end:        stax d \\ lxi h,rkef_pb \\ ret
rksn_bad:        mvi a,254 \\ stc \\ ret

rkef_call:       push h
                lhld rkef_sd
                xthl
                ret
; SD: прочитать -- открыть (2, D=0), читать (4, HL сколько, DE куда) -> HL прочитано
rkefl_sd:        call rkef_sdname \\ jc rkefl9
                mvi d,0 \\ mvi a,2 \\ call rkef_call
                ora a \\ jnz rkefl9
rkfls2:          lhld rkef_buf \\ xchg
                lhld rkef_max
                mvi a,4 \\ call rkef_call
                ora a \\ rz
                jmp rkefl9
; SD: с позиции -- открыть, перейти (3, B=0, DE:HL), читать
rkefr_sd:        call rkef_sdname \\ jc rkefl9
                mvi d,0 \\ mvi a,2 \\ call rkef_call
                ora a \\ jnz rkefl9
                lhld rkef_sk \\ lxi d,0 \\ mvi b,0
                mvi a,3 \\ call rkef_call
                ora a \\ jnz rkefl9
                jmp rkfls2
; SD: записать -- удалить старый (2, D=100: Create на существующий файл -- ошибка 8), создать (2, D=1), писать
; (5, HL сколько, DE откуда), конец файла (5, HL=0)
rkefs_sd:        call rkef_sdname \\ rc
                push h
                mvi d,100 \\ mvi a,2 \\ call rkef_call
                pop h
                mvi d,1 \\ mvi a,2 \\ call rkef_call
                ora a \\ rnz
                lhld rkef_max \\ mov a,h \\ ora l \\ jz rkfss1
                xchg \\ lhld rkef_buf \\ xchg
                mvi a,5 \\ call rkef_call
                ora a \\ rnz
rkfss1:          lxi h,0
                mvi a,5 \\ jmp rkef_call
;@ void rke_fexit(void)
; Выход в оболочку SD BIOS (BOOT/SHELL.RK; экран она ставит сама). Не SD (или без rke_finit) -- просто возврат:
; дальше программа выходит, как умеет (Монитор, ОС).
rke_fexit:       lda rkef_md \\ cpi 2 \\ rnz
                lxi h,rkef_shl \\ lxi d,rkef_shl + 13           ; имя, командная строка -- пустая
                xra a \\ jmp rkef_call                          ; 0 -- Exec, не возвращается
rkef_shl:        db "BOOT/SHELL.RK", 0
rkef_sig:        db $85, $6F, $6E, $E3, $C9
rkef_sd:         dw 0                                    ; вход SD BIOS
rkef_dir:        ds 48                                   ; SD: папка программы ("GAMES/" или пусто)
rkef_pb:         ds 64                                   ; SD: путь для BIOS


RKE_SD_BADPATH   equ 254          ;# normalized SD path would exceed 63 bytes
RKE_SD_NO_BIOS   equ 255          ;# SD-only operation without rke_finit() == 2
RKE_SD_DIR_SIZE equ 20           ;# packed directory record returned by SD BIOS

;@ uint16_t rke_sd_list(const char *directory, uint8_t *entries, uint16_t capacity)
; Directory, not a file mask. ":" continues a listing. Each record is 20 bytes.
; HL = records, $FFFF on error. BIOS status 10 is a full batch, not a read error.
rke_sd_list:    mov a,b \\ ora c \\ jz rkesdl0
                lda rkef_md \\ cpi 2 \\ jnz rkefl9
                push b \\ push d
                mov a,m \\ cpi ':' \\ jz rkesdl_call
                call rkef_sdname \\ jc rkesdl_err
                mov a,m \\ ora a \\ jz rkesdl_call
                dcx d \\ ldax d \\ cpi '/' \\ jnz rkesdl_call
                xra a \\ stax d
rkesdl_call:    pop d \\ pop b
                push h
                mov h,b \\ mov l,c
                mov b,d \\ mov c,e
                xchg \\ pop h
                mvi a,1 \\ call rkef_call
                ora a \\ rz \\ cpi 10 \\ rz
                jmp rkefl9
rkesdl_err:     pop d \\ pop b \\ jmp rkefl9
rkesdl0:        lxi h,0 \\ ret

;@ uint8_t rke_sd_size(const char *path, uint8_t *size_le)
; On success writes the 32-bit size in little-endian order.
rke_sd_size:    lda rkef_md \\ cpi 2 \\ jnz rkesd_no
                push d
                call rkef_sdname \\ jc rkesdz_err
                mvi d,0 \\ mvi a,2 \\ call rkef_call
                ora a \\ jnz rkesdz_err
                lxi h,0 \\ lxi d,0 \\ mvi b,100
                mvi a,3 \\ call rkef_call
                ora a \\ jnz rkesdz_err
                mov b,h \\ mov c,l \\ pop h
                mov m,c \\ inx h \\ mov m,b \\ inx h
                mov m,e \\ inx h \\ mov m,d
                xra a \\ ret
rkesdz_err:     pop d \\ ret

;@ uint8_t rke_sd_move(const char *from, const char *to)
; Status zero means success. Destination is never deleted by RKE.
rke_sd_move:    lda rkef_md \\ cpi 2 \\ jnz rkesd_no
                push d
                call rkef_sdname \\ jc rkesdz_err
                lxi d,rkesd_movebuf
rkesdm_copy:    mov a,m \\ stax d
                inx h \\ inx d \\ ora a \\ jnz rkesdm_copy
                pop h \\ call rkef_sdname \\ rc
                xchg \\ lxi h,rkesd_movebuf
                mvi a,6 \\ jmp rkef_call
rkesd_no:       mvi a,255 \\ ret
rkesd_movebuf:  ds 64
