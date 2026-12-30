/* The splash, the start-up, the loading screen, then the options and a game, again and again. */
#include <stdint.h>
#include <arch/zxn.h>
#include <intrinsic.h>

#include "splash/splash.h"
#include "game.h"

#define BLOCK_AT      225           /* the code in the player's file */
#define BLOCK_SIZE    6144
#define LOADING_TIME  250           /* fiftieths. A key ends it */

static orig_read_t block = { 0, BLOCK_AT, BLOCK_SIZE, PAGE_GAME, 0 };

uint8_t program_runs;               /* for the tests: 0xA5 when the memory is set up */

int main(void)
{
    uint32_t left = FIFTIETHS(LOADING_TIME);
    uint16_t t;

    intrinsic_di();
    sp_far16(splash_show, SP_BANK16(BANK_SPLASH));
    ZXN_NEXTREG(REG_TURBO_MODE, 0x03);      /* 28 MHz */
    sp_far8(boot_run, SPO_PAGE_BOOT);
    sp_far8_ptr(orig_read, &block, SPO_PAGE_DISK);
    scenes_load();
    CALL(VIEW, draw_start);
    CALL(VIEW, view_start);
    CALL(RULES, rules_start);
    keys_start();
    sound_start();
    CALL_U8(VIEW, draw_scene, SCENE_LOADING);
    sys_start();
    program_runs = 0xA5;
    do {
        t = tick();
        left = left > t ? left - t : 0;
    } while (left && !any_key());
    for (;;) {
        CALL(FRONT, front_menu);
        CALL(FRONT, play);
    }
}
