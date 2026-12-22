/* SPDX-License-Identifier: MPL-2.0 */
/* The songs kept from the web page, in the flash's data area below the panel calibration, a song in whole sectors, one
 * after the other: a header (written last, so a song cut short is not there), then its data as SONG's. Dropping one clears its
 * magic; its sectors are free again. Numbered after the built-in songs, in the flash's order. All main loop: nothing plays while the flash
 * is written. song_get() also gives the built-in ones. */
typedef struct { const char *title, *artist; uint32_t ms; const uint8_t *z; uint32_t n; } song_t;
#define ST_LO 0x97000u
#define ST_HI 0xDC000u
#define ST_SEC 4096u
#define ST_SECS ((ST_HI - ST_LO) / ST_SEC)
#define ST_MAX 64u                       /* songs kept */
#define ST_MARK 0x31534D46u              /* "FMS1" */
#define ST_TITLE 64u
#define ST_ARTIST 48u
typedef struct { uint32_t mark, n, ms, crc; char title[ST_TITLE], artist[ST_ARTIST]; } st_head_t;
enum { ST_OK, ST_E_FULL, ST_E_ORDER, ST_E_FLASH, ST_E_CHECK, ST_E_BAD };
static uint8_t st_at[ST_MAX];            /* each kept song's first sector */
static uint32_t st_n, st_gen, st_last;
static uint8_t st_map[ST_SECS];          /* 1: a song's */
static struct { st_head_t h; uint32_t sec, at, erased, seq; uint8_t on; } st_new;

static uint32_t st_secs(uint32_t n) { return (n + (uint32_t)sizeof(st_head_t) + ST_SEC - 1u) / ST_SEC; }
static const st_head_t *st_song(uint32_t sec) { return (const st_head_t *)(const void *)plat_data(ST_LO + sec * ST_SEC); }
static uint32_t st_crc(const uint8_t *p, uint32_t n)
{
    uint32_t c = 0xFFFFFFFFu, k;
    while (n--) {
        c ^= *p++;
        for (k = 0; k < 8; k++)
            c = c >> 1 ^ (0xEDB88320u & (0u - (c & 1u)));
    }
    return ~c;
}
static void store_scan(void)
{
    uint32_t s = 0, k;
    memset(st_map, 0, sizeof st_map);
    st_n = 0;
    st_gen++;
    while (s < ST_SECS) {
        const st_head_t *h = st_song(s);
        if (h && h->mark == ST_MARK && h->n && h->n <= ST_SECS * ST_SEC && s + st_secs(h->n) <= ST_SECS && st_n < ST_MAX &&
            !h->title[ST_TITLE - 1u] && !h->artist[ST_ARTIST - 1u]) {
            st_at[st_n++] = (uint8_t)s;
            for (k = st_secs(h->n); k--;)
                st_map[s++] = 1;
        } else {
            s++;
        }
    }
}
static uint32_t song_count(void) { return SONGS + st_n; }
static int song_get(uint32_t i, song_t *s)
{
    const st_head_t *h;
    if (i < SONGS) {
        s->title = SONG[i].title;
        s->artist = SONG[i].artist;
        s->ms = SONG[i].ms;
        s->z = SONG[i].z;
        s->n = SONG[i].n;
        return 1;
    }
    if (i >= song_count())
        return 0;
    h = st_song(st_at[i - SONGS]);
    s->title = h->title;
    s->artist = h->artist;
    s->ms = h->ms;
    s->z = (const uint8_t *)(h + 1);
    s->n = h->n;
    return 1;
}
/* the free sectors; run: the longest run of them */
static uint32_t store_free(int run)
{
    uint32_t s, all = 0, now = 0, top = 0;
    for (s = 0; s < ST_SECS; s++) {
        now = st_map[s] ? 0 : now + 1;
        all += !st_map[s];
        top = now > top ? now : top;
    }
    return run ? top : all;
}
static int store_begin(uint32_t n, uint32_t ms, const char *title, const char *artist)
{
    uint32_t need = st_secs(n), s, run = 0;
    st_new.on = 0;
    if (!n || n > ST_SECS * ST_SEC)
        return ST_E_BAD;
    for (s = 0; s < ST_SECS && run < need; s++)
        run = st_map[s] ? 0 : run + 1;
    if (run < need || st_n >= ST_MAX)
        return ST_E_FULL;
    memset(&st_new, 0, sizeof st_new);
    st_new.sec = s - need;
    st_new.h.mark = ST_MARK;
    st_new.h.n = n;
    st_new.h.ms = ms;
    for (s = 0; s < ST_TITLE - 1u && title[s]; s++)
        st_new.h.title[s] = title[s];
    for (s = 0; s < ST_ARTIST - 1u && artist[s]; s++)
        st_new.h.artist[s] = artist[s];
    st_new.on = 1;
    return ST_OK;
}
static int store_data(uint32_t seq, const uint8_t *p, uint32_t n)
{
    uint32_t base = ST_LO + st_new.sec * ST_SEC, at = base + (uint32_t)sizeof(st_head_t) + st_new.at;
    if (!st_new.on)
        return ST_E_ORDER;
    if (st_new.seq && seq == st_new.seq - 1u)
        return ST_OK;                    /* its answer was lost: it is written already */
    if (seq != st_new.seq || st_new.at + n > st_new.h.n)
        return ST_E_ORDER;
    while (base + st_new.erased * ST_SEC < at + n) {
        if (plat_data_erase(base + st_new.erased * ST_SEC) != 0)
            return ST_E_FLASH;
        st_new.erased++;
    }
    if (plat_data_write(at, p, n) != 0)
        return ST_E_FLASH;
    st_new.at += n;
    st_new.seq++;
    return ST_OK;
}
static int store_end(uint32_t crc)
{
    uint32_t base = ST_LO + st_new.sec * ST_SEC, i;
    if (!st_new.on || st_new.at != st_new.h.n)
        return ST_E_ORDER;
    st_new.on = 0;
    st_new.h.crc = st_crc(plat_data(base) + sizeof(st_head_t), st_new.h.n);
    if (st_new.h.crc != crc)
        return ST_E_CHECK;
    if (plat_data_write(base + 4u, &st_new.h.n, (uint32_t)sizeof(st_head_t) - 4u) != 0 ||
        plat_data_write(base, &st_new.h.mark, 4u) != 0)
        return ST_E_FLASH;
    store_scan();
    for (i = 0; i < st_n; i++)
        if (st_at[i] == st_new.sec)
            st_last = i;
    return ST_OK;
}
static int store_drop(uint32_t i)
{
    static const uint32_t gone = 0;
    uint32_t zero = gone;                /* (from RAM) */
    if (i >= st_n)
        return ST_E_BAD;
    if (plat_data_write(ST_LO + st_at[i] * ST_SEC, &zero, 4u) != 0)
        return ST_E_FLASH;
    store_scan();
    return ST_OK;
}
