/* A Spectrum +2A/+3 with no disk controller, for the original's own code: memory, paging,
 * keys, the AY's registers and the interrupt. Python drives it (machine.py). */
#include <string.h>
#include "../z80/z80.h"

#define FRAME 70908

uint8_t ram[8 * 16384], rom[16384];
uint8_t rows[8], joystick, ay[16], border;
uint8_t ran[8 * 16384], was_read[8 * 16384], was_written[8 * 16384];
uint32_t reader[8 * 16384], writer[8 * 16384];  /* bank 0..7 << 16 | pc, of the last one */
uint8_t p7ffd, p1ffd;
uint32_t frames, beeps, watch_at = 0xFFFFFFFF, watch_hits, watch_log[4096];
uint32_t calls[65536];                          /* how often each address ran */
uint8_t beeper[1 << 20]; uint32_t beep_times[1 << 20];
z80 cpu;
static uint8_t ay_register;
static unsigned long next_frame = FRAME;
static uint32_t slot[4];                        /* the place in ram of each 16K; slot 0 is ROM */
static uint16_t at_pc;

static void page(void)
{
    static const uint8_t special[4][4] = { {0,1,2,3}, {4,5,6,7}, {4,5,6,3}, {4,7,6,3} };
    if (p1ffd & 1) {
        for (int i = 0; i < 4; i++) slot[i] = special[p1ffd >> 1 & 3][i] * 16384;
    } else {
        slot[0] = 0xFFFFFFFF; slot[1] = 5 * 16384; slot[2] = 2 * 16384; slot[3] = (p7ffd & 7) * 16384;
    }
}
static uint32_t where(uint16_t a)
{
    uint32_t s = slot[a >> 14];
    return s == 0xFFFFFFFF ? s : s + (a & 16383);
}
static uint8_t rd(void *u, uint16_t a)
{
    uint32_t p = where(a); (void)u;
    if (p == 0xFFFFFFFF) return rom[a];
    was_read[p] = 1; reader[p] = (where(at_pc) >> 14 & 15) << 16 | at_pc;
    return ram[p];
}
static void wr(void *u, uint16_t a, uint8_t v)
{
    uint32_t p = where(a); (void)u;
    if (p == 0xFFFFFFFF) return;
    was_written[p] = 1; writer[p] = (where(at_pc) >> 14 & 15) << 16 | at_pc;
    if (p == watch_at) watch_log[watch_hits++ & 4095] = (uint32_t)at_pc << 8 | v;
    ram[p] = v;
}
static uint8_t in(z80 *z, uint8_t p)
{
    uint32_t at = where(at_pc);
    uint8_t code = at == 0xFFFFFFFF ? rom[at_pc] : ram[at];
    uint8_t high = code == 0xDB ? z->a : z->b;  /* IN A,(n) has A on the high lines, the others B */

    if (!(p & 1)) {
        uint8_t r = 0xBF;
        for (int i = 0; i < 8; i++) if (!(high >> i & 1)) r &= rows[i];
        return r;
    }
    if (p == 0xFD && (high & 0xC0) == 0xC0) return ay[ay_register & 15];
    if ((p & 0xE0) == 0) return joystick;
    return 0xFF;
}
static void out(z80 *z, uint8_t p, uint8_t v)
{
    if (!(p & 1)) {
        if ((v ^ border) & 0x10) { beep_times[beeps & 0xFFFFF] = (uint32_t)z->cyc; beeper[beeps++ & 0xFFFFF] = v; }
        border = v; return;
    }
    if (p != 0xFD) return;
    if ((z->b & 0xC0) == 0xC0) ay_register = v;
    else if ((z->b & 0xC0) == 0x80) ay[ay_register & 15] = v;
    else if ((z->b & 0xC0) == 0x40) { if (!(p7ffd & 0x20)) p7ffd = v; page(); }
    else if ((z->b & 0xF0) == 0x10) { p1ffd = v; page(); }
}
void reset(uint16_t pc, uint16_t sp, uint8_t paging)
{
    z80_init(&cpu);
    cpu.read_byte = rd; cpu.write_byte = wr; cpu.port_in = in; cpu.port_out = out;
    cpu.pc = pc; cpu.sp = sp; p7ffd = paging; p1ffd = 4; page();
    memset(rows, 0xFF, 8); frames = 0; next_frame = FRAME;
}
void repage(void) { page(); }
static void step(void)
{
    uint32_t p = where(at_pc = cpu.pc);
    if (p != 0xFFFFFFFF) ran[p] = 1;
    calls[at_pc]++;
    z80_step(&cpu);
    if (cpu.cyc >= next_frame) { next_frame += FRAME; frames++; if (cpu.iff1) z80_gen_int(&cpu, 0xFF); }
}
/* Runs to an address (any bank), or for some T-states. 1: the address was reached. */
int run(long pc, unsigned long tstates)
{
    unsigned long end = cpu.cyc + tstates;
    do {
        step();
        if (cpu.pc == pc) return 1;
    } while (cpu.cyc < end);
    return 0;
}
uint16_t get(int r)
{
    switch (r) {
    case 0: return cpu.pc; case 1: return cpu.sp; case 2: return cpu.a; case 3: return cpu.b << 8 | cpu.c;
    case 4: return cpu.d << 8 | cpu.e; case 5: return cpu.h << 8 | cpu.l; case 6: return cpu.ix; case 7: return cpu.iy;
    case 8: return cpu.cf | cpu.zf << 1 | cpu.sf << 2 | cpu.pf << 3; case 9: return cpu.iff1; case 10: return cpu.i;
    }
    return 0;
}
void set(int r, uint16_t v)
{
    switch (r) {
    case 0: cpu.pc = v; break; case 1: cpu.sp = v; break; case 2: cpu.a = v; break;
    case 3: cpu.b = v >> 8; cpu.c = v; break; case 4: cpu.d = v >> 8; cpu.e = v; break;
    case 5: cpu.h = v >> 8; cpu.l = v; break; case 6: cpu.ix = v; break; case 7: cpu.iy = v; break;
    case 8: cpu.cf = v & 1; break; case 9: cpu.iff1 = cpu.iff2 = v; break;
    }
}
unsigned long cycles(void) { return cpu.cyc; }
