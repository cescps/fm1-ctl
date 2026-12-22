/* SPDX-License-Identifier: MPL-2.0 */
/* The songs kept from the web page (store.c) to the onboard synth's second set of
 * 16 channels, so their programs and volumes never touch what the keys and MIDI in play. song_tick runs every
 * millisecond (app_tick); the main loop starts and stops one under plat_lock. Not sent out over MIDI. */
/* a note's length, by its code (web/pack.js DUR) */
#define SONG_TICK_MS 4u
static const uint16_t SONG_DUR[256] = {
    0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15,
    16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30, 31,
    32, 33, 34, 35, 36, 37, 38, 39, 40, 41, 42, 43, 44, 45, 46, 47,
    49, 51, 53, 55, 57, 59, 61, 63, 65, 67, 69, 71, 73, 75, 77, 79,
    82, 85, 88, 91, 94, 97, 100, 103, 106, 109, 112, 116, 120, 124, 128, 132,
    136, 140, 144, 149, 154, 159, 164, 169, 174, 180, 186, 192, 198, 204, 211, 218,
    225, 232, 239, 247, 255, 263, 271, 280, 289, 298, 308, 318, 328, 338, 349, 360,
    372, 384, 396, 409, 422, 436, 450, 464, 479, 494, 510, 526, 543, 560, 578, 596,
    615, 635, 655, 676, 698, 720, 743, 767, 792, 817, 843, 870, 898, 927, 957, 988,
    1020, 1053, 1087, 1122, 1158, 1195, 1233, 1272, 1313, 1355, 1398, 1443, 1489, 1537, 1586, 1637,
    1689, 1743, 1799, 1857, 1916, 1977, 2040, 2105, 2172, 2242, 2314, 2388, 2464, 2543, 2624, 2708,
    2795, 2884, 2976, 3071, 3169, 3270, 3375, 3483, 3594, 3709, 3828, 3950, 4076, 4206, 4341, 4480,
    4623, 4771, 4924, 5082, 5245, 5413, 5586, 5765, 5949, 6139, 6335, 6538, 6747, 6963, 7186, 7416,
    7653, 7898, 8151, 8412, 8681, 8959, 9246, 9542, 9847, 10162, 10487, 10823, 11169, 11526, 11895, 12276,
    12669, 13074, 13492, 13924, 14370, 14830, 15305, 15795, 16300, 16822, 17360, 17916, 18489, 19081, 19692, 20322,
    20972, 21643, 22336, 23051, 23789, 24550, 25336, 26147, 26984, 27847, 28738, 29658, 30607, 31586, 32597, 33640,
};
#include "inflate.h"
#include "store.c"
#ifdef PLAT_HOST
static inf_t song_z;
#else
static inf_t song_z __attribute__((section(".pool")));
#endif
#define SONG_HELD 96u                    /* the notes on: more than the synth has voices */
static struct {
    volatile uint8_t on, n;              /* playing; which one */
    volatile uint32_t ms;
    uint32_t wait;                       /* ticks to the next event */
    uint32_t held_n;
    struct { uint8_t ch, note; uint16_t left; } held[SONG_HELD];
} song;

/* what comes: the song decoded a second time, ROLL_AHEAD ms before it sounds, by the main loop (roll_ahead, every
 * frame). The screen draws it (ui.c draw_roll) and the web page gets it (link.c). t, dur: SONG_TICK_MS units */
#define ROLL_AHEAD 2400u
#define ROLL_N 224u
typedef struct { uint32_t t; uint16_t dur; uint8_t ch, note, prog, sent; } roll_note_t;
#ifdef PLAT_HOST
static inf_t roll_z;
static roll_note_t roll_q[ROLL_N];
#else
static inf_t roll_z __attribute__((section(".pool")));
static roll_note_t roll_q[ROLL_N] __attribute__((section(".pool")));
#endif
static struct {
    uint32_t n, t;                       /* notes in roll_q (no order); the next event's time */
    uint8_t over, gen;                   /* read to the end; a new number every start */
    uint16_t chans;                      /* channels the song uses, not the drums' */
    uint8_t prog[GM_NCH];
} roll;

static void song_silence(void)
{
    uint32_t ch;
    song.held_n = 0;
    for (ch = 0; ch < GM_NCH; ch++) {
        gm_song_midi(0xB0u | ch, 120, 0);
        gm_song_midi(0xB0u | ch, 121, 0);
    }
}
static uint32_t song_dt(inf_t *z)
{
    uint32_t v = 0;
    int b;
    do {
        b = inf_byte(z);
        if (b < 0)
            return 0;
        v = v << 7 | ((uint32_t)b & 127u);
    } while (b & 128);
    return v;
}
static void song_stop(void)
{
    uint32_t f = plat_lock();
    if (song.on)
        song_silence();
    song.on = 0;
    song.ms = 0;
    plat_unlock(f);
}
static void roll_start(const song_t *s)
{
    uint32_t i;
    inf_open(&roll_z, s->z, s->n);
    roll.n = 0;
    roll.over = 0;
    roll.chans = 0;
    roll.gen = (roll.gen + 1u) & 127u;
    for (i = 0; i < GM_NCH; i++)
        roll.prog[i] = 0;
    roll.t = song_dt(&roll_z);
}
static void roll_ahead(void)
{
    uint32_t now = song.ms / SONG_TICK_MS, i;
    if (!song.on) {
        roll.n = 0;
        return;
    }
    for (i = 0; i < roll.n;)             /* gone by */
        if (roll_q[i].t + roll_q[i].dur < now)
            roll_q[i] = roll_q[--roll.n];
        else
            i++;
    while (!roll.over && roll.n < ROLL_N && roll.t <= now + ROLL_AHEAD / SONG_TICK_MS) {
        int st = inf_byte(&roll_z), a, d;
        if (st < 0x80 || st == 0xFF || (a = inf_byte(&roll_z)) < 0) {
            roll.over = 1;
            return;
        }
        if ((st & 0xF0) == 0xC0) {
            roll.prog[st & 15] = (uint8_t)a;
            if ((st & 15) != 9)
                roll.chans |= (uint16_t)(1u << (st & 15));
        } else {
            inf_byte(&roll_z);
            if ((st & 0xF0) == 0x90 && (d = inf_byte(&roll_z)) >= 0 && roll.t + SONG_DUR[d] >= now) {
                roll_note_t *r = &roll_q[roll.n++];  /* one over already (a start midway): not kept */
                r->t = roll.t;
                r->dur = SONG_DUR[d & 255];
                r->ch = (uint8_t)(st & 15);
                r->note = (uint8_t)a;
                r->prog = roll.prog[r->ch];
                r->sent = 0;
                if (r->ch != 9u)
                    roll.chans |= (uint16_t)(1u << r->ch);
            }
        }
        roll.t += song_dt(&roll_z);
    }
}
static int song_event(uint32_t t, uint32_t from);
static void song_play(uint32_t n, uint32_t ms)   /* from ms in */
{
    song_t s;
    uint32_t f, ch, t, from = ms / SONG_TICK_MS;
    if (!song_get(n, &s))
        return;
    if (ms >= s.ms)
        from = 0;
    song.on = 0;
    roll_start(&s);
    f = plat_lock();
    song_silence();
    for (ch = 0; ch < GM_NCH; ch++) {    /* not the last song's levels */
        gm_song_midi(0xB0u | ch, 7, 100);
        gm_song_midi(0xB0u | ch, 10, 64);
    }
    song.n = (uint8_t)n;
    gm_poly_full();
    plat_unlock(f);
    /* up to there: its programs and levels, and the notes still held. song.on is 0, so song_tick leaves song_z alone */
    inf_open(&song_z, s.z, s.n);
    for (t = song_dt(&song_z); t < from; t += song_dt(&song_z)) {
        int more;
        f = plat_lock();
        more = song_event(t, from);
        plat_unlock(f);
        if (!more)
            break;
    }
    f = plat_lock();
    song.ms = from * SONG_TICK_MS;
    song.wait = t > from ? t - from : 0u;
    song.on = 1;
    plat_unlock(f);
}
static void song_off(uint32_t i)
{
    gm_song_midi(0x80u | song.held[i].ch, song.held[i].note, 0);
    song.held[i] = song.held[--song.held_n];
}
/* the next event, at tick t, the song being at from (later than t: a note over by then does not sound). 0: the end */
static int song_event(uint32_t t, uint32_t from)
{
    int st = inf_byte(&song_z), a, b, d;
    if (st < 0x80 || st == 0xFF || (a = inf_byte(&song_z)) < 0)
        return 0;
    if ((st & 0xF0) == 0xC0) {
        gm_song_midi((uint32_t)st, (uint32_t)a, 0);
        return 1;
    }
    if ((b = inf_byte(&song_z)) < 0)
        return 0;
    if ((st & 0xF0) == 0x90) {
        if ((d = inf_byte(&song_z)) < 0)
            return 0;
        if (t < from && t + SONG_DUR[d] <= from)
            return 1;
        if (song.held_n == SONG_HELD)
            song_off(0);
        song.held[song.held_n].ch = (uint8_t)(st & 15);
        song.held[song.held_n].note = (uint8_t)a;
        song.held[song.held_n++].left = (uint16_t)(t < from ? t + SONG_DUR[d] - from + 1u : SONG_DUR[d]);
    }
    gm_song_midi((uint32_t)st, (uint32_t)a, (uint32_t)b);
    return 1;
}
static void song_tick(void)
{
    uint32_t i;
    if (!song.on)
        return;
    if (song.ms++ % SONG_TICK_MS)
        return;
    for (i = 0; i < song.held_n;)        /* the notes that end now, before the ones that start */
        if (--song.held[i].left == 0)
            song_off(i);
        else
            i++;
    while (song.wait == 0) {
        if (!song_event(0, 0)) {
            song_silence();
            song.on = 0;
            song.ms = 0;
            return;
        }
        song.wait = song_dt(&song_z);
    }
    song.wait--;
}
