/* The interrupt, the time, bytes of the player's file, and texts. */
#include <stdint.h>
#include <string.h>
#include <arch/zxn.h>
#include <intrinsic.h>

#include "file/file.h"
#include "irq/irq.h"
#include "game.h"

volatile uint8_t frames;
uint16_t frames_late;
uint8_t sprite_bytes[SPRITES * 5];
static volatile uint8_t picture_ready;
uint8_t scenes_bad, scene_now;

uint16_t text_x;
uint8_t text_y, text_ink, text_n;
char text_line[41];

uint16_t box_x, box_w;
uint8_t box_y, box_h, box_index;

static uint8_t vectors[64];
static uint8_t last_frame;
static uint16_t frame_units;
static uint8_t card[512];

/* ---- the player's file ---- */

void original_take(uint16_t address, void *to, uint16_t n)
{
    ZXN_WRITE_MMU3(PAGE_GAME);
    memcpy(to, SP_PTR(WIN_B + (address - ORIGINAL_FIRST)), n);
}

uint8_t orig8(uint16_t address)
{
    ZXN_WRITE_MMU3(PAGE_GAME);
    return *SP_PTR(WIN_B + (address - ORIGINAL_FIRST));
}

/* ---- the interrupt ---- */

static void sprites_send(void) __naked __preserves_regs(iyl,iyh)
{
__asm
    ld bc,0x303B
    xor a,a
    out (c),a
    ld hl,_sprite_bytes
    ld bc,0x6857                ; 360 bytes: 104, then 256
    otir
    otir
    ret
__endasm;
}
/* The same in C:
static void sprites_send(void)
{
    uint16_t n;

    IO_SPRITE_SLOT = 0;
    for (n = 0; n != SPRITES * 5; ++n)
        IO_SPRITE_ATTRIBUTE = sprite_bytes[n];
}
 */

static void frame(void)
{
    if (picture_ready) {
        sprites_send();
        picture_ready = 0;
    }
    sound_frame();
    ++frames;
}

/* When the work took too long, the units of the lost frames come too, so the game stays
 * on time. */
uint16_t tick(void)
{
    uint16_t units = 0;

    if (last_frame != frames)
        ++frames_late;
    while (picture_ready)
        intrinsic_halt();
    CALL(VIEW, view_sprites);
    picture_ready = 1;
    while (last_frame == frames)
        intrinsic_halt();
    if ((uint8_t)(frames - last_frame) > 4)
        last_frame = frames - 4;
    while (last_frame != frames) {
        ++last_frame;
        units += frame_units;
    }
    mouse_read();
    return units;
}

void wait(uint8_t fiftieths)
{
    uint32_t left = FIFTIETHS(fiftieths);
    uint16_t t;

    while (left) {
        t = tick();
        left = left > t ? left - t : 0;
    }
}

void sys_start(void)
{
    uint8_t *table = vectors + (0x20 - ((uint8_t)(uint16_t)vectors & 0x1F));

    frame_units = sp_video_is_60hz() ? UNITS_60 : UNITS_50;
    sp_irq_im2_on(table, frame);
}

/* ---- the scenes ---- */

/* The file is before the data of SPO/OGE in the NEX. */
void scenes_load(void)
{
    uint32_t left = SCENES_SIZE;
    uint16_t n;
    uint8_t page = PAGE_SCENES, *to = SP_PTR(WIN_B);

    scenes_bad = sp_nex_data_seek(0 - left);
    while (left && !scenes_bad) {
        n = left > sizeof card ? sizeof card : (uint16_t)left;
        scenes_bad = sp_nex_data_read(card, n) != n;
        ZXN_WRITE_MMU3(page);
        memcpy(to, card, n);
        ZXN_WRITE_MMU3(11);
        to += n;
        if (to == SP_PTR(WIN_B + 0x2000)) {
            to = SP_PTR(WIN_B);
            ++page;
        }
        left -= n;
    }
}

void scene_draw(uint8_t scene)
{
    show_balls = show_cross = show_cue = 0;
    CALL(VIEW, view_clear);
    tick();
    CALL_U8(VIEW, draw_scene, scene);
    scene_now = scene;
}

/* ---- texts ---- */

void text_line_put(uint16_t x, uint8_t y, uint8_t ink)
{
    text_x = x;
    text_y = y;
    text_ink = ink;
    CALL(VIEW, draw_text);
}

uint8_t text_take(uint16_t address, uint8_t at)
{
    char c;

    while (at != sizeof text_line - 1 && (uint8_t)(c = orig8(address++)) >= ' ')
        text_line[at++] = c;
    return at;
}

void text(uint16_t address, uint8_t n, uint16_t x, uint8_t y, uint8_t ink)
{
    text_n = text_take(address, 0);
    if (n < text_n)
        text_n = n;
    text_line_put(x, y, ink);
}

void number_put(uint16_t n, uint16_t x, uint8_t y)
{
    char d[5];
    uint8_t k = 0, i;

    do {
        d[k++] = n % 10;
        n /= 10;
    } while (n);
    for (i = 0; i != k; ++i)
        text_line[i] = d[k - 1 - i];
    text_n = k;
    text_x = x - (uint16_t)k * 10;
    text_y = y;
    CALL(VIEW, draw_figures);
}

/* ---- boxes ---- */

static void box_set(uint16_t x, uint8_t y, uint16_t w, uint8_t h)
{
    box_x = x;
    box_y = y;
    box_w = w;
    box_h = h;
}

void box_restore(uint16_t x, uint8_t y, uint16_t w, uint8_t h)
{
    box_set(x, y, w, h);
    CALL(VIEW, draw_restore);
}

void box_fill(uint16_t x, uint8_t y, uint16_t w, uint8_t h, uint8_t index)
{
    box_set(x, y, w, h);
    box_index = index;
    CALL(VIEW, draw_box);
}
