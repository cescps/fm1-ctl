/* SPDX-License-Identifier: MPL-2.0 */
/* The web page's link (fm.f.cat) over USB and Bluetooth: MASTER's position as it turns, and the songs kept in the FM-1: to list, play and edit.
 * SysEx, F0 7D 46 4D cmd args.. F7 ("FM"):
 *   page -> FM-1   1 HELLO         listen (again every ~2 s: a page not heard for 5 s is gone)
 *                  2 SONG n        its title and length
 *                  3 PLAY n [ms (28)]   play it, from the start or from there (LK_VER 3)
 *                  4 STOP
 *                  6 KEEP n (21 bits), ms (28), title, 0, artist   a song to keep in the flash, n bytes (song.c's data)
 *                  7 DATA seq (14), bytes   its next bytes, 448 at most (all but the last frame), each 7 as 8: their high
 *                          bits first (bit k: byte k), then the seven
 *                  8 DONE crc (35)   the CRC-32 of it all
 *                  9 DROP n [k]    a song, gone
 *                  11 NAME n k title 0 artist   another name for it
 *                  12 ORDER k n0 n1 ..   the songs in another order: the n0-th first, ...
 *                          k: a number that is another one for each edit. The same again (its answer was lost) is only
 *                          answered. LK_VER 4
 *   FM-1 -> page   1 HELLO ver, songs, 0 (built-in ones, before LK_VER 4), free 4 KB sectors, the longest
 *                          run of them, version text
 *                  2 SONG n, length in s (14 bits, high first), title, 0, artist, 0, its KB (14)
 *                  5 STATE volume (0..100), MASTER's controller (0: it is the volume), song, playing, how far in
 *                          tenths of a second (14 bits, high first)
 *                  10 ROLL start, then per note about to sound (2.4 s before): when (21 bits) and how long (14), in 4 ms
 *                          units, channel, note, program. start: a number per start, also in STATE
 *                  6, 7, 8, 9, 11, 12 the answers: 0 done, else why not (LK_E_*); 7 with its seq, 8 with the song's number
 * Numbers over 7 bits: seven a byte, high first. Text is UTF-8, a byte b over 127 as 1, b & 127. STATE goes out when something in it changes (a song's place twice
 * a second). Nothing is sent while no page listens. */
enum { LK_HELLO = 1, LK_SONG = 2, LK_PLAY = 3, LK_STOP = 4, LK_STATE = 5, LK_KEEP = 6, LK_DATA = 7, LK_DONE = 8, LK_DROP = 9, LK_ROLL = 10, LK_NAME = 11, LK_ORDER = 12 };
#define LK_VER 4u
#define LK_GONE_MS 5000u
static struct { uint8_t on; uint32_t heard, sent_t, sig; } lk;

static uint32_t lk_text(uint8_t *f, uint32_t n, uint32_t max, const char *s)
{
    for (; *s && n + 2u <= max; s++) {
        if ((uint8_t)*s & 0x80u)
            f[n++] = 1;
        f[n++] = (uint8_t)*s & 0x7Fu;
    }
    return n;
}
static uint32_t lk_head(uint8_t *f, uint32_t cmd)
{
    f[0] = 0xF0;
    f[1] = 0x7D;
    f[2] = 0x46;
    f[3] = 0x4D;
    f[4] = (uint8_t)cmd;
    return 5;
}
static void lk_send(uint8_t *f, uint32_t n)
{
    f[n++] = 0xF7;
    if (!app_sysex_route(1, f, n))       /* (blesx.c: SX_LINK) */
        return;
    if (plat_sysex_room() >= n)          /* never waits: a STATE lost is followed by another, a SONG is asked again */
        plat_sysex_send(f, n);
}
static void lk_song(uint32_t i)
{
    uint8_t f[200];
    uint32_t n = lk_head(f, LK_SONG), s;
    song_t g;
    if (!song_get(i, &g))
        return;
    s = g.ms / 1000u;
    f[n++] = (uint8_t)i;
    f[n++] = (uint8_t)(s >> 7 & 0x7Fu);
    f[n++] = (uint8_t)(s & 0x7Fu);
    n = lk_text(f, n, 110, g.title);
    f[n++] = 0;
    n = lk_text(f, n, 190, g.artist);
    {                                    /* the KB it takes */
        uint32_t kb = st_secs(g.n) * ST_SEC / 1024u;
        f[n++] = 0;
        f[n++] = (uint8_t)(kb >> 7 & 0x7Fu);
        f[n++] = (uint8_t)(kb & 0x7Fu);
    }
    lk_send(f, n);
}
static void link_tick(void)              /* every frame */
{
    uint8_t f[16];
    uint32_t now = plat_ms(), n, at = song.on ? song.ms / 100u : 0u, sig;
    if (!lk.on)
        return;
    if (now - lk.heard > LK_GONE_MS) {
        lk.on = 0;
        return;
    }
    sig = 1u | (uint32_t)vol_pct() << 1 | (uint32_t)song.on << 8 | (uint32_t)song_sel() << 9 | (uint32_t)proj.master_cc << 16 |
          (at / 5u & 0xFFu) << 24;
    if (sig == lk.sig || now - lk.sent_t < 30u)
        return;
    lk.sig = sig;
    lk.sent_t = now;
    n = lk_head(f, LK_STATE);
    f[n++] = (uint8_t)vol_pct();
    f[n++] = proj.master_cc;
    f[n++] = (uint8_t)song_sel();
    f[n++] = song.on;
    f[n++] = (uint8_t)(at >> 7 & 0x7Fu);
    f[n++] = (uint8_t)(at & 0x7Fu);
    f[n++] = roll.gen;
    f[n++] = (uint8_t)(song.on ? song.ms % 100u : 0u);
    lk_send(f, n);
}
static void lk_roll(void)                /* the notes read ahead, to the page: 14 a frame */
{
    uint8_t f[136];
    uint32_t n = lk_head(f, LK_ROLL), i, k = 0;
    if (!lk.on || !song.on)
        return;
    f[n++] = roll.gen;
    for (i = 0; i < roll.n && k < 14u; i++) {
        roll_note_t *r = &roll_q[i];
        if (r->sent)
            continue;
        r->sent = 1;
        k++;
        f[n++] = (uint8_t)(r->t >> 14 & 0x7Fu);
        f[n++] = (uint8_t)(r->t >> 7 & 0x7Fu);
        f[n++] = (uint8_t)(r->t & 0x7Fu);
        f[n++] = (uint8_t)(r->dur >> 7 & 0x7Fu);
        f[n++] = (uint8_t)(r->dur & 0x7Fu);
        f[n++] = r->ch;
        f[n++] = r->note;
        f[n++] = r->prog;
    }
    if (k)
        lk_send(f, n);
}
static uint32_t lk_num(const uint8_t *p, uint32_t k)
{
    uint32_t v = 0;
    while (k--)
        v = v << 7 | *p++;
    return v;
}
/* text of a frame, to its 0 or the end, into d (max bytes with the 0); where it ended */
static const uint8_t *lk_word(const uint8_t *p, const uint8_t *end, char *d, uint32_t max)
{
    uint32_t k = 0;
    while (p < end && *p) {
        uint8_t b = *p++;
        if (b == 1 && p < end)
            b = *p++ | 0x80u;
        if (k + 1u < max)
            d[k++] = (char)b;
    }
    while (k && k + 1u >= max && ((uint8_t)d[k - 1] & 0x80u))   /* cut: not inside a letter */
        k--;
    d[k] = 0;
    return p < end ? p + 1 : p;
}
static void lk_answer(uint32_t cmd, uint32_t rc, uint32_t v)
{
    uint8_t f[12];
    uint32_t n = lk_head(f, cmd);
    f[n++] = (uint8_t)rc;
    f[n++] = (uint8_t)(v >> 7 & 0x7Fu);
    f[n++] = (uint8_t)(v & 0x7Fu);
    lk_send(f, n);
}
static void lk_keep(const uint8_t *p, uint32_t n)   /* KEEP, DATA, DONE, DROP, NAME, ORDER: the flash is written, so nothing plays */
{
    static uint8_t b[448], edit_k, edit_rc;
    uint32_t i, k = 0, seq;
    int rc;
    if (song.on)
        song_stop();
    ui.song_t = 0;
    switch (p[3]) {
    case LK_KEEP: {
        char title[ST_TITLE], artist[ST_ARTIST];
        if (n < 11u)
            break;
        lk_word(lk_word(p + 11, p + n, title, sizeof title), p + n, artist, sizeof artist);
        lk_answer(LK_KEEP, (uint32_t)store_begin(lk_num(p + 4, 3), lk_num(p + 7, 4), title, artist), 0);
        break;
    }
    case LK_DATA:
        if (n < 6u)
            break;
        seq = lk_num(p + 4, 2);
        for (i = 6; i < n; i += 8) {
            uint32_t hi = p[i], j;
            for (j = 0; j < 7u && i + 1u + j < n && k < sizeof b; j++)
                b[k++] = (uint8_t)(p[i + 1u + j] | (hi >> j & 1u) << 7);
        }
        lk_answer(LK_DATA, (uint32_t)store_data(seq, b, k), seq);
        break;
    case LK_DONE:
        if (n < 9u)
            break;
        rc = store_end(lk_num(p + 4, 5));
        i = rc ? 0 : st_last;
        if (!rc) {
            proj.song = (uint8_t)i;
            say("CANÇÓ", "DESADA");
        }
        lk_answer(LK_DONE, (uint32_t)rc, i);
        break;
    default:
        if (n < 5u)
            break;
        /* DROP n k, NAME n k .., ORDER k ..: once for each k */
        k = p[3] == LK_ORDER ? p[4] : n > 5u ? p[5] : 0u;
        if (!k || k != edit_k) {
            if (p[3] == LK_DROP) {
                rc = song_drop(p[4]);
            } else if (p[3] == LK_ORDER) {
                rc = song_order(p + 5, n - 5u);
            } else {
                char title[ST_TITLE], artist[ST_ARTIST];
                if (n < 7u)
                    break;
                lk_word(lk_word(p + 6, p + n, title, sizeof title), p + n, artist, sizeof artist);
                rc = store_name(p[4], title, artist);
            }
            edit_k = (uint8_t)k;
            edit_rc = (uint8_t)rc;
        }
        lk_answer(p[3], edit_rc, p[4]);
        break;
    }
    lk.sig = 0;
}
int app_sysex(const uint8_t *p, uint32_t n)
{
    if (n < 4u || p[0] != 0x7D || p[1] != 0x46 || p[2] != 0x4D)
        return 0;
    switch (p[3]) {
    case LK_HELLO: {
        uint8_t f[40];
        uint32_t k = lk_head(f, LK_HELLO);
        if (!lk.on)
            lk.sig = 0;                  /* a new page: the state first */
        lk.on = 1;
        lk.heard = plat_ms();
        f[k++] = LK_VER;
        f[k++] = (uint8_t)song_count();
        f[k++] = 0;
        f[k++] = (uint8_t)store_free(0);
        f[k++] = (uint8_t)store_free(1);
        k = lk_text(f, k, 38, APP_VERSION);
        lk_send(f, k);
        break;
    }
    case LK_SONG:
        if (n > 4u)
            lk_song(p[4]);
        break;
    case LK_PLAY:
        if (n > 4u && p[4] < song_count())
            song_start(p[4], n >= 9u ? lk_num(p + 5, 4) : 0u);
        lk.sig = 0;                      /* where it is now, at once */
        break;
    case LK_STOP:
        song_stop();
        break;
    case LK_KEEP: case LK_DATA: case LK_DONE: case LK_DROP: case LK_NAME: case LK_ORDER: lk_keep(p, n); break;
    default: break;
    }
    return 1;
}
