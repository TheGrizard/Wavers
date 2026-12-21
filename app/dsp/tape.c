/* SPDX-License-Identifier: MPL-2.0 */
/* Wavers: the tape. See tape.h. Prototyped on the desktop first (the owner's demos, December 2026): measured there,
 * the tracks and the mix ~33-41 M instructions a second (MOVEMENT and AGE at nothing .. full), the record head ~24 M. */
#include "tape.h"
#undef TAPE_SR
#define TAPE_SR (T->sr)                  /* (v0.16.1: through T, never the global: see Tape.sr) */

/* ------------------------------------------------------------------ IMA ADPCM, 64-sample blocks each decoding alone */
static const int16_t STEP[89] = {
    7, 8, 9, 10, 11, 12, 13, 14, 16, 17, 19, 21, 23, 25, 28, 31, 34, 37, 41, 45, 50, 55, 60, 66, 73, 80, 88, 97, 107,
    118, 130, 143, 157, 173, 190, 209, 230, 253, 279, 307, 337, 371, 408, 449, 494, 544, 598, 658, 724, 796, 876, 963,
    1060, 1166, 1282, 1411, 1552, 1707, 1878, 2066, 2272, 2499, 2749, 3024, 3327, 3660, 4026, 4428, 4871, 5358, 5894,
    6484, 7132, 7845, 8630, 9493, 10442, 11487, 12635, 13899, 15289, 16818, 18500, 20350, 22385, 24623, 27086, 29794,
    32767 };
static const int8_t IDX[8] = { -1, -1, -1, -1, 2, 4, 6, 8 };

static inline int ad_step(int code, int *pred, int *idx)
{
    int st = STEP[*idx], d = st >> 3;
    if (code & 4) d += st;
    if (code & 2) d += st >> 1;
    if (code & 1) d += st >> 2;
    int p = *pred + ((code & 8) ? -d : d);
    *pred = p > 32767 ? 32767 : p < -32768 ? -32768 : p;
    int i = *idx + IDX[code & 7];
    *idx = i < 0 ? 0 : i > 88 ? 88 : i;
    return *pred;
}

void adpcm_enc_block(const int16_t *in, uint8_t *out, int *step_idx, int *pred_io)
{
    int pred = in[0], idx = *step_idx;
    if (pred_io) {                               /* sample 0 coded from where the last block ended, as one long stream */
        int p = *pred_io, best = 0; float be = 1e30f;
        for (int c = 0; c < 16; c++) { int pp = p, ix = idx; float e = (float)(ad_step(c, &pp, &ix) - in[0]); if (e * e < be) { be = e * e; best = c; } }
        pred = p; ad_step(best, &pred, &idx);
    }
    out[0] = (uint8_t)(pred & 255); out[1] = (uint8_t)((pred >> 8) & 255); out[2] = (uint8_t)idx;
    for (int i = 0; i < 32; i++) out[3 + i] = 0;
    for (int i = 1; i < TB; i++) {
        int diff = in[i] - pred, code = 0, st = STEP[idx];
        if (diff < 0) { code = 8; diff = -diff; }
        if (diff >= st) { code |= 4; diff -= st; }
        if (diff >= st >> 1) { code |= 2; diff -= st >> 1; }
        if (diff >= st >> 2) code |= 1;
        ad_step(code, &pred, &idx);
        int k = i - 1;
        out[3 + (k >> 1)] |= (uint8_t)(code << ((k & 1) * 4));
    }
    *step_idx = idx;
    if (pred_io) *pred_io = pred;
}

void adpcm_dec_block(const uint8_t *in, int16_t *out)
{
    int pred = (int16_t)(in[0] | in[1] << 8), idx = in[2] > 88 ? 88 : in[2];
    out[0] = (int16_t)pred;
    for (int i = 1; i < TB; i++) {
        int k = i - 1, code = (in[3 + (k >> 1)] >> ((k & 1) * 4)) & 15;
        out[i] = (int16_t)ad_step(code, &pred, &idx);
    }
}

/* ------------------------------------------------------------------ reading */
static inline const int16_t *blk_get(Track *t, int32_t b)
{
    if (t->c[t->clast].blk == b) return t->c[t->clast].s;
    for (int i = 0; i < NCACHE; i++) if (t->c[i].blk == b) { t->clast = i; return t->c[i].s; }
    TCache *c = &t->c[t->cn]; t->cn = (t->cn + 1) % NCACHE;
    c->blk = b; t->clast = (int)(c - t->c);
    adpcm_dec_block(t->mem + b * TBB, c->s);
    return c->s;
}

static inline float smp(Track *t, int32_t n)
{
    while (n < 0) n += t->len0;
    while (n >= t->len0) n -= t->len0;
    return (float)blk_get(t, n >> 6)[n & 63];
}

static inline float rd(Track *t, int32_t ip, float f)  /* Hermite between samples */
{
    float ym, y0, y1, y2;
    if (ip >= 1 && ip + 2 < t->len0 && (ip - 1) >> 6 == (ip + 2) >> 6) {
        const int16_t *s = blk_get(t, ip >> 6) + (ip & 63);
        ym = s[-1]; y0 = s[0]; y1 = s[1]; y2 = s[2];
    } else { ym = smp(t, ip - 1); y0 = smp(t, ip); y1 = smp(t, ip + 1); y2 = smp(t, ip + 2); }
    float c1 = 0.5f * (y1 - ym), c2 = ym - 2.5f * y0 + 2.0f * y1 - 0.5f * y2, c3 = 0.5f * (y2 - ym) + 1.5f * (y0 - y1);
    return ((c3 * f + c2) * f + c1) * f + y0;
}

/* a head's output, displaced by d (the wow's: never late, the timing holds). The loop may be shorter or longer than the
 * recording (DRIFT): longer, the tape runs on into its own start again. Its seam (unless it's the recording's own,
 * seamless by its folded tail) crossfaded from the tape running on to its start: one continuous signal, any speed,
 * either way */
static inline float head_read(Track *t, const Head *h, float d)
{
    float fd = h->fp + d;
    int32_t k = (int32_t)fd; if (fd < (float)k) k--;
    float f = fd - (float)k;
    int32_t p = h->ip + k, len = h->len, rec = t->len0;
    if (p >= len) p -= len; else if (p < 0) p += len;
    int32_t q = p; while (q >= rec) q -= rec;
    float a = rd(t, q, f);
    if (len == rec || p >= TAPE_SEAM) return a;
    float w = ((float)p + f) * (1.0f / TAPE_SEAM);
    int32_t q2 = p + len; while (q2 >= rec) q2 -= rec;
    float b = rd(t, q2, f);
    return a * sine_c(w * 0.25f) + b * sine_c(0.25f + w * 0.25f);
}

static inline void head_move(Head *h, float inc)
{
    h->fp += inc;
    int32_t k = (int32_t)h->fp; if (h->fp < (float)k) k--;
    h->ip += k; h->fp -= (float)k;
    while (h->ip >= h->len) h->ip -= h->len;
    while (h->ip < 0) h->ip += h->len;
}

/* a splice: the head as it was keeps going and fades out while the new one fades in (equal power, 40 ms). One at a
 * time: the next waits till this one is done */
#define SPLICE_N ((int32_t)(0.04f * HR))
static int splice_n(Track *t, int32_t ip, float fp, int32_t len, int32_t n)
{
    if (t->gh.on || t->h.left > 0) return 0;
    t->gh = t->h; t->gh.on = 1;
    t->gh.g = 1.0f; t->gh.gd = -1.0f / (float)n; t->gh.left = n;
    while (ip >= len) ip -= len;
    while (ip < 0) ip += len;
    t->h.ip = ip; t->h.fp = fp; t->h.len = len;
    t->h.g = 0.0f; t->h.gd = 1.0f / (float)n; t->h.left = n;
    return 1;
}
static int splice(Track *t, int32_t ip, float fp, int32_t len) { return splice_n(t, ip, fp, len, SPLICE_N); }

/* FREEZE (v0.6, the owner's: "latching into a drone"; v0.8, "sounds like a stuck CD"): each head plays grains of about
 * three quarters of a second from anywhere in the 1.2 s of tape around where it froze, each new one fading in over
 * half a second as the last fades out: never the same place twice running, always mid-crossfade, a wash not a loop */
#define FRZ_W (0.75f * TAPE_SR)                  /* (a grain's run, at x1) */
#define FRZ_R (0.6f * TAPE_SR)                   /* (how far either side of the freeze point a grain may start) */
#define FRZ_X ((int32_t)(0.55f * HR))            /* (each grain's crossfade) */
void tape_freeze(Tape *T, int i, int on)
{
    Track *t = &T->t[i];
    if (on && !t->frz) { t->frz_a = t->h.ip; t->frz_run = 0; t->frz_rng = 0x9E3779B9u * (uint32_t)(i + 1); }
    t->frz = on;
}

void tape_init(Tape *T, uint8_t *mem, uint32_t bytes)
{
    memset(T, 0, sizeof *T); T->xtrk = -1;
    space_init(&T->sp);
    for (int i = 0; i < NTRK; i++) T->rv_dry[i] = T->dry_now[i] = 1.0f;
    int32_t per = (int32_t)(bytes / NTRK);
    per -= per % TBB;
    for (int i = 0; i < NTRK; i++) {
        Track *t = &T->t[i];
        t->mem = mem + i * per; t->cap = per;
        for (int c = 0; c < NCACHE; c++) t->c[c].blk = -1;
        t->h.spd = 1.0f; t->h.g = 1.0f; t->h.on = 1; t->h.len = TB; t->len0 = TB; t->fade = t->fade_t = 1.0f; t->glide = 0.0022f;
        t->gain = 0.0f;                          /* (nothing printed yet: silent) */
        t->fl_hz = 5.7f + 1.6f * (float)i;
        rng_seed(&t->rng, 0x7A9Eu + (uint32_t)i * 977u);
        T->spd[i] = 1.0f; T->level[i] = 0.8f; T->mute_now[i] = 1.0f; T->t[i].shelf_g = 1.0f;
    }
    T->sr = (float)TAPE_SR_FULL;
    T->ratio = 1.0f; T->comp_g = 1.0f; T->inc0 = (float)TAPE_SR / HR;
    T->k_wow = T->k_flutter = T->k_chorus = T->k_bleed = T->k_dull = T->k_noise = T->k_glue = 1.0f;
}

int32_t tape_cap_samples(const Tape *T) { return T->t[0].cap / TBB * TB; }

float tape_sr = (float)TAPE_SR_FULL;            /* (the app's and the tools' copy; this file reads T->sr) */
void tape_set_rate(Tape *T, float sr) { tape_sr = sr; T->sr = sr; T->inc0 = sr / HR; }

void tape_layout(Tape *T, int L0, float step_s)
{
    T->L0 = L0;
    T->sps = step_s * TAPE_SR;
    int32_t len0 = (int32_t)(T->sps * (float)L0 + 0.5f);
    if (len0 > tape_cap_samples(T)) len0 = tape_cap_samples(T);
    T->inc0 = (float)len0 / (step_s * HR * (float)L0);   /* (the loop exactly its steps of the clock) */
    for (int i = 0; i < NTRK; i++) { T->t[i].len0 = len0; T->len_steps[i] = L0; }
}

/* ------------------------------------------------------------------ the record head */
static void bq_lpq(float *c, float fc, float sr, float q)
{
    float w = TWO_PI_F * fc / sr, cs = fm_cosf(w), al = fm_sinf(w) / (2.0f * q), a0 = 1.0f + al;
    c[0] = (1.0f - cs) * 0.5f / a0; c[1] = (1.0f - cs) / a0; c[2] = c[0]; c[3] = -2.0f * cs / a0; c[4] = (1.0f - al) / a0;
}
static void bq_lp(float *c, float fc, float sr)
{
    float w = TWO_PI_F * fc / sr, cs = fm_cosf(w), al = fm_sinf(w) / (2.0f * 0.7071f), a0 = 1.0f + al;
    c[0] = (1.0f - cs) * 0.5f / a0; c[1] = (1.0f - cs) / a0; c[2] = c[0]; c[3] = -2.0f * cs / a0; c[4] = (1.0f - al) / a0;
}
static inline float bq(const float *c, float *z, float x)
{
    float y = c[0] * x + z[0];
    z[0] = c[1] * x - c[3] * y + z[1];
    z[1] = c[2] * x - c[4] * y;
    return y;
}

void print_begin(Tape *T, uint32_t mask, float bleed, int relayout)
{
    (void)relayout;
    if (TAPE_SR >= (float)TAPE_SR_FULL) {        /* (v0.5: 5.3 kHz, was 6.9: less for the 4-bit grain to crunch on) */
        T->aa_n = 2; bq_lp(T->aa_c[0], 0.33f * TAPE_SR, SR); bq_lp(T->aa_c[1], 0.33f * TAPE_SR, SR);
    } else {                                     /* (v0.16, the owner's "a low pass to cut out the digital aliasing": a slower tape
                                                    folds far more of the synth back; eight poles, Butterworth, a little lower) */
        static const float Q8[4] = { 0.5098f, 0.6013f, 0.8999f, 2.5629f };
        T->aa_n = 4;
        for (int k = 0; k < 4; k++) bq_lpq(T->aa_c[k], 0.30f * TAPE_SR, SR, Q8[k]);
    }
    T->nband = 0;
    for (int b = 0; b < NBAND; b++) {            /* octave band-passes, 63 Hz .. 4 kHz, at the tape's rate (v0.16: those under a
                                                    slower tape's top only: past its Nyquist a band-pass is nonsense) */
        float fc = 62.5f * (float)(1 << b), w = TWO_PI_F * fc / TAPE_SR, al = fm_sinf(w) / (2.0f * 1.41f), a0 = 1.0f + al;
        if (fc > 0.36f * TAPE_SR) { for (int k = 0; k < 5; k++) T->bc[b][k] = 0.0f; continue; }
        T->nband = b + 1;
        T->bc[b][0] = al / a0; T->bc[b][1] = 0; T->bc[b][2] = -al / a0; T->bc[b][3] = -2.0f * fm_cosf(w) / a0; T->bc[b][4] = (1.0f - al) / a0;
    }
    T->bleed = bleed;
    T->fold = (int32_t)(fm_minf(TAPE_FOLD_S, (float)T->t[0].len0 / TAPE_SR * 0.9f) * TAPE_SR);
    for (int i = 0; i < NTRK; i++) {
        Track *t = &T->t[i];
        if (!(mask >> i & 1u)) continue;
        t->rec = 1;
        memset(t->aa, 0, sizeof t->aa); t->rph = 0; t->rprev = 0; t->rbn = 0; t->rn = 0; t->rstep = 20; t->rpred = 0;
        t->ss = 0; t->nss = 0; memset(t->be, 0, sizeof t->be); memset(t->bz, 0, sizeof t->bz); t->old_lp = 0;
        t->written = 0;
        if (t->pre <= 0) t->pre = 1.0f;
        for (int c = 0; c < NCACHE; c++) t->c[c].blk = -1;
    }
    T->printing = 1; T->xtrk = -1;              /* (v0.18: an overdub's crossfade, if any, asked after) */
    T->bal_ph = 0;                               /* (v0.20: a balance being searched, started again) */
}

static inline int16_t tape_sat(float x)   /* the tape's own saturation on the way in: soft above -6 dB */
{
    float a = fm_fabsf(x);
    if (a > 0.5f) { float y = 0.5f + 0.5f * fm_tanhf((a - 0.5f) * 2.0f); x = x < 0 ? -y : y; }
    return (int16_t)(x * 32000.0f);
}

/* a block of 64 ready: written at block b (the loop: the old recording leaking through, AGE's), or folded onto it (the
 * tail, fading from fd0 to fd1: decoded, added, encoded again) */
static void put_block(Tape *T, Track *t, int32_t b, int fold, float fd0, float fd1)
{
    uint8_t *dst = t->mem + b * TBB;
    int16_t old[TB], out[TB];
    int xf = T->xtrk >= 0 && t == &T->t[T->xtrk] && b < T->xfb;   /* (v0.18) an overdub's start: crossfaded, the pure kept */
    if (fold && xf) adpcm_dec_block(T->xbuf + b * TBB, old);   /* (the fold onto the new start as it was, not the crossfade) */
    else if (fold || T->bleed > 0.0f || xf) adpcm_dec_block(dst, old);
    int16_t pure[TB];
    for (int k = 0; k < TB; k++) {
        float x = (float)t->rblk[k];
        if (fold) x = (float)old[k] + x * (fd0 + (fd1 - fd0) * ((float)k / TB));
        else if (T->bleed > 0.0f) { t->old_lp += 0.25f * ((float)old[k] - t->old_lp); if (fm_fabsf(t->old_lp) < 1e-6f) t->old_lp = 0.0f; x += T->bleed * t->old_lp; }   /* (v0.20: never denormal) */
        x = x > 32767.f ? 32767.f : x < -32768.f ? -32768.f : x;
        if (xf && !fold) {                       /* (the old under it, out over the first blocks: a raised cosine) */
            pure[k] = (int16_t)x;
            float w = 0.5f + 0.5f * fm_cosf(PI_F * (float)(b * TB + k) / (float)(T->xfb * TB));
            x = (float)old[k] * w + x * (1.0f - w);
        }
        out[k] = (int16_t)(x > 32767.f ? 32767 : x < -32768.f ? -32768 : x);
    }
    if (xf && !fold) {
        if (b == 0) T->xpred = pure[0];
        adpcm_enc_block(pure, T->xbuf + b * TBB, &T->xstep, &T->xpred);
    }
    /* the stream carried: the record head's from block to block; the fold's from the loop's end on through its blocks */
    if (!fold && b == 0) t->rpred = out[0];      /* (the tape's first block: from its own first sample) */
    if (!fold) { adpcm_enc_block(out, dst, &t->rstep, &t->rpred); t->fstep = t->rstep; t->fpred = t->rpred; }
    else adpcm_enc_block(out, dst, &t->fstep, &t->fpred);
    for (int c = 0; c < NCACHE; c++) if (t->c[c].blk == b) t->c[c].blk = -1;   /* (the play head reads it fresh) */
}

int print_track(Tape *T, int i, const float *in, int n)
{
    Track *t = &T->t[i];
    const float r = (float)TAPE_SR / SR;
    int32_t len0 = t->len0, total = len0 + T->fold;
    if (!t->rec || t->rn >= total) return 0;
    for (int j = 0; j < n; j++) {
        /* (v0.20: a whisper in, as dsp.h's filters have: a quiet stretch (between a kick's hits, a string rung out) took the
         * anti-alias and the bands' states into the denormals, 4-5 times the record head's work on a CPU that slows on them) */
        float wsp = dn_w(&t->aa_w), v = in[j] * t->pre + wsp;
        for (int k = 0; k < T->aa_n; k++) v = bq(T->aa_c[k], t->aa[k], v);
        float ph0 = t->rph; t->rph += r;
        if (t->rph >= 1.0f) {                    /* a tape sample due between the last input and this one */
            t->rph -= 1.0f;
            float f = (1.0f - ph0) / r, s = t->rprev + (v - t->rprev) * f;
            if (t->rn < len0) {
                if (fm_fabsf(s) > 1e-12f) t->ss += s * s;   /* (v0.20: no denormal squares in a silence) */
                t->nss++;
                /* while it prints, its level matched as it goes (the balance comes at the end): heard from the start */
                if ((t->nss & 255) == 0 && t->ss > 1e-9f && !t->keepg) t->gain = fm_minf(0.085f / fm_sqrtf(t->ss / (float)t->nss), 8.0f);
                for (int b = 0; b < NBAND; b++) { float y = bq(T->bc[b], t->bz[b], s + wsp); if (fm_fabsf(y) > 1e-12f) t->be[b] += y * y; }
            }
            t->rblk[t->rbn++] = tape_sat(s);
            int32_t at = ++t->rn;
            if (t->rbn == TB || at == len0 || at == total) {
                for (int k = t->rbn; k < TB; k++) t->rblk[k] = at <= len0 ? t->rblk[t->rbn - 1] : 0;
                if (at <= len0) { put_block(T, t, (at - 1) / TB, 0, 1, 1); t->written = at; }
                else {                           /* the tail onto the loop's start, faded out over its last half */
                    int32_t j0 = at - len0 - t->rbn, b = j0 / TB;
                    float h = (float)T->fold * 0.5f;
                    float f0 = clamp01(((float)T->fold - (float)j0) / h), f1 = clamp01(((float)T->fold - (float)(j0 + TB)) / h);
                    if (j0 + TB <= len0) put_block(T, t, b, 1, f0, f1);
                }
                t->rbn = 0;
                if (at >= total) { t->rec = 0; return 0; }
            }
        }
        t->rprev = v;
    }
    return 1;
}

/* the pink balance: each track's level chosen so the four together spread their energy evenly across the octaves, as
 * pink noise does (PINK_TILT dB an octave allowed, negative darker), none pushed out (each within 9 dB under and 6 dB
 * over the others' middle: a quiet, thin sound isn't hauled up to fill a gap), then the whole to one loudness. A small search: four numbers, a few hundred tries, once a print */
#define PINK_TILT (-1.0f)
/* how loud each band sounds against how much it measures (the ear's: 1-4 kHz carries furthest, so a melody up there
 * reads as louder than its meter says: the owner's "piercing"), and how much of a track's top cut each band feels */
static const float LOUD_DB[NBAND] = { 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 3.0f, 4.0f };
static const float SHELF_F[NBAND] = { 0.0f, 0.0f, 0.0f, 0.08f, 0.3f, 0.6f, 0.85f };
static float mix_err(const float bd[NTRK][NBAND], const float *x, const float *sh, int mix_nb)   /* (mix_nb: the bands a slower tape has) */
{
    float m[NBAND], mean = 0;
    for (int b = 0; b < mix_nb; b++) {
        float e = 1e-12f;
        for (int i = 0; i < NTRK; i++) e += fm_exp2f((bd[i][b] + x[i] + sh[i] * SHELF_F[b]) * 0.33219f);
        m[b] = 3.0103f * fm_log2f(e) + LOUD_DB[b] - PINK_TILT * (float)b;
        mean += m[b];
    }
    mean /= (float)mix_nb;
    float err = 0, xm = 0;
    for (int b = 0; b < mix_nb; b++) { float d = m[b] - mean; err += (b == 0 ? 0.5f : 1.0f) * d * d; }
    for (int i = 0; i < NTRK; i++) xm += x[i];
    xm /= NTRK;
    for (int i = 0; i < NTRK; i++) { float d = x[i] - xm; err += 0.04f * d * d; if (d < -9.0f) err += (d + 9.0f) * (d + 9.0f) * 4.0f; if (d > 6.0f) err += (d - 6.0f) * (d - 6.0f) * 4.0f; }
    for (int i = 0; i < NTRK; i++) err += 0.015f * sh[i] * sh[i];   /* (a top cut only where it earns its place) */
    return err;
}

/* (v0.20, the owner's "crackling when printing ... when overdubbing") the pink balance's search, ~500 tries of the mix
 * at worst, all in the print's last block: that block took 2-3 times a normal one's work, a dropout at the end of every
 * print and every overdub on the FM-1. Now it's searched a few tries a block (the same tries, in the same order, so the
 * same balance), the print ending once it's found (~10-40 blocks later; the levels meanwhile as while printing) */
#define BAL_PAIRS 4                              /* (a track's level and its top cut tried each way: 2 tries a pair) */
int print_end_step(Tape *T)
{
    if (!T->bal_ph) {                            /* the first block: each printed track measured */
        for (int i = 0; i < NTRK; i++) {
            Track *t = &T->t[i];
            if (t->nss) {                        /* (a track just printed: measured anew; the others as they were) */
                t->rms = fm_sqrtf(t->ss / (float)t->nss);
                for (int b = 0; b < NBAND; b++) t->band_db[b] = 3.0103f * fm_log2f(t->be[b] / (float)t->nss + 1e-12f);
                t->nss = 0;
            }
            for (int b = 0; b < NBAND; b++) T->bal_bd[i][b] = t->band_db[b];
            T->bal_x[i] = -3.0103f * fm_log2f(t->rms * t->rms + 1e-12f);
            T->bal_sh[i] = 0.0f;                 /* (each track's top cut, dB: 0 to -9, found with the levels) */
            t->locked = 0;
        }
        T->bal_nb = T->nband > 2 ? T->nband : NBAND;
        T->bal_best = mix_err(T->bal_bd, T->bal_x, T->bal_sh, T->bal_nb);
        T->bal_st = 3.0f; T->bal_it = 0; T->bal_k = 0; T->bal_moved = 0; T->bal_ph = 1;
        return 0;
    }
    float *x = T->bal_x, *sh = T->bal_sh;
    for (int pairs = 0; pairs < BAL_PAIRS && T->bal_st > 0.2f; pairs++) {
        int i = T->bal_k >> 1, s = T->bal_k & 1 ? 1 : -1; float st = T->bal_st;
        x[i] += st * (float)s; float e = mix_err(T->bal_bd, x, sh, T->bal_nb);
        if (e < T->bal_best) { T->bal_best = e; T->bal_moved = 1; } else x[i] -= st * (float)s;
        float s0 = sh[i]; sh[i] = fm_minf(fm_maxf(sh[i] + st * (float)s, -9.0f), 0.0f);
        e = mix_err(T->bal_bd, x, sh, T->bal_nb);
        if (e < T->bal_best) { T->bal_best = e; T->bal_moved = 1; } else sh[i] = s0;
        if (++T->bal_k < 2 * NTRK) continue;
        T->bal_k = 0;                            /* (a round over every track: again at this step while it helps, up to 12) */
        if (!T->bal_moved || ++T->bal_it >= 12) { T->bal_st *= 0.5f; T->bal_it = 0; }
        T->bal_moved = 0;
    }
    if (T->bal_st > 0.2f) return 0;
    float tot = 0;
    for (int i = 0; i < NTRK; i++) tot += T->t[i].rms * T->t[i].rms * fm_exp2f(x[i] * 0.33219f);
    float norm = -3.0103f * fm_log2f(tot + 1e-12f) + 2.0f * 3.0103f * fm_log2f(0.17f);
    for (int i = 0; i < NTRK; i++) {
        Track *t = &T->t[i];
        t->bal_db = x[i] + norm + T->lift_db[i];
        t->shelf_db = sh[i];
        t->gain = t->rms > 1e-5f ? fm_minf(fm_exp2f(t->bal_db * 0.5f * 0.33219f), 8.0f) : 0.0f;
    }
    T->printing = 0; T->bal_ph = 0;
    return 1;
}

/* ------------------------------------------------------------------ DRIFT and the clock */
void tape_set_len(Tape *T, int i, int steps)
{
    Track *t = &T->t[i];
    int32_t nl = steps == T->L0 ? t->len0 : (int32_t)(T->sps * (float)steps + 0.5f);
    if (nl < TAPE_SEAM * 2) nl = TAPE_SEAM * 2;
    if (nl == t->h.len) { T->len_steps[i] = steps; return; }
    if (t->gh.on || t->h.left > 0) return;       /* (a crossfade under way: this one waits for it) */
    T->len_steps[i] = steps;
    if (t->h.ip >= TAPE_SEAM && t->h.ip < nl - 2) { t->h.len = nl; return; }   /* (inside the new loop: carry on) */
    splice(t, t->h.ip % nl, t->h.fp, nl);
}

float tape_pos_steps(const Tape *T, int i)
{
    const Track *t = &T->t[i];
    return ((float)t->h.ip + t->h.fp) * (float)T->L0 / (float)(t->len0 > 0 ? t->len0 : 1);
}

static float wrapf(float x, float m) { float k = x - m * fm_floorf(x / m); return k < 0 ? k + m : k >= m ? k - m : k; }

void tape_steer(Tape *T, int i, float want_steps, int m)
{
    Track *t = &T->t[i];
    float per = (float)t->len0 / (float)T->L0;           /* tape samples a step, this recording */
    float len = (float)t->h.len, want = wrapf(want_steps * per, len), have = (float)t->h.ip + t->h.fp;
    float err = want - have;
    if (err > len * 0.5f) err -= len; else if (err < -len * 0.5f) err += len;
    float far = 0.25f * TAPE_SR;                         /* a quarter of a second off: a splice, not a chase */
    if ((err > far || err < -far) && !t->locked) { int32_t wi = (int32_t)want; splice(t, wi, (float)(want - wi), t->h.len); t->corr = 0; return; }
    /* a nudge: a twentieth of the error a block, at most 3% of the speed (a small, brief bend, the reel catching up) */
    /* (v0.9: the correction scales the head's speed, so its sign follows the direction: before, a reversed track was
     * pushed the wrong way, drifting until the quarter-second splice caught it) */
    float sp = t->h.spd, asp = fm_maxf(fm_fabsf(sp), 0.25f);
    float c = err * 0.05f / ((float)m * T->inc0 * asp + 1e-9f);
    if (sp < 0.0f) c = -c;
    float lim = err > 0.03f * TAPE_SR || err < -0.03f * TAPE_SR ? 0.06f : 0.03f;   /* (further off, after a spin-up: a little quicker) */
    t->corr = c > lim ? lim : c < -lim ? -lim : c;
}

int tape_jump(Tape *T, int i, float at_steps)
{
    Track *t = &T->t[i];
    float per = (float)t->len0 / (float)T->L0, want = wrapf(at_steps * per, (float)t->h.len);
    int32_t wi = (int32_t)want;
    return splice(t, wi, (float)(want - wi), t->h.len);
}

void tape_start(Tape *T, int i, int32_t wait)
{
    Track *t = &T->t[i];
    t->h.ip = 0; t->h.fp = 0; t->h.len = t->len0; t->h.spd = T->ratio; t->h.left = 0; t->h.g = 1.0f; t->gh.on = 0;
    t->corr = 0; t->wait = wait; t->locked = 1; t->fade = t->fade_t = 1.0f; t->snap = 1;
    /* (v0.11: the play filters emptied too: they held the last of the old tape as it dipped out, and with the gain back
     * at once on the downbeat that came out as a click, a spike a few ms wide, at every print) */
    memset(&t->tone, 0, sizeof t->tone); memset(&t->tone2, 0, sizeof t->tone2); memset(&t->tone3, 0, sizeof t->tone3);
    t->sh_z = 0.0f; t->dc = 0.0f; t->hiss_lp = 0.0f;
    T->len_steps[i] = T->L0;
}

void tape_xfade(Tape *T, int i)
{
    int32_t fb = T->fold / TB, lb = T->t[i].len0 / TB;
    T->xtrk = i; T->xstep = 20; T->xpred = 0;
    T->xfb = (int)(0.25f * TAPE_SR) / TB;           /* (a quarter second at the normal tape: as long as the synth takes to come in) */
    if (T->xfb > XF_BLK) T->xfb = XF_BLK;
    if (T->xfb > fb) T->xfb = (int)fb;
    if (T->xfb > lb / 2) T->xfb = (int)(lb / 2);
    if (T->xfb < 1) T->xtrk = -1;
}

/* (v0.18) an overdub's print: the head isn't stopped, silenced and started again (tape_start: a dip each pass), nor held
 * at x1: it plays on where it is, at its speed, in its direction, drifting, wavering, through the new recording as it's
 * written. The new is the old phrase with the notes played, so where the head crosses the record head it meets nearly
 * the same sound; the first quarter second is crossfaded besides (tape_xfade) */
void tape_start_soft(Tape *T, int i, int32_t wait)
{
    (void)wait;
    T->t[i].fade_t = 1.0f;
}

/* ------------------------------------------------------------------ playing */
static inline float soft(float x)
{
    float a = fm_fabsf(x);
    if (a < 0.6f) return x;
    float y = 0.6f + 0.4f * fm_tanhf((a - 0.6f) * 2.5f);
    return x < 0 ? -y : y;
}

void tape_track(Tape *T, int i, int m)
{
    Track *t = &T->t[i];
    float mv_t = t->locked ? 0.0f : T->movement, ag = T->age;   /* (MOVEMENT glided below: never a jump in the read point) */
    {   /* this block: the tone (the tape's top: with the speed; AGE softens it), wow's next wander, dropouts */
        float sp = fm_fabsf(t->h.spd);
        /* (v0.5, the owner's: AGE more extreme at its top, the top end going much further) */
        float top = 0.31f * TAPE_SR * fm_maxf(sp, 0.25f) * fm_maxf(1.0f - (0.45f * ag * ag + 0.47f * ag * ag * ag * ag) * T->k_dull, 0.06f);
        top = fm_minf(fm_maxf(top, 500.0f), 0.42f * HR);
        if (TAPE_SR >= (float)TAPE_SR_FULL) {
        svf_set(&t->tone, top * 2.0f, 0.54f);    /* (svf_set's rate is SR: twice the cutoff at half the rate) */
        svf_set(&t->tone2, top * 2.0f, 1.31f);
        } else {                                 /* (v0.16: a slower tape: six poles, its images above its top gone) */
            svf_set(&t->tone, top * 2.0f, 0.518f); svf_set(&t->tone2, top * 2.0f, 0.707f); svf_set(&t->tone3, top * 2.0f, 1.932f);
        }   /* (with the first, a Butterworth's four poles: the grain above the
                                                    recording's top taken away, v0.5, the owner's "faint crunchy aliasing") */
        if (t->kin_on) {                         /* (the keys' tone: the tape's top at x1, softened by AGE as it is) */
            float kt = 0.31f * TAPE_SR * fm_maxf(1.0f - (0.45f * ag * ag + 0.47f * ag * ag * ag * ag) * T->k_dull, 0.06f);
            svf_set(&t->ktone, fm_minf(fm_maxf(kt, 500.0f), 0.42f * HR) * 2.0f, 0.62f);
        }
        t->wow_left -= (float)m / HR;
        if (t->wow_left <= 0) { t->wow_t = rng_bi(&t->rng); t->wow_left = 0.6f + 1.4f * rng_f(&t->rng); }
        t->drop_left -= (float)m / HR;
        if (t->drop_left <= 0) {
            t->drop_t = (ag > 0.3f && rng_chance(&t->rng, fm_minf((ag - 0.3f) * 0.9f * T->k_noise, 0.95f))) ? fm_minf(rng_range(&t->rng, 0.15f, 0.7f) * ag * (0.5f + 0.5f * T->k_noise), 0.9f) : 0.0f;
            t->drop_left = t->drop_t > 0 ? rng_range(&t->rng, 0.04f, 0.35f) : rng_range(&t->rng, 0.5f, 3.0f);
        }
    }
    float hiss = ((0.0007f * ag * ag + 0.0026f * ag * ag * ag * ag) * T->k_noise + 0.00004f) * 32000.0f;   /* (v0.5: far more at the top) */
    float shg = t->shelf_g, shg1 = shg + (fm_exp2f(t->shelf_db * 0.16610f) - shg) * 0.05f, dshg = (shg1 - shg) / (float)m;   /* (glided) */
    t->shelf_g = shg1;
    float spd_t = t->locked ? fm_minf(T->ratio, 1.0f) : T->spd[i] * T->ratio;
    float inc = T->inc0 * (1.0f + t->corr);
    float *o = t->out;
    if (t->gain <= 0.0f && t->gain_now <= 0.0f) {   /* silent so far (a print's first notes not come yet): the head still moves,
                                                     * with the clock, so it's in its place when they come */
        int j0 = 0;
        for (; j0 < m && t->wait > 0; j0++, t->wait--) o[j0] = 0;
        for (int j = j0; j < m; j++) { t->h.spd += (spd_t - t->h.spd) * t->glide; head_move(&t->h, t->h.spd * inc); o[j] = 0; }
        if (t->kin_on) for (int j = 0; j < m; j++) t->kout[j] = svf_lp(&t->ktone, t->kin[j]);   /* (the keys still heard) */
        return;
    }
    int j0 = 0;
    for (; j0 < m && t->wait > 0; j0++, t->wait--) {   /* (a print's downbeat not yet: silence, the head waiting) */
        o[j0] = 0;
        if (t->kin_on) t->kout[j0] = svf_lp(&t->ktone, t->kin[j0]) * t->drop;   /* (v0.11: the keys on through it, not
                                                    the last block's samples again) */
    }
    for (int j = j0; j < m; j++) {
        t->h.spd += (spd_t - t->h.spd) * t->glide;           /* the reel's inertia: ~20 ms to a new speed (through zero to reverse; a
                                                             * STOP key's brake slower) */
        t->wow_v += (t->wow_t - t->wow_v) * 0.00008f;
        t->fl_ph += t->fl_hz * (1.0f / HR); if (t->fl_ph >= 1.0f) t->fl_ph -= 1.0f;
        float sp = t->h.spd < 0 ? -t->h.spd : t->h.spd;
        t->mv += (mv_t - t->mv) * 0.0005f;       /* (~90 ms) */
        float d = 0.0f;
        if (t->mv > 1e-4f) d = (t->wow_v * 0.0045f * t->mv * t->mv * T->k_wow + sine_c(t->fl_ph) * 0.00028f * t->mv * T->k_flutter) * (float)TAPE_SR * sp;
        if (t->frz) {                            /* frozen: back to near where it froze each time it has run its half second
                                                    (before this sample's reads: spliced after them, the old head counted twice) */
            t->frz_run += fm_fabsf(t->h.spd * inc);
            if (t->frz_run >= FRZ_W && splice_n(t, t->frz_a, 0.0f, t->h.len, FRZ_X)) {
                t->frz_rng = t->frz_rng * 1664525u + 1013904223u;
                int32_t jit = (int32_t)(((float)(t->frz_rng >> 20) * (1.0f / 2048.0f) - 1.0f) * FRZ_R);
                t->h.ip = t->frz_a + jit;        /* (anywhere around the freeze point) */
                while (t->h.ip < 0) t->h.ip += t->h.len;
                while (t->h.ip >= t->h.len) t->h.ip -= t->h.len;
                t->frz_run = 0;
            }
        }
        float x = head_read(t, &t->h, d);
        if (t->ovd && t->rec) {                  /* (v0.18) an overdub printing under a head at its own speed: where it crosses
                                                    the edge of what's written (the new against the old, or the folded against
                                                    the not yet), the two nearly the same but not quite: the step there taken
                                                    out over ~2 ms, so it never clicks */
            int32_t len0 = t->len0, fr = t->rn <= len0 ? t->written : ((t->rn - len0) / TB) * TB;
            int32_t dd = t->h.ip - fr;
            if (dd > len0 / 2) dd -= len0;
            if (dd < -len0 / 2) dd += len0;
            int side = dd >= 0;
            if (side != t->dk_side && dd < 3 * TB && dd > -3 * TB) t->dk_c += t->dk_last - x;
            t->dk_side = side;
        }
        if (t->dk_c != 0.0f) { x += t->dk_c; t->dk_c *= 0.94f; if (t->dk_c < 0.5f && t->dk_c > -0.5f) t->dk_c = 0.0f; }
        t->dk_last = x;
        if (x != x || d != d) t->dg_n[0]++;      /* (the test build's) */
        if (j == j0) { t->dg_d = d; t->dg_x = x; }
        if (t->h.left > 0) { x *= sine_c(t->h.g * 0.25f); t->h.g += t->h.gd; t->h.left--; }
        head_move(&t->h, t->h.spd * inc);
        if (t->gh.on) {
            t->gh.spd += (spd_t - t->gh.spd) * t->glide;
            float y = head_read(t, &t->gh, d);
            x += y * sine_c(0.25f + (1.0f - t->gh.g) * 0.25f);
            t->gh.g += t->gh.gd; head_move(&t->gh, t->gh.spd * inc);
            if (--t->gh.left <= 0) t->gh.on = 0;
        }
        x = svf_lp(&t->tone2, svf_lp(&t->tone, x * (1.0f / 32000.0f)));
        if (TAPE_SR < (float)TAPE_SR_FULL) x = svf_lp(&t->tone3, x);
        x *= 32000.0f;
        if (x != x) t->dg_n[1]++;
        shg += dshg; t->sh_z += 0.35f * (x - t->sh_z); x = t->sh_z + shg * (x - t->sh_z);   /* (the top cut: ~1.5 kHz up) */
        t->dc += 0.0014f * (x - t->dc); x -= t->dc;   /* (DC out, ~5 Hz: a head slowing to a stop holds no step) */
        t->drop += ((1.0f - t->drop_t) - t->drop) * 0.003f;
        x *= t->drop;
        if (t->kin_on) t->kout[j] = svf_lp(&t->ktone, t->kin[j]) * t->drop;   /* (the keys' notes: AGE's top as at x1,
                                                    the dropouts; the level, pan, sends, glue and chorus in tape_mix) */
        float nz = rng_bi(&t->rng);
        t->hiss_lp += 0.35f * (nz - t->hiss_lp);
        o[j] = x + (nz - 0.6f * t->hiss_lp) * hiss;
        if (o[j] != o[j]) t->dg_n[2]++;
        if (!(fm_fabsf(o[j]) < 1e6f)) {          /* (v0.18.1, a safety net: a filter gone bad, NaN or running away, is
                                                    emptied, not left to silence the track for good) */
            t->tone.ic1 = t->tone.ic2 = t->tone2.ic1 = t->tone2.ic2 = t->tone3.ic1 = t->tone3.ic2 = 0.0f;
            t->ktone.ic1 = t->ktone.ic2 = 0.0f;
            t->sh_z = t->dc = t->dk_c = t->dk_last = t->hiss_lp = 0.0f;
            o[j] = 0.0f; t->kout[j] = 0.0f; t->dg_heal++;
        }
        { float a = fm_fabsf(o[j]); if (j == j0) t->dg_pk = a; else if (a > t->dg_pk) t->dg_pk = a; }
    }
}

/* the mix back up to 44.1 kHz: a halfband filter, 31 taps (flat to 9 kHz, images 48 dB down), then the soft limiter */
static const float HB[16] = { -0.008965333f, 0.014119581f, -0.024814566f, 0.040966308f, -0.065911528f, 0.108373589f, -0.200371838f,
    0.632604582f, 0.632604582f, -0.200371838f, 0.108373589f, -0.065911528f, 0.040966308f, -0.024814566f, 0.014119581f, -0.008965333f };

void tape_mix(Tape *T, float *L, float *R, int n)
{
    int m = n / 2;
    float mv = T->movement, ag = T->age;
    float glue = fm_minf(ag * T->k_glue, 1.6f), dr = 1.0f + 2.5f * glue, dri = 1.0f / (0.4f + 0.6f * dr), bl = 0.06f * ag * T->k_bleed, inv_m = 1.0f / (float)m;
    float gl[NTRK], gr[NTRK], dgl[NTRK], dgr[NTRK];
    float kgl[NTRK], kgr[NTRK], dkl[NTRK], dkr[NTRK];
    for (int i = 0; i < NTRK; i++) {             /* each track's level x pan (constant power) x its balance, glided */
        Track *t = &T->t[i];
        /* its balance glided: quickly while it prints (finding its level), over a second or two when it changes after */
        if (t->gain_now <= 0.0f) t->gain_now = t->gain;
        else t->gain_now += (t->gain - t->gain_now) * (T->printing ? 0.05f : 0.006f);
        t->fade += t->fade_t > t->fade ? fm_minf(t->fade_t - t->fade, 0.25f) : fm_maxf(t->fade_t - t->fade, -0.25f);   /* (~25 ms) */
        {   float mt = 1.0f - T->mute[i];        /* muted: out over ~25 ms, back in the same */
            T->mute_now[i] += mt > T->mute_now[i] ? fm_minf(mt - T->mute_now[i], 0.25f) : fm_maxf(mt - T->mute_now[i], -0.25f); }
        float pg = (T->pan[i] + 1.0f) * 0.125f, g = T->level[i] * T->level[i] * t->gain_now * t->fade * T->mute_now[i] * (1.0f / 32000.0f);
        float tl = g * sine_c(0.25f + pg), tr = g * sine_c(pg);
        if (t->snap) { T->g_l[i] = tl; T->g_r[i] = tr; t->snap = 0; }
        gl[i] = T->g_l[i]; gr[i] = T->g_r[i]; dgl[i] = (tl - T->g_l[i]) * inv_m; dgr[i] = (tr - T->g_r[i]) * inv_m;
        T->g_l[i] = tl; T->g_r[i] = tr;
        float kg = 0.55f * T->level[i] * T->level[i] * T->mute_now[i];   /* (the keys: v0.9's level beside the tape) */
        kgl[i] = T->kg_l[i]; kgr[i] = T->kg_r[i]; T->kg_l[i] = kg * sine_c(0.25f + pg); T->kg_r[i] = kg * sine_c(pg);
        dkl[i] = (T->kg_l[i] - kgl[i]) * inv_m; dkr[i] = (T->kg_r[i] - kgr[i]) * inv_m;
    }
    float cg0 = T->comp_g, cg1 = 1.0f;
    if (glue > 0.01f && T->comp_env > 0.18f) cg1 = fm_powf(0.18f / T->comp_env, 0.5f * glue);
    float dcg = (cg1 - cg0) * inv_m; T->comp_g = cg1;
    static float hl[HBLK], hr[HBLK];             /* (static: not on the audio interrupt's small stack) */
    float lv = 0, e_dry = 0, e_wet = 0;
    float srv[NTRK], sec[NTRK], rv0 = T->rv_now, ec0 = T->ec_now, dy[NTRK], ddy[NTRK];
    T->rv_now += (T->rv_amt - T->rv_now) * 0.05f; T->ec_now += (T->ec_amt - T->ec_now) * 0.05f;
    T->ec_now_push += (T->ec_push - T->ec_now_push) * 0.05f;   /* (v0.13: full wet, the repeats made up to where the dry was) */   /* (glided a block at a time,) */
    for (int i = 0; i < NTRK; i++) { dy[i] = T->dry_now[i]; T->dry_now[i] += (T->rv_dry[i] - T->dry_now[i]) * 0.05f; ddy[i] = (T->dry_now[i] - dy[i]) * inv_m; }
    float drv = (T->rv_now - rv0) * inv_m, dec = (T->ec_now - ec0) * inv_m;   /* (ramped through it) */
    for (int i = 0; i < NTRK; i++) { srv[i] = T->snd_rv[i]; sec[i] = T->snd_ec[i]; }
    for (int j = 0; j < m; j++) {
        float sl = 0, sr = 0, rl = 0, rr = 0, ein = 0, xl = 0, xr = 0;   /* (xl, xr: the dry left by full-wet sends) */
        for (int i = 0; i < NTRK; i++) {
            Track *t = &T->t[i];
            float x = t->out[j];
            if (bl > 0) { t->bleed_lp += 0.16f * (T->t[(i + 1) & 3].out[j] + T->t[(i + 3) & 3].out[j] - t->bleed_lp); x += bl * t->bleed_lp; }
            gl[i] += dgl[i]; gr[i] += dgr[i];
            float yl = x * gl[i], yr = x * gr[i];
            if (t->kin_on) { kgl[i] += dkl[i]; kgr[i] += dkr[i]; yl += t->kout[j] * kgl[i]; yr += t->kout[j] * kgr[i]; }
            if (glue > 0.01f) {                  /* glue: the tape squashing, softly (a rational tanh) */
                float u = (yl + yr) * 0.7071f * dr, s = u * (27.0f + u * u) / (27.0f + 9.0f * u * u);
                float k = u != 0.0f ? s / u * dr * dri : 1.0f;
                k = k > 1.5f ? 1.5f : k;
                yl *= k; yr *= k;
                /* (v0.13, the owner's "more dirt at the top end like overdriven tape"): as a tape driven hard, the highs
                 * saturate first (the record pre-emphasis): the track's sound with its top lifted ~9 dB, driven into an
                 * uneven curve (even harmonics too), and the grit that makes heard over it, its harshest top softened */
                float z = (yl + yr) * 0.7071f;
                T->gd_hp[i] += 0.51f * (z - T->gd_hp[i]);
                { float az = fm_fabsf(z); T->gd_env[i] += (az - T->gd_env[i]) * (az > T->gd_env[i] ? 0.03f : 0.0008f); }   /* (quick up: a note
                                                    out of silence not driven as if it were quiet) */
                float pre = z + 2.0f * (z - T->gd_hp[i]), D = 1.0f / fm_maxf(T->gd_env[i], 0.004f) * (0.6f + 1.2f * glue), v = pre * D;
                float vb = v + 0.3f, sb = vb * (27.0f + vb * vb) / (27.0f + 9.0f * vb * vb);   /* (driven by the track's own level: as hard
                                                    on a quiet pad as on a loud one; uneven: even harmonics too) */
                float h1 = sb - T->gd_h1[i]; T->gd_h1[i] += 0.51f * h1;   /* (two one-pole high-passes ~2.5 kHz: the grit, */
                float h2 = h1 - T->gd_h2[i]; T->gd_h2[i] += 0.51f * h2;   /*  not the body) */
                T->gd_lp[i] += 0.6f * (h2 - T->gd_lp[i]);                 /* (its harshest top softened, ~6 kHz) */
                float dg = fm_minf(glue, 1.6f) * 0.75f * T->gd_env[i] * T->gd_lp[i];
                yl += dg * 0.7071f; yr += dg * 0.7071f;
            }
            sl += yl; sr += yr; dy[i] += ddy[i]; xl += yl * dy[i]; xr += yr * dy[i];
            rl += yl * srv[i]; rr += yr * srv[i]; ein += (yl + yr) * sec[i];
        }
        float lvl = fm_fabsf(sl) + fm_fabsf(sr);
        T->comp_env += (lvl - T->comp_env) * (lvl > T->comp_env ? 0.0016f : 0.0001f);
        lv += lvl;
        cg0 += dcg; sl *= cg0; sr *= cg0;
        {   /* the space: the sends (after the glue, before the bus squeeze) into the reverb and the echo, back in here so
             * MOVEMENT's chorus and the bass-mono below take them too */
            float ol, orr; rv0 += drv; ec0 += dec;
            space_tick(&T->sp, (rl + T->key_rv[0][j]) * rv0, (rr + T->key_rv[1][j]) * rv0, (ein + T->key_ec[j]) * 0.5f * ec0 * (1.0f + 0.6f * T->ec_now_push), T->ec_d, T->ec_fb, &ol, &orr);
            e_dry += sl * sl + sr * sr; e_wet += T->sp.wl * T->sp.wl + T->sp.wr * T->sp.wr;
            sl = xl * cg0 + ol; sr = xr * cg0 + orr;   /* (a send past halfway: its track's dry fading out, all reverb at 100) */
        }
        T->ch_mv += (mv - T->ch_mv) * 0.0005f;   /* (glided: the chorus fading in and out, never switched) */
        {                                        /* chorus: MOVEMENT's third part, two modulated taps 7-13 ms (always running,
                                                  * so its line holds the sound when it comes in) */
            T->ch_buf[0][T->ch_w] = sl; T->ch_buf[1][T->ch_w] = sr;
            T->ch_ph += 0.43f / HR; if (T->ch_ph >= 1.0f) T->ch_ph -= 1.0f;
            float wet[2];
            for (int c = 0; c < 2; c++) {
                float dl = (10.0f + 3.0f * sine_c(T->ch_ph + 0.5f * (float)c)) * 0.001f * HR;
                float pos = (float)T->ch_w - dl; if (pos < 0) pos += 512.0f;
                int a = (int)pos; float f = pos - (float)a; a &= 511; int b = (a + 1) & 511;   /* (v0.14: pos a hair under 0 wraps to 512.0 in float: one past the end) */
                wet[c] = T->ch_buf[c][a] + (T->ch_buf[c][b] - T->ch_buf[c][a]) * f;
            }
            T->ch_w = (T->ch_w + 1) & 511;
            float mm = fm_minf(0.5f * T->ch_mv * T->k_chorus, 0.75f);
            sl = sl * (1.0f - 0.3f * mm) + wet[1] * mm; sr = sr * (1.0f - 0.3f * mm) + wet[0] * mm;
        }
        /* the bass mono and centred: the sides high-passed at ~120 Hz (two one-poles) */
        float mid = 0.5f * (sl + sr), side = 0.5f * (sl - sr);
        T->ms_hp[0] += 0.0342f * (side - T->ms_hp[0]); side -= T->ms_hp[0];
        T->ms_hp[1] += 0.0342f * (side - T->ms_hp[1]); side -= T->ms_hp[1];
        hl[j] = mid + side; hr[j] = mid - side;
    }
    T->out_lvl = lv * inv_m;
    {   /* REVERB past 50: its return brought up to where the dry tracks were (over ~0.6 s), so full wet is as loud as dry */
        T->env_dry += (e_dry * inv_m - T->env_dry) * 0.01f; T->env_wet += (e_wet * inv_m - T->env_wet) * 0.01f;
        float match = T->env_wet > 1e-9f ? fm_sqrtf(T->env_dry / T->env_wet) : 1.1f;
        match = fm_minf(fm_maxf(match, 0.5f), 4.0f);
        T->sp.ret = 1.1f * T->sp.sz_g + (match - 1.1f * T->sp.sz_g) * T->rv_push;   /* (v0.13: SIZE kept level, sz_g; full wet made up as before) */
    }
    for (int j = 0; j < m; j++) {
        int w = T->up_w = (T->up_w + 15) & 15;   /* (each input written twice, 16 apart: the last 16 in one run) */
        T->up[0][w] = T->up[0][w + 16] = hl[j]; T->up[1][w] = T->up[1][w + 16] = hr[j];
        const float *xl = T->up[0] + w, *xr = T->up[1] + w;
        float al = 0, ar = 0;
        for (int k = 0; k < 16; k++) { al += HB[k] * xl[k]; ar += HB[k] * xr[k]; }
        L[2 * j] = soft(xl[8]); R[2 * j] = soft(xr[8]);
        L[2 * j + 1] = soft(al); R[2 * j + 1] = soft(ar);
    }
}
