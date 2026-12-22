/* SPDX-License-Identifier: MPL-2.0 */
/* The built-in songs' data (app/song_data.h): each one inflates whole (app/inflate.h) to well-formed events, every note
 * on ends, and it lasts what its table says. songs_test -d N: song N as "ms status d1 d2" (tests/host/song_render.c). */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
static int dump, ons, offs, bad;
static uint32_t now, after, sum, sum_n;   /* what sounds later than after, in any order within a ms */
static void gm_song_midi(uint32_t st, uint32_t a, uint32_t b)
{
    if (st < 0x80 || st > 0xEF || a > 127 || b > 127) bad++;
    if ((st & 0xF0) == 0x90) ons++;
    if ((st & 0xF0) == 0x80) offs++;
    if (now > after && (st & 0xF0) != 0xB0) { sum += (now * 2654435761u) ^ (st << 16 | a << 8 | b) * 40503u; sum_n++; }
    if (dump) printf("%u %u %u %u\n", now, st, a, b);
}
static void gm_poly_full(void) {}
static uint32_t plat_lock(void) { return 0; }
static void plat_unlock(uint32_t f) { (void)f; }
static const uint8_t *plat_data(uint32_t o) { (void)o; return 0; }
static int plat_data_erase(uint32_t o) { (void)o; return -1; }
static int plat_data_write(uint32_t o, const void *p, uint32_t n) { (void)o; (void)p; (void)n; return -1; }
#include <string.h>
#define GM_NCH 16
#define PLAT_HOST
#include "song.c"
int main(int c, char **v)
{
    int fails = 0;
    for (uint32_t i = 0; i < SONGS; i++) {
        if (c > 2 && atoi(v[2]) != (int)i) continue;
        dump = c > 2;
        ons = offs = bad = 0;
        song_play(i, 0);
        for (now = 0; song.on && now < 3600000; now++) song_tick();
        int off = (int)now - (int)SONG[i].ms, ok = song_z.state >= 2 && !song_z.bad && !bad && ons && offs == ons && abs(off) < 50;
        if (!dump) printf("%s %-24s %6u ms, %5d notes, %5d ended, %+d ms\n", ok ? "ok  " : "FAIL", SONG[i].title, now, ons, offs, off);
        fails += !ok;
        for (uint32_t k = 1; !dump && k < 4; k++) {      /* started midway: from there on, the same */
            uint32_t want, want_n;
            after = SONG[i].ms / 4 * k / SONG_TICK_MS * SONG_TICK_MS + SONG_TICK_MS;
            sum = sum_n = 0;
            song_play(i, 0);
            for (now = 0; song.on && now < 3600000; now++) song_tick();
            want = sum; want_n = sum_n;
            now = sum = sum_n = 0;
            song_play(i, after - SONG_TICK_MS);
            for (now = song.ms; song.on && now < 3600000; now++) song_tick();
            if (sum != want || sum_n != want_n || !want_n) {
                printf("FAIL %s from %u ms: %u events, not %u\n", SONG[i].title, after, sum_n, want_n);
                fails++;
            }
        }
    }
    return fails != 0;
}
