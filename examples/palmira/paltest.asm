; RK Engine Palmira video diagnostic, load at $1000 from Morozov BIOS.
; Space: next page. Enter: 12/16 scanlines. AR2: return to BIOS.
    org $1000

    di
    ld sp,$1000
    ld a,PAL_MEM48
    call pal_config
    ld a,$8A
    ld (PAL_KBD+3),a
    ld hl,test_font
    call pal_font
    ld hl,PAGE_A
    ld e,1
    call fill_page
    ld hl,PAGE_B
    ld e,2
    call fill_page
    call set_mode

main:
    call read_keys
    ld c,a
    ld a,(held)
    cpl
    and c
    ld b,a
    ld a,c
    ld (held),a
    ld a,b
    and 4
    jp nz,quit
    ld a,b
    and 2
    jp nz,toggle_mode
    ld a,b
    and 1
    jp z,main
    ld a,(page)
    xor 1
    ld (page),a
    call page_addr
    call pal_view
    jp main

toggle_mode:
    ld a,(tall)
    xor 1
    ld (tall),a
    call set_mode
    jp main

set_mode:
    call page_addr
    ld a,(tall)
    or a
    ld a,PAL_ROWS12 - 1
    ld b,11
    jp z,pal_video
    ld a,PAL_ROWS16 - 1
    ld b,15
    jp pal_video

page_addr:
    ld hl,PAGE_A
    ld a,(page)
    or a
    ret z
    ld hl,PAGE_B
    ret

; Read Space (PA7/PB7), Enter (PA1/PB2) and AR2 (PA0/PB2).
read_keys:
    ld b,0
    ld a,$7F
    ld (PAL_KBD),a
    ld a,(PAL_KBD+1)
    and $80
    jp nz,.enter
    inc b
.enter:
    ld a,$FD
    ld (PAL_KBD),a
    ld a,(PAL_KBD+1)
    and 4
    jp nz,.ar2
    inc b
    inc b
.ar2:
    ld a,$FE
    ld (PAL_KBD),a
    ld a,(PAL_KBD+1)
    cpl
    and 4
    or b
    ret

quit:
    ld a,PAL_MEM48
    call pal_config
    jp PAL_BIOS

; Alternating bands with opposite diagonal slopes on the two pages.
; The last four font rows appear in 16-line mode.
fill_page:
    ld bc,PAL_BYTES
.loop:
    ld a,l
    and $10
    ld a,0
    jp z,.store
    ld a,e
.store:
    ld (hl),a
    inc hl
    dec bc
    ld a,b
    or c
    jp nz,.loop
    ret

page: db 0
tall: db 0
held: db 0

test_font:
    ds 16,$FF
    db $7F,$7F,$BF,$BF,$DF,$DF,$EF,$EF,$F7,$F7,$FB,$FB,$FD,$FD,$FE,$FE
    db $FE,$FE,$FD,$FD,$FB,$FB,$F7,$F7,$EF,$EF,$DF,$DF,$BF,$BF,$7F,$7F
    ds 125 * 16,$FF
    ASSERT $ - test_font == 128 * 16

    include "../../src/palmira/plat.inc"

PAGE_A EQU $C000 - PAL_BYTES
PAGE_B EQU PAGE_A - PAL_BYTES
    ASSERT $ < PAGE_B
