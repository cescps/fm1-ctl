/* SPDX-License-Identifier: MPL-2.0 */
/* The web page over Bluetooth: its SysEx (the screen reader's, device/announce.c, and link.c's) comes in as MIDI packets
 * like any other, and the answers go out the same way. fm1-base only has them over USB. What each page asks for goes
 * back by the link it came from: a page is on the links it said HELLO on in the last 5 s. */
enum { SX_READER = 0, SX_LINK = 1, SX_PAGES = 2 };
#if FM1B_BLE
#define BSX_GONE_MS 5000u
static struct {
    uint8_t in, over, now;               /* a frame of ours coming in; too long; the one handled came over Bluetooth */
    uint32_t n;
    uint8_t live[SX_PAGES][2];           /* [page][0 USB, 1 Bluetooth] */
    uint32_t t[SX_PAGES][2];
    uint8_t buf[640];
} bsx PLAT_POOL;

/* a packet from Bluetooth: 1 when it is part of a frame of ours (F0 7D ..), which goes no further */
static int bsx_in(uint32_t pkt)
{
    uint32_t cin = pkt & 15u, k = cin == 4u || cin == 7u ? 3u : cin == 6u ? 2u : 1u, i;
    uint8_t b[3] = {(uint8_t)(pkt >> 8), (uint8_t)(pkt >> 16), (uint8_t)(pkt >> 24)};
    if (b[0] >= 0xF8u)
        return 0;                        /* the clock runs through a SysEx */
    if (cin < 4u || cin > 7u || (cin == 5u && b[0] != 0xF7u && b[0] >= 0x80u)) {
        bsx.in = 0;                      /* another message: the frame was cut */
        return 0;
    }
    if (b[0] == 0xF0u) {
        bsx.in = k > 1u && b[1] == 0x7Du;
        bsx.n = bsx.over = 0;
    }
    if (!bsx.in)
        return 0;
    for (i = 0; i < k; i++) {
        if (b[i] == 0xF0u)
            continue;
        if (b[i] == 0xF7u) {
            bsx.in = 0;
            if (bsx.over)
                break;
            bsx.now = 1;
            if (!ann_frame(bsx.buf, bsx.n, plat_ms()))
                app_sysex(bsx.buf, bsx.n);
            bsx.now = 0;
            break;
        }
        if (bsx.n < sizeof bsx.buf)
            bsx.buf[bsx.n++] = b[i];
        else
            bsx.over = 1;
    }
    return 1;
}
static void bsx_send(const uint8_t *f, uint32_t n)   /* whole or not at all; the lock: no note gets in between */
{
    uint32_t l = plat_lock(), i, k;
    if (plat_midi_out_room(TO_BLE) >= (n + 2u) / 3u)
        for (i = 0; i < n; i += k) {
            uint32_t left = n - i;
            k = left > 3u ? 3u : left;
            plat_midi_send((left > 3u ? 4u : 4u + left) | (uint32_t)f[i] << 8 | (k > 1u ? (uint32_t)f[i + 1u] << 16 : 0u) |
                           (k > 2u ? (uint32_t)f[i + 2u] << 24 : 0u), TO_BLE);
        }
    plat_unlock(l);
}
/* a frame (F0 .. F7) for a page: sent over Bluetooth if it listens there; 1: over USB too. The answer to a HELLO
 * (command 1, both pages') goes only where it came from, and says the page is there */
int app_sysex_route(int page, const uint8_t *f, uint32_t n)
{
    int l, to[2];
    for (l = 0; l < 2; l++) {
        if (f[4] == 1u && l == bsx.now) {
            bsx.live[page][l] = 1;
            bsx.t[page][l] = plat_ms();
        }
        if (bsx.live[page][l] && plat_ms() - bsx.t[page][l] > BSX_GONE_MS)
            bsx.live[page][l] = 0;
        to[l] = f[4] == 1u ? l == bsx.now : bsx.live[page][l];
    }
    if (!to[0] && !to[1] && f[4] != 1u)
        to[0] = 1;                       /* asked without a HELLO: over USB, as before */
    if (to[1])
        bsx_send(f, n);
    return to[0];
}
#else
int app_sysex_route(int page, const uint8_t *f, uint32_t n) { (void)page, (void)f, (void)n; return 1; }
#endif
