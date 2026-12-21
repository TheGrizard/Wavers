/* SPDX-License-Identifier: MPL-2.0 */
/* Wavers on the desktop: a patch printed and played to a WAV, without the screen.
 *   render SCENE SECONDS OUT.wav
 * SCENE: plain | driftsweep | speeds | stopstart | reprint | torture (sines printed: clicks show as high bursts)
 * env: SEED (REC's dice), DRONE=0/1, BPM, MOVE, AGE, MOOD, DRIFT, KB (the tape's memory, KB), SOLO=track */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "engine.h"
#if defined(__x86_64__)
#include <xmmintrin.h>
#endif

static Engine eng;
static float sine_mul = 1.0f;
static void sines(int t, float *buf, int n, int32_t at, int32_t loop_end)
{
    static const float hz[4] = { 110.0f, 164.81f, 220.0f, 329.63f };
    for (int j = 0; j < n; j++) {
        int32_t s = at + j; float x = (float)s / SR;
        float env = s < 0 ? 0.0f : clamp01(x / 0.005f) * clamp01((float)(loop_end - s) / (0.03f * SR) + 1.0f);   /* (a release like a note's) */
        buf[j] = 0.05f * env * sine_c(hz[t] * sine_mul * x);
    }
}
static Patch pat;
static uint8_t mem[512 * 1024];
static void w32(FILE *f, uint32_t v) { fputc(v & 255, f); fputc(v >> 8 & 255, f); fputc(v >> 16 & 255, f); fputc(v >> 24 & 255, f); }
static void w16(FILE *f, uint32_t v) { fputc(v & 255, f); fputc(v >> 8 & 255, f); }
static int envi(const char *k, int d) { return getenv(k) ? atoi(getenv(k)) : d; }
static void silent(int t, float *buf, int n, int32_t at, int32_t loop_end) { (void)t; (void)at; (void)loop_end; for (int j = 0; j < n; j++) buf[j] = 0; }

static FILE *prof;                               /* (v0.19.1) BLKPROF=file: each block's time (ns) as the FM-1 splits it: begin, each
                                                  * track, the mix, the print's state, 0 (core 0: begin, tracks 0 and 3, the mix; core 1: tracks 1, 2) */
static double ns_now(void) { struct timespec ts; clock_gettime(CLOCK_MONOTONIC, &ts); return ts.tv_sec * 1e9 + ts.tv_nsec; }
__attribute__((noinline)) void block(float *L, float *R)
{
    if (!prof) {
        engine_block_begin(&eng, BLKN);
        for (int i = 0; i < NTRK; i++) engine_block_track(&eng, i, BLKN);
        engine_block_mix(&eng, L, R, BLKN);
        return;
    }
    float r[8]; double t0 = ns_now();
    engine_block_begin(&eng, BLKN);
    double tb = ns_now(); r[0] = (float)(tb - t0);
    for (int i = 0; i < NTRK; i++) { double ta = ns_now(); engine_block_track(&eng, i, BLKN); r[1 + i] = (float)(ns_now() - ta); }
    double tm = ns_now(); engine_block_mix(&eng, L, R, BLKN); r[5] = (float)(ns_now() - tm); r[6] = (float)eng.pstate; r[7] = 0;
    fwrite(r, sizeof r, 1, prof);
}

int main(int argc, char **argv)
{
    if (argc < 4) { fprintf(stderr, "render SCENE SECONDS OUT.wav\n"); return 2; }
    const char *sc = argv[1];
#if defined(__x86_64__)
    if (getenv("FTZ")) _mm_setcsr(_mm_getcsr() | 0x8040u);   /* (FTZ=1: denormals flushed, to see what they cost here) */
#endif
    if (getenv("BLKPROF")) { prof = fopen(getenv("BLKPROF"), "wb"); if (prof) setvbuf(prof, 0, _IONBF, 0); }
    dsp_init();
    patch_default(&pat);
    if (getenv("TSPD")) pat.ext[EXT_TSPD] = (uint8_t)(envi("TSPD", 0) % 3);   /* (v0.16) PRINT: 0 NORMAL, 1 LONG, 2 LONGER */
    float fit = (float)(envi("KB", 255) * 1024 / NTRK / TBB * TB) / patch_tape_sr(&pat);
    if (getenv("SEED")) patch_roll(&pat, (uint32_t)strtoul(getenv("SEED"), 0, 0), 1, 1, fit);
    if (getenv("SEED") && getenv("REC")) {       /* REC=1: as the machine's REC deals (its SPACE and LFO pages too) */
        uint32_t sd = (uint32_t)strtoul(getenv("SEED"), 0, 0);
        patch_roll_fx(&pat, sd * 747796405u + 1u); patch_roll_lfo(&pat, sd * 2891336453u + 7u);
    }
    if (getenv("DRONE")) pat.drone = (uint8_t)envi("DRONE", 0);
    if (getenv("BPM")) pat.tempo = (uint8_t)(envi("BPM", 80) - 40);
    pat.move = (uint8_t)envi("MOVE", pat.move); pat.age = (uint8_t)envi("AGE", pat.age);
    pat.mood = (uint8_t)envi("MOOD", pat.mood); pat.drift = (uint8_t)envi("DRIFT", 0);
    if (getenv("CHAR")) {                        /* CHAR=idx:val,idx:val: the FX pages' settings (patch_char) */
        const char *s = getenv("CHAR");
        while (*s) { int i = atoi(s); const char *c = strchr(s, ':'); if (!c) break; patch_char_set(&pat, i, atoi(c + 1));
            s = strchr(c, ','); if (!s) break; s++; }
    }
    if (getenv("ENG")) {                         /* ENG=track:engine,...: a track's sound (v0.10's sampler) */
        const char *s = getenv("ENG");
        while (*s) { int i = atoi(s); const char *c = strchr(s, ':'); if (!c) break; pat.eng[i & 3] = (uint8_t)(atoi(c + 1) % NUM_ENGINES);
            s = strchr(c, ','); if (!s) break; s++; }
    }
    int torture = !strcmp(sc, "torture");
    if (getenv("SINEMUL")) sine_mul = (float)atof(getenv("SINEMUL"));
    if (torture || getenv("SINES")) { pat.move = 0; pat.age = 0; wv_print_hook = sines; }
    if (getenv("KEYTEST") && atoi(getenv("KEYTEST")) == 1) wv_print_hook = silent;   /* (KEYTEST=1: the tapes printed silent, only the keys heard; 2: over the tape) */
    if (getenv("SOLO")) for (int i = 0; i < NTRK; i++) if (i != envi("SOLO", 0)) pat.level[i] = 0;
    engine_init(&eng, &pat, mem, (uint32_t)envi("KB", 255) * 1024u);
    char nm[32]; patch_name(pat.seed, nm);
    if (pat.ext[EXT_FEEL]) fprintf(stderr, "[%s, plays %s / %s / %s / %s, swing %d, chords %d voice %d] ", FEEL_NAME[pat.ext[EXT_FEEL] - 1],
            style_name(0, pat.drone, pat.ext[EXT_STYLE]), style_name(1, 0, pat.ext[EXT_STYLE + 1]), style_name(2, 0, pat.ext[EXT_STYLE + 2]),
            style_name(3, 0, pat.ext[EXT_STYLE + 3]), pat.ext[EXT_SWING], pat.ext[EXT_HARM], pat.ext[EXT_VOICE]);
    fprintf(stderr, "%s: %s %s, %d BPM, %d bars; %s, pad %s, melody %s, bass %s; %.2f s of tape a track\n", nm,
            (const char *[]){ "C", "C#", "D", "Eb", "E", "F", "F#", "G", "Ab", "A", "Bb", "B" }[pat.key], SCALES[pat.scale].name,
            40 + pat.tempo, pat.bars, pat.drone ? ENGINE_NAME[pat.eng[0]] : KICK_NAME[pat.kick], ENGINE_NAME[pat.eng[1]],
            ENGINE_NAME[pat.eng[2]], ENGINE_NAME[pat.eng[3]], (double)engine_fit_s(&eng));
    engine_print(&eng, 0xFu, 1);
    int secs = atoi(argv[2]);
    long frames = (long)(secs * SR);
    FILE *f = fopen(argv[3], "wb");
    if (!f) return 1;
    fwrite("RIFF", 1, 4, f); w32(f, 36 + (uint32_t)frames * 4); fwrite("WAVEfmt ", 1, 8, f);
    w32(f, 16); w16(f, 1); w16(f, 2); w32(f, 44100); w32(f, 44100 * 4); w16(f, 4); w16(f, 16);
    fwrite("data", 1, 4, f); w32(f, (uint32_t)frames * 4);
    static float L[BLKN], R[BLKN];
    float peak = 0; int reprinted = 0, printed = 0;
    clock_t c0 = clock();
    for (long done = 0; done < frames; done += BLKN) {
        double t = (double)done / (double)SR;
        {   int cm = envi("CLEAN", 0); eng.clean = cm == 1 || (cm == 2 && t >= 20.0);   /* (v0.17: CLEAN=1 the output CLEAN; 2 switched to it at 20 s) */ }
        if (getenv("KEYTEST") && atoi(getenv("KEYTEST")) == 3) {   /* a phrase in the patch's key from 10 s: root, fifth,
                                                    octave, fifth, root, half a second each (the keys following SPEED) */
            static int kn = -1; static const int ph[] = {0, 7, 12, 7, 0, 7, 12, 19};
            int want = t >= 10.0 ? (int)((t - 10.0) / 0.5) : -1;
            if (want != kn && want <= 8) {
                if (kn >= 0 && kn < 8) engine_key(&eng, 0, 2, 72 + pat.key % 12 + ph[kn], 0);
                if (want < 8) engine_key(&eng, 1, 2, 72 + pat.key % 12 + ph[want], 100);
                kn = want;
            }
        } else if (getenv("KEYTEST")) {          /* the keys (v0.10): two notes on the melody's track, at 11 s and 15 s */
            static int st;
            if (st == 0 && t >= 11.0) { engine_key(&eng, 1, 2, 74, 110); st = 1; }
            if (st == 1 && t >= 11.6) { engine_key(&eng, 0, 2, 74, 0); st = 2; }
            if (st == 2 && t >= 15.0) { engine_key(&eng, 1, 2, 79, 110); st = 3; }
            if (st == 3 && t >= 15.6) { engine_key(&eng, 0, 2, 79, 0); st = 4; }
        }
        if (!strcmp(sc, "driftsweep")) pat.drift = (uint8_t)(t < 6 ? 0 : t < 66 ? (t - 6) / 60.0 * 100 : t < 76 ? 100 : 0);
        else if (!strcmp(sc, "speeds") || torture) {
            static const uint8_t S[][4] = { { SP_X1, SP_X1, SP_X1, SP_X1 }, { SP_X1, SP_HALF, SP_X1, SP_X1 }, { SP_X1, SP_HALF, SP_RX1, SP_X1 },
                { SP_X1, SP_HALF, SP_RX1, SP_X2 }, { SP_RHALF, SP_HALF, SP_RX1, SP_X2 }, { SP_QUARTER, SP_QUARTER, SP_QUARTER, SP_QUARTER },
                { SP_RX1, SP_RX1, SP_RX1, SP_RX1 }, { SP_RX2, SP_X1, SP_RQUARTER, SP_HALF }, { SP_X1, SP_X1, SP_X1, SP_X1 } };
            int seg = (int)((t - 8) / 6.0), ns = (int)(sizeof S / sizeof S[0]);
            if (t < 8) seg = 0;
            if (seg < ns) { for (int i = 0; i < 4; i++) pat.spd[i] = S[seg][i]; pat.mood = 50; }
            else { double v = (t - 8 - ns * 6.0) / 12.0; if (v > 1) v = 1; pat.mood = (uint8_t)(50 - 50 * (v < 0.5 ? v * 2 : 2 - v * 2)); }
            if (torture) pat.drift = (uint8_t)(t < 8 ? 0 : ((int)(t / 3.0) % 4) * 33);
        } else if (!strcmp(sc, "fifths") || !strcmp(sc, "notesjumps")) {   /* (v0.19) SPEED stepped every 4 s from 12 s: on
                                                  * FIFTHS (root, fourth, fifth), or NOTES with any semitone, to compare */
            static const int8_t F[] = { 16, 17, 18, 19, 18, 16, 15, 13, 12, 10, 3, 6, 16 };    /* (FIFTHS' places: 0 +5 +7 +12 +7 0 -5 -12 -17 -24 rev 0 rev -12 0) */
            static const int8_t N[] = { 61, 63, 64, 66, 62, 61, 60, 59, 55, 51, 12, 13, 61 };  /* (NOTES': 0 +2 +3 +5 +1 0 -1 -2 -6 -10 rev 0 rev -1 0) */
            int k = t < 12 ? 0 : (int)((t - 12) / 4.0), nf = (int)sizeof F;
            if (k >= nf) k = nf - 1;
            int notes = sc[0] == 'n';
            pat.ext[EXT_SPDQ] = (uint8_t)(notes ? 1 : 3); pat.ext[EXT_SPDPOS] = (uint8_t)((notes ? N[k] : F[k]) + 1);
        } else if (!strcmp(sc, "punch")) {        /* (v0.21) the black keys: the pad's reverb thrown 12-14 s, the melody's echo
                                                    20-22 s, the loop's first half 28-36 s, its first quarter 36-42 s, whole */
            eng.pk_amt[0][1] = t >= 12 && t < 14 ? 1.0f : 0.0f;
            eng.pk_amt[1][2] = t >= 20 && t < 22 ? 1.0f : 0.0f;
            eng.lf_req = (uint8_t)(t >= 28 && t < 36 ? 1 : t >= 36 && t < 42 ? 2 : 0);
        } else if (!strcmp(sc, "stopstart")) {
            int want = !(t >= 14 && t < 17) && !(t >= 24 && t < 25.5);
            if (want != eng.playing) { eng.playing = want; if (want) eng.sync_req = 1; }
        } else if (!strcmp(sc, "variety")) {     /* a new patch every 20 s (REC while playing): the dealing's variety */
            int k = (int)(t / 20.0);
            if (k > reprinted && k < 99) { reprinted = k; patch_roll(&pat, 1000u + (uint32_t)k * 7919u, 1, 1, fit); engine_print(&eng, 0xFu, 1);
                char n2[32]; patch_name(pat.seed, n2);
                fprintf(stderr, "  %3.0f s: %s, %s %s %d BPM: %s %s, pad %s %s, melody %s %s, bass %s %s\n", t, n2,
                        (const char *[]){ "C", "C#", "D", "Eb", "E", "F", "F#", "G", "Ab", "A", "Bb", "B" }[pat.key], SCALES[pat.scale].name, 40 + pat.tempo,
                        pat.drone ? ENGINE_NAME[pat.eng[0]] : KICK_NAME[pat.kick], style_name(0, pat.drone, pat.ext[EXT_STYLE]),
                        ENGINE_NAME[pat.eng[1]], style_name(1, 0, pat.ext[EXT_STYLE + 1]), ENGINE_NAME[pat.eng[2]], style_name(2, 0, pat.ext[EXT_STYLE + 2]),
                        ENGINE_NAME[pat.eng[3]], style_name(3, 0, pat.ext[EXT_STYLE + 3])); }
        } else if (!strcmp(sc, "perform")) {     /* the black keys (v0.5): speed steps pressed, each drifting back at the
                                                  * loop's start; WOBBLE, WEAR held, fading over a bar; FREEZE */
            static const struct { float at; int trk, dir; } S[] = { { 12, 2, -1 }, { 12.4f, 2, -1 }, { 16, 3, 1 }, { 20, 1, -1 },
                { 20.3f, 1, -1 }, { 20.6f, 1, -1 }, { 21, 1, -1 }, { 26, 0, 1 }, { 30, 3, -1 }, { 30.3f, 3, -1 }, { 30.6f, 3, -1 } };
            static unsigned next;
            while (next < sizeof S / sizeof S[0] && t >= (double)S[next].at) { engine_perf_speed(&eng, S[next].trk, S[next].dir); next++; }
            static const struct { float at, len; uint32_t fx; } P[] = { { 38, 4, FX_WOBBLE }, { 46, 4, FX_WEAR } };
            static int fz;   /* FREEZE pressed at 54 s, pressed again at 60 s (let go at the loop's start) */
            if ((fz == 0 && t >= 54) || (fz == 1 && t >= 60)) { engine_freeze(&eng); fz++; }
            uint32_t fx = 0;
            for (unsigned q = 0; q < sizeof P / sizeof P[0]; q++) if (t >= (double)P[q].at && t < (double)(P[q].at + P[q].len)) fx |= P[q].fx;
            eng.fx = fx;
        } else if (!strcmp(sc, "reprint") && t >= 15 && !reprinted) { reprinted = 1; patch_roll(&pat, 777u, 1, 0, fit); engine_print(&eng, 0xFu, 1); }
        block(L, R);
        if (eng.printed != (uint32_t)printed) { printed = (int)eng.printed; fprintf(stderr, "  printed at %.2f s: balance %+.1f %+.1f %+.1f %+.1f dB, top cuts %.1f %.1f %.1f %.1f dB\n", t,
            (double)eng.T.t[0].bal_db, (double)eng.T.t[1].bal_db, (double)eng.T.t[2].bal_db, (double)eng.T.t[3].bal_db,
            (double)eng.T.t[0].shelf_db, (double)eng.T.t[1].shelf_db, (double)eng.T.t[2].shelf_db, (double)eng.T.t[3].shelf_db); }
        for (int i = 0; i < BLKN && done + i < frames; i++) {
            float l = L[i], r = R[i];
            if (fm_fabsf(l) > peak) peak = fm_fabsf(l);
            w16(f, (uint32_t)(int16_t)(l * 32000.0f)); w16(f, (uint32_t)(int16_t)(r * 32000.0f));
        }
    }
    fclose(f);
    fprintf(stderr, "peak %.2f; %.2f s to render %d s\n", (double)peak, (double)(clock() - c0) / CLOCKS_PER_SEC, secs);
    return 0;
}
