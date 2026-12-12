/* SPDX-License-Identifier: MPL-2.0f */
/* Wavers: the engine. See engine.h. */
#include "engine.h"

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

void engine_init(Engine *e, const Patch *p, uint8_t *tape_mem, uint32_t tape_bytes)
{
    memset(e, 0, sizeof *e);
    e->p = p;
    tape_init(&e->T, tape_mem, tape_bytes);
    kick_init();
    e->bpm = (float)(40 + p->tempo); e->print_bpm = e->bpm;
    e->mood_spd = 1.0f; e->playing = 1;
    e->pstep_s = 15.0f / e->bpm;
    tape_layout(&e->T, p->bars * 16, e->pstep_s);
    /* (the clock starts just before the bar, so the first print's downbeat is the first bar line: no wait) */
    e->step = -(((float)TAPE_LAG / TAPE_SR + FADE_S) / e->pstep_s + 0.02f);
    rng_seed(&e->lp_rng, 0xD21F7u);
    for (int i = 0; i < 4; i++) e->fx_amt[i] = 1.0f;
    for (int i = 0; i < NTRK; i++) e->last_spd[i] = p->spd[i];
}

void (*wv_print_hook)(int t, float *buf, int n, int32_t at, int32_t loop_end);

float engine_fit_s(const Engine *e) { return (float)tape_cap_samples(&e->T) / (float)TAPE_SR; }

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

void engine_all_off(Engine *e)
{
    for (int i = 0; i < KEY_POLY; i++) if (e->kv[i].on) voice_release(&e->kv[i]);
}

/* ------------------------------------------------------------------ the print */
static void print_synth_start(Engine *e, float synth_at, int n)
{
    e->pp = *e->p;
    int relayout = e->preq_relayout;
    if (relayout) {
        e->print_bpm = e->bpm; e->pstep_s = 15.0f / e->print_bpm;
        int bars = e->pp.bars, fit = patch_bars_fit(&e->pp, engine_fit_s(e), e->print_bpm);
        if (bars > fit) bars = fit;
        tape_layout(&e->T, bars * 16, e->pstep_s);
    }
    phrases_make(&e->rc, &e->pp, e->T.L0 / 16);
    for (int t = 0; t < NTRK; t++) if (e->pmask >> t & 1u) {
        for (int v = 0; v < 4; v++) e->pv[t][v].on = 0;
        e->pv_last[t] = -1; e->poff[t] = 0; e->pret[t] = 0;   /* (a speed key's step: gone with the new print) */
        e->T.t[t].pre = t == TR_KICK && !e->rc.drone ? 1.0f : 2.2f;   /* (into the tape: After Images' voices ~ -20 dBFS) */
    }
    for (int t = 0; t < NTRK; t++) if (e->pmask >> t & 1u) tape_freeze(&e->T, t, 0);   /* (a print: not frozen) */
    if (e->pmask == 0xFu) { e->frozen = 0; e->frz_rel = 0; }
    e->T.lift_db[TR_KICK] = e->rc.drone ? 0.0f : 3.0f;   /* (the owner's: the kicks too soft under the balance) */
    print_begin(&e->T, e->pmask, 0.22f * u(e->pp.age) * u(patch_char(&e->pp, EXT_BLEED, 50)) * 2.0f, relayout);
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
        for (int ev = 0; ev < ph->n; ev++) {
            int32_t at = (int32_t)(ph->ev[ev].step * step_smp + 0.5f);
            if (at < t0 || at >= t0 + BLK || at >= loop_end) continue;
            float vel = (float)ph->ev[ev].vel / 127.0f;
            int off = (int)(at - t0);
            if (drum) {
                Kick *kk = &e->pk[e->pk_next++ & 1];
                kick_start(kk, e->rc.kick, 33.0f, vel, e->rc.kweight, e->rc.ktone, e->pp.seed * 31u + (uint32_t)ev);
                float tmp[BLK]; for (int j = 0; j < BLK; j++) tmp[j] = 0;
                kick_render(kk, tmp, BLK - off);         /* (from its own sample on, this control step) */
                for (int j = off; j < BLK; j++) o[k + j] += tmp[j - off];
                ((uint8_t *)kk)[sizeof(Kick) - 1] = 1;   /* (marks it begun this step: not rendered again below) */
            } else {
                Voice *v = e->pv[t]; int s = e->pv_next[t] & 3, gl = e->pp.ext[EXT_GLIDE + t], lg = e->pv_last[t];
                float dur = (float)ph->ev[ev].len * e->pstep_s;
                /* a glide dealt (the owner's legato): a note that comes while the last still sounds (or within a step of
                 * its end) slides there on the same voice, its envelope carried on, not started again */
                if (gl && t >= TR_MELODY && lg >= 0 && v[lg].on && v[lg].hold > -e->pstep_s && ph->ev[ev].note != v[lg].note) {
                    s = lg;
                    voice_glide(&v[s], ph->ev[ev].note, vel, dur, BLK_S * 3.0f / (0.03f + 0.004f * (float)gl));
                } else {
                    e->pv_next[t]++;
                    for (int i = 0; i < 4; i++) if (!v[i].on) { s = i; break; }
                    voice_start(&v[s], &e->rc.snd[t], ph->ev[ev].note, vel, dur, 0.0f, 0.0f, e->pp.seed * 31u + (uint32_t)ev);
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
void engine_block_begin(Engine *e, int n)
{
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
        e->step = 0; e->porigin = 0;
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
        e->pstate = 1;
    }
    if (e->pstate == 1 && e->playing) {
        float lag = (float)TAPE_LAG / TAPE_SR / step_s, synth_at = e->porigin - lag;
        if (s1 >= synth_at - FADE_S / step_s)
            for (int i = 0; i < NTRK; i++) if (e->pmask >> i & 1u) T->t[i].fade_t = 0.0f;
        if (s1 > synth_at) print_synth_start(e, synth_at, n);
    }
    if (e->pstate >= 2 && s0 <= e->porigin && e->porigin < s1) {   /* the print's downbeat: its heads at the tape's start */
        int32_t wait = (int32_t)((e->porigin - s0) * (float)step_s * HR);
        for (int i = 0; i < NTRK; i++) if (e->pmask >> i & 1u) { tape_start(T, i, wait); e->tp[i] = 0; }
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
        static const float FB[4] = { 0.42f, 0.5f, 0.72f, 0.35f };
        T->rv_amt = RV_W * 0.8f; T->ec_amt = 0.35f; T->ec_fb = FB[et];
        int ti = patch_char(p, EXT_ETIME, 2); ti = ti < 0 ? 0 : ti >= NUM_ETIMES ? NUM_ETIMES - 1 : ti;
        float d = ECHO_STEPS[ti] * 15.0f / fm_maxf(e->bpm, 30.0f) * HR;   /* (a step: a sixteenth) */
        while (d > (float)(SP_ECHO - 8) * 2.0f) d *= 0.5f;   /* (longer than the line holds: half as long) */
        T->ec_d = d;
        float pmax = 0.0f;
        for (int i = 0; i < NTRK; i++) {
            float s = u(patch_char(p, EXT_RVS + i, SEND_DEF[0][i])), push = fm_maxf((s - 0.5f) * 2.0f, 0.0f);
            T->snd_rv[i] = s;
            T->rv_dry[i] = sine_c(0.25f + 0.25f * push);
            pmax = fm_maxf(pmax, push);
            T->snd_ec[i] = u(patch_char(p, EXT_ECS + i, SEND_DEF[1][i]));
        }
        T->rv_push = pmax;                       /* (tape_mix makes up the return's level as the dry goes) */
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
    e->mood_spd = mood_speed(p->mood, e->quant, p->ext[EXT_SPDQ] % 3);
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
        if (L < 4) L = 4;
        if (L != L0) any = 1;
        if (L != T->len_steps[i]) { tape_set_len(T, i, L); if (T->len_steps[i] == L) e->tp[i] = wrapf(e->tp[i], (float)L); }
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
    if (e->step >= 3072.0f) { e->step -= 1536.0f; e->porigin -= 1536.0f; }   /* (kept small: single precision) */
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
    tape_track(T, i, n / 2);
}

void engine_block_mix(Engine *e, float *L, float *R, int n)
{
    Tape *T = &e->T;
    if (e->pstate >= 2) {
        e->psmp += n;
        int busy = 0;
        for (int i = 0; i < NTRK; i++) busy |= T->t[i].rec;
        if (!busy) { print_end(T); e->pstate = 0; e->printed++; }
    }
    tape_mix(T, L, R, n);
    /* the keys: each note on its own track's sound (the white keys the melody's, the black the bass's: app.c), at that
     * track's pan and level, beside the tape (not on it) */
    while (e->key_r != e->key_w) {
        uint32_t k = e->key_in[e->key_r % 32u]; e->key_r++;
        int on = (int)(k & 1u), t = (int)(k >> 1 & 3u), note = (int)(k >> 8 & 127u), vel = (int)(k >> 16 & 127u);
        if (on && t == TR_KICK && !e->p->drone) { kick_start(&e->kk[e->kk_next++ & 1], e->p->kick, (float)note - 24.0f, (float)vel / 127.0f, u(e->p->kweight), u(e->p->ktone), (uint32_t)note * 977u); continue; }
        if (on) {
            Sound s; patch_sound(e->p, t, &s);
            int v = e->kv_next++ % KEY_POLY;
            for (int i = 0; i < KEY_POLY; i++) if (!e->kv[i].on) { v = i; break; }
            voice_start(&e->kv[v], &s, note, (float)vel / 127.0f, 30.0f, 0.0f, 0.0f, (uint32_t)note * 2654435761u);
            e->kv_trk[v] = (uint8_t)t;
        } else for (int i = 0; i < KEY_POLY; i++) if (e->kv[i].on && e->kv_trk[i] == t && e->kv[i].note == note && e->kv[i].hold > 0.0f) voice_release(&e->kv[i]);
    }
    {
        /* (v0.6.1: the render runs in the audio interrupt, on its ~7.9 KB stack: v0.5's 7 KB of buffers here overflowed
         * it as tape_mix began, a crash at every start. The keys' tracks in the print's buffers, free by now; the sends
         * static) */
        float (*kb)[BLKN] = e->pbuf, kl[BLK], kr[BLK];
        int any[NTRK] = { 0 };
        for (int k = 0; k < n; k += BLK) {
            for (int i = 0; i < KEY_POLY; i++) {
                if (!e->kv[i].on) continue;
                int t = e->kv_trk[i] & 3;
                if (!any[t]) { for (int j = 0; j < n; j++) kb[t][j] = 0; any[t] = 1; }
                for (int j = 0; j < BLK; j++) kl[j] = kr[j] = 0;
                voice_render(&e->kv[i], kl, kr, BLK);
                for (int j = 0; j < BLK; j++) kb[t][k + j] += 0.5f * (kl[j] + kr[j]);
            }
            for (int q = 0; q < 2; q++) {
                float tmp[BLK]; for (int j = 0; j < BLK; j++) tmp[j] = 0;
                if (kick_render(&e->kk[q], tmp, BLK)) {
                    if (!any[TR_KICK]) { for (int j = 0; j < n; j++) kb[TR_KICK][j] = 0; any[TR_KICK] = 1; }
                    for (int j = 0; j < BLK; j++) kb[TR_KICK][k + j] += tmp[j];
                }
            }
        }
        /* each track's notes at its level and pan (muted with it), and (v0.5) into the reverb and the echo by its sends:
         * gathered here, taken down to the tracks' rate ([1 3 3 1]/8 a pair: the space keeps under 4 kHz anyway) for
         * the next block's mix */
        static float sl[BLKN], sr[BLKN], se[BLKN]; int sends = 0;
        for (int t = 0; t < NTRK; t++) {
            float pg = ((float)((int)e->p->pan[t] - 50) * 0.02f + 1.0f) * 0.125f, g = 0.55f * u(e->p->level[t]) * T->mute_now[t];
            float gl = g * sine_c(0.25f + pg), gr = g * sine_c(pg), dl = (gl - e->kgl[t]) / (float)n, dr = (gr - e->kgr[t]) / (float)n;
            float a = e->kgl[t], b = e->kgr[t];
            if (any[t]) {
                float rv = T->snd_rv[t], ec = T->snd_ec[t];
                if (!sends) { for (int j = 0; j < n; j++) sl[j] = sr[j] = se[j] = 0; sends = 1; }
                for (int j = 0; j < n; j++) {
                    a += dl; b += dr;
                    float xl = kb[t][j] * a, xr = kb[t][j] * b;
                    L[j] += xl; R[j] += xr; sl[j] += xl * rv; sr[j] += xr * rv; se[j] += (xl + xr) * ec;
                }
            }
            e->kgl[t] = gl; e->kgr[t] = gr;
        }
        int m = n / 2;
        if (sends) for (int j = 0; j < m; j++) {
            int i0 = 2 * j;
            float p0l = i0 > 0 ? sl[i0 - 1] : e->kd_prev[0], p0r = i0 > 0 ? sr[i0 - 1] : e->kd_prev[1], p0e = i0 > 0 ? se[i0 - 1] : e->kd_prev[2];
            float n2l = i0 + 2 < n ? sl[i0 + 2] : sl[i0 + 1], n2r = i0 + 2 < n ? sr[i0 + 2] : sr[i0 + 1], n2e = i0 + 2 < n ? se[i0 + 2] : se[i0 + 1];
            T->key_rv[0][j] = (p0l + 3.0f * (sl[i0] + sl[i0 + 1]) + n2l) * 0.125f;
            T->key_rv[1][j] = (p0r + 3.0f * (sr[i0] + sr[i0 + 1]) + n2r) * 0.125f;
            T->key_ec[j] = (p0e + 3.0f * (se[i0] + se[i0 + 1]) + n2e) * 0.125f;
        }
        else for (int j = 0; j < m; j++) T->key_rv[0][j] = T->key_rv[1][j] = T->key_ec[j] = 0;
        if (sends) { e->kd_prev[0] = sl[n - 1]; e->kd_prev[1] = sr[n - 1]; e->kd_prev[2] = se[n - 1]; }
        else e->kd_prev[0] = e->kd_prev[1] = e->kd_prev[2] = 0;
    }
    for (int i = 0; i < NTRK; i++) {             /* the screen's */
        const Track *t = &T->t[i];
        /* how far its print has got round the loop (0..1), -1 not printing (waiting for its line: nothing yet) */
        e->ui_rec[i] = e->pstate >= 1 && (e->pmask >> i & 1u) ? (t->rec ? fm_minf((float)t->rn / (float)(t->len0 > 0 ? t->len0 : 1), 1.0f) : e->pstate == 1 ? 0.0f : 1.0f) : -1.0f;
        e->ui_ph[i] = t->h.len > 0 ? ((float)t->h.ip + t->h.fp) / (float)t->h.len : 0.0f;
        e->ui_len[i] = T->L0 > 0 ? (float)T->len_steps[i] / (float)T->L0 : 1.0f;
        e->ui_spd[i] = t->h.spd;
        float s = 0; for (int j = 0; j < HBLK; j += 4) s += t->out[j] * t->out[j];
        float lv = fm_sqrtf(s / (HBLK / 4)) * t->gain_now * (1.0f / 32000.0f) * 4.0f;
        e->meter[i] += (fm_minf(lv, 1.0f) - e->meter[i]) * 0.2f;
    }
}
