/* SPDX-License-Identifier: MPL-2.0 */
/* Wavers: the space (v0.4, the owner's "lets add reverb and delay"): a reverb (After Images' eight-line feedback delay
 * network, made smaller: 11.025 kHz, 16-bit lines and all-passes) and a tape echo (one 16-bit line at half the rate,
 * darkening and saturating as it repeats, its time in clock steps, gliding when the time changes as a tape echo's
 * pitch bends). Both run in tape_mix at HR, after the tracks are summed. Their memory comes out of the tape's: ~39 KB. */
#ifndef WV_SPACE_H
#define WV_SPACE_H
#include <stdint.h>

#define SP_LINES 8
#define SP_RVTOT 5584                    /* the eight lines' lengths summed (space.c's SP_RV_LEN; at HR/2) */
#define SP_APTOT 316                     /* the four all-passes' (space.c's SP_AP_LEN) */
#define SP_ECHO 13312                    /* the echo's line at HR/2: 1.21 s */
#define SP_SHIM 2048                     /* SHIMMER's pitch shifter's line, at the full rate (v0.13): 93 ms */
enum { RV_ROOM, RV_HALL, RV_SHIMMER, RV_DARK, NUM_RVT };
enum { EC_TAPE, EC_PINGPONG, EC_DUB, EC_REVERSE, NUM_ECT };

typedef struct {
    int16_t rv[SP_RVTOT]; int rv_pos[SP_LINES];
    int16_t ap[2][SP_APTOT]; int ap_pos[4];
    float rv_g[SP_LINES], rv_lp[SP_LINES], rv_damp, rt60_now, hp[2];
    float rv_in[2], rv_prev[2], rv_out[2]; int rv_half;
    float ret;                           /* the reverb's return (glided by space_tick) */
    float aa_c[5], aa_z[3][2], o_lp[2];  /* (v0.5: the sends low-passed before the half rate, no aliasing; the return smoothed) */
    float ret_now, wl, wr;               /* (wl, wr: the reverb's last output, before ret: for the mix's level match) */
    int16_t ec[SP_ECHO]; int ec_w, ec_half; float ec_acc, ec_d, ec_lp, ec_hp, ec_ph, ec_last;
    /* (v0.8, the owner's) the reverb's type and the echo's: ROOM, HALL, SHIMMER, DARK; TAPE, PING-PONG, DUB, REVERSE */
    int rv_type, ec_type; float ec_lpk, ec_wow, ec_drive, ec_rph, o_k;
    int16_t sh[SP_SHIM]; int sh_pos; float sh_ph[2], sh_env, sh_fb;   /* SHIMMER's octaves (After Images' shifter) */
    float sh_c[5], sh_z[2], sh_hp[2], sh_fz[2][2], sh_acc[2];
    /* (v0.13, the owner's: the reverb's LOW CUT and HIGH CUT, the echo's LOW CUT; the return's images out; SIZE not
     * louder) */
    float rv_hpk, ec_hpk, lp_hz, lp_c[5], lp_z[2][2][2], sh_z2[2], sz_g;   /* (v0.13) its input low-passed, its lows out; what goes back in */
} Space;

void space_init(Space *s);
/* rt60 seconds, damp 0..1 (darker); echo_d: the echo's time in HR samples (glided to it), fb 0..0.9 */
void space_set(Space *s, float rt60, float damp);
void space_types(Space *s, int rv_type, int ec_type);   /* the reverb's and the echo's types (their characters) */
void space_cuts(Space *s, float rv_hp_hz, float rv_lp_hz, float ec_hp_hz);   /* (v0.13) the reverb's low and high cuts, the echo's low cut */
/* one sample: the reverb's send (stereo) and the echo's (mono) in, their returns out */
void space_tick(Space *s, float rl, float rr, float ein, float echo_d, float fb, float *ol, float *or_);
#endif
