
; Standalone 8080 example in sjasmplus mnemonics.
        org $0000
        di
        ld sp,$71f3
        call rke_finit
        xor a
        call rke_screen
        ld hl,message
        call $f818
        call rke_waitkey
        call rke_done
        call rke_fexit
        jp $f86c

message: db "RK ENGINE / 8080 ASM / PRESS ANY KEY",13,10,0
        include "plat.asm"
        include "file.asm"
