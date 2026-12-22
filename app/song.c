/* SPDX-License-Identifier: MPL-2.0 */
/* The built-in songs (song_data.h, made by eines/gen-songs.mjs of cescps/fm-1 from tools/songs.txt) to the onboard synth's second set of
 * 16 channels, so their programs and volumes never touch what the keys and MIDI in play. song_tick runs every
 * millisecond (app_tick); the main loop starts and stops one under plat_lock. Not sent out over MIDI. */
#include "song_data.h"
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

static void song_silence(void)
{
    uint32_t ch;
    song.held_n = 0;
    for (ch = 0; ch < GM_NCH; ch++) {
        gm_song_midi(0xB0u | ch, 120, 0);
        gm_song_midi(0xB0u | ch, 121, 0);
    }
}
static uint32_t song_dt(void)
{
    uint32_t v = 0;
    int b;
    do {
        b = inf_byte(&song_z);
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
static void song_play(uint32_t n)
{
    song_t s;
    uint32_t f, ch;
    if (!song_get(n, &s))
        return;
    f = plat_lock();
    song_silence();
    for (ch = 0; ch < GM_NCH; ch++) {    /* not the last song's levels */
        gm_song_midi(0xB0u | ch, 7, 100);
        gm_song_midi(0xB0u | ch, 10, 64);
    }
    song.n = (uint8_t)n;
    song.ms = 0;
    inf_open(&song_z, s.z, s.n);
    song.wait = song_dt();
    song.on = 1;
    gm_poly_full();
    plat_unlock(f);
}
static void song_off(uint32_t i)
{
    gm_song_midi(0x80u | song.held[i].ch, song.held[i].note, 0);
    song.held[i] = song.held[--song.held_n];
}
static int song_event(void)              /* 0: the end */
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
        if (song.held_n == SONG_HELD)
            song_off(0);
        song.held[song.held_n].ch = (uint8_t)(st & 15);
        song.held[song.held_n].note = (uint8_t)a;
        song.held[song.held_n++].left = SONG_DUR[d];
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
        if (!song_event()) {
            song_silence();
            song.on = 0;
            song.ms = 0;
            return;
        }
        song.wait = song_dt();
    }
    song.wait--;
}
