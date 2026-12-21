/* SPDX-License-Identifier: MPL-2.0f */
/* Wavers: the engine. See engine.h. */
#include "engine.h"
#undef TAPE_SR
#define TAPE_SR (e->T.sr)                /* (v0.16.1: through the Tape, never the global: see Tape.sr) */

static float u(int v) { return (float)v * 0.01f; }
#define RV_W 0.5f                         /* the reverb's send at REVERB 50 (35 sounds as v0.4's) */
static float wrapf(float x, float m) { float k = x - m * fm_floorf(x / m); return k < 0 ? k + m : k >= m ? k - m : k; }

/* MOOD: the whole tape's speed. 12 o'clock x1; right, up to x2; left, down through x1/2 and x1/4 to a stop at a quarter
 * and on into reverse, -x1 at the end. Following or leading a clock it steps through the clock's own divisions (no
 * stop); on its own clock (INT) a smooth sweep */
float mood_speed(int mood, int quant, int mode)
{
    /* (v0.5, the owner's: fully left -x2, as fully right is x2; 25 to 50 as it was, so saved patches there sound the same) */
    float s;
    if (mood >= 50) s = fm_exp2f((float)(mood - 50) * 0.02f);
    else if (mood >= 25) s = 1.0f - (float)(50 - mood) * 0.04f;
    else { float k = (float)(25 - mood) * 0.04f; s = -2.0f * k * fm_sqrtf(k); }
    if (mode == 1) {                             /* NOTES (v0.6, the owner's: in tune to play along): whole semitones */
        float a = fm_fabsf(s);
        if (a < 0.06f) return 0.0f;
        float st = fm_floorf(12.0f * fm_log2f(a) + 0.5f);
        return (s < 0 ? -1.0f : 1.0f) * fm_exp2f(st * (1.0f / 12.0f));
    }
    if (mode == 2) {                             /* OCTAVES: x2, x1, x1/2, x1/4 and reversed */
        float a = fm_fabsf(s);
        if (a < 0.125f) return 0.0f;
        float o = fm_floorf(fm_log2f(a) + 0.5f);
        return (s < 0 ? -1.0f : 1.0f) * fm_exp2f(o);
    }
    if (quant) {
        static const float Q[8] = { -2.0f, -1.0f, -0.5f, -0.25f, 0.25f, 0.5f, 1.0f, 2.0f };
        float best = 1.0f, bd = 99.0f;
        for (int i = 0; i < 8; i++) { float d = fm_fabsf(Q[i] - s); if (d < bd) { bd = d; best = Q[i]; } }
        s = best;
    }
    return s;
}

/* (v0.13, the owner's: "I thought it would just be transposing by a note": on NOTES every click a semitone, on OCTAVES
 * an octave. The knob's FREE curve (0..100) is coarse below x1: a click there was over a semitone, so -12 and -24 had no
 * place. The place is kept in the patch; a patch saved before keeps the speed its mood gave) */
float cut_hz(int which, float u)
{
    float h = (u - 0.5f) * 2.0f;
    if (which == 1) return h >= 0.0f ? 4500.0f + 500.0f * h : 4500.0f * fm_powf(400.0f / 4500.0f, -h);
    float mid = which == 0 ? 140.0f : 110.0f, hi = which == 0 ? 1200.0f : 1500.0f;
    return h >= 0.0f ? mid * fm_powf(hi / mid, h) : mid * fm_powf(30.0f / mid, -h);
}

/* (v0.19, the owner's: "musical like circle of fifths ... so the jumps are easy to sound good") FIFTHS: only the tape
 * moved to the key's root, fourth or fifth, in any octave: down two octaves, then a fifth, a fourth, an octave, a fifth,
 * a fourth below, as recorded, a fourth, a fifth, an octave above. The jumps move as I, IV and V do, each key sharing
 * six notes with the original, so anything else playing in the key still fits. A true circle of fifths would walk the
 * tape through all twelve keys: not taken */
static const int8_t FIFTHS[10] = { -24, -19, -17, -12, -7, -5, 0, 5, 7, 12 };
int spd_npos(int mode) { return mode == 1 ? 74 : mode == 2 ? 8 : mode == 3 ? 20 : 0; }
float spd_pos_speed(int mode, int pos)
{
    if (mode == 3) {                             /* (reversed: +12 at 0 down to -24 at 9; forwards -24 at 10 up to +12 at 19) */
        pos = pos < 0 ? 0 : pos > 19 ? 19 : pos;
        if (pos < 10) return -fm_exp2f((float)FIFTHS[9 - pos] * (1.0f / 12.0f));
        return fm_exp2f((float)FIFTHS[pos - 10] * (1.0f / 12.0f));
    }
    if (mode == 2) { static const float O[8] = { -2.0f, -1.0f, -0.5f, -0.25f, 0.25f, 0.5f, 1.0f, 2.0f }; return O[pos < 0 ? 0 : pos > 7 ? 7 : pos]; }
    pos = pos < 0 ? 0 : pos > 73 ? 73 : pos;
    if (pos < 37) return -fm_exp2f((float)(12 - pos) * (1.0f / 12.0f));   /* (reversed: +12 at 0, -24 at 36) */
    return fm_exp2f((float)(pos - 37 - 24) * (1.0f / 12.0f));             /* (forwards: -24 at 37, +12 at 73) */
}
int spd_pos_of(int mode, float s)
{
    int n = spd_npos(mode), best = 0; float bd = 1e9f;
    for (int i = 0; i < n; i++) {
        float q = spd_pos_speed(mode, i), d = (q < 0) != (s < 0) ? 100.0f : fm_fabsf(fm_log2f(fm_fabsf(q)) - fm_log2f(fm_maxf(fm_fabsf(s), 0.01f)));
        if (d < bd) { bd = d; best = i; }
    }
    return best;
}
int mood_of_speed(float s)
{
    float m;
    if (s >= 1.0f) m = 50.0f + 50.0f * fm_log2f(fm_minf(s, 2.0f));
    else if (s >= 0.0f) m = 50.0f - (1.0f - s) * 25.0f;
    else { float k = fm_powf(fm_minf(-s, 2.0f) * 0.5f, 0.6666667f); m = 25.0f - k * 25.0f; }
    int v = (int)(m + 0.5f);
    return v < 0 ? 0 : v > 100 ? 100 : v;
}
float patch_speed(const Patch *p, int quant)
{
    int mode = p->ext[EXT_SPDQ] % NUM_SPDQ;
    if (mode && p->ext[EXT_SPDPOS]) return spd_pos_speed(mode, p->ext[EXT_SPDPOS] - 1);
    if (mode == 3) { float s = mood_speed(p->mood, 0, 0); return fm_fabsf(s) < 0.06f ? 0.0f : spd_pos_speed(3, spd_pos_of(3, s)); }
    return mood_speed(p->mood, quant, mode);
}

void engine_init(Engine *e, const Patch *p, uint8_t *tape_mem, uint32_t tape_bytes)
{
    memset(e, 0, sizeof *e);
    e->p = p;
    for (int k = 0; k < KEY_POLY; k++) e->dub_open[k].trk = -1;   /* (v0.18: no OVERDUB note held) */
    for (int t = 0; t < NTRK; t++) e->cap_s0[t] = -1.0f;
    tape_init(&e->T, tape_mem, tape_bytes);
    kick_init();
    e->bpm = (float)(40 + p->tempo); e->print_bpm = e->bpm;
    e->mood_spd = 1.0f; e->playing = 1;
    e->pstep_s = 15.0f / e->bpm;
    tape_set_rate(&e->T, patch_tape_sr(p));      /* (v0.16: PRINT's speed) */
    tape_layout(&e->T, p->bars * 16, e->pstep_s);
    /* (the clock starts just before the bar, so the first print's downbeat is the first bar line: no wait) */
    e->step = -(((float)TAPE_LAG / TAPE_SR + FADE_S) / e->pstep_s + 0.02f);
    rng_seed(&e->lp_rng, 0xD21F7u);
    for (int i = 0; i < 4; i++) e->fx_amt[i] = 1.0f;
    for (int i = 0; i < NTRK; i++) e->last_spd[i] = p->spd[i];
}

void (*wv_print_hook)(int t, float *buf, int n, int32_t at, int32_t loop_end);

float engine_fit_s(const Engine *e) { return (float)tape_cap_samples(&e->T) / patch_tape_sr(e->p); }   /* (at the patch's PRINT speed: the next print's) */

void engine_print(Engine *e, uint32_t mask, int relayout)
{
    e->preq_mask = mask; e->preq_relayout = relayout;
    __asm__ volatile("" ::: "memory");
    e->preq = 1;
}

void engine_key(Engine *e, int on, int trk, int note, int vel)
{
    uint32_t w = e->key_w;
    if (w - e->key_r >= 32u) return;
    e->key_in[w % 32u] = (uint32_t)(on & 1) | (uint32_t)(trk & 3) << 1 | (uint32_t)(note & 127) << 8 | (uint32_t)(vel & 127) << 16;
    __asm__ volatile("" ::: "memory");
    e->key_w = w + 1u;
}

void engine_perf_speed(Engine *e, int trk, int dir)
{
    int t = trk & 3, i = (int)e->p->spd[t] % NUM_SPEEDS + e->poff[t] - dir;   /* (the index runs x2 .. -x2: up is down it) */
    if (i < 0 || i >= NUM_SPEEDS) return;
    e->poff[t] = (int8_t)(e->poff[t] - dir); e->pel[t] = 0; e->pret[t] = 0;
}

int engine_speed_now(const Engine *e, int trk)
{
    int i = (int)e->p->spd[trk & 3] % NUM_SPEEDS + e->poff[trk & 3];
    return i < 0 ? 0 : i >= NUM_SPEEDS ? NUM_SPEEDS - 1 : i;
}

void engine_freeze(Engine *e) { e->frz_req = 1; }

/* (v0.18) OVERDUB's notes gone from these tracks: REC, SEL + REC (a new phrase), HOME + REC (the notes alone: the track
 * printed again, at the next loop's start, with its phrase only) */
void engine_dub_clear(Engine *e, uint32_t mask, int reprint)
{
    e->dub_clr |= (mask & 0xFu) | (reprint ? (mask & 0xFu) << 4 : 0u);   /* (done in the audio's own time: engine_block_begin) */
}
static void dub_clear_now(Engine *e)
{
    uint32_t m = e->dub_clr;
    if (!m) return;
    e->dub_clr = 0;
    for (int t = 0; t < NTRK; t++) if (m >> t & 1u) { e->ndub[t] = 0; e->ncap[t] = 0; e->cap_add[t] = 0; e->cap_s0[t] = -1.0f; e->dub_req &= ~(1u << t); }
    for (int k = 0; k < KEY_POLY; k++) if (e->dub_open[k].trk >= 0 && (m >> e->dub_open[k].trk & 1u)) e->dub_open[k].trk = -1;
    e->dub_req |= m >> 4 & 0xFu;                 /* (HOME + REC: printed again with its phrase alone) */
    e->dub_done |= m & 0xFu;
}

void engine_all_off(Engine *e)
{
    for (int i = 0; i < KEY_POLY; i++) if (e->kv[i].on) voice_release(&e->kv[i]);
}

/* ------------------------------------------------------------------ the print */
static void print_synth_start(Engine *e, float synth_at, int n)
{
    e->pp = *e->p;
    int relayout = e->preq_relayout;
    if (e->pmask == 0xFu && patch_tape_sr(&e->pp) != TAPE_SR) relayout = 1;   /* (v0.16: PRINT's speed changed: every
                                                  track has dipped out, the tape's rate changes here, before anything's written) */
    if (relayout) {
        tape_set_rate(&e->T, patch_tape_sr(&e->pp));
        e->print_bpm = e->bpm; e->pstep_s = 15.0f / e->print_bpm;
        int bars = e->pp.bars, fit = patch_bars_fit(&e->pp, engine_fit_s(e), e->print_bpm);
        if (bars > fit) bars = fit;
        tape_layout(&e->T, bars * 16, e->pstep_s);
    }
    phrases_make(&e->rc, &e->pp, e->T.L0 / 16);
    for (int t = 0; t < NTRK; t++) if (e->pmask >> t & 1u) {
        e->npdub[t] = e->ndub[t];                /* (v0.18) OVERDUB's notes: this print's copy (a pass kept meanwhile waits) */
        for (int k = 0; k < e->ndub[t]; k++) e->pdub[t][k] = e->dub[t][k];
        e->T.t[t].keepg = e->pnodip && e->T.t[t].gain > 0.0f;   /* (an overdub's: its level kept, not found again from the first notes) */
        e->T.t[t].ovd = e->pnodip; e->T.t[t].dk_side = -1;   /* (and the head playing on through it: tape_track) */
        for (int v = 0; v < 4; v++) e->pv[t][v].on = 0;
        e->pv_last[t] = -1; e->poff[t] = 0; e->pret[t] = 0;   /* (a speed key's step: gone with the new print) */
        e->T.t[t].pre = t == TR_KICK && !e->rc.drone ? 1.0f : 2.2f;   /* (into the tape: After Images' voices ~ -20 dBFS) */
    }
    for (int t = 0; t < NTRK; t++) if (e->pmask >> t & 1u) tape_freeze(&e->T, t, 0);   /* (a print: not frozen) */
    if (e->pmask == 0xFu) { e->frozen = 0; e->frz_rel = 0; }
    e->T.lift_db[TR_KICK] = e->rc.drone ? 0.0f : 3.0f;   /* (the owner's: the kicks too soft under the balance) */
    print_begin(&e->T, e->pmask, 0.22f * u(e->pp.age) * u(patch_char(&e->pp, EXT_BLEED, 50)) * 2.0f, relayout);
    if (e->pnodip) for (int t = 0; t < NTRK; t++) if (e->pmask >> t & 1u) { tape_xfade(&e->T, t); break; }   /* (v0.18) */
    e->psmp = -(int32_t)((synth_at - e->step) * (float)e->pstep_s * SR);
    if (e->psmp < -n) e->psmp = -n;
    if (e->psmp > 0) e->psmp = 0;
    e->pstate = 2;
    e->prints++;
}

/* one track's synth: n samples into pbuf, its notes started on their samples (none past the loop's end: what sounds
 * then rings on, the tail the record head folds onto the loop's start) */
static void print_synth(Engine *e, int t, int n)
{
    float *o = e->pbuf[t];
    const Phrase *ph = &e->rc.ph[t];
    float step_smp = (float)e->pstep_s * SR;
    int32_t loop_end = (int32_t)(step_smp * e->T.L0);
    for (int j = 0; j < n; j++) o[j] = 0;
    int drum = t == TR_KICK && !e->rc.drone;
    for (int k = 0; k < n; k += BLK) {
        int32_t t0 = e->psmp + k;
        if (t0 + BLK <= 0) continue;
        int from = t0 < 0 ? -t0 : 0;
        for (int ev = 0; ev < ph->n + e->npdub[t]; ev++) {
            int32_t at; int ev_note; float ev_len, vel;
            if (ev < ph->n) {
                int st = ph->ev[ev].step;        /* (v0.14) the swing: the and of each beat late, the sixteenths between by half */
                at = (int32_t)(((float)st + ((st & 3) == 2 ? e->rc.swing : st & 1 ? 0.5f * e->rc.swing : 0.0f)) * step_smp + 0.5f);
                ev_note = ph->ev[ev].note; ev_len = (float)ph->ev[ev].len; vel = (float)ph->ev[ev].vel / 127.0f;
            } else {                             /* (v0.18) OVERDUB's: the notes played on the keys, where they were played */
                const DubEv *d = &e->pdub[t][ev - ph->n];
                at = (int32_t)((float)d->pos * (1.0f / 16.0f) * step_smp + 0.5f);
                ev_note = d->note; ev_len = (float)d->len * (1.0f / 16.0f); vel = (float)d->vel / 127.0f;
            }
            if (at < t0 || at >= t0 + BLK || at >= loop_end) continue;
            int off = (int)(at - t0);
            if (drum) {
                Kick *kk = &e->pk[e->pk_next++ & 1];
                kick_start(kk, e->rc.kick, 60.0f, vel,   /* (v0.13: Expectation Reality's drums are tuned from 60: 33 put the kick's body at 8-14 Hz, felt by
                                                    nothing, the owner's "virtually inaudible") */
                           e->rc.kweight, e->rc.ktone, e->pp.seed * 31u + (uint32_t)ev);
                float tmp[BLK]; for (int j = 0; j < BLK; j++) tmp[j] = 0;
                kick_render(kk, tmp, BLK - off);         /* (from its own sample on, this control step) */
                for (int j = off; j < BLK; j++) o[k + j] += tmp[j - off];
                ((uint8_t *)kk)[sizeof(Kick) - 1] = 1;   /* (marks it begun this step: not rendered again below) */
            } else {
                Voice *v = e->pv[t]; int s = e->pv_next[t] & 3, gl = e->pp.ext[EXT_GLIDE + t], lg = e->pv_last[t];
                float dur = ev_len * e->pstep_s;
                /* a glide dealt (the owner's legato): a note that comes while the last still sounds (or within a step of
                 * its end) slides there on the same voice, its envelope carried on, not started again */
                if (gl && t >= TR_MELODY && lg >= 0 && v[lg].on && v[lg].hold > -e->pstep_s && ev_note != v[lg].note) {
                    s = lg;
                    if (off > 0 && v[s].id != 255) {     /* (v0.11: the sounding note's own samples before the glide, this step:
                                                    it was skipped below as begun, a gap of up to 0.7 ms at every glide) */
                        float L0[BLK], R0[BLK];
                        for (int j = 0; j < off; j++) L0[j] = R0[j] = 0;
                        voice_render(&v[s], L0, R0, off);
                        for (int j = from; j < off; j++) o[k + j] += 0.5f * (L0[j] + R0[j]);
                    }
                    voice_glide(&v[s], ev_note, vel, dur, BLK_S * 3.0f / (0.03f + 0.004f * (float)gl));
                } else {
                    e->pv_next[t]++;
                    /* (v0.11) a free voice; if none, the quietest, faded out over the samples before the new note this
                     * step (it was taken in turn, however loud: a pad's release cut off, up to -15 dB, a thump on the tape) */
                    s = -1;
                    for (int i = 0; i < 4; i++) if (!v[i].on) { s = i; break; }
                    if (s < 0) {
                        s = 0;
                        for (int i = 1; i < 4; i++) if (v[i].env < v[s].env) s = i;
                        if (off > 0 && v[s].id != 255) {
                            float L0[BLK], R0[BLK];
                            for (int j = 0; j < off; j++) L0[j] = R0[j] = 0;
                            v[s].kill = 1; voice_render(&v[s], L0, R0, off);
                            for (int j = from; j < off; j++) o[k + j] += 0.5f * (L0[j] + R0[j]);
                        }
                    }
                    voice_start(&v[s], &e->rc.snd[t], ev_note, vel, dur, 0.0f, 0.0f, e->pp.seed * 31u + (uint32_t)ev);
                }
                e->pv_last[t] = s;
                float L[BLK], R[BLK];
                for (int j = 0; j < BLK; j++) L[j] = R[j] = 0;
                voice_render(&v[s], L + off, R + off, BLK - off);
                for (int j = off; j < BLK; j++) o[k + j] += 0.5f * (L[j] + R[j]);
                v[s].kill = 0; ((uint8_t *)&v[s].kill)[0] = 0;
                e->pv_next[t] |= 0;
                e->pv[t][s].id = 255;                    /* (begun this step: not rendered again below) */
            }
        }
        float L[BLK], R[BLK];
        if (drum) {
            for (int q = 0; q < 2; q++) {
                uint8_t *mark = &((uint8_t *)&e->pk[q])[sizeof(Kick) - 1];
                if (*mark) { *mark = 0; continue; }
                float tmp[BLK]; for (int j = 0; j < BLK; j++) tmp[j] = 0;
                if (kick_render(&e->pk[q], tmp, BLK)) for (int j = from; j < BLK; j++) o[k + j] += tmp[j];
            }
        } else {
            for (int i = 0; i < 4; i++) {
                Voice *v = &e->pv[t][i];
                if (v->id == 255) { v->id = 0; continue; }
                if (!v->on) continue;
                for (int j = 0; j < BLK; j++) L[j] = R[j] = 0;
                voice_render(v, L, R, BLK);
                for (int j = from; j < BLK; j++) o[k + j] += 0.5f * (L[j] + R[j]);
            }
        }
    }
}

/* ------------------------------------------------------------------ the block */
/* ------------------------------------------------------------------ OVERDUB (v0.18, the owner's) */
#define DUB_LEAD_S 0.09f                         /* (a note this close before the loop's start lands on its downbeat) */
static float dub_spd(const Engine *e, int t) { return e->T.spd[t] * e->T.ratio; }   /* (the track's tape, as it plays) */
static int dub_listens(const Engine *e, int t)   /* (at any speed, reversed, drifting: not frozen, the tape not crawling.
                                                  * v0.20, the owner's: with OVERDUB off, SEL held overdubs too, adding) */
{
    return (e->overdub || e->dub_add) && e->playing && !e->frozen && e->T.L0 > 0 && e->T.t[t].len0 > 0 && fm_fabsf(dub_spd(e, t)) > 0.05f;
}
/* a note caught where it was played on the tape (the place the track's head was reading, so it lands where it was heard
 * at any speed, in either direction, drifting), and at the pitch it was heard: the tape's speed taken off it (a track
 * at x2 gets it an octave down, which the tape lifts back). Reversed, it goes on forwards from that place, so the tape
 * plays it backwards: swelling up to its attack just as it was played, as on a real tape played the other way */
static void dub_close(Engine *e, int i);
static void dub_key(Engine *e, int on, int t, int note, int vel, int ko)
{
    if (on) {
        if (!dub_listens(e, t) || e->ncap[t] >= DUB_MAX) return;
        const Track *tr = &e->T.t[t];
        float r = dub_spd(e, t), ar = fm_fabsf(r), L0 = (float)e->T.L0, len0 = (float)tr->len0;
        float pos = wrapf((float)tr->h.ip + tr->h.fp, len0) / len0 * L0;   /* (steps of the recording) */
        if (r > 0.0f && pos >= L0 - DUB_LEAD_S / (15.0f / e->bpm) * ar) pos = 0.0f;   /* (just before the loop's start: on its downbeat) */
        if (e->cap_s0[t] < 0.0f) e->cap_s0[t] = e->step;   /* (a pass is a loop's length from its first note: a phrase played
                                                    over the loop's start is caught whole, not cut in two) */
        float np = (float)note + e->key_st - (float)ko - 12.0f * fm_log2f(ar);   /* (as heard, less the tape's own speed) */
        int ni = (int)fm_floorf(np + 0.5f); if (ni < 12) ni = 12; if (ni > 120) ni = 120;
        int k = e->ncap[t]++;
        DubEv *d = &e->cap[t][k];
        d->pos = (uint16_t)(pos * 16.0f + 0.5f); d->len = 16; d->note = (int8_t)ni; d->vel = (uint8_t)vel;
        if (e->dub_add) e->cap_add[t] = 1;
        int s = 0;                               /* (held: measured when it's let go) */
        for (int i = 0; i < KEY_POLY; i++) if (e->dub_open[i].trk < 0) { s = i; break; }
        e->dub_open[s].trk = (int8_t)t; e->dub_open[s].note = (int8_t)note; e->dub_open[s].idx = (uint8_t)k;
        e->dub_open[s].s0 = e->step; e->dub_open[s].ar = ar;
    } else {
        for (int i = 0; i < KEY_POLY; i++) if (e->dub_open[i].trk == t && e->dub_open[i].note == note) {
            dub_close(e, i);
            e->dub_open[i].trk = -1;
        }
    }
}
/* a note let go (or still held as its pass is kept): how much tape it covered */
static void dub_close(Engine *e, int i)
{
    int t = e->dub_open[i].trk;
    if (t < 0 || e->dub_open[i].idx >= e->ncap[t]) return;
    float len = (e->step - e->dub_open[i].s0) * e->dub_open[i].ar;
    e->cap[t][e->dub_open[i].idx].len = (uint16_t)fm_minf(fm_maxf(len * 16.0f, 4.0f), (float)e->T.L0 * 16.0f);
}
/* track t's pass caught: kept (in place of the last, or added to it with SEL held: the oldest going when it's full), the
 * track asked to print again; its notes still held kept as long as they've been so far */
static void dub_keep(Engine *e, int t)
{
    for (int i = 0; i < KEY_POLY; i++) if (e->dub_open[i].trk == t) { dub_close(e, i); e->dub_open[i].trk = -1; }
    int n0 = e->cap_add[t] ? e->ndub[t] : 0, nc = e->ncap[t];
    int drop = n0 + nc > DUB_MAX ? n0 + nc - DUB_MAX : 0;
    for (int k = drop; k < n0; k++) e->dub[t][k - drop] = e->dub[t][k];
    n0 -= drop;
    for (int k = 0; k < nc; k++) e->dub[t][n0 + k] = e->cap[t][k];
    e->ndub[t] = (uint8_t)(n0 + nc);
    e->ncap[t] = 0; e->cap_add[t] = 0; e->cap_s0[t] = -1.0f;
    e->dub_req |= 1u << t; e->dub_done |= 1u << t;
}

void engine_block_begin(Engine *e, int n)
{
    /* the keys: each note on its own track's sound (the chosen track's: app.c), started here so the tracks' jobs (either
     * core) find their voices; played through the track's own tape playing (engine_block_track, tape_track) */
    dub_clear_now(e);                            /* (v0.18) OVERDUB's notes cleared, as the app asked */
    while (e->key_r != e->key_w) {
        uint32_t k = e->key_in[e->key_r % 32u]; e->key_r++;
        int on = (int)(k & 1u), t = (int)(k >> 1 & 3u), note = (int)(k >> 8 & 127u), vel = (int)(k >> 16 & 127u);
        int ko = 12 * (int)fm_floorf((e->key_st + 6.0f) * (1.0f / 12.0f));   /* (the tape's tuning: the nearest octave
                                                    left out, so the keys stay in their register) */
        dub_key(e, on, t, note, vel, ko);        /* (v0.18) OVERDUB: caught where it was played */
        if (on && t == TR_KICK && !e->p->drone) { e->kk_live[e->kk_next & 1] = 1; kick_start(&e->kk[e->kk_next++ & 1], e->p->kick, (float)note + 3.0f + e->key_st - (float)ko, (float)vel / 127.0f, u(e->p->kweight), u(e->p->ktone), (uint32_t)note * 977u); continue; }
        if (on) {
            Sound s; patch_sound(e->p, t, &s);
            int v = -1;                          /* (a free voice, else the quietest: v0.11, was the next in turn however loud) */
            for (int i = 0; i < KEY_POLY; i++) if (!e->kv[i].on) { v = i; break; }
            if (v < 0) { v = 0; for (int i = 1; i < KEY_POLY; i++) if (e->kv[i].env < e->kv[v].env) v = i; }
            e->kv_next++;
            voice_start(&e->kv[v], &s, note, (float)vel / 127.0f, 30.0f, 0.0f, 0.0f, (uint32_t)note * 2654435761u);
            e->kv_trk[v] = (uint8_t)t; e->kv_oct[v] = (int8_t)ko;
            e->kv[v].pm = fm_exp2f((e->key_st - (float)ko) * (1.0f / 12.0f));
        } else for (int i = 0; i < KEY_POLY; i++) if (e->kv[i].on && e->kv_trk[i] == t && e->kv[i].note == note && e->kv[i].hold > 0.0f) voice_release(&e->kv[i]);
    }
    const Patch *p = e->p;
    Tape *T = &e->T;
    e->bpm = e->ext_bpm > 20.0f ? e->ext_bpm : (float)(40 + p->tempo);
    float step_s = 15.0f / e->bpm;
    float dsteps = e->playing ? (float)n / SR / step_s : 0.0f;
    if (e->playing && e->beat_adj != 0.0f) {     /* following: the leader's beat taken up gently (a twentieth a block) */
        float a = e->beat_adj * 0.05f;
        e->beat_adj -= a; dsteps += (float)a * 4.0f;
        if (dsteps < 0) dsteps = 0;
    }
    if (e->sync_req) {                           /* a Start: the top of the loop, every head back to its start */
        e->sync_req = 0;
        for (int t = 0; t < NTRK; t++) e->ncap[t] = e->cap_add[t] = 0;   /* (v0.18: a pass being caught, dropped) */
        for (int k = 0; k < KEY_POLY; k++) e->dub_open[k].trk = -1;
        for (int t = 0; t < NTRK; t++) e->cap_s0[t] = -1.0f;
        e->step = 0; e->porigin = 0;
        if (e->pstate >= 2) e->pstate = 1;       /* (v0.11: stopped and started again while printing: the print starts again
                                                    from its top, as a print waiting for PLAY; its heads were thrown back to
                                                    the tape's start at full level, a hard cut) */
        if (e->pstate == 1) {                    /* (v0.11: a print waiting for PLAY, pressed while the old tape still wound down:
                                                    its heads were thrown to the new tape at once, a hard cut. Now the clock
                                                    starts just before the bar, as at power-on: the old tape dips out first) */
            int loud = 0;
            for (int i = 0; i < NTRK; i++) if ((e->pmask >> i & 1u) && T->t[i].fade > 0.01f) loud = 1;
            if (loud) e->step = -(((float)TAPE_LAG / TAPE_SR + FADE_S) / step_s + 0.02f);
        }
        for (int i = 0; i < NTRK; i++) { e->tp[i] = 0; if (!T->t[i].locked) tape_jump(T, i, 0.0f); }
    }
    if (e->midi && e->midi_clock && e->playing) {   /* MIDI clock out: 24 a beat */
        e->clock_acc += (float)dsteps * 6.0f;
        while (e->clock_acc >= 1.0f) { e->clock_acc -= 1.0f; e->midi(0x0Fu | 0xF8u << 8); }
    }
    float s0 = e->step, s1 = s0 + dsteps;
    /* a print asked for: from the next bar line far enough ahead for the old tape to dip out and the synth to start */
    if (e->preq && e->pstate == 0) {
        e->preq = 0;
        e->pmask = e->preq_mask ? e->preq_mask : 0xFu;
        if (e->preq_relayout) e->pmask = 0xFu;
        float lead = ((float)TAPE_LAG / TAPE_SR + FADE_S) / step_s + 0.01f;
        e->porigin = (float)(int32_t)((s0 + lead) / 16.0f + 1.0f) * 16.0f;   /* (the next bar line far enough ahead) */
        if (e->porigin - 16.0f >= s0 + lead) e->porigin -= 16.0f;
        e->pstate = 1; e->pnodip = 0;
    }
    {   /* (v0.18) OVERDUB: a pass kept just before the loop's end; its track printed again from the next loop's start, the
         * tape not dipped (it plays on into the new recording: same phrase, same place) */
        float L0 = (float)T->L0, lead = DUB_LEAD_S / step_s;
        if (L0 > 0 && e->playing)                /* (each track's pass: a loop's length of time from its first note, or less if its
                                                    tape runs faster, so the tape's gone round once) */
            for (int t = 0; t < NTRK; t++)
                if (e->cap_s0[t] >= 0.0f && (s1 - e->cap_s0[t]) * fm_maxf(fm_fabsf(dub_spd(e, t)), 1.0f) >= L0 - lead) dub_keep(e, t);
        if (e->dub_req && !e->preq && e->pstate == 0 && e->playing && L0 > 0) {
            float lag = (float)TAPE_LAG / TAPE_SR / step_s + 0.01f;
            float k = -fm_floorf(-(s0 + lag - e->porigin) / L0);   /* (the next loop's start far enough ahead) */
            e->porigin += k * L0;
            e->pmask = e->dub_req; e->dub_req = 0;
            e->pstate = 1; e->pnodip = 1;
        }
    }
    if (e->pstate == 1 && e->playing) {
        float lag = (float)TAPE_LAG / TAPE_SR / step_s, synth_at = e->porigin - lag;
        if (s1 >= synth_at - FADE_S / step_s && !e->pnodip)
            for (int i = 0; i < NTRK; i++) if (e->pmask >> i & 1u) T->t[i].fade_t = 0.0f;
        if (s1 > synth_at) print_synth_start(e, synth_at, n);
    }
    if (e->pstate >= 2 && s0 <= e->porigin && e->porigin < s1) {   /* the print's downbeat: its heads at the tape's start */
        int32_t wait = (int32_t)((e->porigin - s0) * (float)step_s * HR);
        for (int i = 0; i < NTRK; i++) if (e->pmask >> i & 1u) {
            if (e->pnodip) tape_start_soft(T, i, wait);   /* (an overdub's: the head plays on where it is, at its speed) */
            else { tape_start(T, i, wait); e->tp[i] = 0; }
        }
    }
    /* the macros, the speeds, the levels; the black keys' effects held on top (the owner's: momentary, each track's
     * DOWN or UP, both together REVERSED; STOP, WOBBLE, SCATTER), every head taken back to where the clock says when
     * they're let go */
    uint32_t fx = e->fx, fx_off = e->fx_was & ~fx;
    e->fx_was = fx;
    /* the macro keys pushed towards full by how hard they're played (the owner's: velocity, and pressure held) */
    T->drift = u(p->drift); T->movement = u(p->move); T->age = u(p->age);
    {   /* held: up to how hard it was struck in ~0.1 s; let go, back down over a bar (SCATTER's loops then realigning at
         * the bar line as DRIFT going back to 0 does) */
        static const uint32_t B[4] = { FX_STOP, FX_WOBBLE, FX_SCATTER, FX_WEAR };
        float down = (float)n / SR / (16.0f * step_s);
        for (int k = 1; k < 4; k++) {
            if (fx & B[k]) e->fx_env[k] += (e->fx_amt[k] - e->fx_env[k]) * 0.05f;   /* (~0.1 s: AGE has no glide of its own) */
            else e->fx_env[k] = fm_maxf(e->fx_env[k] - down, 0.0f);
        }
    }
    T->drift += (1.0f - T->drift) * e->fx_env[2];
    T->movement += (1.0f - T->movement) * e->fx_env[1];
    T->age += (1.0f - T->age) * e->fx_env[3];
    /* FX: the character of MOVEMENT and AGE (each 12 o'clock as v0.3) */
    T->k_wow = u(patch_char(p, EXT_WOW, 50)) * 2.0f; T->k_flutter = u(patch_char(p, EXT_FLUTTER, 50)) * 2.0f;
    T->k_chorus = u(patch_char(p, EXT_CHORUS, 50)) * 2.0f; T->k_bleed = u(patch_char(p, EXT_BLEED, 50)) * 2.0f;
    T->k_dull = u(patch_char(p, EXT_DULL, 50)) * 2.0f; T->k_noise = u(patch_char(p, EXT_NOISE, 50)) * 2.0f;
    T->k_glue = u(patch_char(p, EXT_GLUE, 50)) * 2.0f;
    {   /* the space (v0.4) */
        /* (v0.8, the owner's) the sends set how much; SPACE the reverb's type and size, the echo's type and time. A reverb
         * send past halfway fades its track's dry out (equal power): all reverb at 100. (REVERB and ECHO, v0.4-v0.7's
         * levels, no longer read) */
        int rt = patch_char(p, EXT_RVTYPE, RV_HALL) & 3, et = patch_char(p, EXT_ECTYPE, EC_TAPE) & 3;
        float sz = u(patch_char(p, EXT_SIZE, 55));
        space_types(&T->sp, rt, et);
        static const float RT_A[4] = { 0.3f, 0.8f, 1.5f, 1.2f }, RT_B[4] = { 1.6f, 9.0f, 9.0f, 10.0f };
        float damp = rt == RV_ROOM ? 0.3f : rt == RV_SHIMMER ? 0.25f : rt == RV_DARK ? 0.85f : 0.35f + 0.35f * sz;
        space_set(&T->sp, RT_A[rt] + RT_B[rt] * sz * sz, damp);
        space_cuts(&T->sp, cut_hz(0, u(patch_char(p, EXT_RVHP, 50))), cut_hz(1, u(patch_char(p, EXT_RVLP, 50))), cut_hz(2, u(patch_char(p, EXT_ECHP, 50))));
        static const float FB[4] = { 0.42f, 0.5f, 0.72f, 0.35f };
        T->rv_amt = RV_W * 0.8f; T->ec_amt = 0.7f;   /* (v0.13, the owner's "the delay is very subtle": twice as loud, +6 dB) */
        {   /* (v0.13, the owner's "no feedback on the delay?") FEEDBACK: 12 o'clock the type's own, as before; left to none,
             * right to 0.92 (DUB rings on and on, its saturation holding it) */
            float fk = u(patch_char(p, EXT_ECFB, 50));
            T->ec_fb = fk <= 0.5f ? FB[et] * fk * 2.0f : FB[et] + (0.92f - FB[et]) * (fk - 0.5f) * 2.0f;
        }
        int ti = patch_char(p, EXT_ETIME, 2); ti = ti < 0 ? 0 : ti >= NUM_ETIMES ? NUM_ETIMES - 1 : ti;
        float d = ECHO_STEPS[ti] * 15.0f / fm_maxf(e->bpm, 30.0f) * HR;   /* (a step: a sixteenth) */
        while (d > (float)(SP_ECHO - 8) * 2.0f) d *= 0.5f;   /* (longer than the line holds: half as long) */
        T->ec_d = d;
        float pmax = 0.0f, emax = 0.0f;
        for (int i = 0; i < NTRK; i++) {
            float s = u(patch_char(p, EXT_RVS + i, SEND_DEF[0][i])), se = u(patch_char(p, EXT_ECS + i, SEND_DEF[1][i]));
            {   /* (v0.21, the owner's black keys) a send punched in: pushed that far to full (full wet at full: the dry gone),
                 * up in ~0.1 s; let go, back over a bar, in time with the loop */
                float down = (float)n / SR / (16.0f * step_s);
                for (int k = 0; k < 2; k++) {
                    float a = e->pk_amt[k][i], *en = &e->pk_env[k][i];
                    if (a > *en) *en += (a - *en) * 0.05f; else *en = fm_maxf(*en - down, a);
                }
                s += (1.0f - s) * e->pk_env[0][i]; se += (1.0f - se) * e->pk_env[1][i];
            }
            float push = fm_maxf((s - 0.5f) * 2.0f, 0.0f), epush = fm_maxf((se - 0.5f) * 2.0f, 0.0f);
            T->snd_rv[i] = s; T->snd_ec[i] = se;
            /* (v0.13, the owner's: the echo full wet as the reverb: a send past halfway fades the track's dry too) */
            T->rv_dry[i] = sine_c(0.25f + 0.25f * push) * sine_c(0.25f + 0.25f * epush);
            pmax = fm_maxf(pmax, push); emax = fm_maxf(emax, epush);
        }
        T->rv_push = pmax; T->ec_push = emax;                       /* (tape_mix makes up the return's level as the dry goes) */
        if (e->clean) {                          /* (v0.17, the owner's) OUTPUT CLEAN: nothing more into the reverb or the echo,
                                                    every track's dry back at full; tape_mix glides there (~0.1 s) and the
                                                    tails left ring out */
            T->rv_amt = T->ec_amt = 0.0f; T->rv_push = T->ec_push = 0.0f;
            for (int i = 0; i < NTRK; i++) T->rv_dry[i] = 1.0f;
        }
    }
    if (e->frz_req) {                            /* FREEZE pressed: held at once; pressed again, let go at the loop's start */
        e->frz_req = 0;
        if (!e->frozen) { e->frozen = 1; e->frz_rel = 0; for (int i = 0; i < NTRK; i++) if (!T->t[i].locked) tape_freeze(T, i, 1); }
        else e->frz_rel = !e->frz_rel;           /* (pressed a third time before then: stays) */
    }
    /* the kick (not a drone) out while frozen: a drone has no beat */
    for (int i = 0; i < NTRK; i++) T->mute[i] = (float)((p->ext[EXT_MUTE] >> i & 1u) | (e->frozen && i == TR_KICK && !p->drone));
    /* what DRIFT does (FX's DRIFT DOES): 0 the loops' lengths (v0.3's), 100 each track's level and pan wandering apart,
     * 12 o'clock both */
    int does = patch_char(p, EXT_DDOES, 0);
    float d_len = T->drift * fm_minf((float)(100 - does) * 0.02f, 1.0f), d_lp = T->drift * fm_minf((float)does * 0.02f, 1.0f);
    e->mood_spd = patch_speed(p, e->quant);
    if (e->playing) {   /* the keys follow the tape's tuning: SPEED and a followed clock's tempo (not the tracks' own
                         * octaves, not the wow); as quick as the reels (~20 ms). Stopped, they stay where they were */
        float r = fm_minf(fm_maxf(fm_fabsf(e->mood_spd), 0.25f), 2.0f) * (e->bpm / e->print_bpm);
        float st = 12.0f * fm_log2f(fm_minf(fm_maxf(r, 0.125f), 4.0f));
        e->key_st += (st - e->key_st) * fm_minf((float)n * (1.0f / (0.02f * SR)), 1.0f);
    }
    for (int i = 0; i < NTRK; i++) {
        int si = engine_speed_now(e, i);
        float s = SPEED_VAL[si] * e->mood_spd;
        if (si != e->last_spd[i]) {              /* (a track's speed changed: once the reel's there, spliced to the clock's
                                                    place rather than steered for seconds; SPEED's sweeps still steered) */
            if (e->playing && !T->t[i].locked) e->resync[i] = 1;
            e->last_spd[i] = (uint8_t)si;
        }
        e->base_spd[i] = s;
        Track *t = &T->t[i];
        int held = !t->locked && ((fx >> i & 1u) || (fx >> (4 + i) & 1u) || (fx & FX_STOP));
        if (held) {
            int dn = fx >> i & 1u, up = fx >> (4 + i) & 1u;
            if (dn && up) s = -s; else if (dn) s *= 0.5f; else if (up) s *= 2.0f;
            if (fx & FX_STOP) s = 0.0f;
            e->resync[i] = 1;
        }
        T->spd[i] = s;
        /* the reel: STOP brakes it over ~half a second; let go, it spins up over ~0.2 s; otherwise ~20 ms */
        if ((fx & FX_STOP) && !t->locked) t->glide = 0.00015f + 0.0006f * e->fx_amt[0];   /* (harder, a quicker stop) */
        else if (e->pret[i] && !t->locked) {     /* a speed key's step drifting back: the reel easing to its speed (~1 s) */
            t->glide = 0.00018f;
            if (fm_fabsf(t->h.spd - s * T->ratio) < 0.03f) e->pret[i] = 0;
        } else if (t->glide < 0.001f || ((fx_off & FX_STOP) && !t->locked)) t->glide = 0.0011f;
        if (t->glide < 0.002f && !(fx & FX_STOP) && fm_fabsf(t->h.spd - s * T->ratio) < 0.05f) t->glide = 0.0022f;
        /* DRIFT's level and pan: each track wandering slowly (a new place every 3-9 s), up to 6 dB down or 3 up and
         * well across the stereo field (the kick and the bass, a little: the low end stays in the middle) */
        e->lp_left[i] -= (float)n / SR;
        if (e->lp_left[i] <= 0.0f) { e->lp_t[i][0] = rng_range(&e->lp_rng, -1.0f, 0.5f); e->lp_t[i][1] = rng_bi(&e->lp_rng); e->lp_left[i] = rng_range(&e->lp_rng, 3.0f, 9.0f); }
        for (int k = 0; k < 2; k++) e->lp_v[i][k] += (e->lp_t[i][k] - e->lp_v[i][k]) * ((float)n / SR * 0.35f);
        float lv = u(p->level[i]) * fm_exp2f(e->lp_v[i][0] * d_lp);   /* (-1..0.5 x 6 dB: the level's square law) */
        float pn = (float)((int)p->pan[i] - 50) * 0.02f + e->lp_v[i][1] * d_lp * (i == TR_KICK || i == TR_BASS ? 0.25f : 0.7f);
        T->level[i] = lv; T->pan[i] = pn < -1.0f ? -1.0f : pn > 1.0f ? 1.0f : pn;
    }
    (void)fx_off;
    {   /* a followed clock's tempo against the print's: the tape varispeeds; stopped, the reels wind down */
        float want = e->playing ? e->bpm / e->print_bpm : 0.0f;
        /* (the owner's: STOP a tape slowing down, PLAY a tape speeding up. Stopping, the reels wind down over ~half a
         * second, the pitch diving, then what's left fades; starting, they spin up over ~0.15f s. A tempo moving while
         * it plays, followed at once) */
        float k = !e->playing ? 0.012f : fm_fabsf(want - T->ratio) > 0.3f ? 0.04f : 0.5f;
        T->ratio += (want - T->ratio) * k;
        if (!e->playing && T->ratio < 0.06f) for (int i = 0; i < NTRK; i++) T->t[i].fade_t = 0.0f;
        if (e->playing) for (int i = 0; i < NTRK; i++) if (!T->t[i].locked && T->t[i].fade_t < 1.0f && !(e->pstate >= 1 && (e->pmask >> i & 1u))) T->t[i].fade_t = 1.0f;
    }
    /* DRIFT: each track's loop stretched or shrunk towards its own length (whole steps); back at 0, realigned at the bar */
    int L0 = T->L0, any = 0;
    for (int i = 0; i < NTRK; i++) {
        if (T->t[i].locked) continue;
        int full = (int)p->lfull[i] * L0 / (p->bars * 16 > 0 ? p->bars * 16 : 16);
        int L = L0 + (int)(d_len * (float)(full - L0) + (full > L0 ? 0.5f : -0.5f));
        if (d_len <= 0.0f) L = L0;
        if (e->lfrac) L /= e->lfrac == 1 ? 2 : 4;   /* (v0.21, the owner's: the first half or quarter of the loop, latched;
                                                    let go, back in time at the next bar as DRIFT back at 0) */
        if (L < 4) L = 4;
        if (L != L0) any = 1;
        if (L != T->len_steps[i]) { tape_set_len(T, i, L); if (T->len_steps[i] == L) e->tp[i] = wrapf(e->tp[i], (float)L); }
        if (T->len_steps[i] == L) e->ldiv[i] = (uint8_t)(e->lfrac == 1 ? 2 : e->lfrac == 2 ? 4 : 1);   /* (v2.2: as applied) */
    }
    if (e->drifting && !any) e->realign = 1;
    e->drifting = any;
    if (e->realign && e->playing && (e->realign == 2 ? !any : (int32_t)(s1 / 16.0f) != (int32_t)(s0 / 16.0f))) {
        float at = wrapf(s1 - e->porigin, (float)L0);   /* (at the bar; SCATTER let go, at once) */
        for (int i = 0; i < NTRK; i++) if (!T->t[i].locked) { e->tp[i] = at; if (e->realign == 2) e->resync[i] = 1; }   /* (the heads steered there: a splice) */
        e->realign = 0;
    }
    /* where the clock says each head is (its own speed); the heads steered there as they play */
    float mpos = wrapf(s0 - e->porigin, (float)L0);   /* (the shared loop's place: back past its start, a loop point) */
    int looped = mpos < e->mpos;
    {   /* (v0.22, the owner's: HALF and QUARTER latch "so when it comes to the start it plays to half and then skips back
         * to the start", and pressed again "carries on playing from wherever it is"). Asked for: taken up as the loop, or
         * the part of it playing, comes round to its start (the heads there, so nothing jumps). Let go: at once, each head
         * playing on from its place, the loop's start moved to agree (porigin) so nothing is pulled back to the clock */
        int div = e->lfrac == 1 ? 2 : e->lfrac == 2 ? 4 : 1;
        float seg = (float)L0 / (float)div;
        int req = e->lf_req;
        if (req != e->lfrac && e->playing && L0 > 0) {
            if (!req) {
                float p = wrapf(mpos, seg);
                e->porigin += mpos - p; mpos = p;   /* (whole bars of the loop: the place each head is now is the loop's) */
                e->lfrac = 0;
            } else if (wrapf(mpos, seg) < wrapf(e->mpos, seg) || looped) e->lfrac = (uint8_t)req;
        }
        if (!e->playing && !req) e->lfrac = 0;
    }
    e->mpos = mpos;
    for (int i = 0; i < NTRK; i++) {
        if (T->t[i].locked) e->tp[i] = s0 >= e->porigin ? wrapf(s0 - e->porigin, (float)L0) : 0.0f;
        else e->tp[i] = wrapf(e->tp[i] + 0.0f, (float)T->len_steps[i]);
        /* a speed key's step: back at the loop's start (the shared loop, as at x1) a bar or more on */
        e->pel[i] += dsteps;
        if (e->frozen && e->frz_rel && looped && i == 0) {   /* FREEZE let go: at the loop's start, every head back in time */
            e->frozen = 0; e->frz_rel = 0;
            for (int k = 0; k < NTRK; k++) { tape_freeze(T, k, 0); e->resync[k] = 1; }
        }
        if (e->poff[i] && e->pel[i] >= 16.0f && e->playing && looped) {
            e->poff[i] = 0; e->pret[i] = 1; e->resync[i] = 1;
            e->tp[i] = wrapf(mpos, (float)T->len_steps[i]);   /* (its place as if never moved: in phase with the loop again) */
        }
    }
    for (int i = 0; i < NTRK; i++) {
        Track *t = &T->t[i];
        if (t->locked || !e->playing) continue;
        int held = (fx >> i & 1u) || (fx >> (4 + i) & 1u) || (fx & FX_STOP) || T->t[i].frz;
        if (held) { t->corr = 0; continue; }     /* (an effect held: the head goes its own way) */
        if (e->resync[i]) {                      /* let go: once the reel's back up to speed, spliced to where the clock is */
            float want = T->spd[i] * T->ratio, lim = 0.06f * fm_maxf(fm_fabsf(want), 0.25f);
            t->corr = 0;
            if (!e->pret[i] && fm_fabsf(t->h.spd - want) < lim && tape_jump(T, i, e->tp[i])) e->resync[i] = 0;   /* (a step
                                                    drifting back: once the reel's there) */
            continue;
        }
        tape_steer(T, i, e->tp[i], n / 2);
    }
    /* (the clock's place for each head goes on at its own speed, the effects not counted: let go, it's in time) */
    for (int i = 0; i < NTRK; i++) if (!T->t[i].locked) e->tp[i] = wrapf(e->tp[i] + dsteps * e->base_spd[i], (float)T->len_steps[i]);
    e->step = s1;
    if (e->step >= 3072.0f) { e->step -= 1536.0f; e->porigin -= 1536.0f;
        for (int t = 0; t < NTRK; t++) if (e->cap_s0[t] >= 0.0f) e->cap_s0[t] -= 1536.0f;   /* (v0.18: OVERDUB's passes and notes held, on the same clock) */
        for (int k = 0; k < KEY_POLY; k++) e->dub_open[k].s0 -= 1536.0f; }   /* (kept small: single precision) */
}

void engine_block_track(Engine *e, int i, int n)
{
    Tape *T = &e->T;
    if (e->pstate >= 2 && T->t[i].rec) {
        print_synth(e, i, n);
        if (wv_print_hook) wv_print_hook(i, e->pbuf[i], n, e->psmp, (int32_t)(e->pstep_s * SR * (float)e->T.L0));
        int from = e->psmp < 0 ? -e->psmp : 0;
        if (from < n) print_track(T, i, e->pbuf[i] + from, n - from);
    }
    {   /* this track's keys' notes (v0.10): rendered here, on whichever core plays the track, a [1 4 6 4 1]/16 low-pass
         * taking them down to the tracks' rate, into the track's playing beside its tape */
        Track *tk = &T->t[i];
        int any = 0;
        for (int v = 0; v < KEY_POLY; v++) if (e->kv[v].on && (e->kv_trk[v] & 3) == i) any = 1;
        if (i == TR_KICK) for (int q = 0; q < 2; q++) if (e->kk_live[q]) any = 1;
        if (any || tk->kin_on) {
            float s = 0;
            for (int k = 0; k < n; k += BLK) {
                float kx[BLK], kl[BLK], kr[BLK];
                for (int j = 0; j < BLK; j++) kx[j] = 0;
                for (int v = 0; v < KEY_POLY; v++) {
                    if (!e->kv[v].on || (e->kv_trk[v] & 3) != i) continue;
                    for (int j = 0; j < BLK; j++) kl[j] = kr[j] = 0;
                    e->kv[v].pm = fm_exp2f((e->key_st - (float)e->kv_oct[v]) * (1.0f / 12.0f));   /* (held notes bend with the tape) */
                    voice_render(&e->kv[v], kl, kr, BLK);
                    for (int j = 0; j < BLK; j++) kx[j] += 0.5f * (kl[j] + kr[j]);
                }
                if (i == TR_KICK) for (int q = 0; q < 2; q++) if (e->kk_live[q]) e->kk_live[q] = (uint8_t)kick_render(&e->kk[q], kx, BLK);
                float *h = tk->kd_h;
                for (int j = 0; j < BLK; j += 2) {
                    float y = (h[0] + 4.0f * h[1] + 6.0f * h[2] + 4.0f * h[3] + kx[j]) * 0.0625f;
                    h[0] = h[2]; h[1] = h[3]; h[2] = kx[j]; h[3] = kx[j + 1];
                    tk->kin[(k + j) / 2] = y; s += fm_fabsf(y);
                }
            }
            tk->kin_on = any || s > 1e-5f;       /* (on till the last tail has gone) */
            if (!tk->kin_on) { tk->kd_h[0] = tk->kd_h[1] = tk->kd_h[2] = tk->kd_h[3] = 0; }
        }
    }
    tape_track(T, i, n / 2);
}

void engine_block_mix(Engine *e, float *L, float *R, int n)
{
    Tape *T = &e->T;
    if (e->pstate >= 2) {
        e->psmp += n;
        int busy = 0;
        for (int i = 0; i < NTRK; i++) busy |= T->t[i].rec;
        if (!busy && print_end_step(T)) { e->pstate = 0; e->printed++; }
    }
    tape_mix(T, L, R, n);
    for (int i = 0; i < NTRK; i++) {             /* the screen's */
        const Track *t = &T->t[i];
        /* how far its print has got round the loop (0..1), -1 not printing (waiting for its line: nothing yet) */
        e->ui_rec[i] = e->pstate >= 1 && (e->pmask >> i & 1u) ? (t->rec ? fm_minf((float)t->rn / (float)(t->len0 > 0 ? t->len0 : 1), 1.0f) : e->pstate == 1 ? 0.0f : 1.0f) : -1.0f;
        {   /* (v2.2, the owner's: on HALF the play head goes from 12 to 6 o'clock and skips back, on QUARTER to 3: round the
             * whole loop's circle, not round and round the part playing) */
            float k = e->ldiv[i] > 1 ? (float)e->ldiv[i] : 1.0f;
            e->ui_ph[i] = t->h.len > 0 ? ((float)t->h.ip + t->h.fp) / ((float)t->h.len * k) : 0.0f;
        }
        e->ui_len[i] = T->L0 > 0 ? (float)T->len_steps[i] / (float)T->L0 : 1.0f;
        e->ui_spd[i] = t->h.spd;
        float s = 0; for (int j = 0; j < HBLK; j += 4) s += t->out[j] * t->out[j];
        float lv = fm_sqrtf(s / (HBLK / 4)) * t->gain_now * (1.0f / 32000.0f) * 4.0f;
        e->meter[i] += (fm_minf(lv, 1.0f) - e->meter[i]) * 0.2f;
    }
}
