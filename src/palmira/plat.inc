; Palmira, 48K mode, Morozov BIOS.
PAL_VG       EQU $C000
PAL_DMA      EQU $E000
PAL_KBD      EQU $C200
PAL_TM9      EQU $CE00
PAL_FONT     EQU $D800
PAL_BIOS     EQU $F86C
PAL_MEM48    EQU $80
PAL_SHOW_RAM EQU $40

PAL_STRIDE   EQU 78
PAL_ROWS12   EQU 43
PAL_ROWS16   EQU 32
PAL_BYTES    EQU PAL_STRIDE * PAL_ROWS12

; A = initial configuration. The TM9 register is write-only.
pal_config:
    ld (pal_tm9),a
    ld (PAL_TM9),a
    ret

; Copy the full font (128 glyphs, 16 bytes each) from HL and show it.
; Keep the selected bank, ROM font bits and turbo setting.
pal_font:
    ld a,(pal_tm9)
    and $FF ^ PAL_SHOW_RAM
    call pal_config
    ld de,PAL_FONT
    ld bc,128 * 16
.copy:
    ld a,(hl)
    ld (de),a
    inc hl
    inc de
    dec bc
    ld a,b
    or c
    jp nz,.copy
    ld a,(pal_tm9)
    or PAL_SHOW_RAM
    jp pal_config

; HL = page, A = rows minus one, B = scanlines minus one.
; Both supported modes have 528 scanlines including one retrace row.
pal_video:
    ld c,a
    push bc
    inc c
    push hl
    ld hl,0
    ld de,PAL_STRIDE
.count:
    add hl,de
    dec c
    jp nz,.count
    dec hl
    ld a,h
    or $40
    ld h,a
    ld (pal_count),hl
    pop hl
    pop bc
    call pal_wait
    ld a,$80
    ld (PAL_DMA+8),a
    xor a
    ld (PAL_VG+1),a
    ld a,PAL_STRIDE - 1
    ld (PAL_VG),a
    ld a,c
    ld (PAL_VG),a
    ld a,b
    or $70
    ld (PAL_VG),a
    ld a,$58
    ld (PAL_VG),a
    ld a,$27
    ld (PAL_VG+1),a
    ld a,$80
    ld (PAL_VG+1),a
    ld a,$7F
    ld (PAL_VG),a
    ld (PAL_VG),a
    ; Fall through to show the selected page at the next frame boundary.

; HL = address of the displayed page. Program DMA immediately after sync.
pal_view:
    call pal_wait
    ld a,$80
    ld (PAL_DMA+8),a
    ld a,l
    ld (PAL_DMA+4),a
    ld a,h
    ld (PAL_DMA+4),a
    ld a,(pal_count)
    ld (PAL_DMA+5),a
    ld a,(pal_count+1)
    ld (PAL_DMA+5),a
    ld a,$A4
    ld (PAL_DMA+8),a
    ret

pal_wait:
    ld a,(PAL_VG+1)
.next:
    ld a,(PAL_VG+1)
    and $20
    jp z,.next
    ret

pal_tm9:   db 0
pal_count: dw 0
