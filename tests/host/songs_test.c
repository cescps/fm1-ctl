/* SPDX-License-Identifier: MPL-2.0 */
/* The tests' songs (song_data.h): each one inflates whole (app/inflate.h) to well-formed events, every note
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
static uint8_t flash[0xDC000];           /* as NOR: a write only clears bits */
static int power = -1;                   /* writes and erases left before the power goes; -1: it stays */
static const uint8_t *plat_data(uint32_t o) { return flash + o; }
static int plat_data_erase(uint32_t o) { if (!power) return -1; if (power > 0) power--; for (uint32_t i = 0; i < 4096; i++) flash[o + i] = 0xFF; return 0; }
static int plat_data_write(uint32_t o, const void *p, uint32_t n) { if (!power) return -1; if (power > 0) power--; for (uint32_t i = 0; i < n; i++) flash[o + i] &= ((const uint8_t *)p)[i]; return 0; }
#include <string.h>
#define GM_NCH 16
#define PLAT_HOST
#include "song.c"
#include "../tests/host/song_data.h"
static int keep(uint32_t i, const char *title)
{
    int rc = store_begin(SONG[i].n, SONG[i].ms, title, SONG[i].artist);
    if (!rc) rc = store_data(0, SONG[i].z, SONG[i].n);
    return rc ? rc : store_end(st_crc(SONG[i].z, SONG[i].n));
}
static void clean(void) { for (uint32_t i = 0; i < sizeof flash; i++) flash[i] = 0xFF; store_scan(); }
static const char *all(void)             /* the titles in order, as after a restart */
{
    static char t[200];
    song_t g;
    store_scan();
    t[0] = 0;
    for (uint32_t i = 0; song_get(i, &g); i++) strcat(t, g.title);
    return t;
}
static int is(const char *what, const char *want)
{
    const char *got = all();
    int ok = !strcmp(got, want);
    printf("%s %-24s %s\n", ok ? "ok  " : "FAIL", what, got);
    return !ok;
}
/* kept songs: their order, names and drops, after restarts, a full order sector and the power cut at any write */
static int store_test(void)
{
    int fails = 0;
    static uint8_t was[sizeof flash];
    clean();
    fails += is("empty", "");
    keep(0, "A"); keep(1, "B"); keep(2, "C"); keep(3, "D");
    fails += is("kept", "ABCD");
    fails += store_order((const uint8_t[]){3, 1, 0, 2}, 4) != 0;
    fails += is("ordered", "DBAC");
    fails += store_order((const uint8_t[]){0, 0, 1, 2}, 4) != ST_E_BAD || store_order((const uint8_t[]){0, 1}, 2) != ST_E_BAD;
    fails += is("wrong orders ignored", "DBAC");
    fails += store_name(1, "b", "x") != 0;
    fails += is("named", "DbAC");
    store_drop(2);
    fails += is("dropped", "DbC");
    keep(0, "E");                        /* in A's place in the flash, but the last one */
    fails += is("kept in a hole", "DbCE");
    for (int i = 0; i < 301; i++) store_order((const uint8_t[]){3, 0, 1, 2}, 4);
    fails += is("ordered 301 times", "EDbC");
    fails += st_crc((const uint8_t *)(st_song(st_at[2]) + 1), SONG[1].n) != st_song(st_at[2])->crc;
    memcpy(was, flash, sizeof flash);
    for (int cut = 0; cut < 4; cut++) {  /* an order cut short: the old one or the new one */
        memcpy(flash, was, sizeof flash);
        store_scan();
        power = cut;
        store_order((const uint8_t[]){1, 0, 2, 3}, 4);
        power = -1;
        const char *t = all();
        if (strcmp(t, "EDbC") && strcmp(t, "DEbC")) { printf("FAIL power cut at %d: %s\n", cut, t); fails++; }
    }
    clean();
    int n = 0;
    while (keep(n % SONGS, "x") == 0) n++;
    printf("%s full after %d songs, %u free\n", n > 20 && store_free(1) < 12 ? "ok  " : "FAIL", n, store_free(0));
    return fails + (n <= 20);
}
int main(int c, char **v)
{
    int fails = 0;
    for (uint32_t i = 0; i < SONGS; i++) {
        if (c > 2 && atoi(v[2]) != (int)i) continue;
        dump = c > 2;
        ons = offs = bad = 0;
        clean();
        if (keep(i, SONG[i].title)) { printf("FAIL %s: not kept\n", SONG[i].title); fails++; continue; }
        song_play(0, 0);
        for (now = 0; song.on && now < 3600000; now++) song_tick();
        int off = (int)now - (int)SONG[i].ms, ok = song_z.state >= 2 && !song_z.bad && !bad && ons && offs == ons && abs(off) < 50;
        if (!dump) printf("%s %-24s %6u ms, %5d notes, %5d ended, %+d ms\n", ok ? "ok  " : "FAIL", SONG[i].title, now, ons, offs, off);
        fails += !ok;
        for (uint32_t k = 1; !dump && k < 4; k++) {      /* started midway: from there on, the same */
            uint32_t want, want_n;
            after = SONG[i].ms / 4 * k / SONG_TICK_MS * SONG_TICK_MS + SONG_TICK_MS;
            sum = sum_n = 0;
            song_play(0, 0);
            for (now = 0; song.on && now < 3600000; now++) song_tick();
            want = sum; want_n = sum_n;
            now = sum = sum_n = 0;
            song_play(0, after - SONG_TICK_MS);
            for (now = song.ms; song.on && now < 3600000; now++) song_tick();
            if (sum != want || sum_n != want_n || !want_n) {
                printf("FAIL %s from %u ms: %u events, not %u\n", SONG[i].title, after, sum_n, want_n);
                fails++;
            }
        }
    }
    if (c < 2) fails += store_test();
    return fails != 0;
}
