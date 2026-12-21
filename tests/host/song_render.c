/* SPDX-License-Identifier: MPL-2.0 */
/* Renders a list of MIDI events with the GM synth: song_render EVENTS OUT.raw POLY. Reports the voices, and the
 * notes still held when their voice was taken (heard as missing). OUT: 44.1 kHz stereo, 32-bit float. */
#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include "dsp/gm.c"
/* SPLIT: a real second thread takes the jobs (as the second core: one at a time, waited for in the render) */
#ifdef SPLIT
static void (*job)(uint32_t); static volatile int busy;
static pthread_mutex_t mu = PTHREAD_MUTEX_INITIALIZER; static pthread_cond_t cv = PTHREAD_COND_INITIALIZER;
static void *worker(void *x) { for (;;) { pthread_mutex_lock(&mu); while (!busy) pthread_cond_wait(&cv, &mu);
    pthread_mutex_unlock(&mu); job(0); pthread_mutex_lock(&mu); busy = 0; pthread_cond_broadcast(&cv); pthread_mutex_unlock(&mu); } return x; }
static int run(void (*fn)(uint32_t), uint32_t a) { (void)a; pthread_mutex_lock(&mu); job = fn; busy = 1; pthread_cond_broadcast(&cv); pthread_mutex_unlock(&mu); return 1; }
static int wait_(void) { pthread_mutex_lock(&mu); while (busy) pthread_cond_wait(&cv, &mu); pthread_mutex_unlock(&mu); return 0; }
#endif
int main(int c, char **v)
{
    FILE *f = fopen(v[1], "r"), *o = fopen(v[2], "wb");
    long ms; int s, a, b, more, pk = 0; long blk = 0, held_cut = 0, vsum = 0;
    static int32_t out[512]; static float fo[512];
    static unsigned char on[16][128];
    if (gm_init()) return 1;
#ifdef SPLIT
    { pthread_t t; pthread_create(&t, 0, worker, 0); gm_cores(run, wait_); }
#endif
    EAS_SetSynthPolyphony(eas, 0, atoi(v[3]));
    more = fscanf(f, "%ld %d %d %d", &ms, &s, &a, &b) == 4;
    for (long tail = 0; tail < 500; blk++) {
        while (more && ms * 44.1 <= blk * 256.0) {
            if (c > 4) gm_song_midi(s, a, b); else gm_midi(s, a, b);
            if ((s & 0xF0) == 0x90 && b) on[s & 15][a] = 1;
            else if ((s & 0xF0) == 0x90 || (s & 0xF0) == 0x80) on[s & 15][a] = 0;
            more = fscanf(f, "%ld %d %d %d", &ms, &s, &a, &b) == 4;
        }
        if (!more) tail++;
        gm_render(out, 256, 4096);
        if (gm_voices > pk) pk = gm_voices;
        vsum += gm_voices;
        for (int ch = 0; ch < 16; ch++) for (int n = 0; ch != 9 && n < 128; n++) if (on[ch][n]) {
            int found = 0;
            for (int i = 0; i < MAX_SYNTH_VOICES; i++) {
                S_SYNTH_VOICE *p = &eas->pVoiceMgr->voices[i];
                if (p->voiceState == eVoiceStateFree) continue;
                if (p->voiceState == eVoiceStateStolen ? (p->nextChannel & 15) == ch && p->nextNote == n : (p->channel & 15) == ch && p->note == n) found = 1;
            }
            if (!found) { held_cut++; on[ch][n] = 0; }
        }
        for (int i = 0; i < 512; i++) fo[i] = out[i] / 8388608.f;
        fwrite(fo, 4, 512, o);
    }
    printf("poly %s: peak %d voices, mean %.1f, held notes ended early %ld\n", v[3], pk, (double)vsum / blk, held_cut);
    return 0;
}
