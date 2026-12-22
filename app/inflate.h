/* SPDX-License-Identifier: MPL-2.0 */
/* Raw deflate (RFC 1951), a byte at a time: inf_open(&z, src, n), then inf_byte(&z) until it gives -1 (the end, or data
 * that does not check: z.bad). It keeps the last 32 KB of its output (z.win), so what it reads can stay in the flash.
 * Codes are read a bit at a time by their lengths' counts (as zlib's contrib/puff): slow, and small. */
typedef struct { uint16_t count[16], sym[288]; } inf_code_t;
typedef struct {
    const uint8_t *p, *end;
    uint32_t bits, nbits;
    uint8_t last, state, bad;            /* state: 0 between blocks, 1 stored, 2 coded, 3 over */
    uint32_t left, from;                 /* bytes left of a stored block or a copy; the copy's place in win */
    uint32_t w;                          /* bytes given so far */
    inf_code_t len, dist;
    uint8_t win[32768];
} inf_t;

static uint32_t inf_bits(inf_t *z, uint32_t n)
{
    uint32_t v;
    while (z->nbits < n) {
        if (z->p >= z->end) {
            z->bad = 1;
            return 0;
        }
        z->bits |= (uint32_t)*z->p++ << z->nbits;
        z->nbits += 8;
    }
    v = z->bits & ((1u << n) - 1u);
    z->bits >>= n;
    z->nbits -= n;
    return v;
}
static int inf_sym(inf_t *z, const inf_code_t *h)
{
    int code = 0, first = 0, index = 0, i;
    for (i = 1; i < 16; i++) {
        int c = h->count[i];
        code |= (int)inf_bits(z, 1);
        if (z->bad)
            return -1;
        if (code - c < first)
            return h->sym[index + (code - first)];
        index += c;
        first = (first + c) << 1;
        code <<= 1;
    }
    z->bad = 1;
    return -1;
}
static void inf_make(inf_code_t *h, const uint8_t *len, int n)
{
    uint16_t offs[16];
    int i;
    for (i = 0; i < 16; i++)
        h->count[i] = 0;
    for (i = 0; i < n; i++)
        h->count[len[i]]++;
    offs[1] = 0;
    for (i = 1; i < 15; i++)
        offs[i + 1] = (uint16_t)(offs[i] + h->count[i]);
    for (i = 0; i < n; i++)
        if (len[i])
            h->sym[offs[len[i]]++] = (uint16_t)i;
    h->count[0] = 0;
}
static void inf_block(inf_t *z)
{
    static const uint8_t ORDER[19] = {16, 17, 18, 0, 8, 7, 9, 6, 10, 5, 11, 4, 12, 3, 13, 2, 14, 1, 15};
    uint8_t len[320];
    uint32_t type, i, nl, nd, nc;
    if (z->last) {
        z->state = 3;
        return;
    }
    z->last = (uint8_t)inf_bits(z, 1);
    type = inf_bits(z, 2);
    if (type == 0) {
        z->bits = z->nbits = 0;
        if (z->end - z->p < 4) {
            z->bad = 1;
            return;
        }
        z->left = z->p[0] | (uint32_t)z->p[1] << 8;
        z->p += 4;
        z->state = 1;
        return;
    }
    z->state = 2;
    if (type == 1) {
        for (i = 0; i < 288; i++)
            len[i] = i < 144 ? 8 : i < 256 ? 9 : i < 280 ? 7 : 8;
        inf_make(&z->len, len, 288);
        for (i = 0; i < 30; i++)
            len[i] = 5;
        inf_make(&z->dist, len, 30);
        return;
    }
    if (type == 3) {
        z->bad = 1;
        return;
    }
    nl = inf_bits(z, 5) + 257;
    nd = inf_bits(z, 5) + 1;
    nc = inf_bits(z, 4) + 4;
    if (nl > 286 || nd > 30) {
        z->bad = 1;
        return;
    }
    for (i = 0; i < 19; i++)
        len[ORDER[i]] = i < nc ? (uint8_t)inf_bits(z, 3) : 0;
    inf_make(&z->len, len, 19);
    for (i = 0; i < nl + nd;) {
        int s = inf_sym(z, &z->len);
        uint8_t v = 0;
        uint32_t r;
        if (s < 0)
            return;
        if (s < 16) {
            len[i++] = (uint8_t)s;
            continue;
        }
        if (s == 16) {
            if (!i) {
                z->bad = 1;
                return;
            }
            v = len[i - 1];
        }
        r = s == 16 ? 3 + inf_bits(z, 2) : s == 17 ? 3 + inf_bits(z, 3) : 11 + inf_bits(z, 7);
        if (i + r > nl + nd) {
            z->bad = 1;
            return;
        }
        while (r--)
            len[i++] = v;
    }
    inf_make(&z->len, len, (int)nl);
    inf_make(&z->dist, len + nl, (int)nd);
}
static void inf_open(inf_t *z, const uint8_t *src, uint32_t n)
{
    z->p = src;
    z->end = src + n;
    z->bits = z->nbits = z->left = z->w = 0;
    z->last = z->state = z->bad = 0;
}
static int inf_byte(inf_t *z)
{
    static const uint16_t LB[29] = {3, 4, 5, 6, 7, 8, 9, 10, 11, 13, 15, 17, 19, 23, 27, 31, 35, 43, 51, 59, 67, 83, 99,
                                    115, 131, 163, 195, 227, 258};
    static const uint8_t LX[29] = {0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 2, 2, 2, 2, 3, 3, 3, 3, 4, 4, 4, 4, 5, 5, 5, 5, 0};
    static const uint16_t DB[30] = {1, 2, 3, 4, 5, 7, 9, 13, 17, 25, 33, 49, 65, 97, 129, 193, 257, 385, 513, 769, 1025,
                                    1537, 2049, 3073, 4097, 6145, 8193, 12289, 16385, 24577};
    int s, b = -1;
    while (b < 0) {
        if (z->bad || z->state == 3)
            return -1;
        if (z->state == 0) {
            inf_block(z);
        } else if (z->state == 1) {
            if (!z->left) {
                z->state = 0;
            } else if (z->p >= z->end) {
                z->bad = 1;
            } else {
                z->left--;
                b = *z->p++;
            }
        } else if (z->left) {
            z->left--;
            b = z->win[z->from++ & 32767u];
        } else if ((s = inf_sym(z, &z->len)) < 0) {
            return -1;
        } else if (s < 256) {
            b = s;
        } else if (s == 256) {
            z->state = 0;
        } else {
            uint32_t d;
            if ((s -= 257) >= 29) {
                z->bad = 1;
                return -1;
            }
            z->left = LB[s] + inf_bits(z, LX[s]);
            s = inf_sym(z, &z->dist);
            if (s < 0 || s >= 30) {
                z->bad = 1;
                return -1;
            }
            d = DB[s] + inf_bits(z, s < 4 ? 0 : (uint32_t)s / 2u - 1u);
            if (z->bad || d > z->w) {
                z->bad = 1;
                return -1;
            }
            z->from = z->w - d;
        }
    }
    z->win[z->w++ & 32767u] = (uint8_t)b;
    return b;
}
