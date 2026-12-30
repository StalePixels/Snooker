/* What the parts of the program share: the pages, main memory, and the calls into the
 * banks. The rules are in rules/rules.h. docs/map.md has the original. */
#ifndef GAME_H
#define GAME_H

#include <stdint.h>
#include <arch/zxn.h>

#include "mem/mem.h"
#include "spooge.h"
#include "bank.h"
#include "scenes.h"
#include "rules/rules.h"

/* --- pages above 11 ---------------------------------------------------------
 *
 * 18 to 27     Layer 2, 320 x 256
 * 28, 29       SPO/OGE: where the files are on the card
 * 32, 33       bank rules (16)
 * 34, 35       bank view (17)
 * 36, 37       bank front (18)
 * 40 to 42     SPO/OGE: pages boot and disk, and the index of the pictures
 * 44, 45       bank splash (22). Free when splash_show has returned
 * 48           the original's block, from its address 0x6800
 * 50 to 59     the scene with nothing on it
 * 60           the pictures of the cue
 * 64 to 87     data/scenes.bin
 */
#define BANK_RULES    16
#define BANK_VIEW     17
#define BANK_FRONT    18
#define BANK_SPLASH   22
#define PAGE_L2       18
#define PAGE_GAME     48
#define PAGE_CLEAN    50
#define PAGE_CUE      60
#define PAGE_SCENES   64

#define VIEW          SP_BANK16(BANK_VIEW)
#define RULES         SP_BANK16(BANK_RULES)
#define FRONT         SP_BANK16(BANK_FRONT)

/* Calls from anywhere. A function in a bank takes nothing or one byte, and returns a
 * byte or nothing. */
#define CALL(bank, f) sp_far16(f, bank)
#define ASK(bank, f)  ((uint8_t)(uint16_t)sp_far16(f, bank))
#define CALL_U8(bank, f, v) sp_far16_u8(f, v, bank)

/* MMU2 and MMU3 are windows. A function that uses one maps it first, and nothing
 * expects to find it as it was. Before a read of the card, MMU3 has page 11. */
#define WIN_A         0x4000        /* MMU2 */
#define WIN_B         0x6000        /* MMU3 */

/* --- main memory: sys.c ----------------------------------------------------
 *
 * Time counts in units of 16 T-states of the original. A frame has UNITS_50 of them, or
 * UNITS_60 at 60 Hz, so everything has the original's speed at both. */
#define UNITS_50      4368
#define UNITS_60      3646
#define FIFTIETHS(n)  ((uint32_t)(n) * UNITS_50)

void sys_start(void);
uint16_t tick(void);                /* shows the sprites, waits for the next frame, and returns the units since the last call */
void wait(uint8_t fiftieths);
extern volatile uint8_t frames;
extern uint16_t frames_late;        /* frames that came before the work was ready */

uint8_t orig8(uint16_t address);

/* What the next interrupt sends: sprites of 5 bytes. */
#define SPRITES       72
extern uint8_t sprite_bytes[SPRITES * 5];
extern uint8_t scenes_bad;          /* the scenes could not be read */
void scenes_load(void);             /* from the NEX to PAGE_SCENES, once */
void scene_draw(uint8_t scene);     /* SCENE_*, with no sprites */
extern uint8_t scene_now;           /* the one on the screen */

/* A text of the original, or of text_line. It ends after text_n letters, or at a byte
 * below the space. */
extern uint16_t text_x;
extern uint8_t text_y, text_ink, text_n;
extern char text_line[41];
void text(uint16_t address, uint8_t n, uint16_t x, uint8_t y, uint8_t ink);
void text_line_put(uint16_t x, uint8_t y, uint8_t ink);
uint8_t text_take(uint16_t address, uint8_t at);    /* to text_line + at. Returns its end */
void number_put(uint16_t n, uint16_t x, uint8_t y); /* large figures. x is the right end */

#define HUE_WHITE     0
#define HUE_GOLD      1
#define HUE_GREY      2
#define HUE_POWER     3
#define HUE_SHADOW    0x80          /* added: for a text on cloth */
#define INDEX(ink)    ((ink) << 3)
#define INDEX_SLATE   33
#define INDEX_ON      37            /* behind what is chosen */

extern uint16_t box_x, box_w;
extern uint8_t box_y, box_h, box_index;
void box_fill(uint16_t x, uint8_t y, uint16_t w, uint8_t h, uint8_t index);
void box_restore(uint16_t x, uint8_t y, uint16_t w, uint8_t h);

/* --- main memory: keys.c ---------------------------------------------------*/

#define KEY_LEFT      1
#define KEY_RIGHT     2
#define KEY_UP        4
#define KEY_DOWN      8
#define KEY_FIRE      16
extern uint8_t options;             /* the original's byte, with these bits */
#define OPTION_KEMPSTON 1
#define OPTION_TWO      2
#define OPTION_FIFTEEN  4
void keys_start(void);
uint8_t controls_read(void);        /* KEY_* */
uint8_t any_key(void);              /* or the joystick, or a button of the mouse */
uint8_t key_down(char c);
void keys_up(uint8_t fiftieths);    /* waits until nothing was down for so long */
void key_wait(void);                /* waits until something is down */

extern int16_t mouse_dx, mouse_dy;  /* its way since the last tick. Up is more */
void mouse_read(void);              /* tick calls it */
uint8_t mouse_click(void);          /* its left button is down */

/* --- main memory: sound.c --------------------------------------------------*/

void sound_start(void);
void sound_frame(void);             /* from the interrupt */
void sound_heard(void);             /* what the last pass did: heard, heard_speed */
void sound_strike(void);
void tune(uint16_t address);        /* waits until it ends, as the original does */

/* --- bank view: draw.c, the picture on Layer 2 ------------------------------*/

void *draw_start(void);             /* once */
void *draw_scene(uint8_t scene);
void *draw_text(void);              /* text_* */
void *draw_figures(void);           /* text_line, text_n, text_x, text_y */
void *draw_restore(void);           /* the box box_*, as in the scene */
void *draw_box(void);               /* the box box_*, in box_index */

/* --- bank view: view.c, the sprites; cue.c, the cue ------------------------*/

extern uint8_t show_balls, show_cross, show_cue;
typedef struct {
    uint16_t x, y;
} was_t;
extern was_t was[BALLS];            /* the places before the last pass */
extern uint8_t part;                /* of 256: how far a ball is from there to its place */
extern uint8_t cue_back;            /* pixels between the cue and the ball */
void *view_start(void);             /* once */
void *view_sprites(void);           /* fills sprite_bytes. tick calls it */
void *view_drop(uint8_t n);         /* ball n falls into the pocket next to it */
void *view_clear(void);             /* no ball falls */
void *cue_make(void);               /* its pictures, for a shot from the white ball to aim_x, aim_y */

/* --- bank front: menu.c ----------------------------------------------------*/

void *front_menu(void);             /* returns when a game starts */

/* --- bank front: play.c. Main memory: play/state.c -------------------------*/

void *play(void);                   /* a game */
extern uint8_t who;                 /* 0 or 1 */
extern uint8_t scores[2];           /* in a game of one, the second has the fouls */
extern uint8_t this_break;
extern uint16_t goes;

/* What the game waits for. The tests read it. */
extern uint8_t doing;
enum { DOING_NOTHING, DOING_PLACE, DOING_SELECT, DOING_AIM, DOING_POWER, DOING_SHOT, DOING_ASK, DOING_OVER, DOING_DELETE };

#endif
