; Where the middle of a thing is in the view, for place.c in bank `keep`.
;
; keep_scale, keep_along and keep_sine16 are those of points.asm.
; uint8_t place_make(void);   picture.h
; uint8_t land_make(uint8_t where) __z88dk_fastcall;    picture.h
; void smalls_put(void);      picture.h
; void sides_find(ready_t *r) __z88dk_fastcall;       picture.h
; void order_put(int16_t key) __z88dk_fastcall;    picture.h
; All keep IX and IY.

SECTION BANK_13

PUBLIC _keep_scale
PUBLIC _keep_along
PUBLIC _keep_sine16
PUBLIC _keep_turn_make
PUBLIC _place_make
PUBLIC _order_put
PUBLIC _place_ready
PUBLIC _place_node
PUBLIC _smalls_put
PUBLIC _sides_find
EXTERN _boxes
EXTERN _box_count
EXTERN _behind_x
EXTERN _behind_z
EXTERN _box_keys
EXTERN _ship_boxes
PUBLIC _land_make
PUBLIC _land_round
PUBLIC _land_x
PUBLIC _land_z
EXTERN _view_part

INCLUDE "src/view/math.inc"
INCLUDE "src/view/turn.inc"

defc _keep_turn_make = _turn_make

defc NODE_COUNT = 0x6720          ; look_t
defc ORDER = 0x6721
defc TILTED = 0x6713
defc PLATE_SCALE = 0x673E
defc PLATE_SEEN = 0x671E
defc MOST_NODES = 26
defc READIES = 0x4F38             ; picture.h: 19 bytes each: actor, front, behind
defc READY_COUNT = 0x586D         ; eye_t
defc EYE_HEIGHT = 0x5850          ; its height_b
defc SMALL_MIDDLE = 96
defc BOX_REACH = 1840
defc PLATE_AT = 0x6741

; order_keys has the key of each node of the order, the largest first. The new one goes behind all that are not smaller.
_order_put:
    ld a,(NODE_COUNT)
    ld c,a                      ; C: its number
    inc a
    ld (NODE_COUNT),a
    ld a,h                      ; as numbers without a sign
    xor 0x80
    ld h,a
    ex de,hl                    ; DE: the key
    ld a,c
    ld b,a                      ; B: places before it
    ld hl,order_keys
    add a,a
    add hl,a                    ; behind the last
    or a
    jr z,order_here
order_next:
    dec hl
    ld a,(hl)                   ; the high byte of the one before
    dec hl
    cp d
    jr c,order_move
    jr nz,order_after
    ld a,(hl)
    cp e
    jr nc,order_after
order_move:
    push bc
    ld b,(hl)
    inc hl
    ld a,(hl)
    inc hl
    ld (hl),b
    inc hl
    ld (hl),a
    dec hl
    dec hl
    dec hl
    pop bc
    push hl
    ld hl,ORDER - 1             ; and its number
    ld a,b
    add hl,a
    ld a,(hl)
    inc hl
    ld (hl),a
    pop hl
    djnz order_next
    jr order_here
order_after:
    inc hl
    inc hl
order_here:
    ld (hl),e
    inc hl
    ld (hl),d
    ld hl,ORDER
    ld a,b
    add hl,a
    ld (hl),c
    ret

defc _keep_scale = _scale
defc _keep_along = _along
defc _keep_sine16 = _sine16

; HL = the row of eye_m at m . sum_in. In a level view the middle part of the row is 0.
MACRO sum_row m
LOCAL summed
    ld hl,(sum_in)
    ld de,(m)
    call scale_go
    push hl
    ld hl,(sum_in + 4)
    ld de,(m + 4)
    call scale_go
    ld a,(TILTED)
    or a
    jr z,summed
    push hl
    ld hl,(sum_in + 2)
    ld de,(m + 2)
    call scale_go
    pop de
    add hl,de
summed:
    pop de
    add hl,de
ENDM

; Where it was, and the part of its way.
MACRO place_sum n
LOCAL still
    ld e,(hl)
    inc hl
    ld d,(hl)
    inc hl
    ld a,(hl)
    inc hl
    ld b,(hl)
    inc hl
    push hl
    ld l,a
    ld h,b
    or b
    jr z,still
    push de
    call _along
    pop de
still:
    add hl,de
    ld (sum_in + 2 * n),hl
    pop hl
ENDM

; ready_t: scale 4, round 5, way 7. node_t: key 0, scale 3, at 6, depth 12.
_place_make:
    ld hl,(_place_ready)
    ld a,4
    add hl,a
    ld a,(hl)
    ld (place_scale),a
    inc hl
    ld e,(hl)
    inc hl
    ld d,(hl)
    inc hl
    ld (place_round),de
    place_sum 0
    place_sum 1
    place_sum 2
    ; the depth first: most things that are not in view are behind the eye
    sum_row _eye_m + 12
    ld de,(_from_ship_z)
    call place_ship
    ld (place_depth),hl
    ex de,hl
    call place_key
    ld hl,(place_round)
    add hl,de
    bit 7,h
    jp nz,place_out
    bit 7,d
    jr z,place_deep
    ld de,0
place_deep:                     ; 3/8 of the depth is half the view's width
    ld a,(_zoom)
    add a,2
    ld b,a
    bsrl de,b
    ld h,d
    ld l,e
    srl h
    rr l
    add hl,de
    ld (place_width),hl
    sum_row _eye_m
    ld de,(_from_ship_x)
    call place_ship
    ld (place_across),hl
    ld de,(place_width)
    call place_beside
    jp c,place_out
    ld a,(TILTED)
    or a
    ld hl,(sum_in + 2)          ; in a level view, up stays up
    jr z,place_upright
    sum_row _eye_m + 6
place_upright:
    push hl
    ld de,(place_width)
    srl d
    rr e
    call place_beside
    pop bc                      ; BC: y
    jp c,place_out
    ld (place_up),bc
; From place_scale, place_across, place_up and place_depth, and the key that is there.
place_write:
    ld hl,(_place_node)
    ld e,(hl)
    inc hl
    ld d,(hl)                   ; DE: the key
    inc hl
    inc hl
    ld a,(place_scale)
    ld (hl),a
    inc hl
    inc hl
    inc hl
    ld bc,(place_across)
    ld (hl),c
    inc hl
    ld (hl),b
    inc hl
    ld bc,(place_up)
    ld (hl),c
    inc hl
    ld (hl),b
    inc hl
    ld bc,(place_depth)
    ld (hl),c
    inc hl
    ld (hl),b
    inc hl
    ld a,(_zoom)
    ld b,a
    bsra de,b
    ld (hl),e
    inc hl
    ld (hl),d
    ld l,1
    ret
place_out:
    ld l,0
    ret

; actor_t: b 10. box_t: x 0, z 2, s 4, eye_x 8, left 12, aft 16, low 20, hollow 24, ready 25, mate 26.
; B: boxes, C: the bit of this one. side_flags: bit 0 box_x to eye are those of this place, bit 1 the next box has the same place.
_sides_find:
    push ix
    push hl
    ld a,(hl)
    inc hl
    ld h,(hl)
    ld l,a
    ld a,10
    add hl,a
    ld de,thing_x
    ldi
    ldi
    ld c,(hl)
    inc hl
    ld b,(hl)
    inc hl
    ld de,thing_z
    ld a,(hl)
    ld (de),a
    inc hl
    inc de
    ld a,(hl)
    ld (de),a
    ld hl,(EYE_HEIGHT)          ; how high it is
    or a
    sbc hl,bc
    ld (thing_height),hl
    ld hl,0
    ld (side_front),hl          ; and side_behind
    xor a
    ld (side_flags),a
    ld ix,_boxes
    ld a,(_box_count)
    or a
    jp z,sides_done
    ld b,a
    ld c,1
sides_box:
    ld a,(side_flags)
    bit 1,a
    jr nz,sides_place
    and 0xFE
sides_place:
    and 0x01
    bit 0,(ix+26)
    jr z,sides_flags
    or 0x02
sides_flags:
    ld (side_flags),a
    ld hl,(thing_x)
    ld e,(ix+0)
    ld d,(ix+1)
    call side_near
    jp nc,sides_next
    ld (side_x),de
    ld hl,(thing_z)
    ld e,(ix+2)
    ld d,(ix+3)
    call side_near
    jp nc,sides_next
    ld (side_z),de
    ld hl,(thing_height)
    ld (side_v),hl
    ld hl,(EYE_HEIGHT)
    ld (side_eye),hl
    ld a,20
    call side_ends
    dec a
    jp z,sides_front
    inc a
    ld (side_where),a
    ld hl,side_flags
    bit 0,(hl)
    jr nz,sides_turned
    set 0,(hl)
    bit 0,(ix+25)
    jr nz,sides_eye
    ld (ix+25),1
    ld hl,(_behind_x)
    ld e,(ix+0)
    ld d,(ix+1)
    call side_minus
    ld (box_x),hl
    ld hl,(_behind_z)
    ld e,(ix+2)
    ld d,(ix+3)
    call side_minus
    ld (box_z),hl
    call sides_turn
    ld hl,(box_x)
    ld (ix+8),l
    ld (ix+9),h
    ld hl,(box_z)
    ld (ix+10),l
    ld (ix+11),h
sides_eye:
    ld l,(ix+8)
    ld h,(ix+9)
    ld (side_eye_x),hl
    ld l,(ix+10)
    ld h,(ix+11)
    ld (side_eye_z),hl
    ld hl,(side_x)
    ld (box_x),hl
    ld hl,(side_z)
    ld (box_z),hl
    call sides_turn
sides_turned:
    ld hl,(box_x)
    ld (side_v),hl
    ld hl,(side_eye_x)
    ld (side_eye),hl
    ld a,12
    call side_ends
    dec a
    jp z,sides_front
    inc a
    ld hl,side_where
    or (hl)
    ld (hl),a
    ld hl,(box_z)
    ld (side_v),hl
    ld hl,(side_eye_z)
    ld (side_eye),hl
    ld a,16
    call side_ends
    dec a
    jp z,sides_front
    inc a
    ld hl,side_where
    or (hl)
    or (ix+24)                  ; what is inside a hollow box is hidden
    jr z,sides_next
    ld hl,side_behind
    jr sides_bit
sides_front:
    ld hl,side_front
sides_bit:
    ld a,(hl)
    or c
    ld (hl),a
sides_next:
    ld de,27
    add ix,de
    sla c
    dec b
    jp nz,sides_box
sides_done:
    pop hl
    inc hl
    inc hl
    ld de,(side_front)
    ld (hl),e
    inc hl
    ld (hl),d
    pop ix
    ret

; DE = HL - DE. Carry when it is from -1300 to 1300.
side_near:
    or a
    sbc hl,de
    ex de,hl
    ld hl,1300
    add hl,de
    push de
    ld de,2601
    or a
    sbc hl,de
    pop de
    ret
; HL = - HL - DE
side_minus:
    add hl,de
    ex de,hl
    ld hl,0
    or a
    sbc hl,de
    ret
; A = side_of for the two numbers at A in the box.
side_ends:
    push ix
    pop hl
    add hl,a
    call side_of
    ld a,l
    ret
sides_turn:
    push bc
    push ix
    pop hl
    ld a,4
    add hl,a
    call box_turn
    pop bc
    ret

; box_x and box_z go to the axes of a box with the sine and cosine at HL: x * c - z * s, and x * s + z * c.
box_turn:
    ld e,(hl)
    inc hl
    ld d,(hl)
    inc hl
    ld (box_sine),de
    ld e,(hl)
    inc hl
    ld d,(hl)
    ld (box_cosine),de
    ld hl,(box_x)
    call scale_go
    push hl
    ld hl,(box_z)
    ld de,(box_sine)
    call scale_go
    ex de,hl
    pop hl
    or a
    sbc hl,de
    push hl
    ld hl,(box_x)
    ld de,(box_sine)
    call scale_go
    push hl
    ld hl,(box_z)
    ld de,(box_cosine)
    call scale_go
    pop de
    add hl,de
    ld (box_z),hl
    pop hl
    ld (box_x),hl
    ret

; side_v is outside the range of the two numbers at HL: L = 1 when side_eye is on the same side, 2 when not. 0: it is inside.
; Keeps BC.
side_of:
    ld e,(hl)
    inc hl
    ld d,(hl)                   ; DE: the low end
    inc hl
    push hl
    ld hl,(side_v)
    call side_less
    jr nc,side_not_low
    ld hl,(side_eye)
    call side_less
    pop hl
side_same:                      ; carry: both are on this side
    ld l,1
    ret c
    inc l
    ret
side_not_low:
    pop hl
    ld a,(hl)
    inc hl
    ld h,(hl)
    ld l,a                      ; HL: the high end
    push hl
    ld de,(side_v)
    call side_less
    pop hl
    jr nc,side_inside
    ld de,(side_eye)
    call side_less
    jr side_same
side_inside:
    ld l,0
    ret
; Carry when HL is less than DE, with signs.
side_less:
    ld a,h
    xor d
    jp m,side_signs
    sbc hl,de
    ret
side_signs:
    ld a,h
    rla
    ret

_smalls_put:
    ld a,(READY_COUNT)
    or a
    ret z
    ld b,a
    ld hl,READIES
small_next:
    push bc
    ld (_place_ready),hl
    ld e,(hl)
    inc hl
    ld d,(hl)
    inc de
    ld a,(de)                   ; its type
    cp 8
    jp c,small_done
    ld a,(NODE_COUNT)
    cp MOST_NODES
    jp z,small_done
    call _place_make
    ld a,l
    or a
    jp z,small_done
    ld hl,(_place_node)
    ld e,(hl)
    inc hl
    ld d,(hl)
    ld (small_key),de
    ld hl,-SMALL_MIDDLE - 1
    add hl,de
    bit 7,h
    jp nz,small_done            ; too near
    ld hl,(_place_ready)
    inc hl
    inc hl
    ld a,(PLATE_SEEN)
    or a
    ld a,255
    jr nz,small_land            ; without the island there are only the boxes of the ships
    ld a,(_ship_boxes)
small_land:
    ld d,a
    and (hl)
    ld c,a                      ; C: the boxes that it is before
    inc hl
    ld a,d
    and (hl)
    ld b,a                      ; B: those that it is behind
    ld hl,_box_keys
small_box:
    ld a,b
    or c
    jr z,small_boxed
    and 1
    jr z,small_box_next
    ld e,(hl)
    inc hl
    ld d,(hl)
    dec hl
    push hl
    ld hl,(small_key)
    or a
    sbc hl,de                   ; how much deeper it is than the box
    push hl
    push de
    ld de,BOX_REACH
    add hl,de
    ld de,2 * BOX_REACH + 1
    or a
    sbc hl,de
    pop de
    pop hl
    jr nc,small_far
    bit 0,c
    jr z,small_behind
    bit 7,h
    jr nz,small_far
    dec de
    jr small_moved
small_behind:
    ld a,h
    or l
    jr z,small_push
    bit 7,h
    jr z,small_far
small_push:
    inc de
small_moved:
    ld (small_key),de
small_far:
    pop hl
small_box_next:
    inc hl
    inc hl
    srl b
    srl c
    jr small_box
small_boxed:
    ld hl,(_place_ready)
    ld c,(hl)
    inc hl
    ld b,(hl)                   ; BC: the actor
    ld hl,(_place_node)
    ld de,(small_key)
    ld (hl),e
    inc hl
    ld (hl),d
    inc hl
    inc bc
    ld a,(bc)
    dec bc
    ld (hl),a                   ; the model
    inc hl
    inc hl
    ld (hl),c
    inc hl
    ld (hl),b
    ld a,9
    add hl,a
    ld (_place_node),hl         ; the next node
    ex de,hl
    call _order_put
small_done:
    ld hl,(_place_ready)
    ld a,19
    add hl,a
    pop bc
    dec b
    jp nz,small_next
    ret

; The key of the node from DE, its depth, also when no part of it is in view. Keeps DE.
place_key:
    push de
    ld a,(place_scale)
    ld b,a
    bsra de,b
    ld hl,(_place_node)
    ld (hl),e
    inc hl
    ld (hl),d
    pop de
    ret

; What stands on the island: the middle of the island and one or two steps, which are land_x and land_z in 1/4 units.
; L: 0 a step along x, 1 back along x and one along z, 2 both back.
MACRO land_part n, to
    ld hl,land_most
    push hl
    ld hl,(_land_x + 2 * n)
    ld de,(_land_z + 2 * n)
    call land_step
    ld de,(PLATE_AT + 2 * n)
    add hl,de
    ld (to),hl
    pop de
    call land_size
ENDM

_land_make:
    ld a,l
    ld (land_kind),a
    ld a,(PLATE_SCALE)
    ld (place_scale),a
    ld hl,0
    ld (land_most),hl
    land_part 0, place_across
    land_part 1, place_up
    land_part 2, place_depth
    ld de,(place_depth)
    call place_key
    ; its radius
    ld de,(_land_round)
    ld a,(place_scale)
    ld b,a
    bsla de,b
    ld (place_round),de
    ld hl,(place_depth)
    ex de,hl
    add hl,de
    bit 7,h
    jp nz,place_out
    bit 7,d
    jr z,land_deep
    ld de,0
land_deep:
    ld a,(_zoom)
    add a,2
    ld b,a
    bsrl de,b
    ld h,d
    ld l,e
    srl h
    rr l
    add hl,de
    push hl
    ex de,hl
    ld hl,(place_across)
    call place_beside
    pop de
    jp c,place_out
    srl d
    rr e
    ld hl,(place_up)
    call place_beside
    jp c,place_out
    ; as large as it can be, for the corners
    ld hl,(land_most)
    ld a,h
    cp 0x20
    jp nc,place_write
    ld de,(place_round)
    add hl,de
land_double:
    ld a,h
    cp 0x20
    jp nc,place_write
    ld a,(place_scale)
    cp 6
    jp z,place_write
    inc a
    ld (place_scale),a
    add hl,hl
    push hl
    ld hl,(place_across)
    add hl,hl
    ld (place_across),hl
    ld hl,(place_up)
    add hl,hl
    ld (place_up),hl
    ld hl,(place_depth)
    add hl,hl
    ld (place_depth),hl
    pop hl
    jr land_double

; HL = the step from HL and DE, in the units of the island.
land_step:
    ld a,(land_kind)
    or a
    jr z,land_stepped
    dec a
    jr z,land_back
    add hl,de
    ld de,0
land_back:
    ex de,hl
    or a
    sbc hl,de
land_stepped:
    ex de,hl
    ld a,(place_scale)
    neg
    add a,2
    ld b,a
    bsra de,b
    ex de,hl
    ret

; The bits of the size of HL to the word at DE.
land_size:
    bit 7,h
    jr z,land_size_up
    xor a
    sub l
    ld l,a
    sbc a,a
    sub h
    ld h,a
land_size_up:
    ld a,(de)
    or l
    ld (de),a
    inc de
    ld a,(de)
    or h
    ld (de),a
    ret

; Carry when the size of HL is more than DE and the radius with an eighth of it.
place_beside:
    bit 7,h
    jr z,beside_up
    xor a
    sub l
    ld l,a
    sbc a,a
    sub h
    ld h,a
beside_up:
    ld bc,(place_round)
    or a
    sbc hl,bc                   ; may be below 0
    ex de,hl
    push de
    ld d,b
    ld e,c
    ld b,3
    bsrl de,b
    add hl,de
    pop de
    or a
    sbc hl,de                   ; both are far from overflow
    ld a,h
    rla
    ret

; HL = HL + (DE >> (6 - scale))
place_ship:
    ld a,d
    or e
    ret z
    ld a,(place_scale)
    neg
    add a,6
    ld b,a
    bsra de,b
    add hl,de
    ret

_place_ready:   defw 0
_place_node:    defw 0
place_scale:    defb 0
small_key:      defw 0
box_x:         defw 0
box_z:         defw 0
thing_x:        defw 0
thing_z:        defw 0
thing_height:   defw 0
side_x:         defw 0
side_z:         defw 0
side_eye_x:     defw 0
side_eye_z:     defw 0
side_where:     defb 0
side_flags:     defb 0
side_front:     defb 0
side_behind:    defb 0
box_sine:       defw 0
box_cosine:     defw 0
side_v:        defw 0
side_eye:      defw 0
place_round:    defw 0
place_depth:    defw 0
place_across:   defw 0
place_up:       defw 0
land_kind:      defb 0
land_most:      defw 0
_land_round:    defw 0
_land_x:        defs 6
_land_z:        defs 6
place_width:    defw 0
sum_in:         defs 6
order_keys:     defs 2 * 27
