;=========================================================================
; synthkernel - the ColecoVision side of a synth: samples at an even 182 T
; (19,668 a second on the console), through the three tones as a DAC, and
; one free port write after each, for the screen and the noise channel.
;
; The cart serves it as it serves gbkernel.asm (cvframes.c): this image at
; $8000, a list at $9000, the reports in the address of a read at $FF80+,
; and $FFF0+seq for the next list. Only the list is different: no commands,
; just N packets in a row.
;
;   packet 0 .. N-SPECIAL-1     t0 t1 t2 port data     5 bytes
;   the last SPECIAL packets    t0 t1 t2               3 bytes
;
; t0-t2: the PSG's volume bytes ($90|a, $B0|a, $D0|a). port, data: $BE/$BF
; the VDP, $FF the PSG's noise, $00 nothing. The last packets' free time is
; where the kernel reads both controllers, reports them and takes the next
; list, so every sample is the same 182 T apart.
;
; T count the ColecoVision's wait on each M1, and 29 T of READY on each PSG
; write (MAME 0.288 has 28.1). A free write to the PSG puts the next sample
; 29 T late, once.
;
; No interrupts: the VDP's NMI stays off. VRAM writes are 182 T apart.
;=========================================================================
                DEVICE  NOSLOT64K
PSG             EQU     0xFF
VDP_DATA        EQU     0xBE
VDP_CTRL        EQU     0xBF
KEY_MODE        EQU     0x80
JOY_MODE        EQU     0xC0
CTRL1           EQU     0xFC
CTRL2           EQU     0xFF
LIST            EQU     0x9000
J1              EQU     0x7000
J2              EQU     0x7001
K1              EQU     0x7002
K2              EQU     0x7003
SEQ             EQU     0x7004

        IFNDEF N
N               EQU     128
        ENDIF
SPECIAL         EQU     23

                ORG     0x8000
                DB      0x55,0xAA               ; skip the BIOS title screen
                DW      0,0,0,0
                DW      start
                DUP     7
                ret
                nop
                nop
                EDUP
                retn                            ; $8021: no NMI is on
                nop
                DB      "SYNTH/SD CART/2026",0

start:          di
                ld      sp,0x7300
                im      1
                ld      hl,psg_regs
                ld      b,psg_end-psg_regs
                ld      c,PSG
                otir
                call    vdp_init
                xor     a
                ld      (SEQ),a
                out     (JOY_MODE),a
                ld      d,0xFF                  ; DE: the reports' addresses, $FFxx
                ld      a,(0xFFF0)              ; the first list
                ld      hl,LIST
                jp      block

                MACRO   SAMPLE                  ; 8 + 3 * 47
                ld      c,PSG
                outi
                outi
                outi
                ENDM

block:          ld      c,PSG
first:          outi
                outi
                outi
                ld      c,(hl)                  ; 8
                inc     hl                      ; 7
                outi                            ; 18
                DUP     N-SPECIAL-1
                SAMPLE
                ld      c,(hl)
                inc     hl
                outi
                EDUP

; each of these is 33 T after its sample
                SAMPLE                          ; 1
                in      a,(CTRL1)               ; 12  joystick 1: bits 0-3, left fire bit 6
                ld      (J1),a                  ; 14
                inc     sp                      ; 7
                SAMPLE                          ; 2
                and     0x0F                    ; 8
                or      0xC0                    ; 8
                ld      e,a                     ; 5
                out     (0),a                   ; 12
                SAMPLE                          ; 3
                ld      a,(de)                  ; 8   report it
                in      a,(CTRL2)               ; 12
                jr      $+2                     ; 13
                SAMPLE                          ; 4
                ld      (J2),a                  ; 14
                and     0x0F                    ; 8
                jp      $+3                     ; 11
                SAMPLE                          ; 5
                or      0x80                    ; 8
                ld      e,a                     ; 5
                ld      a,(de)                  ; 8
                out     (KEY_MODE),a            ; 12
                SAMPLE                          ; 6
                in      a,(CTRL1)               ; keypad 1: bits 0-3, right fire bit 6
                ld      (K1),a
                dec     sp
                SAMPLE                          ; 7
                and     0x0F
                or      0xE0
                ld      e,a
                out     (0),a
                SAMPLE                          ; 8
                ld      a,(de)
                in      a,(CTRL2)
                jr      $+2
                SAMPLE                          ; 9
                ld      (K2),a
                and     0x0F
                jp      $+3
                SAMPLE                          ; 10
                or      0xA0
                ld      e,a
                ld      a,(de)
                out     (JOY_MODE),a

                MACRO   FIRES joy,key,base      ; 5 packets
                SAMPLE
                ld      a,(joy)                 ; 14
                rlca                            ; 5
                inc     sp                      ; 7
                dec     sp                      ; 7
                SAMPLE
                rlca                            ; 5
                and     1                       ; 8
                ld      e,a                     ; 5
                nop                             ; 15
                nop
                nop
                SAMPLE
                ld      a,(key)
                rlca
                inc     sp
                dec     sp
                SAMPLE
                rlca                            ; 5
                rlca                            ; 5
                and     2                       ; 8
                or      e                       ; 5
                nop                             ; 10
                nop
                SAMPLE
                or      base                    ; 8
                ld      e,a                     ; 5
                ld      a,(de)                  ; 8
                out     (0),a                   ; 12
                ENDM

                FIRES   J1,K1,0xD0              ; 11-15
                FIRES   J2,K2,0x90              ; 16-20

                SAMPLE                          ; 21
                ld      a,(SEQ)                 ; 14
                inc     a                       ; 5
                ld      (SEQ),a                 ; 14
                SAMPLE                          ; 22
                and     0x0F
                or      0xF0
                ld      e,a
                out     (0),a
                SAMPLE                          ; 23: 41 T, with the next block's ld c (c is the PSG already)
                ld      a,(de)                  ; 8   the cart puts the next list at $9000
                ld      hl,LIST                 ; 11
                jp      again                   ; 11
again:          jp      first                   ; 11

; tones parked at a period of 1 and silent, noise off
psg_regs:       DB      0x81,0x00, 0xA1,0x00, 0xC1,0x00, 0x9F,0xBF,0xDF,0xFF
psg_end:

vdp_init:       ld      hl,vdp_regs
                ld      b,16
                ld      c,VDP_CTRL
                otir
                xor     a                       ; clear all 16K
                out     (VDP_CTRL),a
                ld      a,0x40
                out     (VDP_CTRL),a
                ld      de,0x4000
.clr:           xor     a
                out     (VDP_DATA),a
                dec     de
                ld      a,d
                or      e
                jr      nz,.clr
                xor     a                       ; $1B00: no sprites
                out     (VDP_CTRL),a
                ld      a,0x1B | 0x40
                out     (VDP_CTRL),a
                ld      a,0xD0
                out     (VDP_DATA),a
                ret

; Graphics II, the display on, NMI off; names $1800, colours $2000, patterns
; $0000, sprite attributes $1B00, sprite patterns $3800, backdrop black
vdp_regs:       DB      0x02,0x80, 0xC0,0x81, 0x06,0x82, 0xFF,0x83
                DB      0x03,0x84, 0x36,0x85, 0x07,0x86, 0x01,0x87

                ASSERT  $ <= LIST
                DISPLAY "kernel ends at ",/H,$
                SAVEBIN "synthkernel.bin",0x8000,0x4000
