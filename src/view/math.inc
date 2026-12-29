; The arithmetic of bank `view` and of page `fill`, which both have a copy. points.asm says what each does.
; It needs the pages of tables in MMU2 and MMU3.

defc SINES = 0x59C0             ; picture.h has these places
defc OVERS = 0x5C
defc _eye_m = 0x6700            ; look_t
defc _zoom = 0x6712
defc _from_ship_x = 0x6714
defc _from_ship_z = 0x6716

_scale:
    pop bc
    pop hl
    pop de
    push bc
; HL = HL * DE / 16384, to the nearest. DE is at most 16384 either way. Changes all but IX and IY.
; With 4 * DE the result is the upper half of the product, so nothing has to be shifted at the end.
scale_go:
    ld a,d
    or e
    jr z,scale_none
    ld a,h
    xor d
    ex af,af'
    ex de,hl
    bit 7,h
    jr z,scale_h
    xor a
    sub l
    ld l,a
    sbc a,a
    sub h
    ld h,a
scale_h:
    add hl,hl
    add hl,hl
    ld b,h
    ld c,l                      ; BC: 4 * its size. 16384 gives a carry
    ex de,hl
    jr c,scale_same
    bit 7,h
    jr z,scale_d
    xor a
    sub l
    ld l,a
    sbc a,a
    sub h
    ld h,a
scale_d:
    ld d,l
    ld e,c
    mul d,e
    ld a,d
    ld d,h
    ld e,c
    mul d,e
    add de,a
    ld c,h
    ex de,hl                    ; HL: the middle bytes, E: the low byte of the number, C: its high one
    ld d,b
    mul d,e
    add hl,de
    ld d,b
    ld e,c
    mul d,e
    jr nc,scale_mid
    inc d
scale_mid:
    ld a,h
    add de,a
    bit 7,l
    jr z,scale_near
    inc de
scale_near:
    ex de,hl
    ex af,af'
    ret p
scale_minus:
    xor a
    sub l
    ld l,a
    sbc a,a
    sub h
    ld h,a
    ret
scale_same:                     ; 1 or -1: the number, or that below 0
    ex af,af'
    xor h                       ; the sign of the other one
    ret p
    jr scale_minus
scale_none:
    ld h,a
    ld l,a
    ret

_along:
    ld a,(_view_part)
    ld c,a
    ld b,h
    ld d,l
    ld e,c
    mul d,e
    ld a,d                      ; the low byte's share
    ld d,b
    ld e,c
    mul d,e
    bit 7,b
    jr z,along_up
    ld l,a
    ld a,d
    sub c
    ld d,a
    ld a,l
along_up:
    add de,a
    ex de,hl
    ret

_sine16:
    ld c,l                      ; the part of a step
    ld l,h
    ld h,0
    add hl,hl
    ld de,SINES
    add hl,de
    ld e,(hl)
    inc hl
    ld d,(hl)
    inc hl
    ld a,c
    or a
    jr z,sine_whole
    ld a,(hl)
    inc hl
    ld h,(hl)
    ld l,a
    or a
    sbc hl,de                   ; the step, -402 to 402
    push de
    bit 7,h
    jr nz,sine_down
    ld d,l
    ld e,c
    mul d,e
    ld a,d
    bit 0,h
    ld h,0
    jr z,sine_up
    ld l,c
    add hl,a
    jr sine_add
sine_up:
    ld l,a
sine_add:
    pop de
    add hl,de
    ret
sine_down:
    xor a
    sub l
    ld l,a
    sbc a,a
    sub h
    ld h,a
    ld d,l
    ld e,c
    mul d,e
    ld a,d
    bit 0,h
    ld h,0
    jr z,sine_low
    ld l,c
    add hl,a
    jr sine_sub
sine_low:
    ld l,a
sine_sub:
    ex de,hl
    pop hl
    or a
    sbc hl,de
    ret
sine_whole:
    ex de,hl
    ret

; BC = 65536 * 512 / m for the depth HL, with m = HL / 2^e from 512 to 1023, and IXL = e + 1. Keeps DE.
depth:
    ld a,h
    cp 4
    jr c,depth_near
    ld b,4                      ; most are from 0x2000 to 0x3FFF: they have been made as large as they can be
    cp 32
    jr c,depth_middle
    cp 64
    jr c,depth_shift
    inc b
    jr depth_shift
depth_middle:
    dec b
    cp 16
    jr nc,depth_shift
    dec b
    cp 8
    jr nc,depth_shift
    dec b
depth_shift:
    ex de,hl
    bsrl de,b
    ex de,hl
    ld a,b
    inc a
    ld ixl,a
    jr depth_ready
depth_near:
    ld b,1
depth_loop:
    ld a,h
    cp 2
    jr nc,depth_small
    add hl,hl
    dec b
    jr depth_loop
depth_small:
    ld ixl,b
depth_ready:
    ld a,h
    and 1
    or OVERS
    ld h,a
    ld c,(hl)
    set 1,h
    ld b,(hl)                   ; BC: 65536 * 512 / it
    ret

_ratio:
    pop bc
    pop de                      ; v
    pop hl                      ; z
    push bc
    push ix
    push iy
    call depth
    call divide
    pop iy
    pop ix
    ex de,hl
    ret

; DE = DE * BC / 65536 / 2^(IXL), to the nearest, at most 8191 either way. Bit 7 of IYL is set when it was more.
divide:
    ld a,d
    ld ixh,a
    or a
    jp p,divide_up
    xor a
    sub e
    ld e,a
    sbc a,a
    sub d
    ld d,a
divide_up:
    ld h,d
    ld l,e
    ld e,c
    mul d,e
    ex de,hl                    ; HL the high byte by C, DE the number
    push de
    ld d,e
    ld e,b
    mul d,e
    add hl,de
    pop de
    ld e,b
    mul d,e
    ld a,h
    jr nc,divide_mid
    inc d
divide_mid:
    add de,a                    ; DE and L are the upper 24 bits
    ld a,ixl
    or a
    jr z,divide_whole
    jp m,divide_left
    dec a
    ld b,a
    bsrl de,b
    srl d
    rr e
    jr nc,divide_limit
    inc de
    jr divide_limit
divide_whole:
    sla l
    jr nc,divide_limit
    inc de
    jr divide_limit
divide_left:
    neg
    ld b,a
divide_double:
    sla l
    rl e
    rl d
    ld a,d
    cp 0x20
    jr nc,divide_most
    djnz divide_double
divide_limit:
    ld a,d
    cp 0x20
    jr c,divide_sign
divide_most:
    ld de,0x1FFF
    ld a,iyl
    or 0x80
    ld iyl,a
divide_sign:
    ld a,ixh
    or a
    ret p
    xor a
    sub e
    ld e,a
    sbc a,a
    sub d
    ld d,a
    ret


; DE = D * E, with signs. Keeps BC.
product_small:
    ld h,d
    ld l,e
    mul d,e
    ld a,d
    bit 7,h
    jr z,small_e
    sub l
small_e:
    bit 7,l
    jr z,small_put
    sub h
small_put:
    ld d,a
    ret

