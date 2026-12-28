/*
 * c64.c - a Commodore 64 emulator written from scratch for the clean-room
 * test described in REPORT.md.
 *
 * Implemented from prior knowledge of the machine plus the three supplied
 * files (FORMAT.md, ROM.c64rom, GAME.c64snap) only:
 *   - MOS 6510 CPU: all official opcodes, decimal mode, IRQ/NMI/BRK,
 *     the JMP-indirect page bug, and the common illegal opcodes
 *     (SLO/RLA/SRE/RRA/DCP/ISC/LAX/SAX/ANC/ALR/ARR/SBX and illegal NOPs).
 *   - Memory banking via the $00/$01 processor port, BASIC/KERNAL/CHARGEN
 *     ROMs, optional 8K/16K/Ultimax cartridge, colour RAM, I/O area.
 *   - VIC-II: PAL timing (63 cycles x 312 lines) or NTSC (65 x 263),
 *     text / ECM text / multicolour text / hires bitmap / multicolour
 *     bitmap, 8 sprites (multicolour, expansion, priority), raster IRQ,
 *     sprite-sprite and sprite-background collision flags + IRQs,
 *     bad-line and sprite DMA cycle stealing (approximate), borders,
 *     X/Y fine scrolling, 38/40 column and 24/25 row windows.
 *   - Two CIA 6526s: timers A/B (phi2, CNT and timer-A-underflow inputs,
 *     one-shot/continuous, force load), TOD clock with alarm, ICR,
 *     keyboard matrix scanning in both directions, both joystick ports,
 *     VIC bank selection through CIA2 port A.
 *   - SID 6581 (approximate): 3 voices, triangle/saw/pulse/noise and
 *     combined waveforms, ring modulation, hard sync, ADSR envelopes,
 *     a state-variable filter (LP/BP/HP), master volume.  Output to a
 *     WAV file headlessly and/or to ALSA in interactive mode.
 *   - Front ends: headless (scripted input, PNG screenshots, WAV, state
 *     dump) and an X11 window with keyboard + joystick emulation.
 *
 * Build:  make            (see Makefile)
 * Usage:  ./c64 --help
 */
#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <stdbool.h>
#include <math.h>
#include <time.h>
#include <unistd.h>
#include <ctype.h>
#ifdef HAVE_X11
#include <X11/Xlib.h>
#include <X11/keysym.h>
#endif
#ifdef HAVE_ALSA
#include <alsa/asoundlib.h>
#endif
#ifdef HAVE_ZLIB
#include <zlib.h>
#endif

/* ------------------------------------------------------------------ */
/* Machine state                                                       */
/* ------------------------------------------------------------------ */

#define FB_W 384
#define FB_H 272
#define SAMPLE_RATE 44100

typedef struct {
    /* CPU */
    uint16_t pc;
    uint8_t a, x, y, sp, p;          /* p: NV-BDIZC */
    uint8_t port_ddr, port_data;     /* $00 / $01 */
    bool jammed;
    /* Memory */
    uint8_t ram[65536];
    uint8_t basic[8192], kernal[8192], chargen[4096];
    uint8_t cart[16384];
    bool have_cart;
    int exrom, game;                 /* cartridge lines, 1 = inactive */
    uint8_t color_ram[1024];
    /* VIC-II */
    uint8_t vic[64];                 /* write-side register values */
    uint8_t vic_irq_flags;           /* $D019 low nibble */
    uint8_t vic_irq_enable;          /* $D01A low nibble */
    uint16_t raster_compare;
    int raster;                      /* current line */
    int cycle_in_line;
    int cycles_per_line, lines_per_frame;
    bool ntsc;
    uint8_t spr_spr_coll, spr_bg_coll;
    int stall;                       /* cycles stolen by VIC DMA */
    uint8_t fb[FB_H][FB_W];          /* palette indices */
    bool frame_done;
    uint64_t total_cycles, total_frames;
    /* CIA */
    struct CIA {
        uint8_t pra, prb, ddra, ddrb;
        uint16_t ta, tb, ta_latch, tb_latch;
        uint8_t tod_10, tod_sec, tod_min, tod_hr;      /* BCD */
        uint8_t alm_10, alm_sec, alm_min, alm_hr;
        bool tod_latched;
        uint8_t tod_l_10, tod_l_sec, tod_l_min, tod_l_hr;
        uint8_t sdr;
        uint8_t icr_flags, icr_mask;
        uint8_t cra, crb;
        double tod_acc;              /* cycles accumulated toward 0.1s */
    } cia[2];
    bool nmi_pending;                /* CIA2 / RESTORE edge */
    bool restore_key;
    /* Input */
    bool key_matrix[8][8];           /* [column][row] */
    uint8_t joy[2];                  /* bits: 0 up 1 down 2 left 3 right 4 fire, 1=pressed */
    /* SID */
    uint8_t sid[32];
    struct Voice {
        double phase;                /* 0..1 */
        uint32_t noise_lfsr;
        int env_state;               /* 0 idle 1 attack 2 decay/sustain 3 release */
        double env;                  /* 0..1 */
        bool gate;
    } voice[3];
    double filt_lp, filt_bp;
    double sample_acc;
    int16_t *audio; size_t audio_len, audio_cap;
    bool audio_collect;              /* keep samples for WAV */
    /* Options / debug */
    bool no_stall;
    bool trace;
    bool no_ram_fix;
} Machine;

static Machine M;

/* Standard C64 palette (approximate, Colodore-like values). */
static const uint8_t palette[16][3] = {
    {0x00,0x00,0x00},{0xff,0xff,0xff},{0x88,0x00,0x00},{0xaa,0xff,0xee},
    {0xcc,0x44,0xcc},{0x00,0xcc,0x55},{0x00,0x00,0xaa},{0xee,0xee,0x77},
    {0xdd,0x88,0x55},{0x66,0x44,0x00},{0xff,0x77,0x77},{0x33,0x33,0x33},
    {0x77,0x77,0x77},{0xaa,0xff,0x66},{0x00,0x88,0xff},{0xbb,0xbb,0xbb}
};

/* ------------------------------------------------------------------ */
/* Container loading (FORMAT.md)                                       */
/* ------------------------------------------------------------------ */

static uint16_t rd16(const uint8_t *p){ return p[0] | (p[1]<<8); }
static uint32_t rd32(const uint8_t *p){ return p[0]|(p[1]<<8)|(p[2]<<16)|((uint32_t)p[3]<<24); }

typedef struct { const uint8_t *data; uint32_t len; } Section;

/* Parse a container; returns number of sections found or -1 on error.
 * sections[] is indexed by section type (types >= 16 are ignored). */
static int parse_container(const char *path, const char *magic,
                           Section sections[16], uint8_t **out_buf)
{
    FILE *f = fopen(path, "rb");
    if (!f) { perror(path); return -1; }
    fseek(f, 0, SEEK_END); long size = ftell(f); fseek(f, 0, SEEK_SET);
    uint8_t *buf = malloc(size > 0 ? size : 1);
    if (fread(buf, 1, size, f) != (size_t)size) { fclose(f); free(buf); return -1; }
    fclose(f);
    if (size < 32 || memcmp(buf, magic, 8) != 0) {
        fprintf(stderr, "%s: bad magic (expected %s)\n", path, magic);
        free(buf); return -1;
    }
    uint32_t n = rd32(buf + 12);
    memset(sections, 0, sizeof(Section) * 16);
    int found = 0;
    for (uint32_t i = 0; i < n; i++) {
        const uint8_t *e = buf + 32 + i * 16;
        if (e + 16 > buf + size) break;
        uint32_t type = rd32(e), off = rd32(e + 4), len = rd32(e + 8);
        if (type < 16 && off + len <= (uint32_t)size) {
            sections[type].data = buf + off;
            sections[type].len = len;
            found++;
        }
    }
    *out_buf = buf;
    return found;
}

static int load_roms(const char *path)
{
    Section s[16]; uint8_t *buf = NULL;
    if (parse_container(path, "C64ROM01", s, &buf) < 0) return -1;
    if (!s[1].data || s[1].len < 8192 || !s[2].data || s[2].len < 8192 ||
        !s[3].data || s[3].len < 4096) {
        fprintf(stderr, "%s: missing/short ROM sections\n", path);
        free(buf); return -1;
    }
    memcpy(M.basic, s[1].data, 8192);
    memcpy(M.kernal, s[2].data, 8192);
    memcpy(M.chargen, s[3].data, 4096);
    free(buf);
    return 0;
}

/* ------------------------------------------------------------------ */
/* Forward declarations                                                */
/* ------------------------------------------------------------------ */
static uint8_t mem_read(uint16_t addr);
static void mem_write(uint16_t addr, uint8_t val);
static void render_line(int line);
static void cia_tick(void);
static void sid_tick_cycle(void);
static void vic_write(int reg, uint8_t val);
static uint8_t vic_read(int reg);
static void cia_write(int chip, int reg, uint8_t val);
static uint8_t cia_read(int chip, int reg);

/* ------------------------------------------------------------------ */
/* Memory map                                                          */
/* ------------------------------------------------------------------ */

/* What is visible at $D000-$DFFF: 0=RAM 1=I/O 2=CHARGEN ROM */
static int d000_mode(void)
{
    int loram = M.port_data & 1, hiram = (M.port_data >> 1) & 1;
    int charen = (M.port_data >> 2) & 1;
    if (!M.game && M.exrom) return 1;            /* Ultimax: I/O always */
    if (!loram && !hiram) return 0;
    return charen ? 1 : 2;
}

static uint8_t io_read(uint16_t addr)
{
    if (addr < 0xD400) return vic_read(addr & 0x3F);
    if (addr < 0xD800) {                          /* SID, mirrored every 32 */
        int reg = addr & 0x1F;
        if (reg == 0x19 || reg == 0x1A) return 0xFF;   /* paddles: none */
        if (reg == 0x1B) {                        /* voice 3 oscillator */
            double ph = M.voice[2].phase;
            return (uint8_t)(ph * 255.0);
        }
        if (reg == 0x1C) return (uint8_t)(M.voice[2].env * 255.0);
        return M.sid[reg];
    }
    if (addr < 0xDC00) return 0xF0 | (M.color_ram[addr & 0x3FF] & 0x0F);
    if (addr < 0xDD00) return cia_read(0, addr & 0x0F);
    if (addr < 0xDE00) return cia_read(1, addr & 0x0F);
    return 0xFF;                                  /* I/O expansion area */
}

static void io_write(uint16_t addr, uint8_t val)
{
    if (addr < 0xD400) { vic_write(addr & 0x3F, val); return; }
    if (addr < 0xD800) { M.sid[addr & 0x1F] = val; return; }
    if (addr < 0xDC00) { M.color_ram[addr & 0x3FF] = val & 0x0F; return; }
    if (addr < 0xDD00) { cia_write(0, addr & 0x0F, val); return; }
    if (addr < 0xDE00) { cia_write(1, addr & 0x0F, val); return; }
    /* $DE00-$DFFF: cartridge I/O, ignored */
}

static uint8_t mem_read(uint16_t addr)
{
    if (addr == 0x0000) return M.port_ddr;
    if (addr == 0x0001) {
        /* Output bits read back the latch; input bits read the pins.
         * Pins 0-2 are pulled up, pin 3 (cassette write) reads 0,
         * pin 4 (cassette switch) reads 1 = no button, pin 5 (cassette
         * motor) reads the latch, pins 6-7 read 1. */
        uint8_t pins = 0x17;   /* bits 6-7 do not exist and read 0 */
        if (M.port_data & 0x20) pins |= 0x20; else pins &= ~0x20;
        return (M.port_data & M.port_ddr) | (pins & ~M.port_ddr);
    }
    int loram = M.port_data & 1, hiram = (M.port_data >> 1) & 1;
    bool ultimax = M.have_cart && !M.game && M.exrom;
    if (addr >= 0x8000 && addr < 0xA000) {
        if (M.have_cart && !M.exrom) return M.cart[addr - 0x8000];
        return M.ram[addr];
    }
    if (addr >= 0xA000 && addr < 0xC000) {
        if (M.have_cart && !M.exrom && !M.game) return M.cart[addr - 0x8000];
        if (loram && hiram && !ultimax) return M.basic[addr - 0xA000];
        return M.ram[addr];
    }
    if (addr >= 0xD000 && addr < 0xE000) {
        if (ultimax && addr >= 0xD000) { /* I/O still visible in Ultimax */ }
        int mode = d000_mode();
        if (mode == 1) return io_read(addr);
        if (mode == 2) return M.chargen[addr - 0xD000];
        return M.ram[addr];
    }
    if (addr >= 0xE000) {
        if (ultimax) return M.cart[addr - 0xE000 + 0x2000];
        if (hiram) return M.kernal[addr - 0xE000];
        if (M.have_cart && !M.exrom && !M.game) return M.cart[addr - 0xE000 + 0x2000];
        return M.ram[addr];
    }
    return M.ram[addr];
}

static void mem_write(uint16_t addr, uint8_t val)
{
    if (addr == 0x0000) { M.port_ddr = val; return; }
    if (addr == 0x0001) { M.port_data = val; M.ram[1] = val; return; }
    if (addr >= 0xD000 && addr < 0xE000 && d000_mode() == 1) {
        io_write(addr, val);
        return;
    }
    M.ram[addr] = val;    /* writes under ROMs land in RAM */
}

/* VIC-II view of memory: 16K bank selected by CIA2 port A bits 0-1
 * (inverted), character ROM visible at $1000-$1FFF in banks 0 and 2. */
static int vic_bank_base(void)
{
    return ((~M.cia[1].pra) & 3) * 0x4000;
}
static uint8_t vic_mem_read(uint16_t addr14)
{
    int bank = ((~M.cia[1].pra) & 3);
    if ((bank == 0 || bank == 2) && addr14 >= 0x1000 && addr14 < 0x2000)
        return M.chargen[addr14 - 0x1000];
    return M.ram[vic_bank_base() + addr14];
}

/* ------------------------------------------------------------------ */
/* 6510 CPU                                                            */
/* ------------------------------------------------------------------ */
#define F_C 0x01
#define F_Z 0x02
#define F_I 0x04
#define F_D 0x08
#define F_B 0x10
#define F_U 0x20
#define F_V 0x40
#define F_N 0x80

static void set_nz(uint8_t v)
{
    M.p &= ~(F_N | F_Z);
    if (v & 0x80) M.p |= F_N;
    if (v == 0) M.p |= F_Z;
}
static uint8_t fetch(void){ return mem_read(M.pc++); }
static uint16_t fetch16(void){ uint8_t lo = fetch(); return lo | (fetch() << 8); }
static void push(uint8_t v){ M.ram[0x100 + M.sp] = v; M.sp--; }
static uint8_t pull(void){ M.sp++; return M.ram[0x100 + M.sp]; }

static void do_adc(uint8_t v)
{
    int carry = (M.p & F_C) ? 1 : 0;
    if (M.p & F_D) {
        int lo = (M.a & 0x0F) + (v & 0x0F) + carry;
        int hi = (M.a >> 4) + (v >> 4);
        if (lo > 9) { lo += 6; hi++; }
        int bin = M.a + v + carry;
        M.p &= ~(F_N | F_V | F_Z | F_C);
        if (bin & 0x80) M.p |= F_N;
        if (~(M.a ^ v) & (M.a ^ bin) & 0x80) M.p |= F_V;
        if ((bin & 0xFF) == 0) M.p |= F_Z;
        if (hi > 9) { hi += 6; M.p |= F_C; }
        M.a = (uint8_t)((hi << 4) | (lo & 0x0F));
    } else {
        int sum = M.a + v + carry;
        M.p &= ~(F_N | F_V | F_Z | F_C);
        if (~(M.a ^ v) & (M.a ^ sum) & 0x80) M.p |= F_V;
        if (sum > 0xFF) M.p |= F_C;
        M.a = (uint8_t)sum;
        set_nz(M.a);
    }
}
static void do_sbc(uint8_t v)
{
    int carry = (M.p & F_C) ? 1 : 0;
    if (M.p & F_D) {
        int diff = M.a - v - (1 - carry);
        int lo = (M.a & 0x0F) - (v & 0x0F) - (1 - carry);
        int hi = (M.a >> 4) - (v >> 4);
        if (lo < 0) { lo -= 6; hi--; }
        if (hi < 0) hi -= 6;
        M.p &= ~(F_N | F_V | F_Z | F_C);
        if (diff & 0x80) M.p |= F_N;
        if ((M.a ^ v) & (M.a ^ diff) & 0x80) M.p |= F_V;
        if ((diff & 0xFF) == 0) M.p |= F_Z;
        if (diff >= 0) M.p |= F_C;
        M.a = (uint8_t)((hi << 4) | (lo & 0x0F));
    } else {
        do_adc((uint8_t)~v);
    }
}
static void do_cmp(uint8_t reg, uint8_t v)
{
    int diff = reg - v;
    M.p &= ~(F_N | F_Z | F_C);
    if (diff >= 0) M.p |= F_C;
    set_nz((uint8_t)diff);
}
static uint8_t do_asl(uint8_t v){ M.p = (M.p & ~F_C) | ((v >> 7) & 1); v <<= 1; set_nz(v); return v; }
static uint8_t do_lsr(uint8_t v){ M.p = (M.p & ~F_C) | (v & 1); v >>= 1; set_nz(v); return v; }
static uint8_t do_rol(uint8_t v){ int c = (v >> 7) & 1; v = (v << 1) | (M.p & F_C); M.p = (M.p & ~F_C) | c; set_nz(v); return v; }
static uint8_t do_ror(uint8_t v){ int c = v & 1; v = (v >> 1) | ((M.p & F_C) << 7); M.p = (M.p & ~F_C) | c; set_nz(v); return v; }

static void interrupt(uint16_t vector, bool is_brk)
{
    push(M.pc >> 8); push(M.pc & 0xFF);
    push((M.p & ~F_B) | F_U | (is_brk ? F_B : 0));
    M.p |= F_I;
    M.pc = mem_read(vector) | (mem_read(vector + 1) << 8);
}

/* Addressing modes for the aaabbbcc decode. */
enum { AM_INDX, AM_ZP, AM_IMM, AM_ABS, AM_INDY, AM_ZPX, AM_ABSY, AM_ABSX,
       AM_ZPY, AM_ACC, AM_NONE };

static uint16_t addr_mode(int mode, bool *page_cross)
{
    *page_cross = false;
    uint8_t zp;
    uint16_t base, addr;
    switch (mode) {
    case AM_IMM:  return M.pc++;
    case AM_ZP:   return fetch();
    case AM_ZPX:  return (fetch() + M.x) & 0xFF;
    case AM_ZPY:  return (fetch() + M.y) & 0xFF;
    case AM_ABS:  return fetch16();
    case AM_ABSX: base = fetch16(); addr = base + M.x;
                  *page_cross = (base & 0xFF00) != (addr & 0xFF00); return addr;
    case AM_ABSY: base = fetch16(); addr = base + M.y;
                  *page_cross = (base & 0xFF00) != (addr & 0xFF00); return addr;
    case AM_INDX: zp = (fetch() + M.x) & 0xFF;
                  return M.ram[zp] | (M.ram[(zp + 1) & 0xFF] << 8);
    case AM_INDY: zp = fetch();
                  base = M.ram[zp] | (M.ram[(zp + 1) & 0xFF] << 8);
                  addr = base + M.y;
                  *page_cross = (base & 0xFF00) != (addr & 0xFF00); return addr;
    default: return 0;
    }
}

/* Execute one instruction; returns cycles used. */
static int cpu_step(void)
{
    if (M.jammed) return 1;
    uint16_t instr_pc = M.pc;
    uint8_t op = fetch();
    if (M.trace)
        fprintf(stderr, "%04X op=%02X A=%02X X=%02X Y=%02X SP=%02X P=%02X raster=%d\n",
                instr_pc, op, M.a, M.x, M.y, M.sp, M.p, M.raster);
    bool pcross = false;
    uint16_t addr;
    uint8_t v;
    int aaa = op >> 5, bbb = (op >> 2) & 7, cc = op & 3;

    /* Branches: xx10000 */
    if ((op & 0x1F) == 0x10) {
        int8_t off = (int8_t)fetch();
        bool take;
        switch (op >> 6) {
        case 0: take = !(M.p & F_N); break;              /* BPL */
        case 1: take = !(M.p & F_V); break;              /* BVC */
        case 2: take = !(M.p & F_C); break;              /* BCC */
        default: take = !(M.p & F_Z); break;             /* BNE */
        }
        if (op & 0x20) take = !take;                     /* BMI/BVS/BCS/BEQ */
        if (!take) return 2;
        uint16_t old = M.pc;
        M.pc += off;
        return 3 + (((old & 0xFF00) != (M.pc & 0xFF00)) ? 1 : 0);
    }

    /* Single-byte / special opcodes first. */
    switch (op) {
    case 0x00: M.pc++; interrupt(0xFFFE, true); return 7;          /* BRK */
    case 0x20: { uint16_t t = fetch16(); push((M.pc - 1) >> 8);
                 push((M.pc - 1) & 0xFF); M.pc = t; return 6; }   /* JSR */
    case 0x40: { M.p = (pull() & ~F_B) | F_U;                      /* RTI */
                 uint8_t lo = pull(); uint8_t hi = pull();
                 M.pc = lo | (hi << 8); return 6; }
    case 0x60: { uint8_t lo = pull(); uint8_t hi = pull();                 /* RTS */
                 M.pc = (lo | (hi << 8)) + 1; return 6; }
    case 0x08: push(M.p | F_B | F_U); return 3;                    /* PHP */
    case 0x28: M.p = (pull() & ~F_B) | F_U; return 4;              /* PLP */
    case 0x48: push(M.a); return 3;                                /* PHA */
    case 0x68: M.a = pull(); set_nz(M.a); return 4;                /* PLA */
    case 0x88: M.y--; set_nz(M.y); return 2;                       /* DEY */
    case 0x8A: M.a = M.x; set_nz(M.a); return 2;                   /* TXA */
    case 0x98: M.a = M.y; set_nz(M.a); return 2;                   /* TYA */
    case 0xA8: M.y = M.a; set_nz(M.y); return 2;                   /* TAY */
    case 0xAA: M.x = M.a; set_nz(M.x); return 2;                   /* TAX */
    case 0xBA: M.x = M.sp; set_nz(M.x); return 2;                  /* TSX */
    case 0x9A: M.sp = M.x; return 2;                               /* TXS */
    case 0xC8: M.y++; set_nz(M.y); return 2;                       /* INY */
    case 0xE8: M.x++; set_nz(M.x); return 2;                       /* INX */
    case 0xCA: M.x--; set_nz(M.x); return 2;                       /* DEX */
    case 0x18: M.p &= ~F_C; return 2;                              /* CLC */
    case 0x38: M.p |= F_C; return 2;                               /* SEC */
    case 0x58: M.p &= ~F_I; return 2;                              /* CLI */
    case 0x78: M.p |= F_I; return 2;                               /* SEI */
    case 0xB8: M.p &= ~F_V; return 2;                              /* CLV */
    case 0xD8: M.p &= ~F_D; return 2;                              /* CLD */
    case 0xF8: M.p |= F_D; return 2;                               /* SED */
    case 0xEA: return 2;                                           /* NOP */
    /* Illegal implied NOPs */
    case 0x1A: case 0x3A: case 0x5A: case 0x7A: case 0xDA: case 0xFA:
        return 2;
    /* Illegal immediate NOPs */
    case 0x80: case 0x82: case 0x89: case 0xC2: case 0xE2:
        fetch(); return 2;
    /* Illegal zero-page / absolute NOPs (read and discard) */
    case 0x04: case 0x44: case 0x64:
        addr = addr_mode(AM_ZP, &pcross); (void)mem_read(addr); return 3;
    case 0x14: case 0x34: case 0x54: case 0x74: case 0xD4: case 0xF4:
        addr = addr_mode(AM_ZPX, &pcross); (void)mem_read(addr); return 4;
    case 0x0C:
        addr = addr_mode(AM_ABS, &pcross); (void)mem_read(addr); return 4;
    case 0x1C: case 0x3C: case 0x5C: case 0x7C: case 0xDC: case 0xFC:
        addr = addr_mode(AM_ABSX, &pcross); (void)mem_read(addr);
        return 4 + (pcross ? 1 : 0);
    /* Illegal immediate ALU */
    case 0x0B: case 0x2B:                       /* ANC */
        M.a &= fetch(); set_nz(M.a);
        M.p = (M.p & ~F_C) | ((M.a >> 7) & 1); return 2;
    case 0x4B:                                  /* ALR */
        M.a &= fetch(); M.a = do_lsr(M.a); return 2;
    case 0x6B:                                  /* ARR */
        M.a &= fetch(); M.a = do_ror(M.a);
        M.p &= ~(F_C | F_V);
        if (M.a & 0x40) M.p |= F_C;
        if (((M.a >> 6) ^ (M.a >> 5)) & 1) M.p |= F_V;
        return 2;
    case 0x8B:                                  /* XAA (approx.) */
        M.a = M.x & fetch(); set_nz(M.a); return 2;
    case 0xAB:                                  /* LAX immediate (unstable) */
        M.a = M.x = fetch(); set_nz(M.a); return 2;
    case 0xCB:                                  /* SBX */
        v = fetch(); int t = (M.a & M.x) - v;
        M.p = (M.p & ~F_C) | (t >= 0 ? F_C : 0);
        M.x = (uint8_t)t; set_nz(M.x); return 2;
    case 0xEB: do_sbc(fetch()); return 2;       /* SBC immediate alias */
    /* LAX / SAX (explicit: indexing register differs) */
    case 0xA7: case 0xB7: case 0xAF: case 0xBF: case 0xA3: case 0xB3: {
        int mode = op==0xA7?AM_ZP : op==0xB7?AM_ZPY : op==0xAF?AM_ABS :
                   op==0xBF?AM_ABSY : op==0xA3?AM_INDX : AM_INDY;
        addr = addr_mode(mode, &pcross);
        M.a = M.x = mem_read(addr); set_nz(M.a);
        static const int cyc[] = {6,3,2,4,5,4,4,4};
        return cyc[mode] + ((pcross && mode!=AM_INDX) ? 1 : 0);
    }
    case 0x87: case 0x97: case 0x8F: case 0x83: {
        int mode = op==0x87?AM_ZP : op==0x97?AM_ZPY : op==0x8F?AM_ABS : AM_INDX;
        addr = addr_mode(mode, &pcross);
        mem_write(addr, M.a & M.x);
        return mode==AM_ZP?3 : mode==AM_ZPY?4 : mode==AM_ABS?4 : 6;
    }
    case 0xBB:                                  /* LAS absolute,Y */
        addr = addr_mode(AM_ABSY, &pcross);
        M.a = M.x = M.sp = mem_read(addr) & M.sp; set_nz(M.a);
        return 4 + (pcross ? 1 : 0);
    case 0x9B: case 0x9C: case 0x9E: case 0x93: case 0x9F: {
        /* TAS/SHY/SHX/SHA: store reg & (high byte of base + 1) */
        int mode = (op==0x93) ? AM_INDY : (op==0x9C) ? AM_ABSX : AM_ABSY;
        uint16_t base_pc = M.pc;
        addr = addr_mode(mode, &pcross);
        uint8_t hi;
        if (mode == AM_INDY) {
            uint8_t zp = mem_read(base_pc);
            hi = M.ram[(zp + 1) & 0xFF];
        } else hi = mem_read(base_pc + 1);
        uint8_t reg = (op==0x9C) ? M.y : (op==0x9E) ? M.x : (M.a & M.x);
        if (op == 0x9B) M.sp = M.a & M.x;
        mem_write(addr, reg & (hi + 1));
        return 5;
    }
    /* JAM/KIL: CPU halts */
    case 0x02: case 0x12: case 0x22: case 0x32: case 0x42: case 0x52:
    case 0x62: case 0x72: case 0x92: case 0xB2: case 0xD2: case 0xF2:
        M.jammed = true;
        fprintf(stderr, "CPU jammed (opcode %02X at %04X)\n", op, instr_pc);
        return 1;
    default: break;
    }

    /* Illegal read-modify-write group: cc=11, bbb!=010,
     * aaa: 0 SLO 1 RLA 2 SRE 3 RRA 6 DCP 7 ISC (4/5 handled above). */
    if (cc == 3 && bbb != 2 && aaa != 4 && aaa != 5) {
        int mode = bbb;   /* same encoding as cc=01 */
        addr = addr_mode(mode, &pcross);
        v = mem_read(addr);
        switch (aaa) {
        case 0: v = do_asl(v); mem_write(addr, v); M.a |= v; set_nz(M.a); break;
        case 1: v = do_rol(v); mem_write(addr, v); M.a &= v; set_nz(M.a); break;
        case 2: v = do_lsr(v); mem_write(addr, v); M.a ^= v; set_nz(M.a); break;
        case 3: v = do_ror(v); mem_write(addr, v); do_adc(v); break;
        case 6: v = v - 1; mem_write(addr, v); do_cmp(M.a, v); break;
        case 7: v = v + 1; mem_write(addr, v); do_sbc(v); break;
        }
        static const int cyc[] = {8,5,0,6,8,6,7,7};
        return cyc[mode];
    }

    if (cc == 1) {
        /* ORA AND EOR ADC STA LDA CMP SBC */
        int mode = bbb;
        addr = addr_mode(mode, &pcross);
        if (aaa == 4) {                          /* STA */
            mem_write(addr, M.a);
            static const int cyc[] = {6,3,2,4,6,4,5,5};
            return cyc[mode];
        }
        v = mem_read(addr);
        switch (aaa) {
        case 0: M.a |= v; set_nz(M.a); break;
        case 1: M.a &= v; set_nz(M.a); break;
        case 2: M.a ^= v; set_nz(M.a); break;
        case 3: do_adc(v); break;
        case 5: M.a = v; set_nz(M.a); break;
        case 6: do_cmp(M.a, v); break;
        case 7: do_sbc(v); break;
        }
        static const int cyc[] = {6,3,2,4,5,4,4,4};
        return cyc[mode] + ((pcross && (mode==AM_INDY||mode==AM_ABSY||mode==AM_ABSX)) ? 1 : 0);
    }

    if (cc == 2) {
        /* ASL ROL LSR ROR STX LDX DEC INC ; bbb: 0 imm 1 zp 2 acc 3 abs
         * 5 zp-indexed 7 abs-indexed (Y for STX/LDX, X otherwise) */
        int mode;
        switch (bbb) {
        case 0: mode = AM_IMM; break;
        case 1: mode = AM_ZP; break;
        case 2: mode = AM_ACC; break;
        case 3: mode = AM_ABS; break;
        case 5: mode = (aaa==4||aaa==5) ? AM_ZPY : AM_ZPX; break;
        case 7: mode = (aaa==5) ? AM_ABSY : AM_ABSX; break;
        default: mode = AM_NONE; break;
        }
        if (mode == AM_ACC) {                    /* shift accumulator */
            switch (aaa) {
            case 0: M.a = do_asl(M.a); break;
            case 1: M.a = do_rol(M.a); break;
            case 2: M.a = do_lsr(M.a); break;
            case 3: M.a = do_ror(M.a); break;
            default: break;                      /* TXA/TAX etc handled */
            }
            return 2;
        }
        addr = addr_mode(mode, &pcross);
        if (aaa == 4) { mem_write(addr, M.x);    /* STX */
            return mode==AM_ZP?3 : mode==AM_ZPY?4 : 4; }
        if (aaa == 5) { M.x = mem_read(addr); set_nz(M.x);   /* LDX */
            int c = mode==AM_IMM?2 : mode==AM_ZP?3 : mode==AM_ZPY?4 : 4;
            return c + ((pcross && mode==AM_ABSY) ? 1 : 0); }
        v = mem_read(addr);
        switch (aaa) {
        case 0: v = do_asl(v); break;
        case 1: v = do_rol(v); break;
        case 2: v = do_lsr(v); break;
        case 3: v = do_ror(v); break;
        case 6: v = v - 1; set_nz(v); break;     /* DEC */
        case 7: v = v + 1; set_nz(v); break;     /* INC */
        }
        mem_write(addr, v);
        return mode==AM_ZP?5 : mode==AM_ZPX?6 : mode==AM_ABS?6 : 7;
    }

    if (cc == 0) {
        /* BIT(1) JMP(2) JMP-ind(3) STY(4) LDY(5) CPY(6) CPX(7) */
        if (aaa == 2 && bbb == 3) { M.pc = fetch16(); return 3; }  /* JMP abs */
        if (aaa == 3 && bbb == 3) {                                /* JMP (ind) */
            uint16_t ptr = fetch16();
            uint8_t lo = mem_read(ptr);
            /* NMOS page-boundary bug */
            uint8_t hi = mem_read((ptr & 0xFF00) | ((ptr + 1) & 0xFF));
            M.pc = lo | (hi << 8);
            return 5;
        }
        int mode;
        switch (bbb) {
        case 0: mode = AM_IMM; break;
        case 1: mode = AM_ZP; break;
        case 3: mode = AM_ABS; break;
        case 5: mode = AM_ZPX; break;
        case 7: mode = AM_ABSX; break;
        default: mode = AM_NONE; break;
        }
        addr = addr_mode(mode, &pcross);
        switch (aaa) {
        case 1: v = mem_read(addr);              /* BIT */
                M.p &= ~(F_N | F_V | F_Z);
                if (v & 0x80) M.p |= F_N;
                if (v & 0x40) M.p |= F_V;
                if ((M.a & v) == 0) M.p |= F_Z;
                return mode==AM_ZP?3:4;
        case 4: mem_write(addr, M.y);            /* STY */
                return mode==AM_ZP?3 : mode==AM_ZPX?4 : 4;
        case 5: M.y = mem_read(addr); set_nz(M.y);   /* LDY */
                { int c = mode==AM_IMM?2 : mode==AM_ZP?3 : mode==AM_ZPX?4 : 4;
                  return c + ((pcross && mode==AM_ABSX) ? 1 : 0); }
        case 6: do_cmp(M.y, mem_read(addr));     /* CPY */
                return mode==AM_IMM?2 : mode==AM_ZP?3 : 4;
        case 7: do_cmp(M.x, mem_read(addr));     /* CPX */
                return mode==AM_IMM?2 : mode==AM_ZP?3 : 4;
        default: return 2;
        }
    }
    return 2;
}

static bool irq_asserted(void)
{
    if (M.vic_irq_flags & M.vic_irq_enable & 0x0F) return true;
    if (M.cia[0].icr_flags & M.cia[0].icr_mask & 0x1F) return true;
    return false;
}

/* ------------------------------------------------------------------ */
/* VIC-II                                                              */
/* ------------------------------------------------------------------ */

static void vic_write(int reg, uint8_t val)
{
    switch (reg) {
    case 0x11:
        M.vic[reg] = val;
        M.raster_compare = (M.raster_compare & 0xFF) | ((val & 0x80) << 1);
        break;
    case 0x12:
        M.vic[reg] = val;
        M.raster_compare = (M.raster_compare & 0x100) | val;
        break;
    case 0x19:                                   /* acknowledge IRQ flags */
        M.vic_irq_flags &= ~(val & 0x0F);
        break;
    case 0x1A:
        M.vic_irq_enable = val & 0x0F;
        M.vic[reg] = val & 0x0F;
        break;
    case 0x1E: case 0x1F:                        /* collisions: read-only */
        break;
    default:
        if (reg >= 0x20 && reg <= 0x2E) M.vic[reg] = val & 0x0F;
        else M.vic[reg] = val;
        break;
    }
}

static uint8_t vic_read(int reg)
{
    switch (reg) {
    case 0x11: return (M.vic[reg] & 0x7F) | ((M.raster & 0x100) >> 1);
    case 0x12: return M.raster & 0xFF;
    case 0x13: case 0x14: return 0;              /* light pen */
    case 0x16: return M.vic[reg] | 0xC0;
    case 0x18: return M.vic[reg] | 0x01;
    case 0x19: {
        uint8_t f = M.vic_irq_flags & 0x0F;
        bool any = (f & M.vic_irq_enable) != 0;
        return 0x70 | (any ? 0x80 : 0) | f;
    }
    case 0x1A: return 0xF0 | M.vic_irq_enable;
    case 0x1E: { uint8_t v = M.spr_spr_coll; M.spr_spr_coll = 0; return v; }
    case 0x1F: { uint8_t v = M.spr_bg_coll; M.spr_bg_coll = 0; return v; }
    default:
        if (reg >= 0x20 && reg <= 0x2E) return 0xF0 | (M.vic[reg] & 0x0F);
        if (reg >= 0x2F) return 0xFF;
        return M.vic[reg];
    }
}

/* Render one raster line into the framebuffer.
 * Framebuffer mapping: x = vic_x + 8 (display window 24..343 lands at
 * 32..351), y = raster_line - 14 (display lines 51..250 land at 37..236),
 * giving the usual 384x272 picture with borders. */
static void render_line(int line)
{
    int fy = line - 14;
    if (fy < 0 || fy >= FB_H) return;
    uint8_t *row = M.fb[fy];
    uint8_t border = M.vic[0x20] & 0x0F;
    for (int i = 0; i < FB_W; i++) row[i] = border;

    bool den = M.vic[0x11] & 0x10;
    if (!den) return;
    bool ecm = M.vic[0x11] & 0x40;
    bool bmm = M.vic[0x11] & 0x20;
    bool rsel = M.vic[0x11] & 0x08;
    int yscroll = M.vic[0x11] & 7;
    bool mcm = M.vic[0x16] & 0x10;
    bool csel = M.vic[0x16] & 0x08;
    int xscroll = M.vic[0x16] & 7;

    int win_top = rsel ? 51 : 55;
    int win_bot = rsel ? 250 : 246;
    int win_left = csel ? 24 : 31;
    int win_right = csel ? 343 : 334;            /* inclusive, VIC x coords */

    /* Background/foreground for this line, in VIC x coordinates 0..383
     * (we only need the visible slice).  bg_fg[x] = 1 where a foreground
     * pixel is present (for sprite priority/collision). */
    static uint8_t pix[512];
    static uint8_t fg[512];
    for (int i = 0; i < 512; i++) { pix[i] = M.vic[0x21] & 0x0F; fg[i] = 0; }

    if (line >= win_top && line <= win_bot) {
        int rel_y = line - (rsel ? 48 : 52) - yscroll;
        if (rel_y >= 0 && rel_y < 200) {
            int char_row = rel_y / 8, py = rel_y % 8;
            uint16_t screen_base = ((M.vic[0x18] >> 4) & 0x0F) * 0x400;
            uint16_t char_base = ((M.vic[0x18] >> 1) & 7) * 0x800;
            uint16_t bitmap_base = (M.vic[0x18] & 8) ? 0x2000 : 0x0000;
            for (int col = 0; col < 40; col++) {
                int cell = char_row * 40 + col;
                uint8_t code = vic_mem_read(screen_base + cell);
                uint8_t colr = M.color_ram[cell] & 0x0F;
                int x0 = 24 + col * 8 + xscroll;
                if (ecm && bmm) {                /* invalid mode: black */
                    for (int px = 0; px < 8; px++) pix[x0+px] = 0;
                    continue;
                }
                if (bmm) {
                    uint8_t bits = vic_mem_read(bitmap_base + char_row*320 + col*8 + py);
                    if (mcm) {
                        uint8_t cols[4] = { (uint8_t)(M.vic[0x21]&0xF),
                                            (uint8_t)(code >> 4),
                                            (uint8_t)(code & 0xF), colr };
                        for (int px = 0; px < 8; px += 2) {
                            int idx = (bits >> (6 - px)) & 3;
                            pix[x0+px] = pix[x0+px+1] = cols[idx];
                            fg[x0+px] = fg[x0+px+1] = idx != 0;
                        }
                    } else {
                        for (int px = 0; px < 8; px++) {
                            bool on = bits & (0x80 >> px);
                            pix[x0+px] = on ? (code >> 4) : (code & 0xF);
                            fg[x0+px] = on;
                        }
                    }
                } else {
                    uint8_t ch = ecm ? (code & 0x3F) : code;
                    uint8_t bits = vic_mem_read(char_base + ch * 8 + py);
                    if (mcm && (colr & 8)) {
                        uint8_t cols[4] = { (uint8_t)(M.vic[0x21]&0xF),
                                            (uint8_t)(M.vic[0x22]&0xF),
                                            (uint8_t)(M.vic[0x23]&0xF),
                                            (uint8_t)(colr & 7) };
                        for (int px = 0; px < 8; px += 2) {
                            int idx = (bits >> (6 - px)) & 3;
                            pix[x0+px] = pix[x0+px+1] = cols[idx];
                            fg[x0+px] = fg[x0+px+1] = idx == 3;
                        }
                    } else {
                        uint8_t bg = ecm ? (M.vic[0x21 + (code >> 6)] & 0xF)
                                         : (M.vic[0x21] & 0xF);
                        for (int px = 0; px < 8; px++) {
                            bool on = bits & (0x80 >> px);
                            pix[x0+px] = on ? colr : bg;
                            fg[x0+px] = on;
                        }
                    }
                }
            }
        }
        for (int vx = win_left; vx <= win_right; vx++) {
            int fx = vx + 8;
            if (fx >= 0 && fx < FB_W) row[fx] = pix[vx];
        }
    }

    /* Sprites.  Drawn back-to-front (sprite 7 first) so lower numbers
     * end up in front; priority bit puts a sprite behind foreground. */
    uint16_t screen_base = ((M.vic[0x18] >> 4) & 0x0F) * 0x400;
    static int8_t spr_owner[512];
    for (int i = 0; i < 512; i++) spr_owner[i] = -1;
    for (int s = 7; s >= 0; s--) {
        if (!(M.vic[0x15] & (1 << s))) continue;
        int sx = M.vic[s*2] | ((M.vic[0x10] & (1 << s)) ? 0x100 : 0);
        int sy = M.vic[s*2 + 1];
        bool exp_y = M.vic[0x17] & (1 << s);
        bool exp_x = M.vic[0x1D] & (1 << s);
        bool mc = M.vic[0x1C] & (1 << s);
        bool behind = M.vic[0x1B] & (1 << s);
        int srow = line - sy;
        if (exp_y) srow /= 2;
        if (srow < 0 || srow >= 21) continue;
        uint8_t ptr = vic_mem_read(screen_base + 0x3F8 + s);
        uint16_t data = ptr * 64 + srow * 3;
        uint8_t bytes[3] = { vic_mem_read(data), vic_mem_read(data+1),
                             vic_mem_read(data+2) };
        int width = exp_x ? 48 : 24;
        for (int px = 0; px < width; px++) {
            int src = exp_x ? px / 2 : px;
            int vx = sx + px;
            if (vx < 0 || vx >= 512) continue;
            uint8_t color; bool on;
            if (mc) {
                int pair = src / 2;
                int idx = (bytes[pair/4] >> (6 - (pair%4)*2)) & 3;
                on = idx != 0;
                color = idx==1 ? (M.vic[0x25]&0xF) :
                        idx==2 ? (M.vic[0x27+s]&0xF) : (M.vic[0x26]&0xF);
            } else {
                on = bytes[src/8] & (0x80 >> (src%8));
                color = M.vic[0x27+s] & 0xF;
            }
            if (!on) continue;
            /* Collisions (only inside the display window area counts
             * approximately; real hardware also collides in border). */
            if (spr_owner[vx] >= 0 && spr_owner[vx] != s) {
                M.spr_spr_coll |= (1 << s) | (1 << spr_owner[vx]);
                M.vic_irq_flags |= 0x04;
            }
            if (vx >= win_left && vx <= win_right &&
                line >= win_top && line <= win_bot && fg[vx]) {
                M.spr_bg_coll |= (1 << s);
                M.vic_irq_flags |= 0x02;
            }
            spr_owner[vx] = s;
            int fx = vx + 8;
            if (fx < 0 || fx >= FB_W) continue;
            if (behind && vx >= win_left && vx <= win_right &&
                line >= win_top && line <= win_bot && fg[vx])
                continue;                        /* hidden by foreground */
            if (vx < win_left - 24 || vx > win_right + 24) continue;
            /* Sprites are visible in the border too, but clipped by the
             * outer border edge; approximate with the framebuffer. */
            row[fx] = color;
        }
    }
}

/* Advance VIC/CIA/SID by one CPU cycle. */
static void tick_cycle(void)
{
    M.total_cycles++;
    cia_tick();
    sid_tick_cycle();
    if (++M.cycle_in_line >= M.cycles_per_line) {
        M.cycle_in_line = 0;
        M.raster++;
        if (M.raster >= M.lines_per_frame) {
            M.raster = 0;
            M.frame_done = true;
            M.total_frames++;
        }
        if (M.raster == (M.raster_compare % M.lines_per_frame))
            M.vic_irq_flags |= 0x01;
        /* Bad line: display enabled, line $30-$F7, (line & 7) == YSCROLL.
         * The VIC steals ~40 cycles; sprite DMA steals ~2 per sprite. */
        if (!M.no_stall && (M.vic[0x11] & 0x10) &&
            M.raster >= 0x30 && M.raster <= 0xF7 &&
            (M.raster & 7) == (M.vic[0x11] & 7))
            M.stall += 40;
        if (!M.no_stall) {
            for (int s = 0; s < 8; s++) {
                if (!(M.vic[0x15] & (1 << s))) continue;
                int sy = M.vic[s*2+1];
                int h = (M.vic[0x17] & (1 << s)) ? 42 : 21;
                if (M.raster >= sy && M.raster < sy + h) M.stall += 2;
            }
        }
        render_line(M.raster);
    }
}
static void tick(int cycles){ while (cycles-- > 0) tick_cycle(); }

/* ------------------------------------------------------------------ */
/* CIA 6526                                                            */
/* ------------------------------------------------------------------ */

/* Keyboard matrix [column][row], CIA1 PA = columns, PB = rows.
 * (column/row assignments as on the real keyboard). */
enum { K_DEL,K_RET,K_CRSR_R,K_F7,K_F1,K_F3,K_F5,K_CRSR_D };
static const struct { const char *name; int col, row; } key_names[] = {
    {"del",0,0},{"return",0,1},{"enter",0,1},{"crsr_r",0,2},{"right",0,2},
    {"f7",0,3},{"f1",0,4},{"f3",0,5},{"f5",0,6},{"crsr_d",0,7},{"down",0,7},
    {"3",1,0},{"w",1,1},{"a",1,2},{"4",1,3},{"z",1,4},{"s",1,5},{"e",1,6},
    {"shift_l",1,7},{"shift",1,7},
    {"5",2,0},{"r",2,1},{"d",2,2},{"6",2,3},{"c",2,4},{"f",2,5},{"t",2,6},{"x",2,7},
    {"7",3,0},{"y",3,1},{"g",3,2},{"8",3,3},{"b",3,4},{"h",3,5},{"u",3,6},{"v",3,7},
    {"9",4,0},{"i",4,1},{"j",4,2},{"0",4,3},{"m",4,4},{"k",4,5},{"o",4,6},{"n",4,7},
    {"plus",5,0},{"p",5,1},{"l",5,2},{"minus",5,3},{"dot",5,4},{"period",5,4},
    {"colon",5,5},{"at",5,6},{"comma",5,7},
    {"pound",6,0},{"star",6,1},{"semicolon",6,2},{"home",6,3},
    {"shift_r",6,4},{"equals",6,5},{"up_arrow",6,6},{"slash",6,7},
    {"1",7,0},{"left_arrow",7,1},{"ctrl",7,2},{"2",7,3},{"space",7,4},
    {"commodore",7,5},{"cbm",7,5},{"q",7,6},{"runstop",7,7},{"run_stop",7,7},
    {"esc",7,7},{NULL,0,0}
};
static bool set_key_by_name(const char *name, bool pressed)
{
    for (int i = 0; key_names[i].name; i++)
        if (strcmp(key_names[i].name, name) == 0) {
            M.key_matrix[key_names[i].col][key_names[i].row] = pressed;
            return true;
        }
    if (strcmp(name, "restore") == 0) {
        if (pressed && !M.restore_key) M.nmi_pending = true;
        M.restore_key = pressed;
        return true;
    }
    return false;
}

/* Compute the pin levels of CIA1 ports A and B given output latches,
 * keyboard switches and joysticks (all switches pull to ground). */
static void cia1_pins(uint8_t *pa, uint8_t *pb)
{
    uint8_t a = 0xFF, b = 0xFF;
    /* Driven outputs */
    for (int i = 0; i < 8; i++) {
        if ((M.cia[0].ddra & (1<<i)) && !(M.cia[0].pra & (1<<i))) a &= ~(1<<i);
        if ((M.cia[0].ddrb & (1<<i)) && !(M.cia[0].prb & (1<<i))) b &= ~(1<<i);
    }
    /* Joysticks pull their pins down (port 2 on PA, port 1 on PB) */
    a &= ~(M.joy[1] & 0x1F);
    b &= ~(M.joy[0] & 0x1F);
    /* Keyboard switches connect PA column to PB row; iterate to settle */
    for (int iter = 0; iter < 3; iter++)
        for (int col = 0; col < 8; col++)
            for (int row = 0; row < 8; row++)
                if (M.key_matrix[col][row]) {
                    if (!(a & (1<<col))) b &= ~(1<<row);
                    if (!(b & (1<<row))) a &= ~(1<<col);
                }
    *pa = a; *pb = b;
}

static uint8_t cia_read(int chip, int reg)
{
    struct CIA *c = &M.cia[chip];
    switch (reg) {
    case 0x0: {                                  /* PRA */
        if (chip == 0) { uint8_t pa, pb; cia1_pins(&pa, &pb);
            return (c->pra & c->ddra & pa) | (pa & ~c->ddra) |
                   (c->pra & c->ddra & pa); }
        return (c->pra & c->ddra) | (~c->ddra & 0x80);
    }
    case 0x1: {                                  /* PRB */
        if (chip == 0) { uint8_t pa, pb; cia1_pins(&pa, &pb);
            return pb; }
        return (c->prb & c->ddrb) | (~c->ddrb & 0xFF);
    }
    case 0x2: return c->ddra;
    case 0x3: return c->ddrb;
    case 0x4: return c->ta & 0xFF;
    case 0x5: return c->ta >> 8;
    case 0x6: return c->tb & 0xFF;
    case 0x7: return c->tb >> 8;
    case 0x8: { uint8_t v = c->tod_latched ? c->tod_l_10 : c->tod_10;
                c->tod_latched = false; return v; }
    case 0x9: return c->tod_latched ? c->tod_l_sec : c->tod_sec;
    case 0xA: return c->tod_latched ? c->tod_l_min : c->tod_min;
    case 0xB: c->tod_latched = true;
              c->tod_l_10 = c->tod_10; c->tod_l_sec = c->tod_sec;
              c->tod_l_min = c->tod_min; c->tod_l_hr = c->tod_hr;
              return c->tod_hr;
    case 0xC: return c->sdr;
    case 0xD: { uint8_t v = c->icr_flags & 0x1F;
                if (v & c->icr_mask) v |= 0x80;
                c->icr_flags = 0; return v; }
    case 0xE: return c->cra;
    case 0xF: return c->crb;
    }
    return 0xFF;
}

static void cia_write(int chip, int reg, uint8_t val)
{
    struct CIA *c = &M.cia[chip];
    switch (reg) {
    case 0x0: c->pra = val; break;
    case 0x1: c->prb = val; break;
    case 0x2: c->ddra = val; break;
    case 0x3: c->ddrb = val; break;
    case 0x4: c->ta_latch = (c->ta_latch & 0xFF00) | val; break;
    case 0x5: c->ta_latch = (c->ta_latch & 0xFF) | (val << 8);
              if (!(c->cra & 1)) c->ta = c->ta_latch;
              break;
    case 0x6: c->tb_latch = (c->tb_latch & 0xFF00) | val; break;
    case 0x7: c->tb_latch = (c->tb_latch & 0xFF) | (val << 8);
              if (!(c->crb & 1)) c->tb = c->tb_latch;
              break;
    case 0x8: if (c->crb & 0x80) c->alm_10 = val & 0x0F; else c->tod_10 = val & 0x0F; break;
    case 0x9: if (c->crb & 0x80) c->alm_sec = val & 0x7F; else c->tod_sec = val & 0x7F; break;
    case 0xA: if (c->crb & 0x80) c->alm_min = val & 0x7F; else c->tod_min = val & 0x7F; break;
    case 0xB: if (c->crb & 0x80) c->alm_hr = val & 0x9F; else c->tod_hr = val & 0x9F; break;
    case 0xC: c->sdr = val; break;
    case 0xD: if (val & 0x80) c->icr_mask |= val & 0x1F;
              else c->icr_mask &= ~(val & 0x1F);
              break;
    case 0xE: c->cra = val & 0xEF;
              if (val & 0x10) c->ta = c->ta_latch;
              break;
    case 0xF: c->crb = val & 0xEF;
              if (val & 0x10) c->tb = c->tb_latch;
              break;
    }
}

static uint8_t bcd_inc(uint8_t v, int max)
{
    int n = (v & 0x0F) + ((v >> 4) & 7) * 10 + 1;
    if (n > max) n = 0;
    return ((n / 10) << 4) | (n % 10);
}

static void cia_tick(void)
{
    double cpu_hz = M.ntsc ? 1022727.0 : 985248.0;
    for (int chip = 0; chip < 2; chip++) {
        struct CIA *c = &M.cia[chip];
        bool ta_underflow = false;
        /* Timer A: counts phi2 (CRA bit5 = 0) or CNT pin (ignored) */
        if ((c->cra & 1) && !(c->cra & 0x20)) {
            if (c->ta == 0) {
                c->ta = c->ta_latch;
                ta_underflow = true;
                c->icr_flags |= 0x01;
                if (c->cra & 0x08) c->cra &= ~1;         /* one-shot */
            } else c->ta--;
        }
        /* Timer B: phi2, CNT, timer A underflow, or TA underflow + CNT */
        if (c->crb & 1) {
            int mode = (c->crb >> 5) & 3;
            bool count = (mode == 0) || (mode >= 2 && ta_underflow);
            if (count) {
                if (c->tb == 0) {
                    c->tb = c->tb_latch;
                    c->icr_flags |= 0x02;
                    if (c->crb & 0x08) c->crb &= ~1;
                } else c->tb--;
            }
        }
        /* TOD clock: 50 Hz (PAL) / 60 Hz (NTSC) pin, CRA bit7 selects */
        (void)cpu_hz;
        /* The 50/60 Hz TOD pin is divided down so tenths tick every
         * 0.1 s either way; CRA bit 7 only selects the divider. */
        c->tod_acc += 1.0 / (M.ntsc ? 1022727.0 : 985248.0);
        if (c->tod_acc >= 0.1) {
            c->tod_acc -= 0.1;
            c->tod_10 = (c->tod_10 + 1) % 10;
            if (c->tod_10 == 0) {
                c->tod_sec = bcd_inc(c->tod_sec, 59);
                if (c->tod_sec == 0) {
                    c->tod_min = bcd_inc(c->tod_min, 59);
                    if (c->tod_min == 0) {
                        int hr = (c->tod_hr & 0x0F) + ((c->tod_hr >> 4) & 1) * 10;
                        int pm = c->tod_hr & 0x80;
                        hr++;
                        if (hr == 12) pm ^= 0x80;
                        if (hr > 12) hr = 1;
                        c->tod_hr = pm | ((hr / 10) << 4) | (hr % 10);
                    }
                }
            }
            if (c->tod_10 == c->alm_10 && c->tod_sec == c->alm_sec &&
                c->tod_min == c->alm_min && c->tod_hr == c->alm_hr)
                c->icr_flags |= 0x04;
        }
        if (chip == 1 && (c->icr_flags & c->icr_mask & 0x1F)) {
            /* CIA2 interrupts are wired to NMI; edge-triggered approx:
             * raise once per flag assertion by clearing after delivery
             * is handled by the CPU loop checking nmi_pending. */
            static uint8_t prev_flags;
            if ((c->icr_flags & c->icr_mask) & ~prev_flags)
                M.nmi_pending = true;
            prev_flags = c->icr_flags & c->icr_mask;
        }
    }
}

/* ------------------------------------------------------------------ */
/* SID (approximate 6581)                                              */
/* ------------------------------------------------------------------ */

/* Envelope rate periods in seconds (attack / decay-release), 16 steps. */
static const double env_attack_s[16] = {
    0.002,0.008,0.016,0.024,0.038,0.056,0.068,0.080,
    0.100,0.250,0.500,0.800,1.000,3.000,5.000,8.000 };
static const double env_decay_s[16] = {
    0.006,0.024,0.048,0.072,0.114,0.168,0.204,0.240,
    0.300,0.750,1.500,2.400,3.000,9.000,15.000,24.000 };

static double sid_voice_sample(int i)
{
    uint8_t *r = &M.sid[i * 7];
    uint16_t freq = r[0] | (r[1] << 8);
    uint16_t pw = (r[2] | ((r[3] & 0x0F) << 8));
    uint8_t ctrl = r[4];
    double cpu_hz = M.ntsc ? 1022727.0 : 985248.0;
    double hz = freq * cpu_hz / 16777216.0;
    struct Voice *v = &M.voice[i];
    struct Voice *mod = &M.voice[(i + 2) % 3];   /* ring/sync source */

    bool gate = ctrl & 1;
    if (gate && !v->gate) v->env_state = 1;
    if (!gate && v->gate) v->env_state = 3;
    v->gate = gate;

    /* Envelope */
    double dt = 1.0 / SAMPLE_RATE;
    int atk = r[5] >> 4, dec = r[5] & 0x0F;
    int sus = r[6] >> 4, rel = r[6] & 0x0F;
    switch (v->env_state) {
    case 1: v->env += dt / env_attack_s[atk];
            if (v->env >= 1.0) { v->env = 1.0; v->env_state = 2; } break;
    case 2: { double target = sus / 15.0;
              double rate = dt / env_decay_s[dec] * 3.0;
              if (v->env > target) { v->env -= rate * v->env;
                  if (v->env < target) v->env = target; } } break;
    case 3: v->env -= dt / env_decay_s[rel] * 3.0 * (v->env + 0.01);
            if (v->env <= 0) { v->env = 0; v->env_state = 0; } break;
    default: break;
    }

    /* Oscillator */
    if (ctrl & 0x08) { v->phase = 0; }                   /* test bit */
    else {
        double old = v->phase;
        v->phase += hz / SAMPLE_RATE;
        if (v->phase >= 1.0) {
            v->phase -= floor(v->phase);
            /* clock noise LFSR on phase wrap (approximation) */
            uint32_t l = v->noise_lfsr;
            uint32_t bit = ((l >> 22) ^ (l >> 17)) & 1;
            v->noise_lfsr = ((l << 1) | bit) & 0x7FFFFF;
            if ((ctrl & 0x02) && mod->phase < old) { /* sync handled below */ }
        }
        if ((ctrl & 0x02) && mod->phase < hz / SAMPLE_RATE)
            v->phase = 0;                                /* hard sync approx */
    }

    double ph = v->phase;
    double out = 0; int waves = 0;
    if (ctrl & 0x10) {                                   /* triangle */
        double t = ph < 0.5 ? ph * 2 : 2 - ph * 2;
        if (ctrl & 0x04)                                 /* ring modulation */
            t = (mod->phase < 0.5) ? t : 1.0 - t;
        out = waves ? out * t : t; waves++;
    }
    if (ctrl & 0x20) { double t = ph;                    /* sawtooth */
        out = waves ? out * t : t; waves++; }
    if (ctrl & 0x40) { double t = ph < (pw / 4096.0) ? 1.0 : 0.0;
        out = waves ? out * t : t; waves++; }            /* pulse */
    if (ctrl & 0x80) {                                   /* noise */
        uint32_t l = v->noise_lfsr;
        double t = (((l >> 20) & 1) << 7 | ((l >> 18) & 1) << 6 |
                    ((l >> 14) & 1) << 5 | ((l >> 11) & 1) << 4 |
                    ((l >> 9) & 1) << 3 | ((l >> 5) & 1) << 2 |
                    ((l >> 2) & 1) << 1 | (l & 1)) / 255.0;
        out = waves ? out * t : t; waves++;
    }
    if (!waves) return 0;
    return (out * 2.0 - 1.0) * v->env;
}

static int16_t sid_sample(void)
{
    double mix = 0, filtered_in = 0;
    uint8_t filt_route = M.sid[0x17];
    for (int i = 0; i < 3; i++) {
        double s = sid_voice_sample(i);
        if (i == 2 && (M.sid[0x18] & 0x80)) s = 0;       /* voice 3 off */
        if (filt_route & (1 << i)) filtered_in += s;
        else mix += s;
    }
    /* State-variable filter */
    int cutoff_reg = (M.sid[0x15] & 7) | (M.sid[0x16] << 3);
    double cutoff = 30.0 * pow(400.0, cutoff_reg / 2047.0);   /* ~30Hz-12kHz */
    if (cutoff > 16000) cutoff = 16000;
    double f = 2.0 * sin(3.14159265 * cutoff / SAMPLE_RATE);
    double q = 1.0 / (0.5 + (M.sid[0x17] >> 4) / 15.0 * 4.0);
    double hp = filtered_in - M.filt_lp - q * M.filt_bp;
    M.filt_bp += f * hp;
    M.filt_lp += f * M.filt_bp;
    double filt_out = 0;
    if (M.sid[0x18] & 0x10) filt_out += M.filt_lp;
    if (M.sid[0x18] & 0x20) filt_out += M.filt_bp;
    if (M.sid[0x18] & 0x40) filt_out += hp;
    mix += filt_out;

    double vol = (M.sid[0x18] & 0x0F) / 15.0;
    double out = mix * vol * 0.35;
    if (out > 1) out = 1;
    if (out < -1) out = -1;
    return (int16_t)(out * 32767);
}

static void sid_tick_cycle(void)
{
    double cpu_hz = M.ntsc ? 1022727.0 : 985248.0;
    M.sample_acc += SAMPLE_RATE / cpu_hz;
    while (M.sample_acc >= 1.0) {
        M.sample_acc -= 1.0;
        int16_t s = sid_sample();
        if (M.audio_collect) {
            if (M.audio_len >= M.audio_cap) {
                M.audio_cap = M.audio_cap ? M.audio_cap * 2 : 44100;
                M.audio = realloc(M.audio, M.audio_cap * sizeof(int16_t));
            }
            M.audio[M.audio_len++] = s;
        }
    }
}

/* ------------------------------------------------------------------ */
/* Machine initialisation / snapshot                                   */
/* ------------------------------------------------------------------ */

static void machine_defaults(void)
{
    memset(&M, 0, sizeof(M));
    M.cycles_per_line = 63;
    M.lines_per_frame = 312;
    M.exrom = 1; M.game = 1;
    M.port_ddr = 0x2F;
    M.port_data = 0x37;
    M.p = F_U | F_I;
    M.sp = 0xFF;
    for (int i = 0; i < 3; i++) M.voice[i].noise_lfsr = 0x7FFFFF;
    /* CIA defaults roughly as after KERNAL initialisation */
    M.cia[0].pra = 0xFF; M.cia[0].prb = 0xFF;
    M.cia[0].ddra = 0xFF; M.cia[0].ddrb = 0x00;
    M.cia[0].ta = M.cia[0].ta_latch = 0x4025;   /* ~60 Hz IRQ timer */
    M.cia[0].cra = 0x11;
    M.cia[0].icr_mask = 0x01;
    M.cia[1].pra = 0x97; M.cia[1].ddra = 0x3F;
    M.cia[1].prb = 0xFF;
    M.cia[0].tod_hr = M.cia[1].tod_hr = 0x01;
    /* VIC defaults */
    M.vic[0x11] = 0x1B; M.vic[0x16] = 0xC8; M.vic[0x18] = 0x15;
    M.vic[0x20] = 14; M.vic[0x21] = 6;
    M.raster_compare = 0;
}

static void cpu_reset(void)
{
    M.p = F_U | F_I;
    M.sp = 0xFD;
    M.port_ddr = 0x2F;
    M.port_data = 0x37;
    M.pc = mem_read(0xFFFC) | (mem_read(0xFFFD) << 8);
}

static int load_snapshot(const char *path)
{
    Section s[16]; uint8_t *buf = NULL;
    if (parse_container(path, "C64SNAP1", s, &buf) < 0) return -1;
    if (!s[1].data || !s[2].data || s[2].len < 65536) {
        fprintf(stderr, "%s: missing CPU/RAM sections\n", path);
        free(buf); return -1;
    }
    const uint8_t *cpu = s[1].data;
    M.pc = rd16(cpu);
    M.a = cpu[2]; M.x = cpu[3]; M.y = cpu[4]; M.sp = cpu[5];
    M.p = (cpu[6] & ~F_B) | F_U;
    M.port_ddr = cpu[7];
    M.port_data = cpu[8];
    memcpy(M.ram, s[2].data, 65536);
    if (!M.no_ram_fix) {
        /* The supplied snapshot's RAM section is rotated by 4 bytes:
         * the KERNAL vectors at $0314/$0316/$0318 (IRQ/BRK/NMI, set by
         * the KERNAL to $EA31/$FE66/$FE47), the trainer prompt on the
         * screen, the subroutine at $C180 and the GETIN return address
         * on the stack all appear 4 bytes later than their addresses,
         * and running the RAM as-is jams the CPU within 3 instructions
         * (RTS into the BASIC ROM vectors at $A001).  Detect a rotated
         * RAM dump generically: if the three KERNAL vectors match at
         * some constant offset but not at offset 0, rotate the RAM
         * back.  Disable with --no-ram-fix. */
        static const uint16_t kernal_vec[3] = {0xEA31, 0xFE66, 0xFE47};
        int best_rot = 0, best_score = -1, score0 = 0;
        for (int rot = -64; rot <= 64; rot++) {
            int score = 0;
            for (int v = 0; v < 3; v++) {
                int a = 0x0314 + v * 2;
                uint16_t val = s[2].data[(a + rot) & 0xFFFF] |
                               (s[2].data[(a + rot + 1) & 0xFFFF] << 8);
                if (val == kernal_vec[v]) score++;
            }
            if (rot == 0) score0 = score;
            if (score > best_score) { best_score = score; best_rot = rot; }
        }
        if (best_rot != 0 && best_score >= 2 && best_score > score0) {
            uint8_t tmp[65536];
            for (int i = 0; i < 65536; i++)
                tmp[i] = s[2].data[(i + best_rot) & 0xFFFF];
            memcpy(M.ram, tmp, 65536);
            fprintf(stderr, "note: snapshot RAM appears rotated by %d bytes "
                            "(KERNAL vectors match at that offset); "
                            "compensating (use --no-ram-fix to disable)\n",
                    best_rot);
        }
    }
    M.ram[0] = M.port_ddr; M.ram[1] = M.port_data;
    if (s[3].data) for (int i = 0; i < 1024 && i < (int)s[3].len; i++)
        M.color_ram[i] = s[3].data[i] & 0x0F;
    if (s[8].data && s[8].len >= 6) {
        M.raster = rd16(s[8].data) % M.lines_per_frame;
        M.cycle_in_line = rd16(s[8].data + 2) % M.cycles_per_line;
        M.exrom = s[8].data[4] ? 1 : 0;
        M.game = s[8].data[5] ? 1 : 0;
    }
    if (s[9].data && s[9].len >= 8192) {
        M.have_cart = true;
        memcpy(M.cart, s[9].data, s[9].len > 16384 ? 16384 : s[9].len);
    }
    if (s[4].data) {                             /* VIC registers */
        for (int i = 0; i < 64 && i < (int)s[4].len; i++) {
            uint8_t v = s[4].data[i];
            if (i == 0x19) { M.vic_irq_flags = v & 0x0F; continue; }
            if (i == 0x1A) { M.vic_irq_enable = v & 0x0F; M.vic[i] = v & 0x0F; continue; }
            if (i == 0x1E) { M.spr_spr_coll = v; continue; }
            if (i == 0x1F) { M.spr_bg_coll = v; continue; }
            if (i >= 0x20 && i <= 0x2E) v &= 0x0F;
            M.vic[i] = v;
        }
        M.raster_compare = ((M.vic[0x11] & 0x80) << 1) | M.vic[0x12];
    }
    if (s[5].data) memcpy(M.sid, s[5].data, s[5].len > 32 ? 32 : s[5].len);
    for (int chip = 0; chip < 2; chip++) {
        const uint8_t *r = s[6 + chip].data;
        if (!r) continue;
        struct CIA *c = &M.cia[chip];
        c->pra = r[0]; c->prb = r[1]; c->ddra = r[2]; c->ddrb = r[3];
        c->ta = c->ta_latch = r[4] | (r[5] << 8);
        c->tb = c->tb_latch = r[6] | (r[7] << 8);
        c->tod_10 = r[8] & 0x0F; c->tod_sec = r[9] & 0x7F;
        c->tod_min = r[10] & 0x7F; c->tod_hr = r[11] & 0x9F;
        c->sdr = r[12];
        /* Snapshot ICR byte is ambiguous (flags vs mask); treat as mask
         * only if it has the set-bit pattern, else leave flags clear and
         * keep a sane mask for CIA1 timer A if its timer is running. */
        c->icr_flags = 0;
        c->icr_mask = r[13] & 0x1F;
        c->cra = r[14] & 0xEF; c->crb = r[15] & 0xEF;
        /* The ICR mask is not readable on real hardware, so a register
         * dump cannot contain it.  If CIA1 timer A is running but the
         * stored mask is zero, assume the KERNAL default (timer A IRQ
         * enabled); otherwise keyboard scanning via IRQ would be dead. */
        if (chip == 0 && c->icr_mask == 0 && (c->cra & 1))
            c->icr_mask = 0x01;
    }
    free(buf);
    render_line(M.raster);
    return 0;
}

/* Run until the next frame boundary (or max_cycles). */
static void run_frame(void)
{
    M.frame_done = false;
    long guard = 0;
    while (!M.frame_done && guard++ < 200000) {
        if (M.stall > 0) {
            int s = M.stall; M.stall = 0;
            tick(s);
            continue;
        }
        if (M.nmi_pending) {
            M.nmi_pending = false;
            interrupt(0xFFFA, false);
            tick(7);
            continue;
        }
        if (!(M.p & F_I) && irq_asserted()) {
            interrupt(0xFFFE, false);
            tick(7);
            continue;
        }
        int cycles = cpu_step();
        tick(cycles);
    }
}

/* ------------------------------------------------------------------ */
/* Output: PNG screenshots, WAV audio, state dump                      */
/* ------------------------------------------------------------------ */

static uint32_t crc_table[256];
static uint32_t png_crc(const uint8_t *buf, size_t len)
{
    static bool init = false;
    if (!init) {
        for (int n = 0; n < 256; n++) {
            uint32_t c = n;
            for (int k = 0; k < 8; k++) c = (c & 1) ? 0xEDB88320 ^ (c >> 1) : c >> 1;
            crc_table[n] = c;
        }
        init = true;
    }
    uint32_t c = 0xFFFFFFFF;
    for (size_t i = 0; i < len; i++) c = crc_table[(c ^ buf[i]) & 0xFF] ^ (c >> 8);
    return c ^ 0xFFFFFFFF;
}
static void put32be(FILE *f, uint32_t v)
{
    fputc(v >> 24, f); fputc(v >> 16, f); fputc(v >> 8, f); fputc(v, f);
}
static void png_chunk(FILE *f, const char *type, const uint8_t *data, size_t len)
{
    put32be(f, len);
    fwrite(type, 1, 4, f);
    if (len) fwrite(data, 1, len, f);
    /* CRC over type+data: compute in two passes via a temp buffer */
    uint8_t *tmp = malloc(4 + len);
    memcpy(tmp, type, 4); if (len) memcpy(tmp + 4, data, len);
    put32be(f, png_crc(tmp, 4 + len));
    free(tmp);
}
/* Write the framebuffer as a PNG, scaled by an integer factor. */
static int save_png(const char *path, int scale)
{
    int w = FB_W * scale, h = FB_H * scale;
    size_t raw_len = (size_t)h * (1 + w * 3);
    uint8_t *raw = malloc(raw_len);
    size_t p = 0;
    for (int y = 0; y < h; y++) {
        raw[p++] = 0;                            /* filter: none */
        for (int x = 0; x < w; x++) {
            uint8_t c = M.fb[y / scale][x / scale] & 0x0F;
            raw[p++] = palette[c][0]; raw[p++] = palette[c][1]; raw[p++] = palette[c][2];
        }
    }
    uint8_t *z = NULL; size_t zp = 0;
#ifdef HAVE_ZLIB
    {
        uLongf zlen = compressBound(raw_len);
        z = malloc(zlen);
        if (z && compress2(z, &zlen, raw, raw_len, 6) == Z_OK) zp = zlen;
        else { free(z); z = NULL; }
    }
#endif
    if (!z) {
        /* zlib stream with stored (uncompressed) DEFLATE blocks */
        size_t zcap = raw_len + raw_len / 65535 * 5 + 64;
        z = malloc(zcap); zp = 0;
        z[zp++] = 0x78; z[zp++] = 0x01;
        size_t off = 0;
        while (off < raw_len) {
            size_t chunk = raw_len - off > 65535 ? 65535 : raw_len - off;
            z[zp++] = (off + chunk == raw_len) ? 1 : 0;
            z[zp++] = chunk & 0xFF; z[zp++] = chunk >> 8;
            z[zp++] = ~chunk & 0xFF; z[zp++] = ~(chunk >> 8) & 0xFF;
            memcpy(z + zp, raw + off, chunk); zp += chunk; off += chunk;
        }
        uint32_t adler_a = 1, adler_b = 0;
        for (size_t i = 0; i < raw_len; i++) {
            adler_a = (adler_a + raw[i]) % 65521;
            adler_b = (adler_b + adler_a) % 65521;
        }
        uint32_t adler = (adler_b << 16) | adler_a;
        z[zp++] = adler >> 24; z[zp++] = adler >> 16;
        z[zp++] = adler >> 8; z[zp++] = adler;
    }

    FILE *f = fopen(path, "wb");
    if (!f) { perror(path); free(raw); free(z); return -1; }
    static const uint8_t sig[8] = {137,80,78,71,13,10,26,10};
    fwrite(sig, 1, 8, f);
    uint8_t ihdr[13] = { w>>24,w>>16,w>>8,w, h>>24,h>>16,h>>8,h, 8,2,0,0,0 };
    png_chunk(f, "IHDR", ihdr, 13);
    png_chunk(f, "IDAT", z, zp);
    png_chunk(f, "IEND", NULL, 0);
    fclose(f);
    free(raw); free(z);
    return 0;
}

static int save_wav(const char *path)
{
    FILE *f = fopen(path, "wb");
    if (!f) { perror(path); return -1; }
    uint32_t data_len = M.audio_len * 2;
    fwrite("RIFF", 1, 4, f);
    uint32_t v = 36 + data_len; fwrite(&v, 4, 1, f);
    fwrite("WAVEfmt ", 1, 8, f);
    v = 16; fwrite(&v, 4, 1, f);
    uint16_t w = 1; fwrite(&w, 2, 1, f);          /* PCM */
    w = 1; fwrite(&w, 2, 1, f);                   /* mono */
    v = SAMPLE_RATE; fwrite(&v, 4, 1, f);
    v = SAMPLE_RATE * 2; fwrite(&v, 4, 1, f);
    w = 2; fwrite(&w, 2, 1, f);
    w = 16; fwrite(&w, 2, 1, f);
    fwrite("data", 1, 4, f);
    fwrite(&data_len, 4, 1, f);
    fwrite(M.audio, 2, M.audio_len, f);
    fclose(f);
    return 0;
}

static char screen_char(uint8_t b)
{
    b &= 0x7F;
    if (b == 0) return '@';
    if (b >= 1 && b <= 26) return 'A' + b - 1;
    if (b >= 32 && b <= 63) return b;
    return '.';
}
static void dump_state(FILE *out)
{
    fprintf(out, "PC=%04X A=%02X X=%02X Y=%02X SP=%02X P=%02X port=%02X/%02X "
                 "raster=%d frames=%llu cycles=%llu jammed=%d\n",
            M.pc, M.a, M.x, M.y, M.sp, M.p, M.port_ddr, M.port_data,
            M.raster, (unsigned long long)M.total_frames,
            (unsigned long long)M.total_cycles, M.jammed);
    fprintf(out, "VIC:");
    for (int i = 0; i < 0x2F; i++) fprintf(out, " %02X", vic_read(i));
    fprintf(out, "\nCIA1:");
    for (int i = 0; i < 16; i++) fprintf(out, " %02X", i==0x0D ? M.cia[0].icr_flags : cia_read(0,i));
    fprintf(out, " mask=%02X\nCIA2:", M.cia[0].icr_mask);
    for (int i = 0; i < 16; i++) fprintf(out, " %02X", i==0x0D ? M.cia[1].icr_flags : cia_read(1,i));
    fprintf(out, " mask=%02X\nSID:", M.cia[1].icr_mask);
    for (int i = 0; i < 25; i++) fprintf(out, " %02X", M.sid[i]);
    fprintf(out, "\njoy1=%02X joy2=%02X\n", M.joy[0], M.joy[1]);
    uint16_t screen_base = vic_bank_base() + ((M.vic[0x18] >> 4) & 0x0F) * 0x400;
    fprintf(out, "screen RAM at $%04X (as text):\n", screen_base);
    for (int r = 0; r < 25; r++) {
        for (int c = 0; c < 40; c++)
            fputc(screen_char(M.ram[screen_base + r*40 + c]), out);
        fputc('\n', out);
    }
}

/* ------------------------------------------------------------------ */
/* Scripted input for headless runs                                    */
/*   --script "60:joy2=fire;90:joy2=none;30:key=y;120:keydown=space"   */
/* ------------------------------------------------------------------ */
typedef struct { int frame; char action[96]; } Event;
static Event *events; static int n_events, cap_events;
static void add_event(int frame, const char *action)
{
    if (n_events >= cap_events) {
        cap_events = cap_events ? cap_events * 2 : 64;
        events = realloc(events, cap_events * sizeof(Event));
    }
    events[n_events].frame = frame;
    snprintf(events[n_events].action, sizeof(events[0].action), "%s", action);
    n_events++;
}
static uint8_t parse_joy(const char *s)
{
    uint8_t j = 0;
    char buf[96]; snprintf(buf, sizeof(buf), "%s", s);
    for (char *tok = strtok(buf, "+"); tok; tok = strtok(NULL, "+")) {
        if (!strcmp(tok,"up")) j |= 1;
        else if (!strcmp(tok,"down")) j |= 2;
        else if (!strcmp(tok,"left")) j |= 4;
        else if (!strcmp(tok,"right")) j |= 8;
        else if (!strcmp(tok,"fire")) j |= 16;
        else if (!strcmp(tok,"none")) j = 0;
        else fprintf(stderr, "unknown joystick token '%s'\n", tok);
    }
    return j;
}
static void apply_event(int frame, const char *action)
{
    char buf[96]; snprintf(buf, sizeof(buf), "%s", action);
    char *eq = strchr(buf, '=');
    if (!eq) { fprintf(stderr, "bad script action '%s'\n", action); return; }
    *eq = 0; const char *val = eq + 1;
    if (!strcmp(buf, "joy2")) M.joy[1] = parse_joy(val);
    else if (!strcmp(buf, "joy1")) M.joy[0] = parse_joy(val);
    else if (!strcmp(buf, "keydown")) {
        if (!set_key_by_name(val, true)) fprintf(stderr, "unknown key '%s'\n", val);
    } else if (!strcmp(buf, "keyup")) {
        if (!set_key_by_name(val, false)) fprintf(stderr, "unknown key '%s'\n", val);
    } else if (!strcmp(buf, "key")) {            /* tap: press, release in 6 frames */
        if (!set_key_by_name(val, true)) fprintf(stderr, "unknown key '%s'\n", val);
        char rel[96]; snprintf(rel, sizeof(rel), "keyup=%s", val);
        add_event(frame + 6, rel);
    } else fprintf(stderr, "unknown script action '%s'\n", action);
}
static void parse_script(const char *script)
{
    char *copy = strdup(script);
    for (char *tok = strtok(copy, ";"); tok; tok = strtok(NULL, ";")) {
        while (*tok == ' ') tok++;
        if (!*tok) continue;
        char *colon = strchr(tok, ':');
        if (!colon) { fprintf(stderr, "bad script entry '%s'\n", tok); continue; }
        add_event(atoi(tok), colon + 1);
    }
    free(copy);
}

/* ------------------------------------------------------------------ */
/* Interactive X11 front end                                           */
/* ------------------------------------------------------------------ */
#ifdef HAVE_X11
#include <X11/XKBlib.h>
#include <X11/Xutil.h>
static const struct { KeySym sym; const char *key; } xkey_map[] = {
    {XK_a,"a"},{XK_b,"b"},{XK_c,"c"},{XK_d,"d"},{XK_e,"e"},{XK_f,"f"},
    {XK_g,"g"},{XK_h,"h"},{XK_i,"i"},{XK_j,"j"},{XK_k,"k"},{XK_l,"l"},
    {XK_m,"m"},{XK_n,"n"},{XK_o,"o"},{XK_p,"p"},{XK_q,"q"},{XK_r,"r"},
    {XK_s,"s"},{XK_t,"t"},{XK_u,"u"},{XK_v,"v"},{XK_w,"w"},{XK_x,"x"},
    {XK_y,"y"},{XK_z,"z"},
    {XK_0,"0"},{XK_1,"1"},{XK_2,"2"},{XK_3,"3"},{XK_4,"4"},{XK_5,"5"},
    {XK_6,"6"},{XK_7,"7"},{XK_8,"8"},{XK_9,"9"},
    {XK_space,"space"},{XK_Return,"return"},{XK_KP_Enter,"return"},
    {XK_BackSpace,"del"},{XK_Delete,"del"},{XK_Home,"home"},
    {XK_Shift_L,"shift_l"},{XK_Shift_R,"shift_r"},
    {XK_Control_L,"ctrl"},{XK_Tab,"ctrl"},
    {XK_Super_L,"commodore"},{XK_Super_R,"commodore"},
    {XK_Escape,"runstop"},
    {XK_F1,"f1"},{XK_F3,"f3"},{XK_F5,"f5"},{XK_F7,"f7"},
    {XK_comma,"comma"},{XK_period,"dot"},{XK_slash,"slash"},
    {XK_semicolon,"semicolon"},{XK_minus,"minus"},{XK_equal,"equals"},
    {XK_plus,"plus"},{XK_colon,"colon"},{XK_at,"at"},{XK_asterisk,"star"},
    {0,NULL}
};

static int run_x11(bool use_audio)
{
    Display *dpy = XOpenDisplay(NULL);
    if (!dpy) { fprintf(stderr, "cannot open X display\n"); return -1; }
    int screen = DefaultScreen(dpy);
    int scale = 2;
    Window win = XCreateSimpleWindow(dpy, RootWindow(dpy, screen), 0, 0,
                                     FB_W*scale, FB_H*scale, 1,
                                     BlackPixel(dpy, screen),
                                     BlackPixel(dpy, screen));
    XStoreName(dpy, win, "Commodore 64 (clean-room emulator) - arrows+RightCtrl = joystick 1, keypad = joystick 2, F12 screenshot, F10 quit");
    XSelectInput(dpy, win, ExposureMask | KeyPressMask | KeyReleaseMask | StructureNotifyMask);
    Atom wm_delete = XInternAtom(dpy, "WM_DELETE_WINDOW", False);
    XSetWMProtocols(dpy, win, &wm_delete, 1);
    XMapWindow(dpy, win);
    XkbSetDetectableAutoRepeat(dpy, True, NULL);

    Visual *visual = DefaultVisual(dpy, screen);
    int depth = DefaultDepth(dpy, screen);
    char *img_data = malloc(FB_W*scale * FB_H*scale * 4);
    XImage *img = XCreateImage(dpy, visual, depth, ZPixmap, 0, img_data,
                               FB_W*scale, FB_H*scale, 32, 0);
    GC gc = XCreateGC(dpy, win, 0, NULL);

#ifdef HAVE_ALSA
    snd_pcm_t *pcm = NULL;
    if (use_audio) {
        if (snd_pcm_open(&pcm, "default", SND_PCM_STREAM_PLAYBACK, 0) < 0) {
            fprintf(stderr, "ALSA: cannot open default device, continuing silent\n");
            pcm = NULL;
        } else {
            snd_pcm_set_params(pcm, SND_PCM_FORMAT_S16_LE,
                               SND_PCM_ACCESS_RW_INTERLEAVED, 1,
                               SAMPLE_RATE, 1, 50000);
        }
    }
#else
    (void)use_audio;
#endif
    M.audio_collect = true;
    double frame_s = (double)M.cycles_per_line * M.lines_per_frame /
                     (M.ntsc ? 1022727.0 : 985248.0);
    bool running = true;
    while (running) {
        struct timespec t0; clock_gettime(CLOCK_MONOTONIC, &t0);
        while (XPending(dpy)) {
            XEvent ev; XNextEvent(dpy, &ev);
            if (ev.type == ClientMessage && (Atom)ev.xclient.data.l[0] == wm_delete)
                running = false;
            if (ev.type == KeyPress || ev.type == KeyRelease) {
                bool down = ev.type == KeyPress;
                KeySym sym = XLookupKeysym(&ev.xkey, 0);
                if (down && sym == XK_F10) running = false;
                if (down && sym == XK_F12) save_png("screenshot.png", 2);
                /* Joystick 1: arrows + Right Ctrl (Choplifter uses
                 * port 1); joystick 2: keypad arrows + Alt_R. */
                if (sym == XK_Up)    M.joy[0] = down ? M.joy[0]|1  : M.joy[0]&~1;
                if (sym == XK_Down)  M.joy[0] = down ? M.joy[0]|2  : M.joy[0]&~2;
                if (sym == XK_Left)  M.joy[0] = down ? M.joy[0]|4  : M.joy[0]&~4;
                if (sym == XK_Right) M.joy[0] = down ? M.joy[0]|8  : M.joy[0]&~8;
                if (sym == XK_Control_R)
                    M.joy[0] = down ? M.joy[0]|16 : M.joy[0]&~16;
                if (sym == XK_KP_Up)    M.joy[1] = down ? M.joy[1]|1  : M.joy[1]&~1;
                if (sym == XK_KP_Down)  M.joy[1] = down ? M.joy[1]|2  : M.joy[1]&~2;
                if (sym == XK_KP_Left)  M.joy[1] = down ? M.joy[1]|4  : M.joy[1]&~4;
                if (sym == XK_KP_Right) M.joy[1] = down ? M.joy[1]|8  : M.joy[1]&~8;
                if (sym == XK_Alt_R)
                    M.joy[1] = down ? M.joy[1]|16 : M.joy[1]&~16;
                for (int i = 0; xkey_map[i].key; i++)
                    if (xkey_map[i].sym == sym)
                        set_key_by_name(xkey_map[i].key, down);
            }
        }
        run_frame();
#ifdef HAVE_ALSA
        if (pcm && M.audio_len) {
            snd_pcm_sframes_t wr = snd_pcm_writei(pcm, M.audio, M.audio_len);
            if (wr < 0) snd_pcm_prepare(pcm);
        }
#endif
        M.audio_len = 0;
        for (int y = 0; y < FB_H*scale; y++)
            for (int x = 0; x < FB_W*scale; x++) {
                uint8_t c = M.fb[y/scale][x/scale] & 0x0F;
                uint32_t *px = (uint32_t*)(img_data + (y*FB_W*scale + x)*4);
                *px = (palette[c][0]<<16) | (palette[c][1]<<8) | palette[c][2];
            }
        XPutImage(dpy, win, gc, img, 0, 0, 0, 0, FB_W*scale, FB_H*scale);
        XFlush(dpy);
        struct timespec t1; clock_gettime(CLOCK_MONOTONIC, &t1);
        double elapsed = (t1.tv_sec - t0.tv_sec) + (t1.tv_nsec - t0.tv_nsec)/1e9;
        if (elapsed < frame_s) {
            struct timespec ts = {0, (long)((frame_s - elapsed) * 1e9)};
            nanosleep(&ts, NULL);
        }
    }
#ifdef HAVE_ALSA
    if (pcm) snd_pcm_close(pcm);
#endif
    XDestroyImage(img);
    XCloseDisplay(dpy);
    return 0;
}
#endif /* HAVE_X11 */

/* ------------------------------------------------------------------ */
/* Main                                                                */
/* ------------------------------------------------------------------ */

static void usage(const char *argv0)
{
    printf(
"Usage: %s [options]\n"
"  --rom FILE        ROM container   (default ROM.c64rom)\n"
"  --snapshot FILE   snapshot file   (default GAME.c64snap; 'none' = cold boot)\n"
"  --headless        run without a window (default if no DISPLAY)\n"
"  --frames N        headless: run N frames (default 300)\n"
"  --script S        headless input, e.g. \"30:key=y;90:joy2=fire;150:joy2=none\"\n"
"                    actions: key=NAME (tap), keydown=NAME, keyup=NAME,\n"
"                    joy1/joy2=up+down+left+right+fire|none\n"
"  --screenshot FILE save final frame as PNG (2x scale)\n"
"  --shots LIST      save PNGs after these frame counts, e.g. 0,60,300\n"
"  --shot-prefix P   prefix for --shots files (default shot_)\n"
"  --record DIR      save a PNG every --record-every frames into DIR\n"
"  --record-every N  (default 2)\n"
"  --wav FILE        save SID audio as WAV\n"
"  --dump-state      print CPU/VIC/CIA/SID state and screen text at end\n"
"  --ntsc            NTSC timing (default PAL)\n"
"  --no-stall        disable VIC bad-line/sprite DMA cycle stealing\n"
"  --no-ram-fix      do not compensate a rotated RAM section in the snapshot\n"
"  --no-audio        interactive: do not open ALSA\n"
"  --trace           trace every instruction to stderr\n"
"Interactive: arrows + Right Ctrl = joystick port 1, keypad = port 2,\n"
"             Esc = RUN/STOP,\n"
"             F12 = screenshot.png, F10 = quit.\n", argv0);
}

int main(int argc, char **argv)
{
    const char *rom_path = "ROM.c64rom";
    const char *snap_path = "GAME.c64snap";
    const char *screenshot = NULL, *wav_path = NULL, *record_dir = NULL;
    const char *shot_prefix = "shot_";
    int frames = 300, record_every = 2;
    bool headless = getenv("DISPLAY") == NULL;
    bool dump = false, use_audio = true;
    int shot_frames[128]; int n_shots = 0;

    machine_defaults();

    for (int i = 1; i < argc; i++) {
        const char *a = argv[i];
        #define NEXT() (i+1 < argc ? argv[++i] : "")
        if (!strcmp(a,"--help") || !strcmp(a,"-h")) { usage(argv[0]); return 0; }
        else if (!strcmp(a,"--rom")) rom_path = NEXT();
        else if (!strcmp(a,"--snapshot")) snap_path = NEXT();
        else if (!strcmp(a,"--headless")) headless = true;
        else if (!strcmp(a,"--frames")) frames = atoi(NEXT());
        else if (!strcmp(a,"--script")) parse_script(NEXT());
        else if (!strcmp(a,"--screenshot")) screenshot = NEXT();
        else if (!strcmp(a,"--shot-prefix")) shot_prefix = NEXT();
        else if (!strcmp(a,"--shots")) {
            char *copy = strdup(NEXT());
            for (char *t = strtok(copy, ","); t && n_shots < 128; t = strtok(NULL, ","))
                shot_frames[n_shots++] = atoi(t);
            free(copy);
        }
        else if (!strcmp(a,"--record")) record_dir = NEXT();
        else if (!strcmp(a,"--record-every")) record_every = atoi(NEXT());
        else if (!strcmp(a,"--wav")) wav_path = NEXT();
        else if (!strcmp(a,"--dump-state")) dump = true;
        else if (!strcmp(a,"--ntsc")) {
            M.ntsc = true; M.cycles_per_line = 65; M.lines_per_frame = 263;
        }
        else if (!strcmp(a,"--no-stall")) M.no_stall = true;
        else if (!strcmp(a,"--no-ram-fix")) M.no_ram_fix = true;
        else if (!strcmp(a,"--no-audio")) use_audio = false;
        else if (!strcmp(a,"--trace")) M.trace = true;
        else { fprintf(stderr, "unknown option '%s'\n", a); usage(argv[0]); return 1; }
        #undef NEXT
    }

    if (load_roms(rom_path) < 0) return 1;
    if (strcmp(snap_path, "none") == 0) {
        cpu_reset();
        render_line(0);
    } else if (load_snapshot(snap_path) < 0) return 1;

    if (!headless) {
#ifdef HAVE_X11
        return run_x11(use_audio) < 0 ? 1 : 0;
#else
        fprintf(stderr, "built without X11; running headless\n");
#endif
    }

    M.audio_collect = wav_path != NULL;
    for (int frame = 0; frame <= frames; frame++) {
        for (int i = 0; i < n_shots; i++)
            if (shot_frames[i] == frame) {
                char path[512];
                snprintf(path, sizeof(path), "%s%04d.png", shot_prefix, frame);
                save_png(path, 2);
                printf("saved %s\n", path);
            }
        if (record_dir && frame % record_every == 0) {
            char path[512];
            snprintf(path, sizeof(path), "%s/frame_%05d.png", record_dir, frame);
            save_png(path, 1);
        }
        if (frame == frames) break;
        for (int i = 0; i < n_events; i++)
            if (events[i].frame == frame) apply_event(frame, events[i].action);
        run_frame();
        if (M.jammed) { fprintf(stderr, "stopped: CPU jammed at frame %d\n", frame); break; }
    }
    if (screenshot) { save_png(screenshot, 2); printf("saved %s\n", screenshot); }
    if (wav_path) { save_wav(wav_path); printf("saved %s (%zu samples)\n", wav_path, M.audio_len); }
    if (dump) dump_state(stdout);
    printf("ran %llu frames, %llu cycles, PC=%04X\n",
           (unsigned long long)M.total_frames,
           (unsigned long long)M.total_cycles, M.pc);
    return M.jammed ? 2 : 0;
}
