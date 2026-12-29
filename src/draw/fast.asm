; The inner loops of the drawing on Layer 2. draw.c has the same in C, for the host.
; A pixel is at (row & 63) * 256 + x, with the 64 rows of its third in MMU slots 0 and 1.
; IX and IY keep their values.

SECTION code_user

PUBLIC _third_map
PUBLIC _orig_map
PUBLIC _slots_home
PUBLIC _box
PUBLIC _cell_put
PUBLIC _line_put
PUBLIC _row_copy
PUBLIC _cell_x
PUBLIC _cell_y
PUBLIC _cell_w
PUBLIC _cell_h
PUBLIC _cell_step
PUBLIC _cell_from
PUBLIC _cell_ink
PUBLIC _cell_paper
PUBLIC _line_x
PUBLIC _line_y
PUBLIC _line_dx
PUBLIC _line_dy
PUBLIC _line_up
PUBLIC _line_colour
EXTERN _picture

defc DMA = 0x6B
defc DMA_FROM = 14              ; a shorter row takes less time without the DMA
defc CLEAR = 227

; void third_map(uint8_t third) __z88dk_fastcall. Keeps BC, DE, H.
_third_map:
    ld a,l
    ld (third_now),a
    ld a,(_picture)
    add a,l
    add a,l
    nextreg 0x50,a
    inc a
    nextreg 0x51,a
    ret

; void orig_map(uint8_t page) __z88dk_fastcall. Keeps BC, DE, HL.
_orig_map:
    ld a,l
    nextreg 0x52,a
    inc a
    nextreg 0x53,a
    ret

; void slots_home(void). Keeps all registers.
_slots_home:
    nextreg 0x50,255
    nextreg 0x51,255
    nextreg 0x52,10
    nextreg 0x53,11
    ret

; A: the row. Maps its third, H: the row in it. Keeps BC, DE.
row_at:
    ld h,a
    rlca
    rlca
    and 3
    ld l,a
    call _third_map
    ld a,h
    and 63
    ld h,a
    ret

; HL to the next row. Keeps BC, DE, L.
row_next:
    inc h
    bit 6,h
    ret z
    ld h,l
    ld a,(third_now)
    inc a
    ld l,a
    call _third_map
    ld l,h
    ld h,0
    ret

; HL to the row above. Keeps BC, DE, L.
row_above:
    dec h
    ret p
    ld h,l
    ld a,(third_now)
    dec a
    ld l,a
    call _third_map
    ld l,h
    ld h,63
    ret

; void box(uint8_t x, uint8_t y, uint8_t w, uint8_t h, uint8_t colour) __z88dk_callee
_box:
    pop hl
    pop de                      ; E: x, D: y
    pop bc                      ; C: w, B: h
    dec sp
    pop af                      ; A: colour
    push hl
    ld (box_colour),a
    ld a,b
    or a
    ret z
    ld a,d
    call row_at
    ld l,e
    ld a,c
    dec a
    cp DMA_FROM - 1
    jr nc,box_dma
box_row:
    ld a,(box_colour)
    ld e,l
    ld d,c
box_pixel:
    ld (hl),a
    inc l
    dec d
    jr nz,box_pixel
    ld l,e
    call row_next
    djnz box_row
    ret
box_dma:
    ld a,c
    ld (box_length),a
    sub 1
    sbc a,a
    and 1
    ld (box_length + 1),a       ; a width of 0 is 256
    push bc
    push hl
    ld hl,box_program
    ld bc,(box_program_end - box_program) * 256 + DMA
    otir
    pop hl
    pop bc
    ld c,DMA
box_dma_row:
    ld a,0xAD                   ; WR4: continuous, the address of B
    out (DMA),a
    out (c),l
    out (c),h
    ld a,0xCF                   ; load
    out (DMA),a
    ld a,0x87                   ; go
    out (DMA),a
box_wait:
    ld a,0xBF                   ; read the status: bit 5 is 0 at the end
    out (DMA),a
    in a,(DMA)
    and 0x20
    jr nz,box_wait
    call row_next
    djnz box_dma_row
    ret

; void cell_put(void): cell_h rows of cell_w pixels, 1 to 8, from bit 7 on, of the bytes at
; cell_from, cell_step apart. CLEAR as the paper leaves the picture.
_cell_put:
    ld a,(_cell_h)
    or a
    ret z
    ld a,(_cell_ink)
    ld (cell_set + 1),a
    ld (clear_set + 1),a
    ld a,(_cell_paper)
    ld (cell_reset + 1),a
    ld a,(_cell_y)
    call row_at
    ld a,(_cell_x)
    ld l,a
    ld de,(_cell_from)
    ld a,(_cell_h)
    ld b,a
    ld a,(_cell_paper)
    cp CLEAR
    jr z,clear_row
cell_row:
    push bc
    push hl
    ld a,(_cell_w)
    ld b,a
    ld a,(de)
cell_pixel:
    add a,a
    jr c,cell_set
cell_reset:
    ld (hl),0
    inc l
    djnz cell_pixel
    jr cell_row_end
cell_set:
    ld (hl),0
    inc l
    djnz cell_pixel
cell_row_end:
    ld a,(_cell_step)
    add a,e
    ld e,a
    adc a,d
    sub e
    ld d,a
    pop hl
    call row_next
    pop bc
    djnz cell_row
    ret
clear_row:
    push bc
    push hl
    ld a,(_cell_w)
    ld b,a
    ld a,(de)
clear_pixel:
    add a,a
    jr nc,clear_next
clear_set:
    ld (hl),0
clear_next:
    inc l
    djnz clear_pixel
    ld a,(_cell_step)
    add a,e
    ld e,a
    adc a,d
    sub e
    ld d,a
    pop hl
    call row_next
    pop bc
    djnz clear_row
    ret

; void line_put(void): from (line_x, line_y), line_dx to the right and line_dy down, or up when
; line_up is not 0. Every pixel is on the display.
_line_put:
    ld a,(_line_colour)
    ld (flat_set + 1),a
    ld (steep_set + 1),a
    ld bc,row_next
    ld a,(_line_up)
    or a
    jr z,line_way
    ld bc,row_above
line_way:
    ld (flat_step + 1),bc
    ld (steep_step + 1),bc
    ld a,(_line_y)
    call row_at
    ld a,(_line_x)
    ld l,a
    ld a,(_line_dx)
    ld d,a
    ld a,(_line_dy)
    ld e,a
    cp d
    jr z,line_flat
    jr nc,line_steep
line_flat:
    ld b,d                      ; B: steps, C: the rest
    inc b
    ld c,d
    srl c
flat_set:
    ld (hl),0
    dec b
    ret z
    inc l
    ld a,c
    sub e
    ld c,a
    jr nc,flat_set
    add a,d
    ld c,a
flat_step:
    call row_next
    jr flat_set
line_steep:
    ld b,e
    inc b
    ld c,e
    srl c
steep_set:
    ld (hl),0
    dec b
    ret z
steep_step:
    call row_next
    ld a,c
    sub d
    ld c,a
    jr nc,steep_set
    add a,e
    ld c,a
    inc l
    jr steep_set

; void row_copy(const uint8_t *from, uint8_t *to, uint16_t n) __z88dk_callee: but the pixels of 227.
_row_copy:
    pop af
    pop hl
    pop de
    pop bc
    push af
    ld a,CLEAR
    ldirx
    ret

SECTION data_user

box_program:
    defb 0x83                   ; disable
    defb 0x7D                   ; WR0: A to B, the address of A, the length
    defw box_colour
box_length:
    defw 1
    defb 0x64, 0x02             ; WR1: A is memory, fixed, 2 cycles
    defb 0x50, 0x02             ; WR2: B is memory, counts up, 2 cycles
    defb 0x82                   ; WR5: stop at the end
box_program_end:

SECTION bss_user

box_colour:   defs 1
third_now:    defs 1
_cell_x:      defs 1
_cell_y:      defs 1
_cell_w:      defs 1
_cell_h:      defs 1
_cell_step:   defs 1
_cell_from:   defs 2
_cell_ink:    defs 1
_cell_paper:  defs 1
_line_x:      defs 1
_line_y:      defs 1
_line_dx:     defs 1
_line_dy:     defs 1
_line_up:     defs 1
_line_colour: defs 1
