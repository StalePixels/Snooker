/* The sound. What the balls do is a sample: the copper writes one byte to the DAC at each
 * line of the video, and the interrupt puts the bytes of a frame into the copper's list. A
 * new sample ends the old one, as the speaker of the original has one sound at a time. The
 * tunes are the original's, on the AY. */
#include <stdint.h>
#include <arch/zxn.h>
#include <intrinsic.h>
#include <z80.h>

#include "copper/copper.h"
#include "irq/irq.h"
#include "game.h"

#define LINES         312           /* of the copper's list */
#define REST          0x80

#define SAMPLE(name)  { name##_AT, name##_SIZE }

typedef struct {
    uint32_t at;                    /* in data/scenes.bin */
    uint16_t size;
} sample_t;

static const sample_t clack[3] = { SAMPLE(SAMPLE_CLACK_0), SAMPLE(SAMPLE_CLACK_1), SAMPLE(SAMPLE_CLACK_2) };
static const sample_t thud[3] = { SAMPLE(SAMPLE_THUD_0), SAMPLE(SAMPLE_THUD_1), SAMPLE(SAMPLE_THUD_2) };
static const sample_t strike = SAMPLE(SAMPLE_STRIKE), drop = SAMPLE(SAMPLE_DROP);

static uint8_t play_page;
static const uint8_t *play_from;
static uint16_t play_left;
static uint8_t quiet_now = 1;
static uint16_t frame_lines;

static void sample_play(const sample_t *s)
{
    intrinsic_di();
    play_page = PAGE_SCENES + (uint8_t)(s->at >> 13);
    play_from = SP_PTR(WIN_B + ((uint16_t)s->at & 0x1FFF));
    play_left = s->size;
    intrinsic_ei();
}

void sound_strike(void) { sample_play(&strike); }

/* A pocket is louder than two balls, and they are louder than a cushion. */
void sound_heard(void)
{
    uint8_t loud = heard_speed < 25 ? 0 : heard_speed < 80 ? 1 : 2;

    if (heard & HEARD_POCKET)
        sample_play(&drop);
    else if (heard & HEARD_BALL)
        sample_play(clack + loud);
    else if (heard & HEARD_CUSHION)
        sample_play(thud + loud);
    heard = heard_speed = 0;
}

/* Writes send_n samples from send_from to the copper's list, from the low byte send_at of
 * the address in its memory. A sample is the low byte of a MOVE, 4 bytes from the next
 * one. When send_still is not 0, all of them are the first. */
static const uint8_t *send_from;
static uint8_t send_n, send_at, send_still;
static const uint8_t rest = REST;

static void samples_send(void) __naked __preserves_regs(d,e,iyl,iyh)
{
__asm
    ld a,(_send_still)
    or a,a
    ld a,0x23                   ; inc hl
    jr z,samples_step
    xor a,a                     ; nop
samples_step:
    ld (samples_inc),a
    ld hl,(_send_from)
    ld a,(_send_n)
    ld b,a
    ld a,(_send_at)
    ld c,a
samples_loop:
    ld a,c
    nextreg 0x61,a
    add a,4
    ld c,a
    ld a,(hl)
samples_inc:
    inc hl
    nextreg 0x60,a
    djnz samples_loop
    ret
__endasm;
}
/* The same in C:
static void samples_send(void)
{
    const uint8_t *p = send_from;
    uint8_t n = send_n, at = send_at;

    do {
        ZXN_NEXTREGA(REG_COPPER_CONTROL_L, at);
        ZXN_NEXTREGA(REG_COPPER_DATA, *p);
        at += 4;
        if (!send_still)
            ++p;
    } while (--n);
}
 */

/* A frame of samples, from the line that the beam comes to next. The interrupt calls it. */
void sound_frame(void)
{
    uint16_t todo = frame_lines, line, n, room;
    uint8_t old;

    if (!play_left) {
        if (quiet_now)
            return;
        quiet_now = 1;
    } else
        quiet_now = 0;
    old = ZXN_READ_MMU3();
    line = ((uint16_t)(ZXN_READ_REG(REG_ACTIVE_VIDEO_LINE_H) & 1) << 8 | ZXN_READ_REG(REG_ACTIVE_VIDEO_LINE_L)) + 3;
    if (line >= frame_lines)
        line -= frame_lines;
    while (todo) {
        n = 64 - (line & 63);           /* to the end of 256 bytes */
        if (n > frame_lines - line)
            n = frame_lines - line;
        if (n > todo)
            n = todo;
        if (play_left) {
            if (n > play_left)
                n = play_left;
            room = WIN_B + 0x2000 - (uint16_t)play_from;
            if (n > room)
                n = room;
            ZXN_WRITE_MMU3(play_page);
            send_still = 0;
            send_from = play_from;
            play_from += n;
            play_left -= n;
            if (n == room) {
                play_from = SP_PTR(WIN_B);
                ++play_page;
            }
        } else {
            send_still = 1;
            send_from = &rest;
        }
        ZXN_NEXTREGA(REG_COPPER_CONTROL_H, 0xC0 | (uint8_t)(line >> 6));
        send_at = (uint8_t)(line << 2) + 3;
        send_n = (uint8_t)n;
        samples_send();
        todo -= n;
        line += n;
        if (line == frame_lines)
            line = 0;
    }
    ZXN_WRITE_MMU3(old);
}

/* ---- the tunes ---- */

#define MIDDLE_C      27398000UL    /* the period of the AY, at 1.75 MHz, for 261.63 Hz, times 65536 */
#define LONG_UNITS    72500U        /* a note of 0 in the original, with the time to find the next one */
#define SHORT_UNITS   17900U
#define TUNE_END      0xFE

static void ay(uint8_t reg, uint8_t v)
{
    z80_outp(0xFFFD, reg);
    z80_outp(0xBFFD, v);
}

static void quiet(void)
{
    ay(8, 0);
    ay(9, 0);
    ay(10, 0);
}

/* A line of the copper's list: wait, then write the DAC. */
static uint16_t line_code[2];

void sound_start(void)
{
    uint16_t n;

    frame_lines = sp_video_is_60hz() ? 262 : LINES;
    ZXN_WRITE_REG(REG_PERIPHERAL_3, ZXN_READ_REG(REG_PERIPHERAL_3) | 0x08);     /* the DACs on */
    sp_copper_mode(SP_COPPER_STOP);
    line_code[1] = SP_COPPER_MOVE(0x2D, REST);
    for (n = 0; n != LINES; ++n) {
        line_code[0] = SP_COPPER_WAIT(n, 0);
        sp_copper_load(n * 2, line_code, 2);
    }
    line_code[0] = SP_COPPER_HALT;
    sp_copper_load(LINES * 2, line_code, 1);
    sp_copper_mode(SP_COPPER_FRAME);
    ZXN_WRITE_REG(REG_PERIPHERAL_4, ZXN_READ_REG(REG_PERIPHERAL_4) | 0x20);     /* chip 1 in the middle */
    z80_outp(0xFFFD, 0xFF);         /* chip 1, both sides */
    ay(7, 0x38);
    quiet();
}

/* v is in tenths of a semitone below middle C. Each step is longer by 2^(1/120). */
static uint16_t period(uint8_t v)
{
    uint32_t p = MIDDLE_C;

    for (; v; --v)
        p += (p >> 8) + (p >> 9) - (p >> 14);
    return (uint16_t)(p >> 16);
}

static void voice(uint8_t n, uint16_t p)
{
    ay(n << 1, (uint8_t)p);
    ay((n << 1) + 1, p >> 8);
}

/* The note, a second voice that is a little lower, and the octave above, which dies away
 * first. */
void tune(uint16_t address)
{
    uint32_t left = 0;
    uint16_t p, t;
    uint8_t v, age;

    while ((v = orig8(address++)) != TUNE_END) {
        p = period(v);
        voice(0, p);
        voice(1, p + 2);
        voice(2, p >> 1);
        left += v ? SHORT_UNITS : LONG_UNITS;
        for (age = 0; ; ++age) {
            ay(8, 14 - (age >> 1 > 9 ? 9 : age >> 1));
            ay(9, 11 - (age >> 1 > 9 ? 9 : age >> 1));
            ay(10, age > 11 ? 0 : 11 - age);
            t = tick();
            if (left <= t)
                break;
            left -= t;
        }
        left = 0;
    }
    quiet();
}
