; For the banks `keep` and `view`, which both have a copy. It needs math.inc.

; void turn_make(int16_t *m, uint16_t head, uint16_t pitch, uint16_t roll) __z88dk_callee;
; From sines and cosines of the three: what turns the world to a view. test/view/twin.c has it in C.
_turn_make:
    pop bc
    pop de
    ld (turn_to),de
    pop hl
    pop de
    ld (turn_p),de
    pop de
    ld (turn_r),de
    push bc
    ld de,turn_s
    call turn_sines
    ld hl,(turn_p)
    ld de,(turn_r)
    ld a,h
    or l
    or d
    or e
    jr nz,turn_all
    ld hl,(turn_c)
    call turn_put
    call turn_none
    ld hl,(turn_s)
    call turn_minus
    call turn_put
    call turn_none
    ld hl,16384
    call turn_put
    call turn_none
    ld hl,(turn_s)
    call turn_put
    call turn_none
    ld hl,(turn_c)
    jp turn_put
turn_all:
    ld de,turn_p
    call turn_sines
    ld hl,(turn_r)
    ld de,turn_r
    call turn_sines
    ld hl,(turn_p)
    ld de,(turn_s)
    call scale_go
    call turn_minus
    ld (turn_a),hl
    ld hl,(turn_p)
    ld de,(turn_c)
    call scale_go
    call turn_minus
    ld (turn_b),hl
    ld hl,(turn_r)
    ld de,(turn_a)
    call scale_go
    push hl
    ld hl,(turn_r + 2)
    ld de,(turn_c)
    call scale_go
    pop de
    or a
    sbc hl,de
    call turn_put
    ld hl,(turn_r)
    ld de,(turn_p + 2)
    call scale_go
    call turn_minus
    call turn_put
    ld hl,(turn_r)
    ld de,(turn_b)
    call scale_go
    push hl
    ld hl,(turn_r + 2)
    ld de,(turn_s)
    call scale_go
    pop de
    add hl,de
    call turn_minus
    call turn_put
    ld hl,(turn_r)
    ld de,(turn_c)
    call scale_go
    push hl
    ld hl,(turn_r + 2)
    ld de,(turn_a)
    call scale_go
    pop de
    add hl,de
    call turn_put
    ld hl,(turn_r + 2)
    ld de,(turn_p + 2)
    call scale_go
    call turn_put
    ld hl,(turn_r)
    ld de,(turn_s)
    call scale_go
    push hl
    ld hl,(turn_r + 2)
    ld de,(turn_b)
    call scale_go
    pop de
    or a
    sbc hl,de
    call turn_put
    ld hl,(turn_p + 2)
    ld de,(turn_s)
    call scale_go
    call turn_put
    ld hl,(turn_p)
    call turn_put
    ld hl,(turn_p + 2)
    ld de,(turn_c)
    call scale_go
turn_put:
    ex de,hl
    ld hl,(turn_to)
    ld (hl),e
    inc hl
    ld (hl),d
    inc hl
    ld (turn_to),hl
    ret
turn_none:
    ld hl,0
    jr turn_put
turn_minus:
    xor a
    sub l
    ld l,a
    sbc a,a
    sub h
    ld h,a
    ret
; The sine and the cosine of HL to DE.
turn_sines:
    push de
    push hl
    call _sine16
    ex de,hl
    pop hl
    ld bc,16384
    add hl,bc
    ex (sp),hl
    ld (hl),e
    inc hl
    ld (hl),d
    inc hl
    ex (sp),hl
    call _sine16
    ex de,hl
    pop hl
    ld (hl),e
    inc hl
    ld (hl),d
    ret
turn_to:    defw 0
turn_s:     defw 0
turn_c:     defw 0
turn_p:     defs 4
turn_r:     defs 4
turn_a:     defw 0
turn_b:     defw 0
