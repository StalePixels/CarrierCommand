; The arithmetic and the crests for back.c, in page `fill`.
;
; back_scale, back_along, back_sine16 and back_ratio are those of points.asm.
; void crests_put(void);      the crests of the sea, to back_t: picture.h
; void band_offsets(const int8_t *edges, int16_t over, uint8_t n) __z88dk_callee;
; All keep IX and IY.

SECTION BANK_23_L

PUBLIC _back_scale
PUBLIC _back_along
PUBLIC _back_sine16
PUBLIC _back_ratio
PUBLIC _band_offsets
PUBLIC _crests_put
PUBLIC _crest_rows
PUBLIC _crest_y
PUBLIC _crest_z
PUBLIC _crest_dy
PUBLIC _crest_dz
PUBLIC _crest_row
PUBLIC _crest_step
PUBLIC _crest_turn
PUBLIC _crest_zoom
PUBLIC _crest_horizon
PUBLIC _crest_roll_s
PUBLIC _crest_roll_c
EXTERN _view_part

defc LEFT = 32
defc RIGHT = 223
defc TOP = 16
defc BOTTOM = 111

INCLUDE "src/view/math.inc"

defc _back_scale = _scale
defc _back_along = _along
defc _back_sine16 = _sine16
defc _back_ratio = _ratio

defc BACK_OFFSETS = 0x6300 + 9

_band_offsets:
    pop bc
    pop hl
    pop de
    dec sp
    pop af                      ; A: n
    push bc
    push ix
    ld b,d                      ; BC: over, at most 11523
    ld c,e
    ld ix,BACK_OFFSETS
band_next:
    ex af,af'
    ld a,(hl)
    inc hl
    push hl
    ld l,a
    or a
    jp p,band_up
    neg
band_up:
    ld h,a
    ld d,a
    ld e,c
    mul d,e
    ex de,hl                    ; HL: the low byte's part, D the number, E its sign
    ld a,e
    ld e,b
    mul d,e
    push af
    ld a,h
    add de,a                    ; DE and L are 24 bits
    pop af
    or a
    jp p,band_put
    xor a
    sub l
    ld l,a
    ld a,0
    sbc a,e
    ld e,a
    ld a,0
    sbc a,d
    ld d,a
band_put:
    sla l
    rl e
    rl d
    ld (ix+0),e
    ld (ix+1),d
    inc ix
    inc ix
    pop hl
    ex af,af'
    dec a
    jr nz,band_next
    pop ix
    ret

defc BACK_CREST_COUNT = 0x6300 + 92    ; picture.h: back_t
defc BACK_CRESTS = 0x6300 + 93
defc MOST_CRESTS = 88

_crests_put:
    push ix
    push iy
    ld a,(_crest_rows)
    ld (rows_left),a
    exx                         ; HL': where the next crest goes, C': how many there may still be
    ld hl,BACK_CRESTS
    ld c,MOST_CRESTS
    exx
    ld hl,(_crest_roll_c)       ; 64 pixels along the roll, in 1/64
    ld de,(_crest_roll_s)
    ld b,2
    bsra de,b
    ld (crest_step_y + 2),de
    ex de,hl
    bsra de,b
    ld (crest_step_x + 2),de
crest_line:
    ld hl,(_crest_row)
    ld a,(_crest_step)
    add hl,a
    ld (_crest_row),hl
    ld de,(_crest_y)
    ld hl,(_crest_z)
    ld a,h
    cp 125
    jr c,crest_deep
    or a
    jp p,crests_done            ; from 32000 on
    jp crest_skip
crest_deep:
    or a
    jr nz,crest_level
    ld a,l
    cp 16
    jp c,crest_skip
crest_level:                    ; HL: z, DE: y
    push de
    call depth
    pop de
    call divide
    ex de,hl                    ; a row more than 8191 away is at 8191
    ld a,(_crest_zoom)
    or a
    jr z,crest_seen
    ld b,a
crest_double:
    add hl,hl
    djnz crest_double
crest_seen:
    ld (crest_at),hl
    ld de,(_crest_horizon)
    or a
    sbc hl,de                   ; how far below the horizon it is
    jp m,crests_done
    ld a,h
    or a
    ld b,255
    ld a,32
    jr nz,crest_tone            ; far below: the longest, in the first tone
    ld a,l
    cp 4
    jp c,crests_done
    ld de,TONES + 256
    add hl,de
    ld b,a
    ld a,(hl)
    sub 3
    cp 32                       ; the first tone of the sea
    jr nc,crest_tone
    ld a,32
crest_tone:
    ld (crest_colour),a
    ld a,b
    cp 49
    ld a,8
    jr nc,crest_long
    ld a,b
    srl a
    srl a
    srl a
    add a,2
crest_long:
    ld (crest_length),a
    ld hl,(_crest_row)          ; its start: row * 37 + row / 8 less the turn
    ld d,l
    ld e,37
    mul d,e
    ld a,l
    ld b,h
    srl b
    rra
    srl b
    rra
    srl b
    rra
    add a,e
    ld hl,_crest_turn
    sub (hl)
    and 63
    ld c,a
    ld hl,(_crest_roll_s)
    ld a,h
    or l
    jr nz,crest_rolled
    ; along a row
    ld hl,(crest_at)
    ld de,64
    add hl,de
    ld a,h
    or a
    jp nz,crest_skip
    ld a,l
    cp TOP
    jp c,crest_skip
    cp BOTTOM + 1
    jp nc,crest_skip
    ld d,a
    ld a,c
    add a,LEFT
    ld e,a
    push de
    exx
    pop de
    ld a,c
    sub 3
    jr c,crest_full
    ld c,a
    ld a,(crest_length)
    ld b,a
    ld a,(crest_colour)
REPT 2                          ; three fit: 192 pixels. Only the last one can go on beyond the side
    ld (hl),e
    inc hl
    ld (hl),d
    inc hl
    ld (hl),b
    inc hl
    ld (hl),a
    inc hl
    add de,64
ENDR
    call crest_store
crest_full:
    exx
crest_skip:
    ld hl,(_crest_y)
    ld de,(_crest_dy)
    add hl,de
    ld (_crest_y),hl
    ld hl,(_crest_z)
    ld de,(_crest_dz)
    add hl,de
    ld (_crest_z),hl
    ld a,(rows_left)
    dec a
    ld (rows_left),a
    jp nz,crest_line
crests_done:
    exx
    ld a,MOST_CRESTS
    sub c
    ld (BACK_CREST_COUNT),a
    pop iy
    pop ix
    ret

crest_rolled:
    ; x and y in 1/64 pixels, turned with 7 bits. Then each next one is 64 pixels along the roll
    ld de,(crest_at)
    ld hl,120                   ; no farther from the middle than a corner of the picture
    add hl,de
    ld a,h
    or a
    jp nz,crest_skip
    ld a,l
    cp 241
    jp nc,crest_skip
    ld a,c
    sub 128
    ld b,a                      ; B: x, C: y
    ld c,e
    ld a,(_crest_roll_s + 1)
    ld d,a
    ld e,c
    call crest_product
    push de
    ld a,(_crest_roll_c + 1)
    ld d,a
    ld e,b
    call crest_product
    pop hl
    ex de,hl
    or a
    sbc hl,de
    push hl
    ld a,(_crest_roll_s + 1)
    ld d,a
    ld e,b
    call crest_product
    push de
    ld a,(_crest_roll_c + 1)
    ld d,a
    ld e,c
    call crest_product
    pop hl
    add hl,de                   ; HL: y
    pop de                      ; DE: x
    ld b,5
crest_turned:
    ld a,h                      ; is it in the picture? 48 pixels up and down, 96 to the sides
    add a,12
    cp 24
    jr nc,crest_outside
    ld a,d
    add a,24
    cp 48
    jr nc,crest_outside
    push hl
    add hl,hl
    add hl,hl
    ld a,h                      ; whole pixels
    add a,64
    exx
    ld d,a
    exx
    ld h,d
    ld l,e
    add hl,hl
    add hl,hl
    ld a,h
    add a,128
    exx
    ld e,a
    ld a,c
    or a
    jr z,crest_no_room
    dec c
    ld a,(crest_length)
    ld b,a
    ld a,(crest_colour)
    call crest_store
crest_no_room:
    exx
    pop hl
crest_outside:
crest_step_y:
    add hl,0
    ex de,hl
crest_step_x:
    add hl,0
    ex de,hl
    djnz crest_turned
    jp crest_skip

; DE = D * E, with signs. Keeps BC.
crest_product:
    ld h,d
    ld l,e
    mul d,e
    ld a,d
    bit 7,h
    jr z,crest_e
    sub l
crest_e:
    bit 7,l
    jr z,crest_d
    sub h
crest_d:
    ld d,a
    ret

; A crest of B pixels of colour A at E, D, to HL. It ends at the side of the picture. Keeps C and DE.
crest_store:
    ld (hl),e
    inc hl
    ld (hl),d
    inc hl
    ex af,af'
    ld a,RIGHT + 1
    sub e
    cp b
    jr c,crest_short
    ld a,b
crest_short:
    ld (hl),a
    inc hl
    ex af,af'
    ld (hl),a
    inc hl
    ret

defc TONES = 0x6500             ; picture.h: tones
_crest_rows:    defb 0
_crest_y:       defw 0
_crest_z:       defw 0
_crest_dy:      defw 0
_crest_dz:      defw 0
_crest_row:     defw 0
_crest_step:    defb 0
_crest_turn:    defb 0
_crest_zoom:    defb 0
_crest_horizon: defw 0
_crest_roll_s:  defw 0
_crest_roll_c:  defw 0
rows_left:      defb 0
crest_at:       defw 0
crest_length:   defb 0
crest_colour:   defb 0
