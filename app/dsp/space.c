/* SPDX-License-Identifier: MPL-2.0 */
/* Wavers: the space (space.h). The reverb is After Images' (dsp/fx.c reverb_run): four all-passes diffusing, then eight
 * delay lines mixed by a Hadamard matrix, each damped by a one-pole; here at 11.025 kHz, its lines 0.35 of After Images'
 * (so a little longer in time), all of them 16-bit. */
#include "space.h"
#include "dsp.h"

#define HR_RATE 22050.0f
static const int SP_RV_LEN[SP_LINES] = { 361, 464, 533, 630, 722, 825, 956, 1091 };   /* (5582: under SP_RVTOT; at HR/2) */
static const int SP_AP_LEN[4] = { 50, 37, 132, 97 };   /* (316) */
static int sp_rv_off[SP_LINES], sp_ap_off[4];

void space_init(Space *s)
{
    memset(s, 0, sizeof *s);
    int o = 0;
    for (int i = 0; i < SP_LINES; i++) { sp_rv_off[i] = o; o += SP_RV_LEN[i]; }
    o = 0;
    for (int i = 0; i < 4; i++) { sp_ap_off[i] = o; o += SP_AP_LEN[i]; }
    s->ec_d = 0.3f * HR_RATE; s->ret = s->ret_now = 1.1f;
    space_types(s, RV_HALL, EC_TAPE);
    {   /* a Butterworth low-pass at 3.8 kHz: what goes into the half-rate reverb and echo kept under their 5.5 kHz */
        float w = 6.2831853f * 3800.0f / HR_RATE, cs = fm_cosf(w), al = fm_sinf(w) / (2.0f * 0.7071f), a0 = 1.0f + al;
        s->aa_c[0] = (1.0f - cs) * 0.5f / a0; s->aa_c[1] = (1.0f - cs) / a0; s->aa_c[2] = s->aa_c[0];
        s->aa_c[3] = -2.0f * cs / a0; s->aa_c[4] = (1.0f - al) / a0;
    }
    {   /* (v0.13) SHIMMER's input, a Butterworth low-pass at 4.5 kHz: an octave up it stays under the full rate's 11 kHz */
        float w = 6.2831853f * 4000.0f / HR_RATE, cs = fm_cosf(w), al = fm_sinf(w) / (2.0f * 0.7071f), a0 = 1.0f + al;
        s->sh_c[0] = (1.0f - cs) * 0.5f / a0; s->sh_c[1] = (1.0f - cs) / a0; s->sh_c[2] = s->sh_c[0];
        s->sh_c[3] = -2.0f * cs / a0; s->sh_c[4] = (1.0f - al) / a0;
    }
    s->sz_g = 1.0f;
    space_cuts(s, 140.0f, 4500.0f, 110.0f);
    space_set(s, 3.0f, 0.5f);
}

/* (v0.13) the cuts: one-pole low cuts on the reverb's send and the echo's repeats; the reverb's high cut a 4-pole
 * Butterworth on its return at the full rate, which also takes out the half rate's images (the one-pole there let them
 * through: 12 dB of junk over 6 kHz, the owner's "top end aliasing") */
void space_cuts(Space *s, float rv_hp_hz, float rv_lp_hz, float ec_hp_hz)
{
    s->rv_hpk = 1.0f - fm_expf(-6.2831853f * rv_hp_hz / HR_RATE);
    s->ec_hpk = 1.0f - fm_expf(-6.2831853f * ec_hp_hz / HR_RATE);
    rv_lp_hz = fm_minf(fm_maxf(rv_lp_hz, 300.0f), 5000.0f);
    if (fm_fabsf(rv_lp_hz - s->lp_hz) < 1.0f) return;
    s->lp_hz = rv_lp_hz;
    float w = 6.2831853f * rv_lp_hz / HR_RATE, cs = fm_cosf(w), al = fm_sinf(w) / (2.0f * 0.7071f), a0 = 1.0f + al;
    s->lp_c[0] = (1.0f - cs) * 0.5f / a0; s->lp_c[1] = (1.0f - cs) / a0; s->lp_c[2] = s->lp_c[0];
    s->lp_c[3] = -2.0f * cs / a0; s->lp_c[4] = (1.0f - al) / a0;
}

void space_types(Space *s, int rv_type, int ec_type)
{
    s->rv_type = rv_type; s->ec_type = ec_type;
    s->o_k = rv_type == RV_DARK ? 0.3f : 0.7f;   /* (the return's top: DARK's ~1.3 kHz, the rest ~4.5) */
    /* each echo's repeats: how dark (a one-pole at the half rate), how much they wow, how hard they saturate */
    static const float LPK[NUM_ECT] = { 0.55f, 0.7f, 0.33f, 0.6f }, WOW[NUM_ECT] = { 3.0f, 2.0f, 9.0f, 0.0f }, DRV[NUM_ECT] = { 1.0f, 1.0f, 1.8f, 1.0f };
    s->ec_lpk = LPK[ec_type & 3]; s->ec_wow = WOW[ec_type & 3]; s->ec_drive = DRV[ec_type & 3];
}

void space_set(Space *s, float rt60, float damp)
{
    if (fm_fabsf(rt60 - s->rt60_now) < 0.02f && fm_fabsf(damp - s->rv_damp) < 0.005f) return;
    s->rt60_now = rt60; s->rv_damp = damp;
    s->sz_g = fm_powf(2.0f / fm_maxf(rt60, 0.2f), 0.5f);   /* (v0.13, the owner's "SIZE just makes it louder": the return
                                                    kept level as the tail lengthens; 2 s the reference) */
    for (int i = 0; i < SP_LINES; i++) s->rv_g[i] = fm_exp2f(-9.9658f * (float)SP_RV_LEN[i] / (rt60 * HR_RATE * 0.5f));   /* (-60 dB in rt60) */
}

static inline float sp_bq(const float *c, float *z, float x)
{
    float y = c[0] * x + z[0];
    z[0] = c[1] * x - c[3] * y + z[1];
    z[1] = c[2] * x - c[4] * y;
    return y;
}
static inline int16_t sp_to16(float x) { x *= 16384.0f; if (x > 32767.0f) x = 32767.0f; if (x < -32768.0f) x = -32768.0f; return (int16_t)x; }
static inline float sp_soft(float x) { return x * (27.0f + x * x) / (27.0f + 9.0f * x * x); }   /* (a rational tanh) */

void space_tick(Space *s, float rl, float rr, float ein, float echo_d, float fb, float *ol, float *or_)
{
    /* ---- the reverb: its send's lows taken out first (no mud: the bass and the kick stay dry underneath) */
    s->hp[0] += s->rv_hpk * (rl - s->hp[0]); rl -= s->hp[0];   /* (LOW CUT: 140 Hz at 12 o'clock, as before) */
    s->hp[1] += s->rv_hpk * (rr - s->hp[1]); rr -= s->hp[1];
    /* the reverb runs at half the rate (half the work, half the memory: its tail is dark anyway): each pair of samples
     * averaged in, its output eased between the two it made last */
    s->rv_in[0] += sp_bq(s->aa_c, s->aa_z[0], rl); s->rv_in[1] += sp_bq(s->aa_c, s->aa_z[1], rr);
    float wl, wr;
    if (!s->rv_half) {
        s->rv_half = 1;
        wl = 0.5f * (s->rv_prev[0] + s->rv_out[0]); wr = 0.5f * (s->rv_prev[1] + s->rv_out[1]);
    } else {
    s->rv_half = 0;
    float in[2] = { s->rv_in[0] * 0.5f, s->rv_in[1] * 0.5f };
    s->rv_in[0] = s->rv_in[1] = 0;
    if (s->rv_type == RV_SHIMMER) {              /* (SHIMMER's octave up, from the full rate below, back into the reverb:
                                                  * the tail climbs as it rings) */
        in[0] += s->sh_acc[0] * 0.5f; in[1] += s->sh_acc[1] * 0.5f;
    }
    s->sh_acc[0] = s->sh_acc[1] = 0.0f;
    for (int a = 0; a < 4; a++) {                /* diffusion: each channel through its own all-pass of the four */
        int p = s->ap_pos[a];
        for (int c = 0; c < 2; c++) {
            int16_t *b = s->ap[c] + sp_ap_off[a];
            float d = (float)b[p] * (1.0f / 16384.0f), y = -0.6f * in[c] + d;
            b[p] = sp_to16(in[c] + 0.6f * y);
            in[c] = y;
        }
        s->ap_pos[a] = p + 1 >= SP_AP_LEN[a] ? 0 : p + 1;
    }
    float o[SP_LINES], dk0 = 0.85f - 0.7f * (1.0f - s->rv_damp), dk = 1.0f - dk0 * dk0;   /* (the damping: a one-pole each
                                                    line, as it was at the full rate) */
    int16_t *ln[SP_LINES];
    for (int k = 0; k < SP_LINES; k++) {
        ln[k] = s->rv + sp_rv_off[k] + s->rv_pos[k];
        s->rv_lp[k] += dk * ((float)*ln[k] * (1.0f / 16384.0f) - s->rv_lp[k]);
        o[k] = s->rv_lp[k] * s->rv_g[k];
    }
    /* the Hadamard mix, written out (three stages of butterflies), scaled by 1/sqrt(8); the send in, alternating signs */
    float a0 = o[0] + o[1], a1 = o[0] - o[1], a2 = o[2] + o[3], a3 = o[2] - o[3], a4 = o[4] + o[5], a5 = o[4] - o[5], a6 = o[6] + o[7], a7 = o[6] - o[7];
    float b0 = a0 + a2, b2 = a0 - a2, b1 = a1 + a3, b3 = a1 - a3, b4 = a4 + a6, b6 = a4 - a6, b5 = a5 + a7, b7 = a5 - a7;
    const float q = 0.35355339f, il = in[0] * 0.5f, ir = in[1] * 0.5f;
    *ln[0] = sp_to16((b0 + b4) * q + il); *ln[4] = sp_to16((b0 - b4) * q + il);
    *ln[1] = sp_to16((b1 + b5) * q + ir); *ln[5] = sp_to16((b1 - b5) * q + ir);
    *ln[2] = sp_to16((b2 + b6) * q - il); *ln[6] = sp_to16((b2 - b6) * q - il);
    *ln[3] = sp_to16((b3 + b7) * q - ir); *ln[7] = sp_to16((b3 - b7) * q - ir);
    for (int k = 0; k < SP_LINES; k++) s->rv_pos[k] = s->rv_pos[k] + 1 >= SP_RV_LEN[k] ? 0 : s->rv_pos[k] + 1;
    s->rv_prev[0] = s->rv_out[0]; s->rv_prev[1] = s->rv_out[1];
    s->rv_out[0] = o[0] - o[2] + o[4] - o[6]; s->rv_out[1] = o[1] - o[3] + o[5] - o[7];
    wl = s->rv_out[0]; wr = s->rv_out[1];
    }
    /* (v0.13) the return's HIGH CUT: two Butterworth stages at the full rate (the half rate's images out) */
    wl = sp_bq(s->lp_c, s->lp_z[0][1], sp_bq(s->lp_c, s->lp_z[0][0], wl));
    wr = sp_bq(s->lp_c, s->lp_z[1][1], sp_bq(s->lp_c, s->lp_z[1][0], wr));
    if (s->rv_type == RV_SHIMMER) {
        /* SHIMMER (v0.13, the owner's "really cheap"; After Images' shifter made over): the reverb's output an octave up
         * (and a little an octave down), now at the full rate so the octave up rings clear to 9 kHz (at the reverb's half
         * rate it stopped at 5.5 kHz and above that folded back down, out of tune); three heads a direction over 82 ms
         * windows (two over 46 ms fluttered); the left and right a sixth of a window apart, wide; heard on top of the
         * reverb, and fed back into it, low-passed, so the tail climbs */
        const float W = 1800.0f;
        s->sh[s->sh_pos] = sp_to16(sp_bq(s->sh_c, s->sh_z2, sp_bq(s->sh_c, s->sh_z, 0.5f * (wl + wr))));   /* (v0.13: 4 poles at 4 kHz: the octave up under 8 kHz, nothing folding back) */
        float up[2] = { 0, 0 }, dn = 0.0f;
        s->sh_ph[0] -= 1.0f / W; if (s->sh_ph[0] < 0.0f) s->sh_ph[0] += 1.0f;
        s->sh_ph[1] += 0.5f / W; if (s->sh_ph[1] >= 1.0f) s->sh_ph[1] -= 1.0f;
        for (int h = 0; h < 3; h++) {
            for (int c = 0; c < 3; c++) {        /* (c 0, 1: the octave up, left and right; 2: the octave down) */
                float ph = s->sh_ph[c < 2 ? 0 : 1] + 0.33333333f * (float)h + (c == 1 ? 0.16666667f : 0.0f); ph -= fm_floorf(ph);
                float p = (float)s->sh_pos - (4.0f + ph * W); while (p < 0) p += (float)SP_SHIM;
                int a = (int)p; float f = p - (float)a; a &= SP_SHIM - 1; int b = (a + 1) & (SP_SHIM - 1);   /* (v0.14: p a hair under 0 wraps to SP_SHIM in float) */
                float v = ((float)s->sh[a] + ((float)s->sh[b] - (float)s->sh[a]) * f) * (1.0f / 16384.0f) * (0.5f - 0.5f * sine_c(ph + 0.25f));
                if (c < 2) up[c] += v; else dn += v;
            }
        }
        s->sh_pos = (s->sh_pos + 1) & (SP_SHIM - 1);
        float e = 0.5f * (fm_fabsf(up[0]) + fm_fabsf(up[1])) * 0.6667f;
        s->sh_env += (e - s->sh_env) * (e > s->sh_env ? 0.005f : 0.0002f);
        float lim = 1.0f / (1.0f + 30.0f * fm_maxf(0.0f, s->sh_env - 0.04f));   /* (never running away) */
        for (int c = 0; c < 2; c++) {            /* (three Hann heads sum to 1.5) */
            float y = (0.85f * up[c] + 0.15f * dn) * 0.6667f * lim;
            s->sh_hp[c] += 0.03f * (y - s->sh_hp[c]); y -= s->sh_hp[c];   /* (its lows out: ~110 Hz) */
            s->sh_acc[c] += sp_bq(s->aa_c, s->sh_fz[c], y) * 0.4f;     /* (back in, kept under the reverb's half rate) */
            if (c) wr += 0.55f * y; else wl += 0.55f * y;
        }
    }

    /* ---- the tape echo: written at half the rate (each pair averaged), read back between its samples; what comes back
     * goes round again darker, thinner and softly saturated, as on a tape echo */
    s->ec_d += (echo_d - s->ec_d) * 0.00008f;    /* (~0.6 s: a new time bends the pitch on its way) */
    s->ec_ph += 0.55f / HR_RATE; if (s->ec_ph >= 1.0f) s->ec_ph -= 1.0f;
    int et = s->ec_type;
    float d = s->ec_d * 0.5f + s->ec_wow * sine_c(s->ec_ph);   /* (in half-rate samples, the tape's wow) */
    float wpos = (float)s->ec_w + (s->ec_half ? 0.5f : 0.0f), el, er, back;
    /* (v0.14: a read a hair behind the line's start wrapped to exactly its length in float, one past its end: a sample
     * of whatever lay beyond, an impulse into the echo every few minutes, heard with REVERSE most) */
#define EC_TAP(dd, out) do { float p_ = wpos - (dd); if (p_ < 0) p_ += (float)SP_ECHO; int a_ = (int)p_; if (a_ >= SP_ECHO) { a_ = 0; p_ = 0; } float f_ = p_ - (float)a_; \
        int b_ = a_ + 1 >= SP_ECHO ? 0 : a_ + 1; out = ((float)s->ec[a_] + ((float)s->ec[b_] - (float)s->ec[a_]) * f_) * (1.0f / 16384.0f); } while (0)
    if (et == EC_REVERSE) {                      /* REVERSE: the line read backwards in windows of the echo's time, two heads
                                                  * crossfaded (Hann), the right a quarter window on: each repeat backwards */
        float D = fm_minf(fm_maxf(d, 64.0f), (float)(SP_ECHO - 8) * 0.5f);
        s->ec_rph += 0.5f / D; if (s->ec_rph >= 1.0f) s->ec_rph -= 1.0f;
        el = er = 0;
        for (int h = 0; h < 4; h++) {
            float ph = s->ec_rph + 0.5f * (float)(h & 1) + (h >= 2 ? 0.25f : 0.0f); if (ph >= 1.0f) ph -= 1.0f;
            float x; EC_TAP(2.0f + 2.0f * ph * D, x);
            float wv = 0.5f - 0.5f * sine_c(ph + 0.25f);
            if (h < 2) el += x * wv; else er += x * wv;
        }
        back = el;
    } else {
        float mul = et == EC_PINGPONG ? 2.0f : 1.5f;   /* (PING-PONG: left at the time, right at twice, round from the right) */
        if (d * mul > (float)(SP_ECHO - 4)) d = (float)(SP_ECHO - 4) / mul;
        if (d < 2.0f) d = 2.0f;
        EC_TAP(d, el); EC_TAP(d * mul, er);
        back = et == EC_PINGPONG ? er : el;
    }
#undef EC_TAP
    s->ec_hp += s->ec_hpk * (back - s->ec_hp); back -= s->ec_hp;    /* (the echo's LOW CUT: ~110 Hz at 12 o'clock, as before) */
    s->ec_lp += s->ec_lpk * (back - s->ec_lp); back = s->ec_lp;     /* (each repeat darker: DUB's the darkest) */
    float w = sp_soft((sp_bq(s->aa_c, s->aa_z[2], ein) + fb * back) * s->ec_drive) / s->ec_drive;
    s->ec_acc += w;
    if (s->ec_half) {
        s->ec[s->ec_w] = sp_to16(s->ec_acc * 0.5f);
        s->ec_acc = 0; s->ec_w = s->ec_w + 1 >= SP_ECHO ? 0 : s->ec_w + 1;
    }
    s->ec_half ^= 1;
    s->ret_now += (s->ret - s->ret_now) * 0.0005f; s->wl = wl; s->wr = wr;
    if (s->rv_type == RV_DARK) { s->o_lp[0] += s->o_k * (wl - s->o_lp[0]); s->o_lp[1] += s->o_k * (wr - s->o_lp[1]); }   /* (DARK: darker still) */
    else { s->o_lp[0] = wl; s->o_lp[1] = wr; }
    *ol = s->ret_now * s->o_lp[0] + el; *or_ = s->ret_now * s->o_lp[1] + er;
}
