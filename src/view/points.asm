; The corners and the faces of one model, and the products that the view uses. test/view/twin.c is
; the same in C, with the same results.
;
; int16_t scale(int16_t a, int16_t b) __z88dk_callee;    a * b / 16384, to the nearest
; int16_t along(int16_t d) __z88dk_fastcall;             d * view_part / 256, rounded down
; int16_t sine16(uint16_t angle) __z88dk_fastcall;       16384 is 1
; int16_t ratio(int16_t v, int16_t z) __z88dk_callee;   256 * v / z, at most 8191 either way
; uint8_t piece_put(void);    a piece of a machine as a flat diamond: picture.h
; void ready_make(ready_t *r) __z88dk_fastcall;      what a pass has of a thing: picture.h
; void eye_times(void);       thing_m = eye_m * own_m with its rows and columns exchanged
; void eye_times_rough(void); the same from the upper 8 bits. rough_set 0: the view is another one
; void eye_times_head(void);  the same for a thing with only a heading
; void light_make(void);      sun from own_m: picture.h
; void turn_rough(void);      own_m in the upper 8 bits: picture.h
; void way_scale(int16_t over, uint8_t n) __z88dk_callee;    way_m = thing_m * over / 16384
; void ways_make(void);       from the numbers of a model: the way of each along x, y, z
; void points_make(void);     the corners: places from the eye, and on the screen
; void points_flat(void);     the corners of a thing with all its depth the same
; void faces_make(void);      the faces that are seen, to the list
; uint8_t cut_near(void);     a face that goes through the near plane: picture.h
; All keep IX and IY.

SECTION BANK_22

PUBLIC _scale
PUBLIC _along
PUBLIC _sine16
PUBLIC _ratio
PUBLIC _ready_make
PUBLIC _turn_make
PUBLIC _piece_put
PUBLIC _part_near
PUBLIC _node_ratios
PUBLIC _node_x
PUBLIC _node_angles
PUBLIC _node_head
PUBLIC _node_pitch
PUBLIC _node_roll
PUBLIC _model_points
EXTERN _node_model
EXTERN _node_radius
EXTERN _busy
PUBLIC _node_y
PUBLIC _eye_times
PUBLIC _eye_times_rough
PUBLIC _eye_times_head
PUBLIC _rough_set
PUBLIC _turn_rough
PUBLIC _light_make
PUBLIC _rough_head
PUBLIC _rough_pitch
PUBLIC _rough_roll
PUBLIC _way_scale
PUBLIC _points_flat
PUBLIC _points_middle
PUBLIC _codes_any
PUBLIC _codes_all
PUBLIC _ways_make
PUBLIC _ways_x
PUBLIC _ways_z
PUBLIC _points_make
PUBLIC _faces_make
PUBLIC _cut_near
PUBLIC _thing_at
PUBLIC _scale_by
PUBLIC _number_at
PUBLIC _number_size
PUBLIC _point_at
PUBLIC _point_count
PUBLIC _face_at
PUBLIC _face_most
PUBLIC _face_shown
PUBLIC _face_colour
PUBLIC _tint
PUBLIC _tint_plain
PUBLIC _sun
EXTERN _view_part
EXTERN _own_m
EXTERN _thing_m
EXTERN _way_m
EXTERN _near_z
EXTERN _node
EXTERN _list_end
EXTERN _face_cut
EXTERN _cut_at
EXTERN _cut_head

defc CORNERS = 0x60             ; high bytes of addresses: picture.h has these places
defc DEEP = 0x61
defc WAYS = 0x62
defc NEARER = 0x51
defc LEFT = 32
defc RIGHT = 223
defc TOP = 16
defc BOTTOM = 111

INCLUDE "src/view/math.inc"
INCLUDE "src/view/turn.inc"

; ready_t: actor 0, scale 4, round 5, way 7. actor_t: a 4, b 10.
_ready_make:
    push ix
    push hl
    pop ix
    push hl
    ld a,(hl)
    inc hl
    ld h,(hl)
    ld l,a
    ld a,4
    add hl,a
    ld bc,0                     ; BC: the bits of all sizes
REPT 3
    ld e,(hl)
    inc hl
    ld d,(hl)
    ld (ix+7),e
    ld (ix+8),d
    call ready_or
    push de
    ld a,5
    add hl,a
    ld e,(hl)
    inc hl
    ld d,(hl)
    call ready_or
    ex (sp),hl
    ex de,hl
    or a
    sbc hl,de
    ld (ix+9),l
    ld (ix+10),h
    pop hl
    add hl,-5
    ld de,4
    add ix,de
ENDR
    pop ix
    ; as large as it can be: the sum of the size and the radius from 8192 to 16383, by 2^6 at most
    ld e,0
    ld a,b
    cp 0x20
    jr nc,ready_scaled
    ld l,(ix+5)
    ld h,(ix+6)
    add hl,bc
ready_double:
    ld a,h
    cp 0x20
    jr nc,ready_scaled
    add hl,hl
    inc e
    ld a,e
    cp 6
    jr nz,ready_double
ready_scaled:
    ld (ix+4),e
    ld b,e
    push ix
    pop hl
    ld a,5
    add hl,a
    ld c,7
ready_shift:
    ld e,(hl)
    inc hl
    ld d,(hl)
    bsla de,b
    ld (hl),d
    dec hl
    ld (hl),e
    inc hl
    inc hl
    dec c
    jr nz,ready_shift
    pop ix
    ret

ready_or:                       ; BC = BC or the size of DE
    ld a,d
    or a
    jp p,ready_or_up
    cpl                         ; one less than its size does not matter
    or b
    ld b,a
    ld a,e
    cpl
    or c
    ld c,a
    ret
ready_or_up:
    or b
    ld b,a
    ld a,e
    or c
    ld c,a
    ret

_eye_times:
    push ix
    push iy
    ld ix,_eye_m
    ld hl,_thing_m
    ld (times_to),hl
    ld a,3
times_row:
    ld (times_rows),a
    ld iy,_own_m
    ld a,3
times_next:
    ld (times_left),a
    ld l,(ix+0)
    ld h,(ix+1)
    ld e,(iy+0)
    ld d,(iy+1)
    call scale_go
    push hl
    ld l,(ix+2)
    ld h,(ix+3)
    ld e,(iy+2)
    ld d,(iy+3)
    call scale_go
    pop de
    add hl,de
    push hl
    ld l,(ix+4)
    ld h,(ix+5)
    ld e,(iy+4)
    ld d,(iy+5)
    call scale_go
    pop de
    add hl,de
    ex de,hl
    ld hl,(times_to)
    ld (hl),e
    inc hl
    ld (hl),d
    inc hl
    ld (times_to),hl
    ld de,6
    add iy,de
    ld a,(times_left)
    dec a
    jr nz,times_next
    add ix,de
    ld a,(times_rows)
    dec a
    jr nz,times_row
    pop iy
    pop ix
    ret

; The numbers of the model along x, y and z times the columns of way_m. For each of the three sides, the size and the sign of
; the three parts of the column go into the code first.
; HL: where the ways go. DE': the numbers, B': how many are left along this axis.
_ways_make:
    push ix
    push iy
    exx
    ld de,(_number_at)
    exx
    ld hl,WAYS * 256
    ld iy,_way_m
    ld a,3
ways_axis:
    ld (ways_axes),a
    push hl
    ld a,(_number_size)
    inc a
    jp z,wide_axis
    ; small numbers: the matrix goes down first, so that the products have the scale
    add a,5
    ld hl,_scale_by
    sub (hl)
    ld b,a
    ld e,(iy+0)
    ld d,(iy+1)
    bsra de,b
    ld a,d
    or e                        ; a part of 0 needs no product
    ld hl,(small_0_none - small_0 - 2) * 256 + 0x18
    jr z,small_0_some
    ld a,d
    ld (small_0_sign + 1),a
    or a
    call m,part_size
    ld a,e
    ld (small_0_low + 1),a
    ld a,d
    ld (small_0_high + 1),a
    ld hl,0x1E51                ; ld d,c and ld e,n
small_0_some:
    ld (small_0),hl
    ld e,(iy+6)
    ld d,(iy+7)
    bsra de,b
    ld a,d
    or e                        ; a part of 0 needs no product
    ld hl,(small_1_none - small_1 - 2) * 256 + 0x18
    jr z,small_1_some
    ld a,d
    ld (small_1_sign + 1),a
    or a
    call m,part_size
    ld a,e
    ld (small_1_low + 1),a
    ld a,d
    ld (small_1_high + 1),a
    ld hl,0x1E51                ; ld d,c and ld e,n
small_1_some:
    ld (small_1),hl
    ld e,(iy+12)
    ld d,(iy+13)
    bsra de,b
    ld a,d
    or e                        ; a part of 0 needs no product
    ld hl,(small_2_none - small_2 - 2) * 256 + 0x18
    jr z,small_2_some
    ld a,d
    ld (small_2_sign + 1),a
    or a
    call m,part_size
    ld a,e
    ld (small_2_low + 1),a
    ld a,d
    ld (small_2_high + 1),a
    ld hl,0x1E51                ; ld d,c and ld e,n
small_2_some:
    ld (small_2),hl
    pop hl
    exx
    ld a,(de)
    inc de
    ld b,a
    ld a,(_ways_x)
    inc a
    call nz,ways_limit
small_next:
    ld a,(de)
    inc de
    exx
    cp 0x80
    jp z,small_opposite
    ld b,a                      ; B: its sign, C: its size
    or a
    jp p,small_size
    neg
small_size:
    ld c,a
small_0:
    ld d,c
small_0_low:
    ld e,0
    mul d,e
    ld a,d
    ld d,c
small_0_high:
    ld e,0
    mul d,e
    add de,a
    ld a,b
small_0_sign:
    xor 0
    jp p,small_0_up
    xor a
    sub e
    ld (hl),a
    inc l
    sbc a,a
    sub d
    ld (hl),a
    inc l
    jp small_1
small_0_none:
    xor a
    ld (hl),a
    inc l
    ld (hl),a
    inc l
    jp small_1
small_0_up:
    ld (hl),e
    inc l
    ld (hl),d
    inc l
small_1:
    ld d,c
small_1_low:
    ld e,0
    mul d,e
    ld a,d
    ld d,c
small_1_high:
    ld e,0
    mul d,e
    add de,a
    ld a,b
small_1_sign:
    xor 0
    jp p,small_1_up
    xor a
    sub e
    ld (hl),a
    inc l
    sbc a,a
    sub d
    ld (hl),a
    inc l
    jp small_2
small_1_none:
    xor a
    ld (hl),a
    inc l
    ld (hl),a
    inc l
    jp small_2
small_1_up:
    ld (hl),e
    inc l
    ld (hl),d
    inc l
small_2:
    ld d,c
small_2_low:
    ld e,0
    mul d,e
    ld a,d
    ld d,c
small_2_high:
    ld e,0
    mul d,e
    add de,a
    ld a,b
small_2_sign:
    xor 0
    jp p,small_2_up
    xor a
    sub e
    ld (hl),a
    inc l
    sbc a,a
    sub d
    ld (hl),a
    inc l
    jp small_done
small_2_none:
    xor a
    ld (hl),a
    inc l
    ld (hl),a
    inc l
    jp small_done
small_2_up:
    ld (hl),e
    inc l
    ld (hl),d
    inc l
small_done:
    exx
    dec b
    jp nz,small_next
    exx
ways_next:
    ld a,(ways_left)            ; go over the numbers and the ways that this thing does not need
    or a
    jr z,ways_all
    ld e,a
    xor a
    ld (ways_left),a
    ld a,e
    ld (ways_over + 1),a
    ld d,6
    mul d,e
    ld a,l
    add a,e
    ld l,a
    ld a,(_number_size)
    inc a
ways_over:
    ld a,0
    jr nz,ways_small
    add a,a                     ; each has two bytes
ways_small:
    exx
    ld l,a
    ld h,0
    add hl,de
    ex de,hl
    exx
ways_all:
    inc iy
    inc iy
    ld a,(ways_axes)
    dec a
    jp nz,ways_axis
    pop iy
    pop ix
    ; the middle of the thing goes to all the ways along y. When the ways along y only go up and down and the others only to
    ; the sides, its part to the sides goes to those along x: then point_level needs no third way
    ld hl,(_way_m + 2)
    ld de,(_way_m + 6)
    ld a,h
    or l
    or d
    or e
    ld hl,(_way_m + 10)
    ld de,(_way_m + 14)
    or h
    or l
    or d
    or e
    ld a,0
    jr nz,middle_kind
    inc a
middle_kind:
    ld (ways_level),a
    ld hl,(_number_at)
    ld a,(hl)                   ; how many are along x
    ld c,a
    ld b,a
    inc hl
    ld a,(_number_size)
    inc a
    ld a,b
    jr nz,middle_small
    add hl,a
middle_small:
    add hl,a
    ld a,(ways_level)
    or a
    ld a,(hl)                   ; and along y
    ld hl,WAYS * 256
    jr z,middle_all
    push af
middle_side:
    ld de,(_thing_at)
    call middle_add
    inc l
    inc l
    ld de,(_thing_at + 4)
    call middle_add
    dec b
    jp nz,middle_side
    pop bc
middle_height:
    inc l
    inc l
    ld de,(_thing_at + 2)
    call middle_add
    inc l
    inc l
    djnz middle_height
    ret
middle_all:
    ld b,a
    ld e,c
    ld d,6
    mul d,e
    ld l,e
middle_next:
    ld de,(_thing_at)
    call middle_add
    ld de,(_thing_at + 2)
    call middle_add
    ld de,(_thing_at + 4)
    call middle_add
    djnz middle_next
    ret
middle_add:
    ld a,(hl)
    add a,e
    ld (hl),a
    inc l
    ld a,(hl)
    adc a,d
    ld (hl),a
    inc l
    ret
; B: how many numbers there are along this axis. It goes down to how many of them this thing needs.
ways_limit:
    ld a,(ways_axes)
    ld hl,_ways_x
    cp 2
    ret z                       ; all for y
    jr nc,ways_side
    ld hl,_ways_z
ways_side:
    ld a,b
    sub (hl)
    ret c
    ld (ways_left),a
    ld b,(hl)
    ret

small_opposite:
    call way_opposite
    jp small_done

; The way before, below 0, to HL.
way_opposite:
    ld a,l
    sub 6
    ld e,a
    ld d,h
REPT 3
    ld a,(de)
    inc e
    cpl
    add a,1
    ld (hl),a
    inc l
    ld a,(de)
    inc e
    cpl
    adc a,0
    ld (hl),a
    inc l
ENDR
    ret

; DE = the size of DE, A = what it was in its high byte.
part_size:
    ld a,d
    or a
    ret p
    push af
    xor a
    sub e
    ld e,a
    sbc a,a
    sub d
    ld d,a
    pop af
    ret

; The products are the upper half of the size of a number by 4 * that of a part. A part of 1 is the number itself.
wide_axis:
    pop hl
    ld (wide_to),hl
    ld e,(iy+0)
    ld d,(iy+1)
    ld a,d
    or e                        ; a part of 0 needs no product
    ld hl,(wide_0_none - wide_0 - 2) * 256 + 0x18
    jr z,wide_0_put
    call part_size
    ld (wide_0_sign + 1),a
    ex de,hl
    add hl,hl
    add hl,hl
    ld de,(wide_0_same - wide_0 - 2) * 256 + 0x18
    ex de,hl
    jr c,wide_0_put
    ld a,e
    ld (wide_0_low + 1),a
    ld (wide_0_low_2 + 1),a
    ld a,d
    ld (wide_0_high + 1),a
    ld (wide_0_high_2 + 1),a
    ld hl,0x1E51                ; ld d,c and ld e,n
wide_0_put:
    ld (wide_0),hl
    ld e,(iy+6)
    ld d,(iy+7)
    ld a,d
    or e                        ; a part of 0 needs no product
    ld hl,(wide_1_none - wide_1 - 2) * 256 + 0x18
    jr z,wide_1_put
    call part_size
    ld (wide_1_sign + 1),a
    ex de,hl
    add hl,hl
    add hl,hl
    ld de,(wide_1_same - wide_1 - 2) * 256 + 0x18
    ex de,hl
    jr c,wide_1_put
    ld a,e
    ld (wide_1_low + 1),a
    ld (wide_1_low_2 + 1),a
    ld a,d
    ld (wide_1_high + 1),a
    ld (wide_1_high_2 + 1),a
    ld hl,0x1E51                ; ld d,c and ld e,n
wide_1_put:
    ld (wide_1),hl
    ld e,(iy+12)
    ld d,(iy+13)
    ld a,d
    or e                        ; a part of 0 needs no product
    ld hl,(wide_2_none - wide_2 - 2) * 256 + 0x18
    jr z,wide_2_put
    call part_size
    ld (wide_2_sign + 1),a
    ex de,hl
    add hl,hl
    add hl,hl
    ld de,(wide_2_same - wide_2 - 2) * 256 + 0x18
    ex de,hl
    jr c,wide_2_put
    ld a,e
    ld (wide_2_low + 1),a
    ld (wide_2_low_2 + 1),a
    ld a,d
    ld (wide_2_high + 1),a
    ld (wide_2_high_2 + 1),a
    ld hl,0x1E51                ; ld d,c and ld e,n
wide_2_put:
    ld (wide_2),hl
    ld a,(_scale_by)
    ld (wide_scale + 1),a
    exx
    ld a,(de)
    inc de
    ld b,a
    ld a,(_ways_x)
    inc a
    call nz,ways_limit
    ld a,b
    ld ixl,a
    ld hl,(wide_to)
wide_next:
    ld a,(de)
    inc de
    ld c,a
    ld a,(de)
    inc de
    cp 0x80
    jp z,wide_opposite
    ld b,a
    push bc
    exx
    pop de
wide_scale:
    ld b,0
    bsla de,b
    ld a,d
    ld ixh,a                    ; its sign
    or a
    call m,part_size
    ld b,d
    ld c,e
wide_0:
    ld d,c
wide_0_low:
    ld e,0
    mul d,e
    ld a,d
    ld d,b
wide_0_low_2:
    ld e,0
    mul d,e
    add de,a
    ex de,hl
    ld d,c
wide_0_high:
    ld e,0
    mul d,e
    add hl,de
    ld d,b
wide_0_high_2:
    ld e,0
    mul d,e
    jr nc,wide_0_mid
    inc d
wide_0_mid:
    ld a,h
    add de,a
    rl l
    jr nc,wide_0_near
    inc de
wide_0_near:
    ld a,ixh
wide_0_sign:
    xor 0
    jp p,wide_0_up
    xor a
    sub e
    ld e,a
    sbc a,a
    sub d
    ld d,a
    jr wide_0_up
wide_0_same:
    ld e,c
    ld d,b
    jr wide_0_near
wide_0_none:
    exx
    xor a
    ld (hl),a
    inc l
    ld (hl),a
    inc l
    exx
    jr wide_1
wide_0_up:
    ld a,e
    exx
    ld (hl),a
    inc l
    exx
    ld a,d
    exx
    ld (hl),a
    inc l
    exx
wide_1:
    ld d,c
wide_1_low:
    ld e,0
    mul d,e
    ld a,d
    ld d,b
wide_1_low_2:
    ld e,0
    mul d,e
    add de,a
    ex de,hl
    ld d,c
wide_1_high:
    ld e,0
    mul d,e
    add hl,de
    ld d,b
wide_1_high_2:
    ld e,0
    mul d,e
    jr nc,wide_1_mid
    inc d
wide_1_mid:
    ld a,h
    add de,a
    rl l
    jr nc,wide_1_near
    inc de
wide_1_near:
    ld a,ixh
wide_1_sign:
    xor 0
    jp p,wide_1_up
    xor a
    sub e
    ld e,a
    sbc a,a
    sub d
    ld d,a
    jr wide_1_up
wide_1_same:
    ld e,c
    ld d,b
    jr wide_1_near
wide_1_none:
    exx
    xor a
    ld (hl),a
    inc l
    ld (hl),a
    inc l
    exx
    jr wide_2
wide_1_up:
    ld a,e
    exx
    ld (hl),a
    inc l
    exx
    ld a,d
    exx
    ld (hl),a
    inc l
    exx
wide_2:
    ld d,c
wide_2_low:
    ld e,0
    mul d,e
    ld a,d
    ld d,b
wide_2_low_2:
    ld e,0
    mul d,e
    add de,a
    ex de,hl
    ld d,c
wide_2_high:
    ld e,0
    mul d,e
    add hl,de
    ld d,b
wide_2_high_2:
    ld e,0
    mul d,e
    jr nc,wide_2_mid
    inc d
wide_2_mid:
    ld a,h
    add de,a
    rl l
    jr nc,wide_2_near
    inc de
wide_2_near:
    ld a,ixh
wide_2_sign:
    xor 0
    jp p,wide_2_up
    xor a
    sub e
    ld e,a
    sbc a,a
    sub d
    ld d,a
    jr wide_2_up
wide_2_same:
    ld e,c
    ld d,b
    jr wide_2_near
wide_2_none:
    exx
    xor a
    ld (hl),a
    inc l
    ld (hl),a
    inc l
    exx
    jr wide_done
wide_2_up:
    ld a,e
    exx
    ld (hl),a
    inc l
    exx
    ld a,d
    exx
    ld (hl),a
    inc l
    exx
wide_done:
    exx
wide_ended:
    dec ixl
    jp nz,wide_next
    push hl
    exx
    pop hl
    jp ways_next
wide_opposite:
    push de
    call way_opposite
    pop de
    jp wide_ended

; A part of a corner is the sum of three ways, at BC, DE and HL. The other registers have the way in DEEP.
MACRO part_add
    ld a,(de)
    inc e
    add a,(hl)
    inc l
    ld ixl,a
    ld a,(de)
    inc e
    adc a,(hl)
    inc l
    ld ixh,a
    ld a,(bc)
    inc c
    add a,ixl
ENDM

; IYH: 8 * the number of the corner, the low byte of its places in CORNERS and in DEEP.
_points_make:
    push ix
    push iy
    ld a,(_point_count)
    ld (points_left),a
    ld hl,0x7F00                ; codes_any 0, codes_all 0x7F
    ld (_codes_any),hl
    ld iyh,0
    ld a,(_zoom)
    ld (point_zoom + 1),a
    ld de,(_near_z)
    or a
    sbc hl,hl
    sbc hl,de
    ld (point_near + 1),hl
    ld a,(ways_level)
    or a
    ld hl,point_level
    jr nz,point_kind_set
    ld hl,point_sums
point_kind_set:
    ld (point_kind + 1),hl
    exx
    ld hl,DEEP * 256
    exx
    ld hl,(_point_at)
point:
    ld e,(hl)
    inc hl
    ld c,(hl)
    inc hl
    ld a,(hl)
    inc hl
    ld (point_from + 1),hl
    ld l,a
    ld h,WAYS
    ld d,h
    ld b,h
point_kind:
    jp point_sums
; Only the way along y goes up or down, and it goes to no side.
point_level:
    ld a,(de)
    inc e
    add a,(hl)
    inc l
    exx
    ld (hl),a
    inc l
    exx
    ld a,(de)
    adc a,(hl)
    exx
    ld (hl),a
    inc l
    exx
    inc c
    inc c
    ld a,(bc)
    inc c
    exx
    ld (hl),a
    inc l
    exx
    ld a,(bc)
    exx
    ld (hl),a
    inc l
    exx
    ld a,3
    add a,e
    ld e,a
    ld a,3
    add a,l
    ld l,a
    ld a,(de)
    inc e
    add a,(hl)
    inc l
    exx
    ld e,a
    exx
    ld a,(de)
    adc a,(hl)
    exx
    ld d,a
    jp point_zoom
point_sums:
REPT 2
    part_add
    exx
    ld (hl),a
    inc l
    exx
    ld a,(bc)
    inc c
    adc a,ixh
    exx
    ld (hl),a
    inc l
    exx
ENDR
    part_add
    exx
    ld e,a
    exx
    ld a,(bc)
    adc a,ixh
    exx
    ld d,a                      ; DE: z. From here on in the other registers
point_zoom:
    ld b,0
    bsra de,b
    ld (hl),e
    inc l
    ld (hl),d
point_near:
    ld hl,0
    add hl,de
    bit 7,h
    jp nz,point_behind
    ; BC: 65536 * 512 / m with m = z / 2^b from 512 to 1023, as in depth
    ld a,d
    cp 32
    jr c,point_nearer
    ld b,4                      ; most are here: they have been made as large as they can be
    cp 64
    jr c,point_shift
    inc b
    jr point_shift
point_nearer:
    cp 4
    jp c,point_slow
    ld b,3
    cp 16
    jr nc,point_shift
    dec b
    cp 8
    jr nc,point_shift
    dec b
point_shift:
    bsrl de,b
    ld a,b
    ld (point_y_by + 1),a
    ld (point_x_by + 1),a
    ld a,d
    and 1
    or OVERS
    ld h,a
    ld l,e
    ld c,(hl)
    set 1,h
    ld b,(hl)
    ld h,DEEP
    ld a,iyh
    add a,2
    ld l,a
    ld e,(hl)
    inc l
    ld d,(hl)
    ; number * BC / 65536 / 2^(b + 1), to the nearest. b is 1 or more, so no result is too large
    ld a,d
    ex af,af'
    bit 7,d
    jr z,point_y_up
    xor a
    sub e
    ld e,a
    sbc a,a
    sub d
    ld d,a
point_y_up:
    ld h,d
    ld l,e
    ld e,c
    mul d,e
    ex de,hl                    ; HL the high byte by C, DE the number
    ld a,d
    ld d,b
    mul d,e
    add hl,de
    ld d,a
    ld e,b
    mul d,e
    jr nc,point_y_mid
    inc d
point_y_mid:
    ld a,h
    add de,a
    ld a,b
point_y_by:
    ld b,0
    bsrl de,b
    ld b,a
    srl d
    rr e
    jr nc,point_y_near
    inc de
point_y_near:
    ex af,af'
    rla
    ld a,64
    jr c,point_y_minus
    add a,e
    ld e,a
    ld a,0
    adc a,d
    jr point_y_there
point_y_minus:
    sub e
    ld e,a
    ld a,0
    sbc a,d
point_y_there:
    ld d,a
    ld h,CORNERS
    ld a,iyh
    add a,3
    ld l,a
    ld a,d
    ld (hl),e
    inc l
    ld (hl),a
    or a
    jr nz,point_y_far
    ld iyl,a
    ld a,e
    cp TOP
    jr c,point_y_above
    cp BOTTOM + 1
    jr c,point_y_done
point_y_below:
    ld iyl,8
    jr point_y_done
point_y_far:
    jp p,point_y_below
point_y_above:
    ld iyl,4
point_y_done:
    ld h,DEEP
    ld a,iyh
    ld l,a
    ld e,(hl)
    inc l
    ld d,(hl)
    ld a,d
    ex af,af'
    bit 7,d
    jr z,point_x_up
    xor a
    sub e
    ld e,a
    sbc a,a
    sub d
    ld d,a
point_x_up:
    ld h,d
    ld l,e
    ld e,c
    mul d,e
    ex de,hl                    ; HL the high byte by C, DE the number
    ld a,d
    ld d,b
    mul d,e
    add hl,de
    ld d,a
    ld e,b
    mul d,e
    jr nc,point_x_mid
    inc d
point_x_mid:
    ld a,h
    add de,a
    ld a,b
point_x_by:
    ld b,0
    bsrl de,b
    ld b,a
    srl d
    rr e
    jr nc,point_x_near
    inc de
point_x_near:
    ex af,af'
    rla
    ld a,128
    jr c,point_x_minus
    add a,e
    ld e,a
    ld a,0
    adc a,d
    jr point_x_there
point_x_minus:
    sub e
    ld e,a
    ld a,0
    sbc a,d
point_x_there:
    ld d,a
    ld h,CORNERS
    ld a,iyh
    inc a
    ld l,a
    ld a,d
    ld (hl),e
    inc l
    ld (hl),a
    dec l
    dec l
    or a
    jr nz,point_x_far
    ld a,e
    cp LEFT
    jr c,point_x_left
    cp RIGHT + 1
    jr nc,point_x_right
    ld a,iyl
    ld (hl),a
    jp point_code
point_x_far:
    jp m,point_x_left
point_x_right:
    ld a,iyl
    or 2
    ld (hl),a
    jp point_code
point_x_left:
    ld a,iyl
    or 1
    ld (hl),a
point_code:                     ; A: where it is off the screen
    ld hl,_codes_any
    ld b,a
    or (hl)
    ld (hl),a
    inc hl
    ld a,b
    and (hl)
    ld (hl),a
point_next:
    ld a,iyh
    add a,8
    ld iyh,a
    ld l,a
    ld h,DEEP
    exx
    ld hl,points_left
    dec (hl)
point_from:
    ld hl,0
    jp nz,point
    pop iy
    pop ix
    ret
point_behind:
    ld h,CORNERS
    ld a,iyh
    ld l,a
    ld a,0xC0
    ld (hl),a
    jp point_code

; z is less than 1024: the products can be too large. DE: z.
point_slow:
    ex de,hl
    call depth
    ld (over),bc
    ld iyl,0
    ld h,DEEP
    ld a,iyh
    add a,2
    ld l,a
    ld e,(hl)
    inc l
    ld d,(hl)
    push hl
    call divide
    pop hl
    dec h                       ; to the same place in CORNERS
    ld a,64
    add a,e
    ld e,a
    ld a,0
    adc a,d
    ld (hl),e
    inc l
    ld (hl),a
    ld bc,TOP * 256 + BOTTOM
    call side_of_window
    add a,a
    add a,a
    or iyl
    ld iyl,a
    inc h
    dec l
    dec l
    dec l
    ld d,(hl)
    dec l
    ld e,(hl)
    push hl
    ld bc,(over)
    call divide
    pop hl
    dec h
    ld a,128
    add a,e
    ld e,a
    ld a,0
    adc a,d
    inc l
    ld (hl),e
    inc l
    ld (hl),a
    ld bc,LEFT * 256 + RIGHT
    call side_of_window
    or iyl
    dec l
    dec l
    ld (hl),a
    jp point_code

; A: 0 when A * 256 + E is from B to C, 1 before that, 2 after it.
side_of_window:
    or a
    jr nz,side_far
    ld a,e
    cp b
    jr c,side_before
    ld a,c
    cp e
    ld a,0
    ret nc
side_after:
    ld a,2
    ret
side_far:
    jp p,side_after
side_before:
    ld a,1
    ret


; actor_t: flies 3, head_a 16, head_b 18, pitch_a 20, pitch_b 21, roll_a 22, roll_b 23.
_node_angles:
    ld a,3
    add hl,a
    ld a,(hl)
    ld b,a
    ld a,13
    add hl,a
    ld e,(hl)
    inc hl
    ld d,(hl)
    inc hl
    push bc
    ld c,(hl)
    inc hl
    ld b,(hl)
    inc hl
    push hl
    call angle_between
    ld (_node_head),hl
    ld a,h
    ld (_rough_head),a
    pop hl
    pop bc
    ld a,b
    or a
    jr z,angles_level
    call angle_byte
    ld (_node_pitch),de
    ld a,d
    ld (_rough_pitch),a
    call angle_byte
    ld (_node_roll),de
    ld a,d
    ld (_rough_roll),a
    ret
angles_level:
    ld (_rough_pitch),a
    ld (_rough_roll),a
    ld h,a
    ld l,a
    ld (_node_pitch),hl
    ld (_node_roll),hl
    ret
; DE = the angle at HL and HL + 1. HL goes on by 2.
angle_byte:
    ld d,(hl)
    inc hl
    ld b,(hl)
    inc hl
    ld e,0
    ld c,e
    push hl
    call angle_between
    ex de,hl
    pop hl
    ret
; HL = DE + (BC - DE) * the part of the pass
angle_between:
    ld h,b
    ld l,c
    or a
    sbc hl,de
    ex de,hl
    ret z                       ; it does not turn: HL is DE
    ex de,hl
    push de
    call _along
    pop de
    add hl,de
    ret

; model_t: numbers 0, far_numbers 2, points 4, radius 8, count 10, plain_count 11, size 14, far_size 15, plain_x 17, plain_z 18.
; IYL: 0 for all the corners with their own depth, 1 for points_flat, 2 for points_middle.
_model_points:
    push iy
    ld a,l
    ld (_point_count),a
    ld hl,(_node_model)
    ld de,_number_at
    ldi
    ldi
    inc hl
    inc hl
    ld de,_point_at
    ldi
    ldi
    ld a,5
    add hl,a
    ld a,(_point_count)
    ld b,a
    ld a,(hl)
    sub b
    ld b,a                      ; 0: only the plain corners
    ld a,3
    add hl,a
    ld a,(hl)
    ld (_number_size),a
    inc hl
    ld a,(hl)
    ld (points_far),a
    inc b
    ld de,0xFFFF
    djnz model_whole
    inc hl
    inc hl
    ld e,(hl)
    inc hl
    ld d,(hl)
model_whole:
    ld (_ways_x),de             ; and _ways_z
    ; far enough?
    ld hl,(_node_radius)
    ld d,h
    ld e,l
    add hl,hl
    add hl,hl
    add hl,de
    ex de,hl
    ld hl,(_node + 12)
    bit 7,h                     ; its middle can be behind the eye
    jp nz,model_near
    or a
    sbc hl,de
    jp c,model_near
    ld b,a
    ld de,1024
    bsla de,b
    ld hl,(_node + 12)
    or a
    sbc hl,de
    jp c,model_near
    ld hl,(_node_model)
    ld de,MODEL_RUNWAY
    or a
    sbc hl,de
    jp z,model_near
    ld a,(_zoom)
    ld b,a
    ld de,(_node + 10)
    bsra de,b
    ex de,hl
    call _node_ratios
    ; It reaches 256 / 14 or 256 / 8 pixels from its middle. points_flat has no test of the sides of the picture, so all of
    ; it must be inside
    ld iyl,2
    ld hl,(_node_radius)
    ld a,(_busy)
    or a
    jr z,model_few
    add hl,hl
    add hl,hl
    add hl,hl
    ld bc,34
    jr model_least
model_few:
    ld d,h
    ld e,l
    add hl,hl
    add hl,de
    add hl,hl
    add hl,de
    add hl,hl                   ; 14 times
    ld bc,20
model_least:
    ex de,hl
    ld hl,(_node + 12)
    or a
    sbc hl,de
    jr c,model_middle
    ld de,96                    ; 0 <= x + 96 - BC and x + BC <= 95
    ld hl,(_node_x)
    call model_inside
    jr nz,model_middle
    ld de,48
    ld hl,(_node_y)
    call model_inside
    jr nz,model_middle
    ld iyl,1
model_middle:
    ld a,(_node + 3)
    ld hl,points_far
    add a,(hl)
    sub iyl
    cpl                         ; HL = 2^(25 + A) / z: node_ratios has BC / 2^(shift - 1) of it
    ld b,a
    ld a,(points_shift)
    add a,b
    ld b,a
    ld de,(points_over)
    bsrl de,b
    ex de,hl
    ld a,iyl
    dec a
    ld a,6
    jr z,model_scale
    ld a,9
model_scale:
    push af
    inc sp
    push hl
    call _way_scale
    ld hl,(_node_model)
    ld a,(_number_size)
    inc a
    jr nz,model_small
    ld (_number_size),a         ; SMALLEST
model_small:
    inc hl
    inc hl
    ld de,_number_at
    ldi
    ldi
    ld a,6
    ld (_scale_by),a
    ld a,iyl
    dec a
    jr nz,model_corrected
    ld hl,0
    ld (_way_m + 12),hl
    ld (_way_m + 14),hl
    ld (_way_m + 16),hl
    ld a,(_node_x)
    add a,128
    ld h,a
    ld l,0x80
    ld (_thing_at),hl
    ld a,(_node_y)
    add a,64
    ld h,a
    ld (_thing_at + 2),hl
    call _ways_make
    call _points_flat
    pop iy
    ret
model_corrected:
    ld hl,(_node_x)
    ld b,7
    ex de,hl
    bsla de,b
    ld (_thing_at),de
    ld de,(_node_y)
    bsla de,b
    ld (_thing_at + 2),de
    ld hl,0
    ld (_thing_at + 4),hl
    call _ways_make
    call _points_middle
    pop iy
    ret
model_near:
    ld hl,_thing_m
    ld de,_way_m
    ld bc,18
    ldir
    ld hl,_node + 6
    ld de,_thing_at
    ld c,6
    ldir
    ld a,(_node + 3)
    ld (_scale_by),a
    call _ways_make
    call _points_make
    pop iy
    ret
; Z when HL is at least BC inside both ends of -DE to DE - 1.
model_inside:
    add hl,de
    push hl
    or a
    sbc hl,bc
    bit 7,h
    pop hl
    ret nz
    add hl,bc
    or a
    sbc hl,de
    sbc hl,de                   ; below 0 when it is inside
    ld a,h
    cpl
    and 0x80
    ret

; node_x and node_y = the middle of the node on the screen, as ratio has it: HL is its depth.
_node_ratios:
    push ix
    push iy
    call depth
    ld (points_over),bc
    ld a,ixl
    ld (points_shift),a
    push bc
    ld de,(_node + 6)
    call divide
    ld (_node_x),de
    pop bc
    ld de,(_node + 8)
    call divide
    ld (_node_y),de
    pop iy
    pop ix
    ret

; node_t: scale 3, actor 4, at 6, depth 12. actor_t: pitch 20, roll 22.
defc PIECE = 33
defc MODEL_LENGTH = 39
defc MODEL_RUNWAY = 0x5200 + 21 * MODEL_LENGTH      ; picture.h
_piece_put:
    ld hl,(_node + 12)
    ld de,-7 * PIECE
    add hl,de
    bit 7,h
    ld l,0
    ret nz
    push ix
    push iy
    ld de,(_node + 10)
    ld a,(_zoom)
    ld b,a
    bsra de,b
    ex de,hl
    call depth
    push bc
    ld de,(_node + 6)
    call divide
    ld (piece_x),de
    pop bc
    push bc
    ld de,(_node + 8)
    call divide
    ld (piece_y),de
    ld de,PIECE
    ld a,(_node + 3)
    ld b,a
    bsla de,b
    pop bc
    call divide
    ld a,e
    ld (piece_r),a
    xor a
    ld (piece_cut),a
    ld hl,(piece_x)
    ld bc,96
    call piece_side
    jp c,piece_done
    ld hl,(piece_y)
    ld bc,48
    call piece_side
    jp c,piece_done
    ; the two axes of the diamond
    ld hl,(_node + 4)
    ld a,20
    add hl,a
    call piece_angle
    push hl
    push af
    add a,64
    call rough_sine
    call piece_part
    ld (piece_ax),a
    pop af
    call rough_sine
    call piece_part
    ld (piece_ay),a
    pop hl
    call piece_angle
    and 127
    call rough_sine
    srl a
    add a,12                    ; how much of its width shows, of 64
    ld b,a
    ld d,a
    ld a,(piece_ay)
    ld e,a
    call rough_part
    neg
    ld (piece_bx),a
    ld d,b
    ld a,(piece_ax)
    ld e,a
    call rough_part
    ld (piece_by),a
    ld ix,(_list_end)
    ld a,(piece_cut)
    or a
    ld a,4
    jr nz,piece_head
    ld a,0x44
piece_head:
    ld (ix+0),a
    ld a,(_tint_plain)
    add a,160                   ; C_FIRE
    ld (ix+1),a
    inc ix
    inc ix
    ld bc,(piece_ax)            ; C: along x, B: along y
    call piece_corner
    ld bc,(piece_bx)
    call piece_corner
    ld bc,(piece_ax)
    call piece_opposite
    ld bc,(piece_bx)
    call piece_opposite
    ld bc,(piece_ax)
    ld a,(piece_cut)
    or a
    call z,piece_corner
    ld (_list_end),ix
piece_done:
    pop iy
    pop ix
    ld l,1
    ret

; HL: its middle, BC: half of the picture. Carry: all of it is outside. piece_cut is not 0 when a part of it is.
piece_side:
    add hl,bc
    ld a,(piece_r)
    ld e,a
    ld d,0
    push hl
    or a
    sbc hl,de
    bit 7,h
    call nz,piece_is_cut
    or a
    sbc hl,bc
    or a
    sbc hl,bc
    pop hl
    bit 7,h
    jr nz,piece_low
    push hl
    add hl,de
    or a
    sbc hl,bc
    or a
    sbc hl,bc                   ; the last column is one less
    bit 7,h
    call z,piece_is_cut
    pop hl
    or a
    sbc hl,de
    or a
    sbc hl,bc
    or a
    sbc hl,bc
    ld a,h
    cpl
    rla
    ret
piece_low:
    add hl,de
    ld a,h
    rla
    ret
piece_is_cut:
    ld a,1
    ld (piece_cut),a
    ret

; A = the angle at HL and HL + 1 at this time of the pass. HL goes on by 2.
piece_angle:
    ld c,(hl)
    inc hl
    ld a,(hl)
    inc hl
    push hl
    sub c
    ld h,a
    ld l,0
    push bc
    call _along
    pop bc
    ld a,h
    add a,c
    pop hl
    ret

piece_part:
    ld d,a
    ld a,(piece_r)
    ld e,a
    jp rough_part

piece_opposite:
    xor a
    sub c
    ld c,a
    xor a
    sub b
    ld b,a
piece_corner:
    ld hl,(piece_x)
    ld de,128
    ld a,c
    call piece_place
    ld hl,(piece_y)
    ld de,64
    ld a,b
piece_place:
    add hl,de
    ld e,a
    rla
    sbc a,a
    ld d,a
    add hl,de
    ld (ix+0),l
    inc ix
    ld a,(piece_cut)
    or a
    ret z
    ld (ix+0),h
    inc ix
    ret

; own_m as turn_make has it, from sines of 7 bits: 64 is 1.
MACRO rough_times one, other
    ld a,(one)
    ld d,a
    ld a,(other)
    ld e,a
    call rough_part
ENDM

_turn_rough:
    ld a,(_rough_head)
    call rough_sine
    ld (rough_s),a
    ld a,(_rough_head)
    add a,64
    call rough_sine
    ld (rough_c),a
    ld a,(_rough_pitch)
    call rough_sine
    ld (rough_sp),a
    ld (_own_m + 15),a
    ld a,(_rough_pitch)
    add a,64
    call rough_sine
    ld (rough_cp),a
    ld a,(_rough_roll)
    call rough_sine
    ld (rough_sr),a
    ld a,(_rough_roll)
    add a,64
    call rough_sine
    ld (rough_cr),a
    rough_times rough_sp, rough_s
    neg
    ld (rough_a),a
    rough_times rough_sp, rough_c
    neg
    ld (rough_b),a
    rough_times rough_cp, rough_s
    ld (_own_m + 13),a
    rough_times rough_cp, rough_c
    ld (_own_m + 17),a
    rough_times rough_sr, rough_a
    ld c,a
    rough_times rough_cr, rough_c
    sub c
    ld (_own_m + 1),a
    rough_times rough_sr, rough_cp
    neg
    ld (_own_m + 3),a
    rough_times rough_sr, rough_b
    ld c,a
    rough_times rough_cr, rough_s
    add a,c
    neg
    ld (_own_m + 5),a
    rough_times rough_cr, rough_a
    ld c,a
    rough_times rough_sr, rough_c
    add a,c
    ld (_own_m + 7),a
    rough_times rough_cr, rough_cp
    ld (_own_m + 9),a
    rough_times rough_sr, rough_s
    ld c,a
    rough_times rough_cr, rough_b
    sub c
    ld (_own_m + 11),a
    ret

; 7 bits are enough for 8 shades. The light is below 0 on all three axes: sum = 128 * 213 - (m + 128) . (57, 95, 61).
_light_make:
    ld bc,_own_m + 1
    ld hl,-128 * 213 & 0xFFFF
    ld a,(bc)
    inc bc
    inc bc
    xor 0x80
    ld d,a
    ld e,57
    mul d,e
    add hl,de
    ld a,(bc)
    inc bc
    inc bc
    xor 0x80
    ld d,a
    ld e,95
    mul d,e
    add hl,de
    ld a,(bc)
    inc bc
    inc bc
    xor 0x80
    ld d,a
    ld e,61
    mul d,e
    add hl,de
    ld de,63                    ; so that what is less than nothing goes down when it is turned round
    add hl,de
    add hl,hl
    add hl,hl
    ld a,h
    neg
    ld (_sun + 0),a
    ld hl,-128 * 213 & 0xFFFF
    ld a,(bc)
    inc bc
    inc bc
    xor 0x80
    ld d,a
    ld e,57
    mul d,e
    add hl,de
    ld a,(bc)
    inc bc
    inc bc
    xor 0x80
    ld d,a
    ld e,95
    mul d,e
    add hl,de
    ld a,(bc)
    inc bc
    inc bc
    xor 0x80
    ld d,a
    ld e,61
    mul d,e
    add hl,de
    ld de,63                    ; so that what is less than nothing goes down when it is turned round
    add hl,de
    add hl,hl
    add hl,hl
    ld a,h
    neg
    ld (_sun + 1),a
    ld hl,-128 * 213 & 0xFFFF
    ld a,(bc)
    inc bc
    inc bc
    xor 0x80
    ld d,a
    ld e,57
    mul d,e
    add hl,de
    ld a,(bc)
    inc bc
    inc bc
    xor 0x80
    ld d,a
    ld e,95
    mul d,e
    add hl,de
    ld a,(bc)
    inc bc
    inc bc
    xor 0x80
    ld d,a
    ld e,61
    mul d,e
    add hl,de
    ld de,63                    ; so that what is less than nothing goes down when it is turned round
    add hl,de
    add hl,hl
    add hl,hl
    ld a,h
    neg
    ld (_sun + 2),a
    ; the operands of light_add
    ld bc,0x3800
    ld a,(_sun + 0)
    ld hl,light_0_flip + 1
    ld (hl),0x80
    ld d,128
    or a
    jp p,light_0_up
    ld (hl),0x7F
    dec d
    neg
light_0_up:
    ld (light_0_size + 1),a
    ld e,a
    mul d,e
    ld h,b
    ld l,c
    or a
    sbc hl,de
    ld b,h
    ld c,l
    ld a,(_sun + 1)
    ld hl,light_1_flip + 1
    ld (hl),0x80
    ld d,128
    or a
    jp p,light_1_up
    ld (hl),0x7F
    dec d
    neg
light_1_up:
    ld (light_1_size + 1),a
    ld e,a
    mul d,e
    ld h,b
    ld l,c
    or a
    sbc hl,de
    ld b,h
    ld c,l
    ld a,(_sun + 2)
    ld hl,light_2_flip + 1
    ld (hl),0x80
    ld d,128
    or a
    jp p,light_2_up
    ld (hl),0x7F
    dec d
    neg
light_2_up:
    ld (light_2_size + 1),a
    ld e,a
    mul d,e
    ld h,b
    ld l,c
    or a
    sbc hl,de
    ld b,h
    ld c,l
    ld (light_from + 1),bc
    ret

; A = the sine of A in the upper bits of the table.
rough_sine:
    ld l,a
    ld h,0
    add hl,hl
    ld de,SINES + 1
    add hl,de
    ld a,(hl)
    ret

; A = D * E / 64, rounded down. Keeps BC.
rough_part:
    ld h,d
    ld l,e
    mul d,e
    ld a,d
    bit 7,h
    jr z,rough_e
    sub l
rough_e:
    bit 7,l
    jr z,rough_d
    sub h
rough_d:
    sla e
    rla
    sla e
    rla
    ret

; Each part is a sum of three products of upper bytes, times 4. The view is the same for all things of a picture: rough_ready
; puts its sizes and signs into the code, in the way of light_add.
_eye_times_rough:
    ld a,(_rough_set)
    or a
    call z,rough_ready
    ld bc,_own_m + 1
    ld a,3
    ld (times_left),a
    ld hl,_thing_m
    ld (rough_to),hl
rough_next:
rough_0_from:
    ld hl,0
    ld a,(bc)
    inc bc
    inc bc
rough_00_flip:
    xor 0x80
    ld d,a
rough_00_size:
    ld e,0
    mul d,e
    add hl,de
    ld a,(bc)
    inc bc
    inc bc
rough_01_flip:
    xor 0x80
    ld d,a
rough_01_size:
    ld e,0
    mul d,e
    add hl,de
    ld a,(bc)
rough_02_flip:
    xor 0x80
    ld d,a
rough_02_size:
    ld e,0
    mul d,e
    add hl,de
    dec bc
    dec bc
    dec bc
    dec bc
    add hl,hl
    add hl,hl
    ex de,hl
    ld hl,(rough_to)
    ld a,0
    add hl,a
    ld (hl),e
    inc hl
    ld (hl),d
rough_1_from:
    ld hl,0
    ld a,(bc)
    inc bc
    inc bc
rough_10_flip:
    xor 0x80
    ld d,a
rough_10_size:
    ld e,0
    mul d,e
    add hl,de
    ld a,(bc)
    inc bc
    inc bc
rough_11_flip:
    xor 0x80
    ld d,a
rough_11_size:
    ld e,0
    mul d,e
    add hl,de
    ld a,(bc)
rough_12_flip:
    xor 0x80
    ld d,a
rough_12_size:
    ld e,0
    mul d,e
    add hl,de
    dec bc
    dec bc
    dec bc
    dec bc
    add hl,hl
    add hl,hl
    ex de,hl
    ld hl,(rough_to)
    ld a,6
    add hl,a
    ld (hl),e
    inc hl
    ld (hl),d
rough_2_from:
    ld hl,0
    ld a,(bc)
    inc bc
    inc bc
rough_20_flip:
    xor 0x80
    ld d,a
rough_20_size:
    ld e,0
    mul d,e
    add hl,de
    ld a,(bc)
    inc bc
    inc bc
rough_21_flip:
    xor 0x80
    ld d,a
rough_21_size:
    ld e,0
    mul d,e
    add hl,de
    ld a,(bc)
rough_22_flip:
    xor 0x80
    ld d,a
rough_22_size:
    ld e,0
    mul d,e
    add hl,de
    add hl,hl
    add hl,hl
    ex de,hl
    ld hl,(rough_to)
    ld a,12
    add hl,a
    ld (hl),e
    inc hl
    ld (hl),d
    ld hl,(rough_to)
    inc hl
    inc hl
    ld (rough_to),hl
    inc bc
    inc bc
    ld a,(times_left)
    dec a
    ld (times_left),a
    jp nz,rough_next
    ret

rough_ready:
    ld a,1
    ld (_rough_set),a
    ld bc,0
    ld a,(_eye_m + 1)
    ld hl,rough_00_flip + 1
    call rough_part_ready
    ld a,(_eye_m + 3)
    ld hl,rough_01_flip + 1
    call rough_part_ready
    ld a,(_eye_m + 5)
    ld hl,rough_02_flip + 1
    call rough_part_ready
    ld (rough_0_from + 1),bc
    ld bc,0
    ld a,(_eye_m + 7)
    ld hl,rough_10_flip + 1
    call rough_part_ready
    ld a,(_eye_m + 9)
    ld hl,rough_11_flip + 1
    call rough_part_ready
    ld a,(_eye_m + 11)
    ld hl,rough_12_flip + 1
    call rough_part_ready
    ld (rough_1_from + 1),bc
    ld bc,0
    ld a,(_eye_m + 13)
    ld hl,rough_20_flip + 1
    call rough_part_ready
    ld a,(_eye_m + 15)
    ld hl,rough_21_flip + 1
    call rough_part_ready
    ld a,(_eye_m + 17)
    ld hl,rough_22_flip + 1
    call rough_part_ready
    ld (rough_2_from + 1),bc
    ret
; HL at the operand of xor, that of ld e is 3 bytes on. A: a part of the view. BC = BC - what it adds.
rough_part_ready:
    ld (hl),0x80
    ld d,128
    or a
    jp p,rough_part_up
    ld (hl),0x7F
    dec d
    neg
rough_part_up:
    inc hl
    inc hl
    inc hl
    ld (hl),a
    ld e,a
    mul d,e
    ld h,b
    ld l,c
    or a
    sbc hl,de
    ld b,h
    ld c,l
    ret

; thing_m for a thing that only has a heading: own_m has c, 0, -s, then 0, 1, 0, then s, 0, c.
_eye_times_head:
    ld bc,_eye_m
    ld hl,_thing_m
    ld a,3
head_row:
    ld (times_rows),a
    ld a,(bc)
    ld e,a
    inc bc
    ld a,(bc)
    ld d,a
    inc bc
    ld (head_x),de
    ld a,(bc)                   ; the middle one stays
    ld e,a
    inc bc
    ld a,(bc)
    ld d,a
    inc bc
    inc hl
    inc hl
    ld (hl),e
    inc hl
    ld (hl),d
    dec hl
    dec hl
    dec hl
    ld a,(bc)
    ld e,a
    inc bc
    ld a,(bc)
    ld d,a
    inc bc
    ld (head_z),de
    push bc
    push hl
    ex de,hl
    ld de,(_own_m + 4)
    call scale_go
    push hl
    ld hl,(head_x)
    ld de,(_own_m)
    call scale_go
    pop de
    add hl,de
    ex de,hl
    pop hl
    ld (hl),e
    inc hl
    ld (hl),d
    inc hl
    inc hl
    inc hl
    push hl
    ld hl,(head_z)
    ld de,(_own_m + 16)
    call scale_go
    push hl
    ld hl,(head_x)
    ld de,(_own_m + 12)
    call scale_go
    pop de
    add hl,de
    ex de,hl
    pop hl
    ld (hl),e
    inc hl
    ld (hl),d
    inc hl
    pop bc
    ld a,(times_rows)
    dec a
    jp nz,head_row
    ret

; The product is the upper half of the size by 4 * over, or the number itself when over is 1.
_way_scale:
    pop hl
    pop de                      ; over
    dec sp
    pop bc                      ; B: n
    push hl
    ex de,hl
    add hl,hl
    add hl,hl
    jr c,scale_copy
    ld a,h
    ld (scale_high + 1),a
    ld a,l
    ld (scale_low_2 + 1),a
    ld a,h
    ld (scale_high_2 + 1),a
    ld a,l
    ld (scale_low + 1),a
    ld hl,_thing_m
    ld de,_way_m
    ld a,b
scale_next:
    ex af,af'
    push de
    ld c,(hl)
    inc hl
    ld b,(hl)
    inc hl
    push hl
    ld h,b                      ; its sign
    bit 7,b
    jr z,scale_plus
    xor a
    sub c
    ld c,a
    sbc a,a
    sub b
    ld b,a
scale_plus:
    push hl
    ld d,c
scale_low:
    ld e,0
    mul d,e
    ld a,d
    ld d,b
scale_low_2:
    ld e,0
    mul d,e
    add de,a
    ex de,hl
    ld d,c
scale_high:
    ld e,0
    mul d,e
    add hl,de
    ld d,b
scale_high_2:
    ld e,0
    mul d,e
    jr nc,scale_carried
    inc d
scale_carried:
    ld a,h
    add de,a
    rl l
    jr nc,scale_rounded
    inc de
scale_rounded:
    pop af                      ; A: its sign
    pop hl
    ex (sp),hl
    or a
    jp p,scale_store
    xor a
    sub e
    ld e,a
    sbc a,a
    sub d
    ld d,a
scale_store:
    ld (hl),e
    inc hl
    ld (hl),d
    inc hl
    ex de,hl
    pop hl
    ex af,af'
    dec a
    jr nz,scale_next
    ret
scale_copy:
    ld c,b
    ld b,0
    sla c
    ld hl,_thing_m
    ld de,_way_m
    ldir
    ret

_points_flat:
    push ix
    ld a,(_point_count)
    ld ixl,a
    ld hl,0                     ; all are on the screen
    ld (_codes_any),hl
    exx
    ld hl,CORNERS * 256
    exx
    ld hl,(_point_at)
flat_point:
    ld e,(hl)
    inc hl
    ld c,(hl)
    inc hl
    ld a,(hl)
    inc hl
    push hl
    ld l,a
    ld h,WAYS
    ld d,h
    ld b,h
    exx
    ld (hl),0
    inc l
    exx
REPT 2
    ld a,(de)
    inc e
    add a,(hl)
    inc l
    ld ixh,a
    ld a,(de)
    inc e
    adc a,(hl)
    inc l
    push de
    ld d,a
    ld a,(bc)
    inc c
    add a,ixh
    ld a,(bc)
    inc c
    adc a,d
    pop de
    exx
    ld (hl),a
    inc l
    ld (hl),0
    inc l
    exx
ENDR
    exx
    inc l
    inc l
    inc l
    exx
    pop hl
    dec ixl
    jr nz,flat_point
    pop ix
    ret

; X = X - X * g / 512 with g from TABLE_NEARER, X the sum of three ways: what is nearer or farther than the middle of the thing
; moves away from the middle of the view or to it.
_points_middle:
    push ix
    push iy
    ld a,(_point_count)
    ld (points_left),a
    ld hl,0x7F00
    ld (_codes_any),hl
    exx
    ld hl,CORNERS * 256
    exx
    ld hl,(_point_at)
middle_point:
    ld e,(hl)
    inc hl
    ld c,(hl)
    inc hl
    ld a,(hl)
    inc hl
    push hl
    ld l,a
    ld h,WAYS
    ld d,h
    ld b,h
    part_add
    ld iyl,a
    ld a,(bc)
    inc c
    adc a,ixh
    ld iyh,a
    push iy                     ; x
    part_add
    ld iyl,a
    ld a,(bc)
    inc c
    adc a,ixh
    ld iyh,a                    ; IY: y
    part_add
    ld l,a
    ld a,(bc)
    adc a,ixh
    ld h,a
    ld de,32
    add hl,de
    add hl,hl
    add hl,hl
    ld l,h
    ld h,NEARER
    ld c,(hl)                   ; C: g
    pop de
    call middle_part
    ld hl,128 * 128 + 64
    add hl,de
    add hl,hl                   ; no x is so far off that this overflows
    ld ixl,0
    ld a,h
    jr c,middle_x_out
    cp LEFT
    jr c,middle_left
    cp RIGHT + 1
    jr c,middle_x
    jr middle_right
middle_x_out:
    cp 0x80                     ; below 0, or 256 and more
    jr nc,middle_left
middle_right:
    ld ixl,2
    ld b,0
    jr nc,middle_x_put
    ld b,1
    jr middle_x_put
middle_left:
    ld ixl,1
    ld b,0
    jr c,middle_x_put
    ld b,0xFF
    jr middle_x_put
middle_x:
    ld b,0
middle_x_put:
    exx
    inc l
    ld (hl),a
    inc l
    exx
    ld a,b
    exx
    ld (hl),a
    inc l
    exx
    push iy
    pop de
    call middle_part
    ld hl,64 * 128 + 64
    add hl,de
    add hl,hl
    ld b,0
    ld a,h
    jr nc,middle_y_in
    ld b,0xFF                   ; above 0. No y is 256 or more
    jr middle_above
middle_y_in:
    cp TOP
    jr c,middle_above
    cp BOTTOM + 1
    jr c,middle_y_put
    ld a,ixl
    or 8
    jr middle_y_code
middle_above:
    ld a,ixl
    or 4
middle_y_code:
    ld ixl,a
    ld a,h
middle_y_put:
    exx
    ld (hl),a
    inc l
    exx
    ld a,b
    exx
    ld (hl),a
    dec l
    dec l
    dec l
    dec l
    exx
    ld a,ixl
    ld de,(_codes_any)          ; E any, D all
    or e
    ld e,a
    ld a,ixl
    and d
    ld d,a
    ld (_codes_any),de
    ld a,ixl
    exx
    ld (hl),a
    ld a,l
    add a,8
    ld l,a
    exx
    pop hl
    ld a,(points_left)
    dec a
    ld (points_left),a
    jp nz,middle_point
    pop iy
    pop ix
    ret

; DE = DE - DE * C / 512, the product cut towards zero. Keeps BC.
middle_part:
    push bc
    ld b,d                      ; its sign
    push de
    bit 7,d
    jr z,middle_up
    xor a
    sub e
    ld e,a
    sbc a,a
    sub d
    ld d,a
middle_up:
    ld a,c
    or a
    jp p,middle_size
    neg
middle_size:
    ld h,d
    ld d,a
    mul d,e
    ld l,d
    ld d,h
    ld e,a
    mul d,e
    ld a,l
    add de,a
    srl d
    rr e
    ld a,b
    xor c
    pop hl
    pop bc
    jp m,middle_more
    or a
    sbc hl,de
    ex de,hl
    ret
middle_more:
    add hl,de
    ex de,hl
    ret

; --- the faces -----------------------------------------------------------------------------------

_faces_make:
    ld a,(_codes_all)
    and 0x7F
    ret nz                      ; all of the thing is off one side
    push ix
    push iy
    ld a,(_face_most)           ; 255: no limit, and the code goes over it
    ld hl,(face_free - face - 2) * 256 + 0x18
    inc a
    jr z,face_limit
    ld hl,0x003E                ; ld a,0
face_limit:
    ld (face),hl
    ld hl,(_face_at)
face:
    jr face_free
    ld a,(_face_most)
    or a
    jp z,faces_done
    dec a
    ld (_face_most),a
face_free:
    ld a,(hl)
    or a
    jp z,faces_done
    ld ixh,a                    ; IXH: the head
    and 15
    ld ixl,a                    ; IXL: corners
    ; All of the thing is on the screen, and this is a common face: the corners first, all else when it is seen
    ld a,(_codes_any)
    or a
    jp nz,face_slow
    ld iyh,a
    ld a,ixh
    and 0x60
    jp nz,face_slow
    ld (_face_shown),a
    ld (face_start),hl
    ld a,5
    add hl,a
    ld (_cut_at),hl
    ld d,(hl)
    inc hl
    ld e,(hl)
    inc hl
    ld c,(hl)
    inc hl
    ld b,(hl)                   ; D to C and E to B
    ld a,ixl
    cp 4
    jr nc,quick_small_four
    ld b,d
quick_small_four:
    ld h,CORNERS
    ld iyl,0
    ld l,c
    inc l
    ld a,(hl)
    ld l,d
    inc l
    sub (hl)
    jr nc,quick_faces_1
    neg
    inc iyl
quick_faces_1:
    ld (small_x),a
    ld a,c
    add a,3
    ld l,a
    ld c,(hl)
    ld a,d
    add a,3
    ld l,a
    ld a,c
    sub (hl)
    jr nc,quick_faces_2
    neg
    inc iyh
quick_faces_2:
    ld c,a
    ld l,b
    inc l
    ld a,(hl)
    ld l,e
    inc l
    sub (hl)
    jr nc,quick_faces_3
    neg
    inc iyh
quick_faces_3:
    ld d,a
    ld a,b
    add a,3
    ld l,a
    ld b,(hl)
    ld a,e
    add a,3
    ld l,a
    ld a,b
    sub (hl)
    jr nc,quick_faces_4
    neg
    inc iyl
quick_faces_4:
    ld e,c
    mul d,e
    ld h,a
    ex de,hl                    ; HL the second product
    ld a,(small_x)
    ld e,a
    mul d,e                     ; DE the first
    ld a,iyl
    xor iyh
    rra
    ld a,iyl
    jr c,quick_small_signs
    rra
    jr nc,quick_small_order
    ex de,hl
quick_small_order:
    or a
    sbc hl,de                   ; carry: the first is more
    jr c,quick_seen
    jr quick_away
quick_small_signs:
    rra
    jr c,quick_away
    ld a,h
    or l
    or d
    or e
    jr nz,quick_seen
quick_away:
    ld a,ixh
    rla
    jr c,quick_back
    ld hl,(_cut_at)
    ld a,ixl
    add hl,a
    jp face
quick_seen:
    xor a
quick_back:                     ; carry: it shows from its back
    push af
    ld hl,(face_start)
    inc hl
    ld a,ixh
    and 0x10
    ld a,(_tint)
    jr z,quick_tint
    ld a,(_tint_plain)
quick_tint:
    add a,(hl)
    ld (_face_colour),a
    inc hl
    ld (look_at),hl
    ld hl,(_cut_at)
    ld a,ixl
    add hl,a
    ld iyh,0
    pop af
    push hl                     ; the next face
    jp c,face_write_back
    jp face_write
face_slow:
    ld a,ixh
    ld (_cut_head),a
    inc hl
    ld a,ixh
    and 0x10
    ld a,(_tint)
    jr z,face_tint
    ld a,(_tint_plain)
face_tint:
    add a,(hl)
    ld (_face_colour),a
    inc hl
    ld (look_at),hl
    inc hl
    inc hl
    inc hl
    ld (_cut_at),hl
    ld a,ixl
    add hl,a
    push hl                     ; the next face
    ld a,ixh
    and 0x20
    jr z,face_first
    ld a,(_face_shown)          ; it lies on the face before it
    or a
    jp z,face_next
    jr face_codes
face_first:
    ld (_face_shown),a
face_codes:
    ld a,(_codes_any)
    or a
    ld iyh,a
    jr z,face_inside            ; all of the thing is on the screen
    ld hl,(_cut_at)
    ld b,ixl
    ld d,CORNERS
    ld c,0x7F                   ; C: what all share of where they are off the screen
    ld iyh,0                    ; IYH: all that any has
code_next:
    ld e,(hl)
    inc hl
    ld a,(de)
    ld iyl,a
    or iyh
    ld iyh,a
    ld a,iyl
    and c
    ld c,a
    djnz code_next
    or a
    jp nz,face_next             ; all off one side
face_inside:
    ld a,ixh
    and 0x40
    ld a,iyh
    jr z,face_not_line
    or a
    jp nz,face_cuts
    jp face_write
face_not_line:
    or a
    jp m,face_cuts
    ld a,ixh
    and 0x20
    jp nz,face_write
    ld a,iyh
    or a
    jp nz,face_large
    ; Does it face the eye? The two lines across it say so. All are on the screen, so 8 bits do.
    ld hl,(_cut_at)
    ld d,(hl)
    inc hl
    ld e,(hl)
    inc hl
    ld c,(hl)
    inc hl
    ld b,(hl)                   ; D to C and E to B
    ld a,ixl
    cp 4
    jr nc,small_four
    ld b,d
small_four:
    ld a,iyh
    ld (small_codes + 2),a
    ld iyh,0
    ld h,CORNERS
    ld iyl,0
    ld l,c
    inc l
    ld a,(hl)
    ld l,d
    inc l
    sub (hl)
    jr nc,faces_1
    neg
    inc iyl
faces_1:
    ld (small_x),a
    ld a,c
    add a,3
    ld l,a
    ld c,(hl)
    ld a,d
    add a,3
    ld l,a
    ld a,c
    sub (hl)
    jr nc,faces_2
    neg
    inc iyh
faces_2:
    ld c,a
    ld l,b
    inc l
    ld a,(hl)
    ld l,e
    inc l
    sub (hl)
    jr nc,faces_3
    neg
    inc iyh
faces_3:
    ld d,a
    ld a,b
    add a,3
    ld l,a
    ld b,(hl)
    ld a,e
    add a,3
    ld l,a
    ld a,b
    sub (hl)
    jr nc,faces_4
    neg
    inc iyl
faces_4:
    ld e,c
    mul d,e
    ld h,a
    ex de,hl                    ; HL the second product
    ld a,(small_x)
    ld e,a
    mul d,e                     ; DE the first
    ld a,iyl
    xor iyh
small_codes:
    ld iyh,0                    ; where its corners are, for face_write
    rra
    ld a,iyl
    jr c,small_signs
    rra
    jr nc,small_order
    ex de,hl
small_order:
    or a
    sbc hl,de                   ; carry: the first is more
    jr c,face_write
    jr face_away
small_signs:
    rra
    jr c,face_away
    ld a,h
    or l
    or d
    or e
    jr nz,face_write
face_away:
    ld a,ixh
    rla
    jp nc,face_next
    jp face_write_back          ; it shows from both sides: its corners go the other way round

face_write:
    ld a,0x23                   ; inc hl
    ld hl,(_cut_at)
face_write_go:
    ld (write_step),a
    ld (write_step_2),a
    push hl
    call light_add
    pop hl
    ld a,1
    ld (_face_shown),a
    ld de,(_list_end)
    ld b,ixl
    ld a,iyh
    and 0x0F
    jr nz,face_write_large
    ld a,ixh
    and 0x40
    ld a,0x80
    jr nz,write_head
    ld a,0x40
write_head:
    or ixl
    ld (de),a
    inc de
    ld a,(_face_colour)
    ld (de),a
    inc de
    ld a,(hl)
    ld (write_first + 1),a      ; the first one again at the end
write_next:                     ; HL: the corners, DE: the list
    ld a,(hl)
write_step:
    inc hl
    inc a
    ld c,a
    ld a,b
    ld b,CORNERS
    ex af,af'
    ld a,(bc)
    ld (de),a
    inc de
    inc c
    inc c
    ld a,(bc)
    ld (de),a
    inc de
    ex af,af'
    ld b,a
    djnz write_next
    ld a,ixh
    and 0x40
    jr nz,write_done
    ld h,CORNERS
write_first:
    ld l,0
    inc l
    ld a,(hl)
    ld (de),a
    inc de
    inc l
    inc l
    ld a,(hl)
    ld (de),a
    inc de
write_done:
    ld (_list_end),de
face_next:
    pop hl
    jp face
face_write_large:
    ld a,ixl
    ld (de),a
    inc de
    ld a,(_face_colour)
    ld (de),a
    inc de
write_large:
    ld a,(hl)
write_step_2:
    inc hl
    push hl
    ld h,CORNERS
    inc a
    ld l,a
    push bc
    ldi
    ldi
    ldi
    ldi
    pop bc
    pop hl
    djnz write_large
    jr write_done
face_write_back:
    ld hl,(_cut_at)
    ld a,ixl
    dec a
    add hl,a
    ld a,0x2B                   ; dec hl
    jp face_write_go

face_cuts:
    call light_add
    ld a,(_face_shown)
    push af
    push ix
    ld a,ixh
    and 0xC0                    ; lines, and faces that show from both sides, take the long way
    jr nz,face_cuts_all
    call _cut_near
    ld a,l
    or a
    jr nz,face_cuts_done
face_cuts_all:
    call _face_cut
face_cuts_done:
    pop ix
    pop bc
    ld a,ixh
    and 0x20
    jr z,face_next
    ld a,b
    ld (_face_shown),a
    jr face_next

faces_done:
    pop iy
    pop ix
    ret

; Goes round the face. A corner in front goes to the list as it is. Where the side between two corners goes through
; the plane, a new one goes there. L = 0 when a corner is too far off the screen for the fill.
_cut_near:
    push ix
    push iy
    ld hl,(_cut_at)
    ld a,(_cut_head)
    and 15
    ld (cut_left),a
    dec a
    ld e,a
    ld d,0
    push hl
    add hl,de
    ld a,(hl)
    pop hl
    ld (cut_last),a
    xor a
    ld (cut_count),a
    ld de,(_list_end)
    inc de
    inc de
    ld (cut_to),de
cut_corner:
    ld a,(hl)
    inc hl
    push hl
    ld (cut_this),a
    ld l,a
    ld h,CORNERS
    ld b,(hl)
    ld a,(cut_last)
    ld l,a
    ld a,(hl)
    xor b
    and 0x40
    jr z,cut_same
    push bc
    bit 6,b                     ; E the one behind the plane, D the other
    ld a,(cut_last)
    ld d,a
    ld a,(cut_this)
    ld e,a
    jr nz,cut_order
    ld a,d
    ld d,e
    ld e,a
cut_order:
    call cut_side
    pop bc
    ld a,iyl
    or a
    jp m,cut_fails
cut_same:
    bit 6,b
    jr nz,cut_next
    bit 7,b
    jp nz,cut_fails
    ld a,(cut_this)
    inc a
    ld l,a
    ld h,CORNERS
    ld de,(cut_to)
    ldi
    ldi
    ldi
    ldi
    ld (cut_to),de
    ld hl,cut_count
    inc (hl)
cut_next:
    ld a,(cut_this)
    ld (cut_last),a
    pop hl
    ld a,(cut_left)
    dec a
    ld (cut_left),a
    jr nz,cut_corner
    ld a,(cut_count)
    cp 3
    jp c,cut_ends
    ld b,a
    ld a,(_cut_head)
    and 0x20
    jr nz,cut_keeps             ; it lies on another one, which has had the test
    ; the two lines across it, as in face_large
    ld iy,(_list_end)
    ld a,b
    cp 4
    ld de,(cut_to)              ; the first corner is also the fourth of three
    jr nc,cut_four
    ld l,(iy+2)
    ld h,(iy+3)
    ex de,hl
    ld (hl),e
    inc hl
    ld (hl),d
    inc hl
    ld e,(iy+4)
    ld d,(iy+5)
    ld (hl),e
    inc hl
    ld (hl),d
cut_four:
    ld l,(iy+10)                ; x of 2 less x of 0
    ld h,(iy+11)
    ld e,(iy+2)
    ld d,(iy+3)
    or a
    sbc hl,de
    push hl
    ld l,(iy+16)                ; y of 3 less y of 1
    ld h,(iy+17)
    ld e,(iy+8)
    ld d,(iy+9)
    or a
    sbc hl,de
    pop de
    call times
    push bc
    push hl
    ld l,(iy+12)                ; y of 2 less y of 0
    ld h,(iy+13)
    ld e,(iy+4)
    ld d,(iy+5)
    or a
    sbc hl,de
    push hl
    ld l,(iy+14)                ; x of 3 less x of 1
    ld h,(iy+15)
    ld e,(iy+6)
    ld d,(iy+7)
    or a
    sbc hl,de
    pop de
    call times
    pop de
    or a
    sbc hl,de                   ; the second less the first: below 0 when it faces the eye
    pop hl
    ld d,b
    ld e,c
    ex de,hl
    sbc hl,de
    ld a,h
    rla
    jp nc,cut_ends
cut_keeps:
    ld hl,(_list_end)
    ld a,(cut_count)
    ld (hl),a
    inc hl
    ld a,(_face_colour)
    ld (hl),a
    ld hl,(cut_to)
    ld (_list_end),hl
    ld a,1
    ld (_face_shown),a
cut_ends:
    pop iy
    pop ix
    ld l,1
    ret
cut_fails:
    pop hl
    pop iy
    pop ix
    ld l,0
    ret

; The corner on the side from E, behind the plane, to D. Bit 7 of IYL: it is too far off.
cut_side:
    ld (cut_ends_at),de
    ld h,DEEP
    ld a,e
    add a,4
    ld l,a
    ld c,(hl)
    inc l
    ld b,(hl)                   ; BC: z behind
    ld a,d
    add a,4
    ld l,a
    ld e,(hl)
    inc l
    ld d,(hl)
    ex de,hl
    or a
    sbc hl,bc                   ; from one to the other
    push hl
    ld hl,(_near_z)
    or a
    sbc hl,bc
    ex de,hl                    ; DE: from the one to the plane
    pop hl
    call depth
    ld a,ixl
    sub 5
    ld ixl,a
    ld iyl,0
    call divide                 ; DE = 8192 * the share
    ex de,hl
    add hl,hl
    ld (cut_share),hl
    ld a,4
    call cut_part
    ld (cut_z),hl
    xor a
    call cut_part
    push hl
    ld a,2
    call cut_part
    push hl
    ld hl,(cut_z)
    call depth
    ld (over),bc
    ld iyl,0
    pop de
    call divide
    ld hl,64
    add hl,de
    ex (sp),hl                  ; y stays there
    ex de,hl
    ld bc,(over)
    call divide
    ld hl,128
    add hl,de
    ex de,hl
    ld hl,(cut_to)
    ld (hl),e
    inc hl
    ld (hl),d
    inc hl
    pop de
    ld (hl),e
    inc hl
    ld (hl),d
    inc hl
    ld (cut_to),hl
    ld hl,cut_count
    inc (hl)
    ret

; HL = the part at A of the corner on the side: from the one behind, the share of the way.
cut_part:
    ld de,(cut_ends_at)
    ld c,a
    add a,e
    ld l,a
    ld h,DEEP
    ld a,(hl)
    inc l
    ld b,(hl)
    push bc                     ; B its high byte
    ld b,a
    ld a,c
    add a,d
    ld l,a
    ld e,(hl)
    inc l
    ld d,(hl)
    ex de,hl
    ld e,b
    pop bc
    ld d,b
    push de
    or a
    sbc hl,de
    ld de,(cut_share)
    call scale_go
    pop de
    add hl,de
    ret

; The light on the face at look_at: 0 to 7 more for its colour.
light_add:
    ld a,ixh
    and 0x10
    ret nz
    ld bc,(look_at)
; HL = 0x3800 + the way of the face . sun. light_make has put the sun here. With x + 128 in the place of x only the sign of
; the sun counts: below 0, the product is by 127 - x. What this adds is taken off at the start.
light_from:
    ld hl,0
    ld a,(bc)
light_0_flip:
    xor 0x80
    ld d,a
light_0_size:
    ld e,0
    mul d,e
    add hl,de
    inc bc
    ld a,(bc)
light_1_flip:
    xor 0x80
    ld d,a
light_1_size:
    ld e,0
    mul d,e
    add hl,de
    inc bc
    ld a,(bc)
light_2_flip:
    xor 0x80
    ld d,a
light_2_size:
    ld e,0
    mul d,e
    add hl,de
    ld a,h
    or a
    ret m
    swapnib
    and 7
    ld hl,_face_colour
    add a,(hl)
    ld (hl),a
    ret

; The same question for a face that is partly off the screen, in 16 bits.
face_large:
    ld hl,(_cut_at)
    ld d,(hl)
    inc hl
    ld e,(hl)
    inc hl
    ld c,(hl)
    inc hl
    ld b,(hl)
    ld a,ixl
    cp 4
    jr nc,large_four
    ld b,d
large_four:
    ld h,CORNERS                ; do all of them have 8 bits?
    ld l,d
    inc l
    inc l
    ld a,(hl)
    inc l
    inc l
    or (hl)
    ld l,e
    inc l
    inc l
    or (hl)
    inc l
    inc l
    or (hl)
    ld l,c
    inc l
    inc l
    or (hl)
    inc l
    inc l
    or (hl)
    ld l,b
    inc l
    inc l
    or (hl)
    inc l
    inc l
    or (hl)
    jr nz,large_wide
    jp small_four
large_wide:
    call cross
    jp z,face_away
    jp face_write

; uint8_t part_near(const uint8_t *at) __z88dk_fastcall;    are the three corners clockwise?
_part_near:
    ld d,(hl)
    inc hl
    ld e,(hl)
    inc hl
    ld c,(hl)
    ld b,d
    call cross
    ld l,a
    ret

; The two lines of four corners, D to C and E to B: A = 0 when they do not say clockwise.
cross:
    push bc
    push de
    ld a,c                      ; x and y from D to C
    call corner_way
    ld (large_x),bc
    ld (large_y),hl
    pop de
    pop bc
    ld d,e
    ld a,b
    call corner_way
    push bc                     ; from E to B
    ld de,(large_x)
    call times
    ex (sp),hl
    push bc
    ld de,(large_y)
    call times                  ; BC:HL is y of the first by x of the second
    pop de                      ; DE and the word on the stack: x of the first by y of the second
    ex (sp),hl
    ex de,hl                    ; HL high of the first, DE low of it
    ex (sp),hl                  ; HL low of the second
    ex de,hl
    or a
    sbc hl,de                   ; low of the first less low of the second
    ld d,h
    ld e,l
    pop hl
    push af
    ld a,d
    or e
    ld e,a
    pop af
    sbc hl,bc
    jp m,cross_not
    ld a,h
    or l
    or e
    ret z
    ld a,1
    or a
    ret
cross_not:
    xor a
    ret

; BC = x of corner A less x of corner D, HL the same for y.
corner_way:
    ld h,CORNERS
    inc a
    ld l,a
    ld c,(hl)
    inc l
    ld b,(hl)
    inc l
    ld a,(hl)
    inc l
    push af
    ld a,(hl)
    push af                     ; y
    ld l,d
    inc l
    ld e,(hl)
    inc l
    ld d,(hl)
    inc l
    ld a,c
    sub e
    ld c,a
    ld a,b
    sbc a,d
    ld b,a
    ld e,(hl)
    inc l
    ld d,(hl)
    pop af
    ld h,a
    pop af
    ld l,a
    or a
    sbc hl,de
    ret

; BC:HL = HL * DE, with signs.
times:
    ld a,h
    xor d
    push af
    bit 7,h
    jr z,times_h
    xor a
    sub l
    ld l,a
    sbc a,a
    sub h
    ld h,a
times_h:
    bit 7,d
    jr z,times_d
    xor a
    sub e
    ld e,a
    sbc a,a
    sub d
    ld d,a
times_d:
    ld a,h
    or d
    jr nz,times_long
    ld d,l                      ; both have 8 bits
    mul d,e
    ex de,hl
    ld b,a
    ld c,a
    jr times_sign
times_long:
    ld b,d
    ld c,e
    ld d,l
    mul d,e
    ld a,e
    ld (times_low),a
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
    ld b,d
    ld c,e
    ld h,l
    ld a,(times_low)
    ld l,a
times_sign:
    pop af
    or a
    ret p
    xor a
    sub l
    ld l,a
    ld a,0
    sbc a,h
    ld h,a
    ld a,0
    sbc a,c
    ld c,a
    ld a,0
    sbc a,b
    ld b,a
    ret

_thing_at:      defs 6
_scale_by:      defb 0
_number_at:     defw 0
_number_size:   defb 0
_point_at:      defw 0
_point_count:   defb 0
_codes_any:     defb 0                  ; these two are read as a word
_codes_all:     defb 0
_face_at:       defw 0
_face_most:     defb 0
_face_shown:    defb 0
_face_colour:   defb 0
_tint:          defb 0
_tint_plain:    defb 0
_sun:           defs 3
_rough_head:    defb 0
_rough_pitch:   defb 0
_rough_roll:    defb 0
rough_s:        defb 0
rough_c:        defb 0
rough_sp:       defb 0
rough_cp:       defb 0
rough_sr:       defb 0
rough_cr:       defb 0
rough_a:        defb 0
rough_b:        defb 0
times_to:       defw 0
times_rows:     defb 0
times_left:     defb 0
times_low:      defb 0
_node_head:     defw 0
_node_pitch:    defw 0
_node_roll:     defw 0
points_far:     defb 0
points_over:    defw 0
points_shift:   defb 0
_node_x:        defw 0
_node_y:        defw 0
piece_x:        defw 0
piece_y:        defw 0
piece_ax:       defb 0
piece_ay:       defb 0
piece_bx:       defb 0
piece_by:       defb 0
piece_r:        defb 0
piece_cut:      defb 0
wide_to:        defw 0
_ways_x:        defb 255
_ways_z:        defb 255
ways_left:      defb 0
ways_level:     defb 0          ; the thing and the view have no pitch and no roll
rough_to:       defw 0
_rough_set:     defb 0
head_x:         defw 0
head_z:         defw 0
ways_axes:      defb 0
points_left:    defb 0
over:           defw 0
look_at:        defw 0
face_start:     defw 0
cut_left:       defb 0
cut_last:       defb 0
cut_this:       defb 0
cut_count:      defb 0
cut_to:         defw 0
cut_ends_at:    defw 0
cut_share:      defw 0
cut_z:          defw 0
small_x:        defb 0
large_x:        defw 0
large_y:        defw 0
