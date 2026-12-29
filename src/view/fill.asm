; Draws the picture that bank `view` has left in page WORK. test/view/twin.c is the same in C.
;
; void *fill_start(void);     once: the reciprocals
; void *fill_make(void);      the sky and the sea, the crests, then the list
; void *fill_over(void);      only the list, over what is there, from row _fill_first down
;
; The picture is 256 pixels wide. Its four 8K pages from _view_page are in MMU0 to MMU3, so the
; pixel at column x of row y is at y * 256 + x. Page WORK is in MMU7. All of these slots get their
; pages back at the end. Interrupts may stay on when their handler does not use the zxnDMA and
; reads nothing below 0x8000. All keep IX and IY.
;
; Clockwise, an edge that goes down is on the right and an edge that goes up is on the left. Each
; edge writes its x for each of its rows in the table of its side. Then the rows between the tables
; are filled, long ones by DMA.

SECTION BANK_23_L

PUBLIC _fill_start
PUBLIC _fill_make
PUBLIC _fill_over
EXTERN _view_page
EXTERN _fill_first

defc DMA = 0x6B
defc DMA_FROM = 14              ; a shorter row takes less time without DMA
defc LEFT = 32
defc RIGHT = 223
defc TOP = 16
defc BOTTOM = 111
defc WIDTH = 192
defc ROWS = 96
defc SHOT = 168                 ; a line of this colour is two pixels high

; Page WORK and the parts of back_t in picture.h.
defc PAGE_WORK = 25
defc WORK = 0xE000
defc LIST = WORK + 0x900
defc TONES = WORK + 0x500
defc BACK = WORK + 0x300
defc BACK_TONE = BACK + 1
defc BACK_FROM = BACK + 3
defc BACK_FROM_PART = BACK + 5
defc BACK_STEP = BACK + 6
defc BACK_STEP_PART = BACK + 8
defc BACK_OFFSETS = BACK + 9
defc BACK_COLOURS = BACK + 89
defc BACK_BANDS = BACK + 91
defc BACK_CRESTS = BACK + 92
defc BACK_STRIP_MOST = BACK + 93 + 4 * 88
defc BACK_STRIP_LENGTH = BACK + 95 + 4 * 88
defc STRIP = WORK + 0x1800
defc COVERS = WORK + 0x700 + 31     ; look_t
defc DECK_NEW = WORK + 0x700 + 0x1C3
defc DECK_AT = DECK_NEW + 1
defc ITEM_DECK = 0xE0           ; the head of the deck in the list, once its sides are in deck_sides

; Tables at the end of this 8K page: 65536 / n, low and high bytes, and the sides of a polygon.
; hole: for each row, what is hidden from the sea and the sky. test_random.py sees to it that no code comes near them.
; deck_sides: what the deck under the camera of the ship has of row n is from byte n to byte n + 128.
defc deck_sides = 0xD900
defc hole_left = 0xDA00
defc hole_right = 0xDB00
defc reciprocal_low = 0xDC00
defc reciprocal_high = 0xDD00
defc side_left = 0xDE00
defc side_right = 0xDF00

_fill_start:
    ld hl,reciprocal_low
    ld de,0xFFFF                ; for 0 and 1
    ld b,2
start_first:
    ld (hl),e
    inc h
    ld (hl),d
    dec h
    inc l
    djnz start_first
start_next:                     ; 65536 / L
    push hl
    ld c,l
    ld de,0
    ld hl,1
    ld b,16
start_bit:
    add hl,hl
    ld a,l
    sub c
    ld l,a
    ld a,h
    sbc a,0
    ld h,a
    jr nc,start_one
    ld a,l
    add a,c
    ld l,a
    ld a,h
    adc a,0
    ld h,a
    or a
    jr start_shift
start_one:
    scf
start_shift:
    rl e
    rl d
    djnz start_bit
    pop hl
    ld (hl),e
    inc h
    ld (hl),d
    dec h
    inc l
    jr nz,start_next
    ret

; A = the page in the slot of NextReg A.
slot_get:
    ld bc,0x243B
    out (c),a
    inc b
    in a,(c)
    ret

pages_in:
    ld hl,old_pages
    ld a,0x50
    call slot_get
    ld (hl),a
    inc hl
    ld a,0x51
    call slot_get
    ld (hl),a
    inc hl
    ld a,0x52
    call slot_get
    ld (hl),a
    inc hl
    ld a,0x53
    call slot_get
    ld (hl),a
    inc hl
    ld a,0x57
    call slot_get
    ld (hl),a
    nextreg 0x57,PAGE_WORK
    ld a,(_view_page)
    nextreg 0x50,a
    inc a
    nextreg 0x51,a
    inc a
    nextreg 0x52,a
    inc a
    nextreg 0x53,a
    ret

pages_out:
    ld hl,old_pages
    ld a,(hl)
    nextreg 0x50,a
    inc hl
    ld a,(hl)
    nextreg 0x51,a
    inc hl
    ld a,(hl)
    nextreg 0x52,a
    inc hl
    ld a,(hl)
    nextreg 0x53,a
    inc hl
    ld a,(hl)
    nextreg 0x57,a
    ret

_fill_over:
    push ix
    push iy
    call pages_in
    call dma_ready
    ld hl,LIST
    jr fill_go

_fill_make:
    push ix
    push iy
    call pages_in
    ld a,TOP
    ld (_fill_first),a
    call dma_ready
    ld a,(COVERS)
    or a
    call nz,cover_find
    ld de,(DECK_AT)
    ld a,d
    or e
    call nz,deck_ready
    ld a,(BACK)                 ; BACK_BANDS, BACK_LEVEL, BACK_STRIP
    or a
    jr z,fill_bands
    dec a
    jr z,fill_level
    call back_strip
    call dma_ready
    jr fill_crests
fill_level:
    call back_level
    jr fill_crests
fill_bands:
    call back_tilted
fill_crests:
    call crests
    ld hl,LIST
    ld a,(COVERS)
    or a
    call nz,cover_beach
fill_go:
    call list_fill
    call pages_out
    pop iy
    pop ix
    ret

dma_ready:
    ld hl,dma_fixed
    ld bc,(dma_fixed_end - dma_fixed) * 256 + DMA
    otir
    ret
dma_fixed:
    defb 0x83                   ; disable
    defb 0x7D                   ; WR0: A to B, the address of A, the length
    defw colour
    defw WIDTH
    defb 0x64, 0x02             ; WR1: A is memory, fixed, 2 cycles
    defb 0x50, 0x02             ; WR2: B is memory, counts up, 2 cycles
    defb 0x82                   ; WR5: stop at the end
dma_fixed_end:

; --- the sky and the sea ------------------------------------------------------------------------

back_level:
    ld hl,(BACK_TONE)
    ld de,TONES
    add hl,de
    ld de,TOP * 256 + LEFT
    ld a,(COVERS)
    or a
    jp nz,holed_level
    ld a,(DECK_AT)
    ld b,a
    ld a,(DECK_AT + 1)
    or b
    jr nz,decked_level
    ld bc,ROWS * 256 + DMA
level_row:
    ld a,(hl)
    inc hl
    ld (colour),a
    ld a,0xAD                   ; WR4: continuous, the address of B
    out (DMA),a
    out (c),e
    out (c),d
    ld a,0xCF                   ; load
    out (DMA),a
    ld a,0x87                   ; go
    out (DMA),a
    inc d
    djnz level_row
    ret
; Only what the deck leaves of the rows.
decked_level:
    ld c,DMA
    ld a,(deck_top)
    sub TOP
    ld b,a
    call nz,level_row
decked_row:
    ld a,(deck_full)
    cp d
    ret z
    ld a,(hl)
    inc hl
    ld (colour),a
    push hl
    ld h,deck_sides / 256 & 0xFF
    ld l,d
    ld a,(hl)
    set 7,l
    ld b,(hl)                   ; A to B: the deck
    sub LEFT
    jr z,decked_right
    push bc
    ld b,a
    ld h,d
    ld l,LEFT
    ld a,(colour)
    call run
    pop bc
decked_right:
    ld a,RIGHT
    sub b
    jr z,decked_next
    ld h,d
    ld l,b
    inc l
    ld b,a
    ld a,(colour)
    call run
decked_next:
    pop hl
    inc d
    jr decked_row

; DE: the deck, from WORK on. Its item in the list gets another head, and when it is a new one its sides go to the table.
deck_ready:
    ld hl,WORK
    add hl,de
    ld a,(DECK_NEW)
    or a
    jr z,deck_known
    xor a
    ld (DECK_NEW),a
    push hl
    call sides
    pop bc
    push bc
    push hl
    ex de,hl
    or a
    sbc hl,bc
    ld (deck_length),hl         ; of the item
    ld hl,deck_sides + TOP
    ld (hl),RIGHT + 1           ; nothing: from 224 to 223
    ld de,deck_sides + TOP + 1
    ld bc,ROWS - 1
    ldir
    ld hl,deck_sides + TOP + 128
    ld (hl),RIGHT
    ld de,deck_sides + TOP + 129
    ld bc,ROWS - 1
    ldir
    pop hl                      ; H: its first row, L: its last one
    ld a,l
    cp h
    jr c,deck_sided
    sub h
    inc a
    ld b,a
    ld l,h
deck_side:
    call side_clamped
    jr c,deck_side_next
    ld h,deck_sides / 256 & 0xFF
    ld (hl),d
    set 7,l
    ld (hl),e
    res 7,l
deck_side_next:
    inc l
    djnz deck_side
deck_sided:
    ld hl,deck_sides + TOP      ; the first row that has any of it
deck_top_next:
    ld a,(hl)
    cp RIGHT + 1
    jr nz,deck_top_found
    inc l
    ld a,l
    cp BOTTOM + 1
    jr nz,deck_top_next
deck_top_found:
    ld a,l
    ld (deck_top),a
    ld l,BOTTOM                 ; and the first one from which on it has all
deck_full_next:
    ld a,(hl)
    cp LEFT
    jr nz,deck_full_found
    set 7,l
    ld a,(hl)
    res 7,l
    cp RIGHT
    jr nz,deck_full_found
    dec l
    ld a,l
    cp TOP
    jr nc,deck_full_next
deck_full_found:
    ld a,l
    inc a
    ld (deck_full),a
    pop hl
deck_known:
    ld (hl),ITEM_DECK
    ret

; The deck: C is the colour, HL behind it.
deck_draw:
    ld a,c
    ld (colour),a
    push hl
    ld a,(deck_top)
    ld d,a
deck_row:
    ld a,(deck_full)
    cp d
    jr z,deck_rows
    ld h,deck_sides / 256 & 0xFF
    ld l,d
    ld e,(hl)
    set 7,l
    ld a,(hl)
    sub e
    jr c,deck_row_next
    inc a
    ld b,a
    ld h,d
    ld l,e
    ld a,(colour)
    call run
deck_row_next:
    inc d
    jr deck_row
deck_rows:
    ld a,BOTTOM + 1
    sub d
    jr z,deck_drawn
    ld b,a
    ld e,LEFT
    ld c,DMA
    ld a,0x25                   ; the length of a whole row
    out (DMA),a
    ld a,WIDTH
    out (DMA),a
deck_whole:
    ld a,0xAD
    out (DMA),a
    out (c),e
    out (c),d
    ld a,0xCF
    out (DMA),a
    ld a,0x87
    out (DMA),a
    inc d
    djnz deck_whole
deck_drawn:
    pop hl
    dec hl
    dec hl
    ld de,(deck_length)
    add hl,de
    jp item

holed_level:
    ld c,DMA                    ; HL: the colours, DE: the start of the row
holed_row:
    ld a,(hl)
    inc hl
    ld (colour),a
    push hl
    ld h,hole_left / 256 & 0xFF
    ld l,d
    ld a,(hl)
    inc h
    ld l,(hl)                   ; L: where the hole ends
    cp RIGHT + 1
    jr nz,holed_part
    ld a,0xAD                   ; no hole. The length is still that of a whole row, or it is set again
    out (DMA),a
    out (c),e
    out (c),d
    ld a,0xCF
    out (DMA),a
    ld a,0x87
    out (DMA),a
holed_next:
    pop hl
    inc d
    ld a,d
    cp BOTTOM + 1
    jr nz,holed_row
    ret
holed_part:
    ld h,a
    ld a,l
    cp RIGHT
    jr nz,holed_two
    ld a,h
    cp LEFT
    jr z,holed_next             ; all of it is hidden
holed_two:
    ld b,l
    ld a,h
    sub e
    jr z,holed_right
    push bc
    ld b,a
    ld h,d
    ld l,e
    ld a,(colour)
    call run
    pop bc
holed_right:
    ld a,RIGHT
    sub b
    jr z,holed_again
    ld h,d
    ld l,b
    inc l
    ld b,a
    ld a,(colour)
    call run
holed_again:
    ld c,DMA
    ld a,0x25                   ; the length of a whole row again
    out (DMA),a
    ld a,WIDTH
    out (DMA),a
    jr holed_next

; The ground of an island: its first item is the beach. The hole of each row is what the beach has of it.
cover_find:
    ld hl,hole_left + TOP
    ld (hl),RIGHT + 1           ; nothing: from 224 to 223
    ld de,hole_left + TOP + 1
    ld bc,ROWS - 1
    ldir
    ld hl,hole_right + TOP
    ld (hl),RIGHT
    ld de,hole_right + TOP + 1
    ld bc,ROWS - 1
    ldir
    ld hl,LIST
    call sides
    ld (cover_grass),de
    ld a,l
    cp h
    ret c
    sub h
    inc a
    ld b,a                      ; B: rows, H: the first
    ld l,h
hole_row:
    call side_clamped
    jr c,hole_next
    ld h,hole_left / 256 & 0xFF
    ld (hl),d
    inc h
    ld (hl),e
hole_next:
    inc l
    djnz hole_row
    ret

; D and E: the sides of row L, cut at those of the picture. Carry: there is nothing between them. Keeps BC and L.
side_clamped:
    ld h,side_left / 256 & 0xFF
    ld a,(hl)
    cp LEFT
    jr nc,clamped_left
    ld a,LEFT
clamped_left:
    ld d,a
    inc h
    ld a,(hl)
    cp RIGHT + 1
    jr c,clamped_right
    ld a,RIGHT
clamped_right:
    ld e,a
    cp d
    ret

; The sides of the polygon at HL in the two tables, and nothing on the picture. H, L: its first and last row, DE: the next item.
sides:
    ld a,1
    ld (sides_only),a
    call item
    xor a
    ld (sides_only),a
    ret

; What the grass leaves of the beach. HL: the grass, which is the next item to draw.
cover_beach:
    ld hl,(cover_grass)
    push hl
    call sides
    ld (cover_rows),hl
    ld l,TOP
beach_row:
    ld h,hole_left / 256 & 0xFF
    ld b,(hl)
    inc h
    ld c,(hl)                   ; B to C: the beach
    ld a,c
    sub b
    jr c,beach_next
    ld a,(cover_rows + 1)
    ld d,a
    ld a,l
    cp d
    jr c,beach_all              ; above the grass
    ld a,(cover_rows)
    cp l
    jr c,beach_all              ; below it
    call side_clamped
    jr c,beach_all
    ld h,l
    push hl
    ld a,c                      ; left of the grass, or all when the grass starts right of it
    cp d
    jr nc,beach_left
    ld d,c
    inc d
beach_left:
    ld a,d
    sub b
    jr c,beach_right
    jr z,beach_right
    ld l,b
    push bc
    ld b,a
    ld a,(LIST + 1)
    call run
    pop bc
beach_right:
    ld a,e                      ; right of the grass, or all when the grass ends left of it
    cp b
    jr nc,beach_rest
    ld e,b
    dec e
beach_rest:
    ld a,c
    sub e
    jr c,beach_ends
    jr z,beach_ends
    ld b,a
    ld l,e
    inc l
    ld a,(LIST + 1)
    call run
beach_ends:
    pop hl
    jr beach_next
beach_all:
    push hl
    ld h,l
    ld l,b
    ld a,c
    sub b
    inc a
    ld b,a
    ld a,(LIST + 1)
    call run
    pop hl
beach_next:
    inc l
    ld a,l
    cp BOTTOM + 1
    jr nz,beach_row
    pop hl
    ret

; B pixels of colour A from HL. B is not 0. L goes on by B. Changes A, BC.
run:
    ld c,a
    ld a,b
    cp DMA_FROM
    jr nc,run_long
    ld a,c
run_short:
    ld (hl),a
    inc l
    djnz run_short
    ret
run_long:
    ld a,c
    ld (colour),a
    ld c,DMA
    ld a,0x25                   ; WR0: the low byte of the length
    out (DMA),a
    out (c),b
    ld a,0xAD
    out (DMA),a
    out (c),l
    out (c),h
    ld a,0xCF
    out (DMA),a
    ld a,0x87
    out (DMA),a
    ld a,l
    add a,b
    ld l,a
    ret

; Bands that lean, as pieces of one strip. The strip starts LEFT - strip_most from the middle.
back_strip:
    ld de,STRIP
    ld hl,LEFT
    ld bc,(BACK_STRIP_MOST)
    or a
    sbc hl,bc
    ld (strip_at),hl            ; where the next band starts, from the middle
    ld hl,(BACK_STRIP_LENGTH)
    ld (strip_left),hl
    ld ix,BACK_OFFSETS
    ld iy,(BACK_COLOURS)
    ld a,(BACK_BANDS)
strip_band:
    ex af,af'
    ld l,(ix+0)
    ld h,(ix+1)
    ld bc,(strip_at)
    or a
    sbc hl,bc                   ; how long it is. No band is so far that this overflows
    jr z,strip_next
    jp m,strip_next
    ld bc,(strip_left)
    or a
    sbc hl,bc
    add hl,bc
    jr nc,strip_last
    push hl
    ld bc,(strip_at)
    add hl,bc
    ld (strip_at),hl
    pop bc                      ; BC: its length
    ld hl,(strip_left)
    or a
    sbc hl,bc
    ld (strip_left),hl
    call strip_fill
strip_next:
    inc ix
    inc ix
    inc iy
    ex af,af'
    dec a
    jr nz,strip_band
strip_last:
    ld bc,(strip_left)
    call strip_fill
    ; now each row is a copy
    ld hl,strip_fixed
    ld bc,(strip_fixed_end - strip_fixed) * 256 + DMA
    otir
    ld hl,STRIP
    ld bc,(BACK_STRIP_MOST)
    add hl,bc
    ld bc,(BACK_FROM)
    or a
    sbc hl,bc                   ; HL and A: where the row starts. It moves against the middle
    ld a,(BACK_FROM_PART)
    ld b,a
    ld de,TOP * 256 + LEFT
    ld a,(COVERS)
    or a
    jp nz,strip_holed
    push hl
    ld hl,(BACK_STEP)           ; the step goes into the code
    ld a,l
    ld (strip_low + 1),a
    ld a,h
    ld (strip_high + 1),a
    ld a,(BACK_STEP_PART)
    ld (strip_part + 1),a
    pop hl
    ld c,DMA
strip_row:
    ld a,0x1D                   ; WR0: A to B, the address of A
    out (DMA),a
    out (c),l
    out (c),h
    ld a,0xAD
    out (DMA),a
    out (c),e
    out (c),d
    ld a,0xCF
    out (DMA),a
    ld a,0x87
    out (DMA),a
    ld a,b
strip_part:
    add a,0
    ld b,a
    ld a,l
strip_low:
    sbc a,0
    ld l,a
    ld a,h
strip_high:
    sbc a,0
    ld h,a
    inc d
    ld a,d
    cp BOTTOM + 1
    jr nz,strip_row
    ret
strip_holed:
    push hl
    ld h,hole_left / 256 & 0xFF
    ld l,d
    ld a,(hl)
    inc h
    ld c,(hl)
    pop hl
    cp RIGHT + 1
    jr z,strip_whole
    cp LEFT
    jr nz,strip_two
    ld a,c
    cp RIGHT
    jr nz,strip_two
strip_step:
    ld a,(BACK_STEP_PART)
    add a,b
    ld b,a
    push de
    ld de,(BACK_STEP)
    sbc hl,de
    pop de
    inc d
    ld a,d
    cp BOTTOM + 1
    jr nz,strip_holed
    ret
strip_whole:
    ld a,WIDTH
    call strip_copy
    jr strip_step
strip_two:
    push bc
    push de
    push hl
    ld c,d
    ld h,hole_left / 256 & 0xFF
    ld l,d
    ld a,(hl)
    inc h
    ld b,(hl)                   ; B: where the hole ends
    pop hl
    push hl
    sub LEFT
    jr z,strip_right
    ld d,c
    ld e,LEFT
    call strip_copy
strip_right:
    ld a,b
    sub LEFT - 1
    add hl,a
    ld d,c
    ld e,b
    inc e
    ld a,RIGHT
    sub b
    call nz,strip_copy
    pop hl
    pop de
    pop bc
    jr strip_step

; A bytes from HL to DE. Keeps all but A.
strip_copy:
    push bc
    ld b,a
    ld c,DMA
    ld a,0x3D                   ; WR0: the address of A and the low byte of the length
    out (DMA),a
    out (c),l
    out (c),h
    out (c),b
    ld a,0xAD
    out (DMA),a
    out (c),e
    out (c),d
    ld a,0xCF
    out (DMA),a
    ld a,0x87
    out (DMA),a
    pop bc
    ret

strip_fixed:
    defb 0x83
    defb 0x7D
    defw STRIP
    defw WIDTH
    defb 0x54, 0x02             ; WR1: A is memory, counts up, 2 cycles
    defb 0x50, 0x02
    defb 0x82
strip_fixed_end:

; BC bytes of the colour at IY from DE. DE goes on by BC.
strip_fill:
    ld a,(iy+0)
    ld (colour),a
    push bc
    ld l,c
    ld h,b
    ld c,DMA
    ld a,0x65                   ; WR0: the length
    out (DMA),a
    out (c),l
    out (c),h
    ld a,0xAD
    out (DMA),a
    out (c),e
    out (c),d
    ld a,0xCF
    out (DMA),a
    ld a,0x87
    out (DMA),a
    pop hl
    add hl,de
    ex de,hl
    ret

; Bands that lean. Each ends at the same distance from the middle of the bands in all rows, and the
; middle moves by a step with each row. HL' is the middle, C' its part.
back_tilted:
    ld a,(BACK_FROM_PART)
    ld c,a
    ld hl,(BACK_FROM)
    exx
    ld ix,BACK_OFFSETS          ; IX: the first band that ends in the row
    ld iy,(BACK_COLOURS)
    ld a,(BACK_BANDS)
    ld (bands_after),a          ; how many ends there are from IX on
    ld h,TOP
tilted_row:
    ld l,LEFT
    ; back to the first band that ends right of the left side
tilted_back:
    ld a,(BACK_BANDS)
    ld b,a
    ld a,(bands_after)
    cp b
    jr z,tilted_on
    ld e,(ix-2)
    ld d,(ix-1)
    exx
    push hl
    exx
    pop bc
    ex de,hl
    add hl,bc
    ex de,hl                    ; DE: where the band before ends
    call right_of_left
    jr c,tilted_on
    dec ix
    dec ix
    dec iy
    ld a,(bands_after)
    inc a
    ld (bands_after),a
    jr tilted_back
tilted_on:
    ld a,(bands_after)
    or a
    jp z,tilted_last
    ld e,(ix+0)
    ld d,(ix+1)
    exx
    push hl
    exx
    pop bc
    ex de,hl
    add hl,bc
    ex de,hl
    call right_of_left
    jr nc,tilted_draw
    inc ix
    inc ix
    inc iy
    ld a,(bands_after)
    dec a
    ld (bands_after),a
    jr tilted_on
tilted_draw:                    ; DE: the end of the band at IX
    push ix
    push iy
    ld a,(bands_after)
    ld (bands_left),a
tilted_band:
    ld a,d
    or a
    jr nz,tilted_beyond         ; it is not below 0: the ends go up
    ld a,e
    cp RIGHT + 1
    jr nc,tilted_beyond
    sub l
    jr z,tilted_next
    jr c,tilted_next
    ld b,a
    ld a,(iy+0)
    call run
tilted_next:
    inc ix
    inc ix
    inc iy
    ld a,(bands_left)
    dec a
    ld (bands_left),a
    jr z,tilted_beyond
    ld e,(ix+0)
    ld d,(ix+1)
    exx
    push hl
    exx
    pop bc
    ex de,hl
    add hl,bc
    ex de,hl
    jr tilted_band
tilted_beyond:                  ; the rest of the row
    ld a,RIGHT + 1
    sub l
    jr z,tilted_end
    ld b,a
    ld a,(iy+0)
    call run
tilted_end:
    pop iy
    pop ix
tilted_step:
    exx
    ld a,(BACK_STEP_PART)
    add a,c
    ld c,a
    ld de,(BACK_STEP)
    adc hl,de
    exx
    inc h
    ld a,h
    cp BOTTOM + 1
    jp nz,tilted_row
    ret
tilted_last:                    ; all bands but the last one end left of the picture
    ld b,WIDTH
    ld a,(iy+0)
    call run
    jr tilted_step

; Carry when DE is at LEFT or left of it.
right_of_left:
    ld a,d
    rla
    ret c
    ld a,LEFT
    cp e
    ld a,0
    sbc a,d
    ccf
    ret

crests:
    ld hl,BACK_CRESTS
    ld a,(hl)
    inc hl
    or a
    ret z
crest:
    ld ixl,a
    ld e,(hl)                   ; x, y, length, colour
    inc hl
    ld d,(hl)
    inc hl
    ld b,(hl)
    inc hl
    ld a,(hl)
    inc hl
crest_pixel:
    ld (de),a
    inc e
    djnz crest_pixel
    ld a,ixl
    dec a
    jr nz,crest
    ret

; --- the list -----------------------------------------------------------------------------------

; From the item at HL.
list_fill:
item:
    ld a,(hl)
    or a
    ret z
    inc hl
    ld c,(hl)
    inc hl
    jp m,item_other
    ld b,a
    ld a,c
    ld (colour),a
    ld a,b
    bit 6,a
    jp z,large
    and 15
    ld ixl,a
    ld iy,0x00FF                ; IYH the last row, IYL the first
    ld (small_at),hl
edge:
    ld c,(hl)                   ; from C, B to E, D
    inc hl
    ld b,(hl)
    inc hl
    ld e,(hl)
    inc hl
    ld d,(hl)
    dec hl
    ld a,b
    cp iyl
    jr nc,edge_low
    ld iyl,a
edge_low:
    cp iyh
    jr c,edge_high
    ld iyh,a
edge_high:
    ld a,d
    sub b
    jr z,edge_next              ; along a row: its ends are ends of other edges
    push hl
    jr c,edge_up
    ld h,(side_right / 256) & 0xFF
    jr edge_walk
edge_up:
    neg
    ex de,hl
    ld d,b
    ld e,c
    ld b,h
    ld c,l
    ld h,(side_left / 256) & 0xFF
edge_walk:
    call walk
    pop hl
edge_next:
    dec ixl
    jr nz,edge
    inc hl
    inc hl
    push hl
    ld a,(sides_only)
    or a
    jr nz,edge_sides
    ld a,iyl
    cp iyh
    jr z,edge_flat
    call rows
    pop hl
    jp item
edge_sides:
    pop de
    ld a,iyh
    ld l,a
    ld a,iyl
    ld h,a
    cp l
    ret nz
    inc h                       ; one row: it has no sides
    ret
edge_flat:                      ; it is one row high: from its smallest to its largest x
    ld h,a
    call row_shown
    jr c,flat_done
    ld a,h
    ld hl,(small_at)
    pop de
    push de
    ld b,a                      ; B: the row, C: the largest, IXL: the smallest
    ld c,0
    ld ixl,255
flat_next:
    ld a,(hl)
    cp c
    jr c,flat_low
    ld c,a
flat_low:
    cp ixl
    jr nc,flat_high
    ld ixl,a
flat_high:
    inc hl
    inc hl
    ld a,l
    cp e
    jr nz,flat_next
    ld h,b
    ld a,ixl
    ld l,a
    ld a,c
    sub l
    inc a
    ld b,a
    ld a,(colour)
    call run
flat_done:
    pop hl
    jp item

; Carry when row H is above the first that may change.
row_shown:
    push hl
    ld a,h
    ld hl,_fill_first
    cp (hl)
    pop hl
    ret

; One edge from C, B down to E, D, with A = D - B rows. H is the table. The first and the last row
; have the corners themselves.
walk:
    ld l,d
    ld (hl),e
    ld l,b
    push hl
    ld b,a
    ld h,(reciprocal_low / 256) & 0xFF
    ld l,a
    ld a,e
    sub c
    jr z,walk_straight
    jr c,walk_back
    ld e,(hl)                   ; DE = A * reciprocal / 256
    ld d,a
    mul d,e
    ld e,d
    inc h
    ld l,(hl)
    ld h,a
    ld a,e
    ld d,h
    ld e,l
    mul d,e
    add de,a
    jr walk_go
walk_back:
    neg
    ld e,(hl)
    ld d,a
    mul d,e
    ld e,d
    inc h
    ld l,(hl)
    ld h,a
    ld a,e
    ld d,h
    ld e,l
    mul d,e
    add de,a
    xor a
    sub e
    ld e,a
    sbc a,a
    sub d
    ld d,a
    jr walk_go
walk_straight:
    ld de,0
walk_go:
    ld h,c                      ; x in 8.8, from the middle of the pixel
    ld l,0x80
    ld a,b
    pop bc                      ; the table at the first row
; HL: x in 8.8, DE: its step, BC: the table, A: rows. Changes IXH.
walk_rows:
    srl a
    jr nc,walk_even
    ex af,af'
    ld a,h
    ld (bc),a
    inc c
    add hl,de
    ex af,af'
walk_even:
    or a
    ret z
    ld ixh,a
walk_loop:
    ld a,h
    ld (bc),a
    inc c
    add hl,de
    ld a,h
    ld (bc),a
    inc c
    add hl,de
    dec ixh
    jp nz,walk_loop
    ret

; Fills rows IYL to IYH between the two tables.
rows:
    ld a,(_fill_first)
    cp iyl
    jr c,rows_go
    ld iyl,a
    ld a,iyh
    cp iyl
    ret c
rows_go:
    ld a,iyl
    ld h,a
    ld a,(colour)
    ld ixh,a
row:
    ld d,(side_left / 256) & 0xFF
    ld e,h
    ld a,(de)
    ld l,a
    inc d
    ld a,(de)
    sub l
    jr c,row_next               ; the sides have crossed
    cp DMA_FROM - 1
    jr c,row_short
    inc a
    ld b,a
    ld c,DMA
    ld a,0x25                   ; WR0: A to B, the low byte of the length
    out (DMA),a
    out (c),b
    ld a,0xAD                   ; WR4: continuous, the address of B
    out (DMA),a
    out (c),l
    out (c),h
    ld a,0xCF                   ; load
    out (DMA),a
    ld a,0x87                   ; go
    out (DMA),a
row_next:
    ld a,h
    inc h
    cp iyh
    jr nz,row
    ret
row_short:
    cpl
    add a,DMA_FROM - 1
    add a,a
    ld (row_jump + 1),a
    ld a,ixh
row_jump:
    jr row_writes
row_writes:
REPT DMA_FROM - 2
    ld (hl),a
    inc l
ENDR
    ld (hl),a
    jr row_next

; A polygon with corners of 16 bits: some are off the screen. A: how many, HL: the first.
large:
    ld ixl,a
    ld (large_at),hl            ; this corner
    ld de,first_x
    push hl
    ldi
    ldi
    ldi
    ldi
    pop hl
    add a,a
    add a,a
    add hl,a
    push hl                     ; the next item
    ld hl,0x7F00                ; H the first row, L the last
    ld (span),hl
large_edge:
    ld hl,(large_at)            ; x0, y0, x1, y1 are one after the other, and so are first_x and first_y
    ld de,x0
    ldi
    ldi
    ldi
    ldi
    ld (large_at),hl
    ld a,ixl
    dec a
    jr nz,large_next
    ld hl,first_x
large_next:
    ldi
    ldi
    ldi
    ld a,(hl)
    ld (de),a
    ; all of it inside: as in a small one
    ld hl,x0 + 1
    or (hl)
    ld hl,x1 + 1
    or (hl)
    ld hl,y0 + 1
    or (hl)
    jr nz,large_side
    ld a,(y0)
    ld b,a
    cp TOP
    jr c,large_side
    cp BOTTOM + 1
    jr nc,large_side
    ld a,(y1)
    ld d,a
    cp TOP
    jr c,large_side
    cp BOTTOM + 1
    jr nc,large_side
    sub b
    jp z,large_done
    ld a,(x0)
    ld c,a
    ld a,(x1)
    ld e,a
    ld a,(side_right / 256) & 0xFF
    jr nc,large_ordered
    ld h,d                      ; go down it from the other end
    ld l,e
    ld d,b
    ld e,c
    ld b,h
    ld c,l
    ld a,(side_left / 256) & 0xFF
large_ordered:
    ld hl,span                  ; the rows that it has
    ex af,af'
    ld a,d
    cp (hl)
    jr c,large_low_kept
    ld (hl),a
large_low_kept:
    inc hl
    ld a,b
    cp (hl)
    jr nc,large_top_kept
    ld (hl),a
large_top_kept:
    ex af,af'
    ld h,a
    ld a,d
    sub b
    call walk
    jp large_done
large_side:
    ld hl,(y1)
    ld de,(y0)
    or a
    sbc hl,de                   ; no corner is far enough to overflow this
    jp z,large_done
    ld a,(side_right / 256) & 0xFF
    jp p,large_down
    ex de,hl                    ; go down it from the other end
    ld hl,0
    or a
    sbc hl,de
    push hl
    ld hl,(x0)
    ld de,(x1)
    ld (x1),hl
    ld (x0),de
    ld hl,(y0)
    ld de,(y1)
    ld (y1),hl
    ld (y0),de
    pop hl
    ld a,(side_left / 256) & 0xFF
large_down:
    ld (side),a
    ld (height),hl
    ld hl,(y1)
    ld a,h
    or a
    jp m,large_done             ; it is above the picture
    jr nz,large_first
    ld a,l
    cp TOP
    jp c,large_done
large_first:
    ld hl,(y0)
    ld a,h
    or a
    jp m,large_go
    jp nz,large_done
    ld a,l
    cp BOTTOM + 1
    jp nc,large_done            ; it is below the picture
large_go:
    call large_walk
large_done:
    dec ixl
    jp nz,large_edge
    ld hl,(span)
    ld a,(sides_only)
    or a
    jr z,large_first_row
    pop de
    ret
large_first_row:
    ld a,(_fill_first)
    cp h
    jr c,large_rows
    ld h,a
large_rows:
    ld a,l
    cp h
    call nc,rows_cut
    pop hl
    jp item

; Walks from x0, y0 down to x1, y1 in 16.8, only through the rows of the picture.
large_walk:
    ld hl,(x1)
    ld de,(x0)
    or a
    sbc hl,de
    ld a,h
    ld (way),a                  ; its sign
    jp p,large_right
    ex de,hl
    ld hl,0
    or a
    sbc hl,de
large_right:
    ld bc,(height)
    ld a,b
    or a
    jr nz,large_divide
    ; HL * reciprocal / 256: the whole part in DE, the rest in C
    ld a,c
    ld c,l
    ld b,h                      ; BC: the way
    ld h,(reciprocal_low / 256) & 0xFF
    ld l,a
    ld a,(hl)
    inc h
    ld h,(hl)
    ld l,a                      ; HL: the reciprocal
    ld d,l
    ld e,c
    mul d,e
    ld a,d                      ; the low bytes: only what they carry
    ld d,h
    ld e,c
    mul d,e
    add de,a
    push de
    ld d,l
    ld e,b
    mul d,e
    ld l,e
    ld a,d
    ld d,h
    ld e,b
    mul d,e
    add de,a                    ; DE and L: from the high byte of the way
    ex (sp),hl                  ; HL: from the low one
    ld a,l
    ex (sp),hl
    add a,l
    ld c,a
    pop hl
    ld a,h
    jr nc,large_carry
    inc de
large_carry:
    add de,a
    jr large_stepped
large_divide:
    ; HL * 256 / height, the long way
    ex de,hl
    ld hl,0
    ld a,16
divide_whole:
    sla e
    rl d
    adc hl,hl
    sbc hl,bc
    jr nc,divide_one
    add hl,bc
    jr divide_step
divide_one:
    inc e
divide_step:
    dec a
    jr nz,divide_whole
    push de
    ld de,0x0800                ; D counts, E takes the bits
divide_part:
    add hl,hl
    sla e
    or a
    sbc hl,bc
    jr nc,divide_bit
    add hl,bc
    jr divide_next
divide_bit:
    inc e
divide_next:
    dec d
    jr nz,divide_part
    ld c,e
    pop de                      ; DE.C is the step
large_stepped:
    ld a,(way)
    rla
    jr nc,step_ready
    xor a
    sub c
    ld c,a
    ld a,0
    sbc a,e
    ld e,a
    ld a,0
    sbc a,d
    ld d,a
step_ready:
    ld a,c
    ld (step_part),a
    ld (step_whole),de
    ; the last row
    ld hl,(y1)
    ld a,h
    or a
    jr nz,walk_low
    ld a,l
    cp BOTTOM + 1
    jr c,walk_low_ready
walk_low:
    ld a,BOTTOM
walk_low_ready:
    ld (last_row),a
    ld hl,span
    cp (hl)
    jr c,walk_low_kept
    ld (hl),a
walk_low_kept:
    ; the first row: TOP when it starts above the picture
    ld hl,(y0)
    ld a,h
    or a
    jp m,walk_above             ; it is not more than 0: large_down has seen to that
    ld a,l
    cp TOP
    jr c,walk_above
    ld (first_row),a
    ld bc,(x0)
    ld a,0x80
    jr walk_start
walk_above:
    ex de,hl
    ld hl,TOP
    or a
    sbc hl,de                   ; rows above the picture
    ; x0.5 + step * HL
    ld bc,(x0)
    ld a,0x80
    ld (at_part),a
    ld (at_whole),bc
    ex de,hl
    ld a,(step_part)
    ld (keep_part),a
    ld hl,(step_whole)
    ld (keep_whole),hl
skip_loop:
    srl d
    rr e
    jr nc,skip_no
    ld a,(at_part)
    ld hl,step_part
    add a,(hl)
    ld (at_part),a
    ld hl,(at_whole)
    ld bc,(step_whole)
    adc hl,bc
    ld (at_whole),hl
skip_no:
    ld a,d
    or e
    jr z,skip_done
    ld hl,step_part
    sla (hl)
    ld hl,(step_whole)
    adc hl,hl
    ld (step_whole),hl
    jr skip_loop
skip_done:
    ld a,TOP
    ld (first_row),a
    ld hl,(keep_whole)          ; the step was doubled on the way
    ld (step_whole),hl
    ld a,(keep_part)
    ld (step_part),a
    ld bc,(at_whole)
    ld a,(at_part)
walk_start:
    ld (at_part),a
    ld hl,span + 1
    ld a,(first_row)
    cp (hl)
    jr nc,walk_top_kept
    ld (hl),a
walk_top_kept:
    ld e,a                      ; E: the row
    ld a,(last_row)
    sub e
    inc a
    ld d,a                      ; D: rows to do
    push de
    exx
    pop hl
    ld a,(side)
    ld b,h
    ld h,a                      ; HL': the table, B': rows
    ld a,b
    exx
    ld h,b
    ld l,c                      ; HL: x
    ld b,a
    ld a,(at_part)
    ld c,a
    ld de,(step_whole)
    ld a,(step_part)
    ld (walk_part + 1),a
    ld a,(x0 + 1)
    push hl
    ld hl,x1 + 1
    or (hl)
    pop hl
    jr nz,walk_beyond
    ld h,l                      ; it goes from 0 to 255 only: 8.8 is enough
    ld l,c
    ld d,e
    ld a,(walk_part + 1)
    ld e,a
    ld a,b
    exx
    push hl
    exx
    pop bc
    jp walk_rows
walk_beyond:
    ld a,(side)
    cp (side_left / 256) & 0xFF
    jr z,walk_left
walk_right:                     ; left of the picture: 0, an empty row
    ld a,h
    or a
    ld a,l
    jr z,walk_right_put
    ld a,255
    bit 7,h
    jr z,walk_right_put
    xor a
walk_right_put:
    exx
    ld (hl),a
    inc l
    exx
    ld a,(walk_part + 1)
    add a,c
    ld c,a
    adc hl,de
    djnz walk_right
    ret
walk_left:                      ; right of the picture: 255, an empty row
    ld a,h
    or a
    ld a,l
    jr z,walk_left_put
    ld a,255
    bit 7,h
    jr z,walk_left_put
    xor a
walk_left_put:
    exx
    ld (hl),a
    inc l
    exx
walk_part:
    ld a,0
    add a,c
    ld c,a
    adc hl,de
    djnz walk_left
    ret

; As rows, from H to L, for tables that go beyond the sides of the picture.
rows_cut:
    ld a,l
    ld iyh,a
    ld a,(colour)
    ld ixh,a
cut_row:
    ld d,(side_left / 256) & 0xFF
    ld e,h
    ld a,(de)
    cp RIGHT + 1
    jr nc,cut_next
    cp LEFT
    jr nc,cut_left
    ld a,LEFT
cut_left:
    ld l,a
    inc d
    ld a,(de)
    cp LEFT
    jr c,cut_next
    cp RIGHT + 1
    jr c,cut_right
    ld a,RIGHT
cut_right:
    sub l
    jr c,cut_next
    cp DMA_FROM - 1
    jr c,cut_short
    inc a
    ld b,a
    ld c,DMA
    ld a,0x25                   ; as in row
    out (DMA),a
    out (c),b
    ld a,0xAD
    out (DMA),a
    out (c),l
    out (c),h
    ld a,0xCF
    out (DMA),a
    ld a,0x87
    out (DMA),a
cut_next:
    ld a,h
    inc h
    cp iyh
    jr nz,cut_row
    ret
cut_short:
    inc a
    ld b,a
    ld a,ixh
    call run_short
    jr cut_next

; A line or a square: C is the colour, HL behind it.
item_other:
    cp 0xC0
    jr c,line
    cp ITEM_DECK
    jp z,deck_draw
    ld e,(hl)                   ; a square
    inc hl
    ld d,(hl)
    inc hl
    ld b,(hl)
    inc hl
    push hl
    ld l,b
    ld h,e
square_row:
    ld e,h
    push bc
    ld b,l
    ld a,c
square_pixel:
    ld (de),a
    inc e
    djnz square_pixel
    pop bc
    inc d
    djnz square_row
    pop hl
    jp item

; A line inside the picture, from x, y to x, y.
line:
    ld a,c
    ld (line_colour + 1),a
    ld (line_colour_2 + 1),a
    ld e,(hl)
    inc hl
    ld d,(hl)
    inc hl                      ; DE: where it starts
    ld a,(hl)
    inc hl
    ld b,(hl)
    inc hl
    push hl
    ld hl,0x1C1C                ; inc e, for the step along x
    sub e
    jr nc,line_x
    neg
    ld hl,0x1D1D                ; dec e
line_x:
    ld c,a                      ; C: the way along x
    ld a,l
    ld (line_step_x),a
    ld l,0x14                   ; inc d
    ld a,b
    sub d
    jr nc,line_y
    neg
    ld l,0x15                   ; dec d
line_y:
    ld b,a                      ; B: along y
    ld a,(line_step_x)
    ld h,a
    ld a,b
    cp c
    jr c,line_flat
    ld a,l                      ; steep: along y each time
    ld (line_long),a
    ld a,h
    ld (line_short),a
    ld a,b
    ld b,c
    ld c,a
    jr line_go
line_flat:
    ld a,h
    ld (line_long),a
    ld a,l
    ld (line_short),a
line_go:
    ld h,c                      ; C: the long way, B: the short one, H counts
    ld l,c
    srl l                       ; L: what is left before a step to the side
    inc h
    ld a,(line_colour + 1)
    cp SHOT
    jr z,line_thick
line_colour:
    ld a,0
    ld (de),a
    dec h
    jr z,line_done
    ld a,l
    sub b
    jr nc,line_same
    add a,c
line_short:
    inc d
line_same:
    ld l,a
line_long:
    inc e
    jr line_colour
line_done:
    pop hl
    jp item
line_step_x:
    defb 0

line_thick:
    ld a,(line_short)
    ld (thick_short),a
    ld a,(line_long)
    ld (thick_long),a
line_colour_2:
    ld a,0
    ld (de),a
    ld a,d
    cp BOTTOM
    jr nc,thick_low
    inc d
    ld a,SHOT
    ld (de),a
    dec d
thick_low:
    dec h
    jr z,line_done
    ld a,l
    sub b
    jr nc,thick_same
    add a,c
thick_short:
    inc d
thick_same:
    ld l,a
thick_long:
    inc e
    jr line_colour_2

old_pages:      defs 5
strip_at:       defw 0
deck_length:    defw 0
deck_top:       defb 0
deck_full:      defb 0
sides_only:     defb 0
cover_grass:    defw 0
cover_rows:     defw 0
strip_left:     defw 0
colour:         defb 0
bands_after:    defb 0
bands_left:     defb 0
small_at:       defw 0
large_at:       defw 0
first_x:        defw 0
first_y:        defw 0
x0:             defw 0
y0:             defw 0
x1:             defw 0
y1:             defw 0
span:           defw 0
side:           defb 0
height:         defw 0
way:            defb 0
step_part:      defb 0
step_whole:     defw 0
keep_part:      defb 0
keep_whole:     defw 0
at_part:        defb 0
at_whole:       defw 0
first_row:      defb 0
last_row:       defb 0
