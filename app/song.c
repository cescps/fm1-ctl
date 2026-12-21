/* SPDX-License-Identifier: MPL-2.0 */
/* The built-in song: its events (song_data.h) to the onboard synth's second set of 16 channels, so its programs and
 * volumes never touch what the keys and MIDI in play. song_tick runs every millisecond (app_tick); the main loop starts
 * and stops it under plat_lock. Not sent out over MIDI. */
typedef struct { uint16_t dt; uint8_t st, a, b; } song_ev_t;
#include "song_data.h"
static struct { volatile uint8_t on; uint32_t i, wait; volatile uint32_t ms; } song;

static void song_silence(void)
{
    uint32_t ch;
    for (ch = 0; ch < GM_NCH; ch++) {
        gm_song_midi(0xB0u | ch, 120, 0);
        gm_song_midi(0xB0u | ch, 121, 0);
    }
}
static void song_set(int on)
{
    uint32_t f = plat_lock();
    song_silence();
    song.i = song.ms = 0;
    song.wait = SONG[0].dt;
    song.on = (uint8_t)on;
    if (on)
        gm_poly_full();
    plat_unlock(f);
}
static void song_tick(void)
{
    if (!song.on)
        return;
    while (song.i < SONG_N && song.wait == 0) {
        const song_ev_t *e = &SONG[song.i++];
        gm_song_midi(e->st, e->a, e->b);
        if (song.i < SONG_N)
            song.wait = SONG[song.i].dt;
    }
    if (song.i >= SONG_N) {
        song.on = 0;
        return;
    }
    song.wait--;
    song.ms++;
}
