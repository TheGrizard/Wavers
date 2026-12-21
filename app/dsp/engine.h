/* SPDX-License-Identifier: MPL-2.0 */
/* Wavers: the engine. The clock (steps: sixteenths), the print (REC: the four phrases played by the synth onto the tape
 * from the next bar line, the record head 10 ms ahead of the play heads), the play heads following the clock at their
 * speeds, MOOD, DRIFT, the keys, MIDI clock out. An app block in three parts so two cores can share it, as Bubble
 * Gardens': engine_block_begin (one core), engine_block_track (any track on either core), engine_block_mix (one core,
 * after both). Plain C, no hardware calls: the FM-1, the simulator and tools/render. */
#ifndef WV_ENGINE_H
#define WV_ENGINE_H
#include "patch.h"
#include "tape.h"

#define ENGINE_SUB 8                     /* control steps (BLK, 32 samples) an app block holds */
#define BLKN (ENGINE_SUB * BLK)          /* 256: fm1-base's block */
#define KEY_POLY 8
#define UI_Q 32
#define FADE_S 0.03f                     /* the old tape dipping out before a new print's line */
/* the black keys' effects, held (Engine.fx bits): 0-3 each track DOWN (half speed, an octave down), 4-7 each track UP
 * (double speed, an octave up), both a track's together REVERSED; then STOP (the whole tape braking), WOBBLE (MOVEMENT
 * full), SCATTER (DRIFT full) */
#define FX_DOWN(t) (1u << (t))
#define FX_UP(t) (1u << (4 + (t)))
#define FX_STOP (1u << 8)
#define FX_WOBBLE (1u << 9)
#define FX_SCATTER (1u << 10)
#define FX_WEAR (1u << 11)               /* (AGE full) */

typedef struct { uint8_t trk, note, vel; } UiNote;

/* (v0.18, the owner's) OVERDUB: the notes played on the keys, kept with the tape and printed onto it with the track's
 * phrase. pos and len in sixteenths of a step from the loop's start; note as played (the keys' octave taken out) */
typedef struct { uint16_t pos, len; int8_t note; uint8_t vel; } DubEv;
#define DUB_MAX 48                       /* a track's notes at most (held and new: the oldest go first) */
typedef struct Engine Engine;
struct Engine {
    const Patch *p;                      /* the settings it follows (the app's) */
    Tape T;
    /* the print's synth: each track's voices (After Images'), the kick (Expectation Reality's) */
    Recipe rc;
    Voice pv[NTRK][4]; int pv_next[NTRK]; int pv_last[NTRK];   /* (pv_last: the voice of the track's last note, -1 none: legato's) */
    Kick pk[2]; int pk_next;
    float pbuf[NTRK][BLKN];
    Patch pp;                            /* the recipe being printed (a copy: the knobs may move on meanwhile) */
    int pstate;                          /* 0 none, 1 waiting for its line, 2 the synth playing, 3 its tail folding */
    uint32_t pmask;                      /* the tracks it prints */
    float porigin;                      /* the step its loop starts on (a bar line) */
    int32_t psmp;                        /* the synth's samples since it began (negative: not yet, this block) */
    float pstep_s;                       /* a step's seconds at the print's tempo */
    float print_bpm;
    volatile int preq; volatile uint32_t preq_mask; volatile int preq_relayout;   /* a print asked for (the app) */
    uint32_t prints;                     /* prints begun, prints done (the screen's) */
    uint32_t printed;
    /* the clock */
    float step;                          /* steps (sixteenths) since the start, kept under 3072 (wrapped with porigin
                                          * by 1536: every loop length divides it; the FM-1 has no doubles) */
    float bpm, ext_bpm;                  /* the tempo now; a followed clock's (0: our own) */
    volatile float beat_adj;             /* following: how far our beat is off the leader's, taken up gently */
    volatile int sync_req;               /* a Start: the top of the bar */
    int playing;
    int clean;                           /* (v0.17) USB AUDIO's OUTPUT CLEAN: no reverb or echo (the owner's own effects instead) */
    int quant;                           /* MOOD in clock-friendly steps (a clock followed or led), else a free sweep */
    float mood_spd;
    /* each track's place, steps into its loop, where the clock says */
    float tp[NTRK];
    int drifting, realign;
    volatile uint32_t fx; uint32_t fx_was;   /* the black keys' effects held (FX_*), and last block's */
    volatile float fx_amt[4];            /* how hard: STOP, WOBBLE, SCATTER, WEAR (0..1: the key's velocity, or its pressure held) */
    volatile float pk_amt[2][NTRK];      /* (v0.21, the owner's black keys) a reverb [0] or echo [1] send punched in, held: how
                                            hard (0 let go); pk_env the punch as heard, up in ~0.1 s, back down over a bar */
    float pk_env[2][NTRK];
    volatile uint8_t lfrac;              /* (v0.21) the loop played: 0 whole, 1 its first half, 2 its first quarter (the engine's) */
    uint8_t ldiv[NTRK];                  /* (v2.2) the HALF (2) or QUARTER (4) each track's loop has now (1 none): the
                                            screen's play head goes round the whole loop's circle, 12 to 6 o'clock and back */
    volatile uint8_t lf_req;             /* (v0.22, the owner's) the keys' wish: taken up when the loop (or the half or quarter
                                            playing) next comes round to its start; 0, let go at once, playing on from there */
    float lp_v[NTRK][2], lp_t[NTRK][2], lp_left[NTRK];   /* DRIFT's level and pan wandering: where, where to, how long */
    Rng lp_rng;
    float base_spd[NTRK]; int resync[NTRK];   /* each track's speed without them; to be put back in time once let go */
    uint8_t last_spd[NTRK];                /* each track's speed as last seen (a change: resync) */
    /* the performance (v0.5, the owner's: "drift back to unity to align with the loop so they fade out"): the speed
     * keys' steps on top of each track's own speed, back to it at the first loop point a bar or more after the last
     * press, the reel easing there; the macro keys' strengths, fading over a bar once let go */
    volatile int frz_req; int frozen, frz_rel;   /* FREEZE (v0.6): a key's press asked; held now; let go at the loop's start */
    volatile int8_t poff[NTRK]; float pel[NTRK], mpos; uint8_t pret[NTRK]; float fx_env[4];
    /* the keys: the chosen track's sound in the scale */
    Voice kv[KEY_POLY]; uint8_t kv_trk[KEY_POLY]; int kv_next; Kick kk[2]; int kk_next; uint8_t kk_live[2];
    float key_st; int8_t kv_oct[KEY_POLY];   /* (v0.10) the keys following the tape's tuning: semitones (SPEED, a clock's
                                                tempo), each note keeping the octave it started in */ float kd_prev[3];
    volatile uint32_t key_in[32]; volatile uint32_t key_w, key_r;
    float kgl[NTRK], kgr[NTRK];
    /* MIDI out */
    void (*midi)(uint32_t pkt); uint8_t midi_clock; float clock_acc;
    /* the screen's */
    float ui_ph[NTRK], ui_len[NTRK], ui_spd[NTRK], meter[NTRK], ui_rec[NTRK];
    uint32_t (*clock)(void); float cost[3];
    /* OVERDUB (v0.18, the owner's): the keys' notes caught over a pass of the loop (cap), at its end kept (dub: in place of
     * the last pass's, or added to them with SEL held) and that track printed again at the next loop's start with its
     * phrase and them (pdub: the print's copy), no dip: the tape plays on through it */
    int overdub, dub_add;                /* the app's: OVERDUB on; SEL held now */
    DubEv dub[NTRK][DUB_MAX]; uint8_t ndub[NTRK];
    DubEv pdub[NTRK][DUB_MAX]; uint8_t npdub[NTRK];
    DubEv cap[NTRK][DUB_MAX]; uint8_t ncap[NTRK], cap_add[NTRK];
    struct { float s0, ar; int8_t trk, note; uint8_t idx; } dub_open[KEY_POLY];   /* (the notes held: their start, to measure them) */
    uint32_t dub_req;                    /* tracks kept and waiting for their print */
    float cap_s0[NTRK];                  /* the step each track's pass being caught began on (its first note; -1 none) */
    volatile uint32_t dub_done;          /* tracks kept since the app last looked (it puts their speed back to x1 and saves) */
    int pnodip;                          /* this print an overdub's: the tape not dipped, the level kept */
    volatile uint32_t dub_clr;           /* tracks to clear (bits 0-3), and print again (4-7): the app's */
};

void engine_init(Engine *e, const Patch *p, uint8_t *tape_mem, uint32_t tape_bytes);
float engine_fit_s(const Engine *e);     /* the seconds of tape a track has */
/* a print: the patch's recipe onto the tape (mask: which tracks; relayout: the loop's length or tempo anew, every track).
 * Playing: from the next bar line; stopped: as it starts */
void engine_print(Engine *e, uint32_t mask, int relayout);
void engine_key(Engine *e, int on, int trk, int note, int vel);
void engine_perf_speed(Engine *e, int trk, int dir);   /* a speed key: one step down (-1) or up (+1), for a while */
void engine_freeze(Engine *e);                          /* the FREEZE key: held on, or (pressed again) let go at the loop's start */
int engine_speed_now(const Engine *e, int trk);         /* a track's speed with the keys' steps (SPEED_VAL's index) */
void engine_block_begin(Engine *e, int n);
void engine_block_track(Engine *e, int i, int n);
void engine_block_mix(Engine *e, float *L, float *R, int n);
void engine_all_off(Engine *e);
void engine_dub_clear(Engine *e, uint32_t mask, int reprint);   /* (v0.18) OVERDUB's notes gone from these tracks (REC, SEL + REC;
                                                    reprint: HOME + REC, the track printed again with its phrase alone) */
float mood_speed(int mood, int quant, int mode);
int spd_npos(int mode);                          /* (v0.13) how many places SPEED has on NOTES (74) or OCTAVES (8) */
float spd_pos_speed(int mode, int pos);          /* a place's speed */
int spd_pos_of(int mode, float s);               /* the place nearest a speed */
int mood_of_speed(float s);                      /* the knob's FREE value nearest a speed */
float patch_speed(const Patch *p, int quant);
float cut_hz(int which, float u);                /* (v0.13) a cut's frequency from its knob (0..1, 12 o'clock as before): 0 the reverb's
                                                    low, 1 its high, 2 the echo's low */    /* the SPEED macro's speed, every mode */   /* mode: 0 free (clock-friendly steps when a clock's followed or led), 1 semitones, 2 octaves */
extern void (*wv_print_hook)(int t, float *buf, int n, int32_t at, int32_t loop_end);   /* (tools/render's torture test: sines in place of the synth) */
#endif
