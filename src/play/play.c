/* A game: the turns, the aim, the shot and the points. docs/map.md has the rules. */
#include <stdint.h>

#include "game.h"

/* Texts of the original */
#define TEXT_SELECT     0x70BF
#define TEXT_PLACE      0x70D4
#define TEXT_POSITION   0x70F3
#define TEXT_RETRY      0x7110
#define TEXT_DELETE     0x712E
#define TEXT_POWER      0x714B
#define TEXT_ABORT      0x7151
#define TEXT_FOUL       0x7163
#define TEXT_FOUL_END   0x7173
#define TEXT_BREAK      0x7180
#define TEXT_BREAK_END  0x7193
#define TEXT_GAME_OVER  0x719B
#define TEXT_PRESS_KEY  0x71B0
#define TEXT_PASS       0x71CD
#define TEXT_COPYRIGHT  0x71E6
#define TEXT_PLAYER_1   0x7202
#define TEXT_GOES       0x720C
#define TEXT_FOULS      0x7216
#define TEXT_PLAYER_2   0x7220
#define TEXT_NO         0x722A
#define TEXT_YES        0x722E
#define TUNE_BREAK      0x7BC0
#define TUNE_FOUL       0x7BD4

/* Units of time, as docs/map.md has them */
#define PASS_UNITS      3688
#define AIM_UNITS       1682
#define PLACE_UNITS     1878
#define POWER_UNITS     4709
#define BLINK_UNITS     (16L * UNITS_50)
#define UP_TIME         16      /* fiftieths without a key before the game goes on */
#define HIT_TIME        4       /* the last of them: the cue goes forward */
#define TURN_TIME       4

#define POWER_MOST      179
#define POWER_LEAST     5

#define TOP_Y           5
#define BOTTOM_Y        243U
#define BAR_X           88
#define NAMES_Y         28


/* The names of the kinds, in the text of the panel. */
typedef struct {
    uint16_t text;
    uint8_t n;
} name_t;
static const name_t names_room[8] = {
    { 0x6E58, 5 }, { 0x6E63, 3 }, { 0x6E69, 6 }, { 0x6E74, 5 }, { 0x6E7C, 5 }, { 0x6E87, 4 }, { 0x6E8E, 4 }, { 0x6E99, 5 },
};
BANK_TABLE(name_t, names);

/* ---- the panel ---- */

static void top_clear(void) { box_restore(6, TOP_Y - 1U, 308, 9); }
static void bottom_clear(void) { box_restore(6, BOTTOM_Y - 1U, 308, 9); }

/* A text in the middle of its board. text_line has it, and text_n its length. */
static void middle(uint8_t y, uint8_t ink)
{
    uint8_t at = 0, n;

    while (text_n && text_line[at] == ' ') {
        ++at;
        --text_n;
    }
    if (at)
        for (n = 0; n != text_n; ++n)
            text_line[n] = text_line[n + at];
    text_line_put(160 - ((uint16_t)text_n << 2), y, ink);
}

static void top(uint16_t address)
{
    top_clear();
    text_n = text_take(address, 0);
    middle(TOP_Y, HUE_WHITE);
}

static void name(uint8_t k, uint8_t ink)
{
    const name_t *n = names + k;

    text(n->text, n->n, k & 1 ? 124 : 30, NAMES_Y + (k >> 1) * 14, ink);
}

/* The mark points at the ball that is on, from the middle of the board. */
static void mark(void)
{
    uint8_t n, x, h;

    box_restore(82, 24, 20, 55);
    if (ball_on > 7)
        return;
    for (n = 0; n != 6; ++n) {
        x = ball_on & 1 ? 100 - n : 82 + n;
        h = (n << 1) + 1;
        box_fill(x, NAMES_Y + 3 - n + (ball_on >> 1) * 14, 1, h, INDEX(HUE_GOLD) + (n >> 1));
    }
}

static void score_row(uint8_t y, uint16_t address, uint16_t n, uint8_t on)
{
    box_restore(195, y, 119, 17);
    if (on)
        box_fill(195, y, 119, 17, INDEX_ON);
    text(address, 9, 201, y + 5, on ? HUE_GOLD : HUE_WHITE);
    number_put(n, 311, y + 2);
}

static void scores_show(void)
{
    score_row(24, TEXT_PLAYER_1, scores[0], who == 0);
    score_row(43, TEXT_GOES, goes, 0);
    score_row(62, options & OPTION_TWO ? TEXT_PLAYER_2 : TEXT_FOULS, scores[1], who == 1);
}

/* ---- the points of the last shot ---- */

static void player_next(void)
{
    if (options & OPTION_TWO)
        who ^= 1;
}

static void count(void)
{
    uint8_t at;

    if (foul) {
        scores[who ^ 1] += foul;
        bottom_clear();
        at = text_take(TEXT_FOUL, 0);
        text_line[at++] = '0' + foul;
        text_n = text_take(TEXT_FOUL_END, at);
        middle(BOTTOM_Y, HUE_WHITE);
        tune(TUNE_FOUL);
        this_break = 0;
        player_next();
    } else if (points) {
        scores[who] += points;
        this_break += points;
        bottom_clear();
        at = text_take(TEXT_BREAK, 0);
        if (this_break > 9)
            text_line[at++] = '0' + this_break / 10;        /* a colon from 100 on, as the original has it */
        text_line[at++] = '0' + this_break % 10;
        text_n = text_take(TEXT_BREAK_END, at);
        middle(BOTTOM_Y, HUE_GOLD);
        tune(TUNE_BREAK);
    } else {
        this_break = 0;
        player_next();
    }
    wait(TURN_TIME);
    scores_show();
}

/* ---- the cross ---- */

static uint8_t under;           /* the kind of the ball below the cross, or GONE */
static uint8_t bright;
static int32_t blink;

static void under_set(uint8_t k)
{
    if (k == under)
        return;
    if (under != GONE)
        name(under, HUE_WHITE);
    under = k;
    bright = 0;
    blink = 0;
}

static void under_find(void)
{
    uint8_t n = ASK(RULES, aim_ball);

    under_set(n == GONE ? GONE : kind[n]);
}

/* The name of the ball below the cross flashes. */
static void under_blink(uint16_t t)
{
    if (under == GONE)
        return;
    blink -= t;
    if (blink < 0) {
        blink = BLINK_UNITS;
        bright ^= 1;
        name(under, bright ? HUE_GOLD : HUE_GREY);
    }
}

static void cross_at(uint8_t x, uint8_t y)
{
    aim_x = x;
    aim_y = y;
    show_cross = 1;
    under_find();
}

static void cross_off(void)
{
    show_cross = 0;
    under_set(GONE);
}

static uint8_t place_ok(void) { return ASK(RULES, aim_inside); }

static uint8_t aim_ok(void) { return aim_x >= 8 && aim_x < 234 && aim_y >= 3 && aim_y < 94; }

/* Moves the cross for the time t. A step that ends where `ok` says no does not happen. */
static uint16_t cross_time;

/* The mouse takes the cross along: two counts are one unit of the table. Where one way is
 * closed, the cross goes along the edge. */
static int16_t mouse_x, mouse_y;

static void one_way(uint8_t *at, int16_t *left, uint8_t (*ok)(void))
{
    int8_t d = *left < 0 ? -1 : 1;

    while (*left > 1 || *left < -1) {
        *left -= d << 1;
        *at += d;
        if (!ok()) {
            *at -= d;
            *left = 0;
        }
    }
}

static void cross_mouse(uint8_t (*ok)(void))
{
    if (!mouse_dx && !mouse_dy)
        return;
    mouse_x += mouse_dx;
    mouse_y += mouse_dy;
    one_way(&aim_x, &mouse_x, ok);
    one_way(&aim_y, &mouse_y, ok);
    under_find();
}

static void cross_move(uint8_t k, uint16_t t, uint16_t units, uint8_t (*ok)(void))
{
    uint8_t x, y;

    cross_mouse(ok);
    if (!(k & (KEY_LEFT | KEY_RIGHT | KEY_UP | KEY_DOWN))) {
        cross_time = 0;
        return;
    }
    for (cross_time += t; cross_time >= units; cross_time -= units) {
        x = aim_x;
        y = aim_y;
        if (k & KEY_LEFT)
            --aim_x;
        if (k & KEY_RIGHT)
            ++aim_x;
        if (k & KEY_UP)
            ++aim_y;
        if (k & KEY_DOWN)
            --aim_y;
        if (!ok()) {
            aim_x = x;
            aim_y = y;
        }
    }
    under_find();
}

static void white_place(void)
{
    uint16_t t;
    uint8_t k;

    top(TEXT_PLACE);
    for (;;) {
        cross_at(52, 50);
        keys_up(1);
        doing = DOING_PLACE;
        do {
            t = tick();
            k = controls_read();
            cross_move(k, t, PLACE_UNITS, place_ok);
            under_blink(t);
        } while (!(k & KEY_FIRE));
        doing = DOING_NOTHING;
        cross_off();
        if (ASK(RULES, aim_free))
            break;
        top(TEXT_RETRY);
        keys_up(UP_TIME);
    }
    balls->x = aim_x;
    balls->y = aim_y;
    balls->x_part = balls->y_part = 0;
    balls->state = 0;
    keys_up(UP_TIME);
}

/* A push of the mouse, of n counts or more, as a direction. */
static uint8_t mouse_push(int16_t n)
{
    uint8_t k = 0;

    if (mouse_x <= -n)
        k = KEY_LEFT;
    if (mouse_x >= n)
        k = KEY_RIGHT;
    if (mouse_y >= n)
        k |= KEY_UP;
    if (mouse_y <= -n)
        k |= KEY_DOWN;
    if (k)
        mouse_x = mouse_y = 0;
    return k;
}

/* ---- questions ---- */

static void colour_select(void)
{
    uint8_t k, to;

    top(TEXT_SELECT);
    ball_on = KIND_YELLOW;
    for (;;) {
        mark();
        keys_up(1);
        mouse_x = mouse_y = 0;
        doing = DOING_SELECT;
        do {
            tick();
            mouse_x += mouse_dx;
            mouse_y += mouse_dy;
            k = controls_read() | mouse_push(20);
        } while (!k);
        doing = DOING_NOTHING;
        if (k & KEY_FIRE)
            break;
        to = ball_on;
        if (k & KEY_LEFT)
            to &= ~1;
        if (k & KEY_RIGHT)
            to |= 1;
        if (k & KEY_UP)
            to -= 2;
        if (k & KEY_DOWN)
            to += 2;
        if (to >= KIND_YELLOW && to < 8)
            ball_on = to;
    }
    keys_up(UP_TIME);
}

static uint8_t yes(uint16_t address)
{
    uint8_t y;

    top(address);
    doing = DOING_ASK;
    do {
        tick();
        y = key_down('Y');
    } while (!y && !key_down('N'));
    doing = DOING_NOTHING;
    text(y ? TEXT_YES : TEXT_NO, 4, 260, TOP_Y, HUE_GOLD);
    return y;
}

/* Balls go away, one by one, for practice. */
static void balls_delete(void)
{
    uint8_t n, k, t;

    cross_off();
    top(TEXT_DELETE);
    any_colour = 0;
    for (n = 1; n != BALLS; ++n) {
        if (balls[n].state == GONE)
            continue;
        keys_up(UP_TIME);
        t = 0;
        doing = DOING_DELETE;
        do {
            tick();
            balls[n].state = ++t & 8 ? GONE : 0;            /* it flashes */
            k = controls_read();
        } while (!k && !any_key());
        balls[n].state = k & KEY_FIRE ? GONE : 0;
        doing = DOING_NOTHING;
    }
    keys_up(UP_TIME);
}

/* ---- the shot ---- */

static void bar_show(uint8_t from)
{
    for (; from < power; ++from)
        box_fill(BAR_X + from, TOP_Y, 1, 7, INDEX(HUE_POWER) + (uint8_t)((uint16_t)from * 3 >> 6));
}

/* Fire is down. The power grows while anything is, and a direction gives spin. */
static void power_take(void)
{
    uint16_t t = POWER_UNITS;
    uint8_t k, from;

    top_clear();
    text(TEXT_POWER, 5, 32, TOP_Y, HUE_WHITE);
    spin_x = spin_y = 0;
    power = 0;
    cue_back = 8;
    CALL(VIEW, cue_make);
    show_cue = 1;
    doing = DOING_POWER;
    for (;;) {
        k = controls_read();
        if (!k && !any_key())
            break;
        mouse_x = mouse_dx;
        mouse_y = mouse_dy;
        k |= mouse_push(4);
        for (from = power; t >= POWER_UNITS && power < POWER_MOST; t -= POWER_UNITS) {
            if (!(power & 1)) {
                if (k & KEY_LEFT)
                    --spin_x;
                if (k & KEY_RIGHT)
                    ++spin_x;
                if (k & KEY_UP)
                    ++spin_y;
                if (k & KEY_DOWN)
                    --spin_y;
            }
            ++power;
        }
        bar_show(from);
        cue_back = 8 + (power >> 2);
        if (power == POWER_MOST)
            break;
        t += tick();
    }
    power += POWER_LEAST;
    mouse_x = mouse_y = 0;
}

/* The cue goes forward and stops where the ball was. */
static void cue_hit(void)
{
    uint8_t n, back = cue_back - 4;

    keys_up(UP_TIME - HIT_TIME);
    for (n = HIT_TIME; n; --n) {
        cue_back = 4 + (uint8_t)((uint16_t)back * (n - 1) / HIT_TIME);
        wait(1);
    }
    show_cue = 0;
    sound_strike();
}

static void places_keep(void)
{
    const ball_t *b;
    was_t *w = was;

    for (b = balls; b != balls + BALLS; ++b, ++w) {
        w->x = (uint16_t)b->x << 8 | b->x_part;
        w->y = (uint16_t)b->y << 8 | b->y_part;
    }
}

/* The picture is between the last two passes, so the balls move at each frame. */
static void shot(void)
{
    uint8_t moves = 1;
    uint16_t t = PASS_UNITS;

    doing = DOING_SHOT;
    CALL(RULES, shot_start);
    ++goes;
    bottom_clear();
    CALL(RULES, shot_speed);
    for (;;) {
        while (t >= PASS_UNITS && moves) {
            t -= PASS_UNITS;
            places_keep();
            dropped = GONE;
            moves = ASK(RULES, balls_pass);
            if (dropped != GONE)
                CALL_U8(VIEW, view_drop, dropped);
        }
        if (heard)
            sound_heard();
        if (!moves)
            break;
        part = (uint8_t)(((uint32_t)t << 8) / PASS_UNITS);
        t += tick();
    }
    CALL(RULES, shot_end);
    doing = DOING_NOTHING;
}

/* ---- the game ---- */

#define ASK_COLOUR      1       /* what comes next in a turn */
#define SHOOT           2
#define END             3

/* A player who comes after a foul can pass: the other one goes again, or any colour is on. */
static uint8_t pass(void)
{
    cross_off();
    if (!(options & OPTION_TWO) || !foul)
        return ASK_COLOUR;
    foul = points = 0;
    if (yes(TEXT_PASS)) {
        player_next();
        wait(TURN_TIME);
        scores_show();
    } else
        ball_on = any_colour = 1;
    keys_up(UP_TIME);
    return ASK_COLOUR;
}

static uint8_t aim(void)
{
    uint16_t t;
    uint8_t k;

    top(TEXT_POSITION);
    for (;;) {
        doing = DOING_AIM;
        t = tick();
        k = controls_read();
        doing = DOING_NOTHING;
        if (k & KEY_FIRE) {
            cross_off();
            return SHOOT;
        }
        if (key_down('1')) {
            balls_delete();
            if (!ASK(RULES, turn_ball_on))
                return END;
            mark();
            show_cross = 1;
            top(TEXT_POSITION);
            continue;
        }
        if (key_down('2')) {
            if (yes(TEXT_ABORT))
                return END;
            keys_up(UP_TIME);
            top(TEXT_POSITION);
            continue;
        }
        if (key_down('3'))
            return pass();
        cross_move(k, t, AIM_UNITS, aim_ok);
        under_blink(t);
    }
}

static uint8_t turn(void)
{
    uint8_t next = ASK_COLOUR;

    if (!ASK(RULES, turn_ball_on))
        return END;
    count();
    mark();
    if (balls->state == GONE)
        white_place();
    keys_up(UP_TIME);
    while (next == ASK_COLOUR) {
        if (any_colour && ball_on == KIND_RED)
            colour_select();
        mark();
        cross_at(124, 49);
        next = aim();
    }
    return next;
}

void *play(void)
{
    uint8_t n;

    CALL(RULES, balls_new);
    if (!(options & OPTION_FIFTEEN))
        for (n = BALLS - 5; n != BALLS; ++n)
            balls[n].state = GONE;
    scores[0] = scores[1] = this_break = 0;
    goes = 0;
    who = options & OPTION_TWO ? 1 : 0;             /* the first turn changes it */
    under = GONE;
    scene_draw(SCENE_TABLE);
    for (n = 0; n != 8; ++n)
        name(n, HUE_WHITE);
    text_n = text_take(TEXT_COPYRIGHT, 0);
    middle(BOTTOM_Y, HUE_WHITE);
    show_balls = 1;
    while (turn() == SHOOT) {
        power_take();
        cue_hit();
        shot();
    }
    cross_off();
    count();                        /* once more, as in the original */
    top(TEXT_GAME_OVER);
    bottom_clear();
    text_n = text_take(TEXT_PRESS_KEY, 0);
    middle(BOTTOM_Y, HUE_WHITE);
    keys_up(UP_TIME);
    doing = DOING_OVER;
    key_wait();
    doing = DOING_NOTHING;
    keys_up(UP_TIME);
    return 0;
}
