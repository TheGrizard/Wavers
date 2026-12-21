/* SPDX-License-Identifier: MPL-2.0 */
/* Wavers: the tape. Four mono tracks, each a loop stored as 4-bit IMA ADPCM in independent 64-sample blocks (each block
 * carries its first sample and its step, so it decodes on its own: read forwards, backwards, at any speed). 16 kHz. A
 * record head prints the synth onto it; a play head per track reads it back, varispeed (the pitch with the speed),
 * reversed, wobbling (MOVEMENT), worn (AGE), each track's loop stretched or shrunk (DRIFT), splices crossfaded. The
 * tracks run at half the output's rate (22.05 kHz: the tape holds nothing above 8 kHz) and the mix is brought back up
 * to 44.1 kHz once. Plain C, the FM-1's maths (fastmath.h), no allocation: the FM-1, the simulator and tools/render. */
#ifndef WV_TAPE_H
#define WV_TAPE_H
#include "dsp.h"
#include "space.h"

#ifndef NTRK
#define NTRK 4
#endif
#define TAPE_SR_FULL 16000               /* the tape's rate: the owner's, on the demos ("the lower one sounds better") */
extern float tape_sr;                    /* (v0.16) the rate the tape is printed at: 16000, or slower for PRINT's LONG (8000)
                                            and LONGER (5333): twice and three times the time, darker. Changed only as a
                                            whole print starts (`tape_set_rate`), when every track has dipped out */
#define TAPE_SR tape_sr
#define TB 64                            /* samples a block */
#define TBB 35                           /* bytes a block: the first sample (int16), the step, 63 nibbles */
#define NCACHE 4                         /* decoded blocks kept, a track */
#define NBAND 7                          /* octave bands 63 Hz .. 4 kHz: the pink balance */
#define HR (SR * 0.5f)                   /* the tracks' rate */
#define HBLK 128                         /* a block's samples at HR (fm1-base's 256 at 44.1 kHz) */
#define TAPE_SEAM 800                    /* a loop's seam, shorter or longer than the recording: 50 ms crossfaded */
#define TAPE_LAG 160                     /* the play head this far behind the record head while printing: 10 ms */
#define TAPE_FOLD_S 2.5f                 /* the print's tail, folded onto the loop's start: the loop seamless */

typedef struct { int32_t blk; int16_t s[TB]; } TCache;

typedef struct {                         /* a play head */
    int32_t ip; float fp;                /* where, tape samples (whole and fraction); within its loop 0 .. len */
    int32_t len;                         /* its loop, tape samples (DRIFT: may be longer than the recording) */
    float spd;                           /* its speed now (gliding to the asked: the reel's inertia) */
    float g, gd; int32_t left;           /* a splice's crossfade: its gain, its step, samples left */
    int on;
} Head;

typedef struct {
    uint8_t *mem; int32_t cap;           /* its storage, bytes */
    int32_t len0;                        /* the recording, tape samples: the loop at DRIFT 0 */
    int32_t written;                     /* (printing) tape samples the record head has finished: blocks below are readable */
    TCache c[NCACHE]; int cn, clast;
    Head h, gh;                          /* the head, and a ghost fading out after a splice */
    float corr;                          /* the clock's nudge on the speed, this block (staying locked) */
    int frz; int32_t frz_a; float frz_run; uint32_t frz_rng;   /* FREEZE (v0.6): held round frz_a, a drone; how far since */
    float mv;                            /* MOVEMENT as it glides (a WOBBLE key jumps it: the read point mustn't)
                                          */
    float glide;                         /* how quickly its reel takes a new speed (a sample's share): 0.0022 ~20 ms; STOP's brake slower */
    int locked;                          /* printing: its first pass and the tail's fold at x1, its loop the recording's, no wow
                                          * (its play head mustn't pass its record head) */
    int rec;                             /* its record head running */
    int keepg;                           /* (v0.18) an overdub's print: its level kept as it was, not found again as it goes */
    int ovd; int dk_side; float dk_c, dk_last;   /* (v0.18) an overdub's print, the head playing on through it: where the
                                          * written tape meets the old (or the folded the not yet), the step taken out */
    int32_t wait;                        /* HR samples of silence before its head starts (a print's first downbeat, exactly) */
    float fade, fade_t;                  /* its level into the mix: the old recording dipping out before a new print */
    int snap;                            /* (its gains taken at once, not glided: it was silent, a print's downbeat comes in whole) */
    uint32_t dg_n[3]; float dg_pk, dg_d, dg_x;   /* (the test build's: NaNs read, after the tone, out; this block's peak; d; x read) */
    uint32_t dg_heal;                    /* (v0.18.1: how often the safety net emptied its filters) */
    Svf tone, tone2, tone3;              /* the tape's top: with the speed and AGE (two in a row: 24 dB an octave, v0.5; a slower
                                            tape three: 36 dB an octave, v0.16) */
    Rng rng;                             /* its own noises (hiss, dropouts, wow): no core shares it */
    float drop, drop_t, drop_left, hiss_lp, wow_v, wow_t, wow_left, fl_ph, fl_hz;
    float gain, gain_now;                /* its level: the pink balance (while printing, a running level match), and as it glides */
    float bal_db, rms, band_db[NBAND];
    float shelf_db, shelf_g, sh_z;       /* the balance's top cut (a shelf from ~1.5 kHz, 0 to -9 dB): a piercing part tamed */
    float bleed_lp, dc;                  /* AGE's crosstalk (the mix's); the DC blocker's */
    /* its record head */
    float aa[4][2], rph, rprev;          /* anti-alias (two sections; four on a slower tape, v0.16), resampler */
    float aa_w;                          /* (v0.20: the record head's whisper, against denormals) */
    int16_t rblk[TB]; int rbn;           /* the block being filled */
    int32_t rn;                          /* tape samples written */
    int rstep, rpred, fstep, fpred;      /* the ADPCM's step and value carried block to block (the fold's its own) */
    float ss, be[NBAND]; int32_t nss; float bz[NBAND][2];
    float old_lp;                        /* the old recording's leak (AGE's bleed at the print) */
    float pre;                           /* its level into the tape */
    float out[HBLK];                     /* this block's samples, HR, for the mix */
    /* (v0.10, the owner's: the keys' notes through the track like its tape: AGE, dropouts, level, pan, mutes, sends,
     * glue, chorus) the notes played on this track's sound this block, at HR, added to the head's sound */
    float kin[HBLK], kout[HBLK], kd_h[4]; int kin_on; Svf ktone;   /* (kout: after AGE's top and the dropouts) */
} Track;

typedef struct {
    Track t[NTRK];
    int L0;                              /* the loop at DRIFT 0, steps */
    float sps;                           /* tape samples a step */
    float inc0;                          /* tape samples per HR sample at x1, the loop exactly L0 steps */
    float ratio;                         /* the clock's tempo over the print's (a followed clock: varispeed) */
    float drift, movement, age;          /* the macros, 0..1 */
    float k_wow, k_flutter, k_chorus, k_bleed, k_dull, k_noise, k_glue;   /* FX: the character of MOVEMENT and AGE (1 as v0.3) */
    float mute[NTRK], mute_now[NTRK];    /* each track muted (0 or 1), and as it fades (~25 ms) */
    float spd[NTRK];                     /* each track's speed asked (its own x MOOD's) */
    int len_steps[NTRK];                 /* each track's loop now, steps (DRIFT) */
    float pan[NTRK], level[NTRK];        /* -1..1; 0..1 */
    /* the print */
    int printing; float bleed; int32_t fold; float aa_c[4][5], bc[NBAND][5]; int aa_n, nband;
    int bal_ph, bal_nb, bal_it, bal_k, bal_moved; float bal_bd[NTRK][NBAND], bal_x[NTRK], bal_sh[NTRK], bal_best, bal_st;   /* (v0.20: print_end_step's search) */
    /* (v0.18) an overdub's print: its first blocks crossfaded from the old recording into the new as they're written (the
     * synth starts cold: a gap of ~0.1 s under the head playing on through it), the new kept here pure for the fold to
     * put back with its tail; one track at a time (xtrk, -1 none) */
#define XF_BLK 64
    int xtrk, xfb, xstep, xpred; uint8_t xbuf[XF_BLK * TBB];
    float sr;                            /* (v0.16.1) the tape's rate, read through T (the second core's tracks never read the
                                            global `tape_sr`: v0.16 did, and on the FM-1 they went silent once the first pass ended) */
    /* the mix */
    float g_l[NTRK], g_r[NTRK], comp_env, comp_g;
    float ch_buf[2][512]; int ch_w; float ch_ph, ch_mv;
    float ms_hp[2];
    float up[2][32]; int up_w;
    float out_lvl;
    /* the space (v0.4): the reverb and the tape echo, each track's sends, the returns' levels */
    Space sp;
    float snd_rv[NTRK], snd_ec[NTRK];    /* each track's sends, 0..1 */
    float rv_amt, ec_amt, ec_fb, ec_d;   /* the reverb's and the echo's levels, the echo's repeats, its time (HR samples) */
    float gd_hp[NTRK], gd_lp[NTRK], gd_h1[NTRK], gd_h2[NTRK], gd_env[NTRK];   /* (v0.13) GLUE's dirt: each track's pre-emphasis, the grit's
                                                    high-passes and top, the track's level */
    float ec_push, ec_now_push;          /* (v0.13) the furthest echo send past halfway: the echo's input made up (glided) */
    float rv_dry[NTRK], rv_push;         /* each track's dry level (v0.8: its reverb send past halfway fades it, all reverb at
                                          * 100); the furthest any send is past halfway */
    float env_dry, env_wet;              /* (their levels, slowly: full wet made as loud as the dry was) */
    float rv_now, ec_now, dry_now[NTRK];   /* (glided) */
    float key_rv[2][HBLK], key_ec[HBLK];   /* the keys' notes into the reverb and the echo (the last block's, HR; v0.5) */
    float kg_l[NTRK], kg_r[NTRK];        /* the keys' gains (the track's level, pan and mute; not its balance) */
    float lift_db[NTRK];                 /* each track's place over the pink balance (v0.5: the kick 3 dB up, the owner's) */
} Tape;

/* pred: the decoder's value before this block (the last one's end), carried so the block starts where that one left
 * off (v0.5: a fresh start every block buzzed at 250 Hz, its 64 samples' rate); NULL: the block starts at in[0] exactly */
void adpcm_enc_block(const int16_t *in, uint8_t *out, int *step_idx, int *pred);
void adpcm_dec_block(const uint8_t *in, int16_t *out);

void tape_init(Tape *T, uint8_t *mem, uint32_t bytes);
int32_t tape_cap_samples(const Tape *T);                  /* a track's room, tape samples */
void tape_set_rate(Tape *T, float sr);    /* (v0.16) the rate the next whole print is made at */
void tape_layout(Tape *T, int L0, float step_s);           /* the next print's loop: L0 steps of step_s seconds */

/* the record head: print_begin, then each track's synth (44.1 kHz) block by block (either core, a track each), then
 * print_end (one core, once every track is done: the pink balance) */
void print_begin(Tape *T, uint32_t mask, float bleed, int relayout);   /* mask: the tracks printed */
int print_track(Tape *T, int i, const float *in, int n);   /* 1 while it wants more */
int print_end_step(Tape *T);                /* (v0.20) the balance a few tries a block: 1 once it's done */

/* a track's play head: m samples at HR into its out[] (either core) */
void tape_track(Tape *T, int i, int m);
/* the four into stereo, AGE's bleed and glue, MOVEMENT's chorus, the bass mono, up to 44.1 kHz: n samples */
void tape_mix(Tape *T, float *L, float *R, int n);

/* DRIFT, the clock: each track's loop length (steps), a splice when the head must move; where the clock says a head
 * should be (steps into its loop): the speed nudged to get there, or a splice if it's far */
void tape_set_len(Tape *T, int i, int steps);
void tape_steer(Tape *T, int i, float want_steps, int m);
int tape_jump(Tape *T, int i, float at_steps);          /* 1: spliced (0: a crossfade under way, try again) */           /* a splice to there (realigning) */
void tape_freeze(Tape *T, int i, int on);                  /* FREEZE: the head held round where it is (a drone), or let go */
void tape_start(Tape *T, int i, int32_t wait);
void tape_start_soft(Tape *T, int i, int32_t wait);
void tape_xfade(Tape *T, int i);          /* (v0.18) this print's track i crossfaded in from its old recording */   /* (v0.18) an overdub's print: the head playing on into it, no dip */             /* its head at the tape's start after wait HR samples (a print's downbeat) */
float tape_pos_steps(const Tape *T, int i);              /* where its head is, steps into its loop */
#endif
