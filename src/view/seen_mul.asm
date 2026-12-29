; The two products of seen.c.
;
; int16_t seen_16(int16_t v, int8_t a) __z88dk_callee;    floor(v * a / 128)
; int16_t seen_14(int16_t s, int16_t v) __z88dk_callee;   |s| * (|v| & 0x3FFF) / 16384, cut, with the
;                                                         sign of the product
; Both keep IX and IY.

SECTION BANK_23_H

PUBLIC _seen_16
PUBLIC _seen_14

_seen_16:
    pop bc
    pop hl
    dec sp
    pop de                      ; D: a
    push bc
    ld a,h
    xor d
    push af
    bit 7,h
    jr z,seen_h
    xor a
    sub l
    ld l,a
    sbc a,a
    sub h
    ld h,a
seen_h:
    ld a,d
    or a
    jp p,seen_a
    neg
seen_a:
    ld c,a
    ld d,l
    ld e,a
    mul d,e
    ld l,e
    ld a,d
    ld d,h
    ld e,c
    mul d,e
    add de,a                    ; DE and L: 24 bits
    pop af
    or a
    jp p,seen_up
    xor a                       ; below 0: turn all 24 bits round before the shift
    sub l
    ld l,a
    ld a,0
    sbc a,e
    ld e,a
    ld a,0
    sbc a,d
    ld d,a
seen_up:
    sla l
    rl e
    rl d
    ex de,hl
    ret

_seen_14:
    pop bc
    pop hl
    pop de
    push bc
    ld a,h
    xor d
    push af
    bit 7,h
    jr z,fine_h
    xor a
    sub l
    ld l,a
    sbc a,a
    sub h
    ld h,a
fine_h:
    bit 7,d
    jr z,fine_d
    xor a
    sub e
    ld e,a
    sbc a,a
    sub d
    ld d,a
fine_d:
    ld a,d
    and 0x3F
    ld b,a
    ld c,e                      ; HL * BC
    ld d,l
    mul d,e
    ld a,d
    ld e,c
    ld d,h
    mul d,e
    add de,a
    push de
    ld d,l
    ld e,b
    mul d,e
    ex (sp),hl
    add hl,de
    pop de
    ld e,b
    mul d,e
    ld a,h
    add de,a
    ld a,l
    rla
    rl e
    rl d
    rla
    rl e
    rl d
    pop af
    ex de,hl
    ret p
    xor a
    sub l
    ld l,a
    sbc a,a
    sub h
    ld h,a
    ret
