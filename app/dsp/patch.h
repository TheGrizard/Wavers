/* SPDX-License-Identifier: MPL-2.0 */
/* Wavers: the patch, the recipe for four loops (what SAVE keeps: never the audio), and the dealing. REC deals a patch from
 * a seed; each part has its own seed so it can be dealt anew alone (the sounds, the phrases, DRIFT's lengths, one track).
 * From a patch, phrases_make() makes the four phrases the synth plays onto the tape. Plain C: the FM-1, the simulator
 * and tools/render. */
#ifndef WV_PATCH_H
#define WV_PATCH_H
#include "voice.h"
#include "kick.h"

#ifndef NTRK
#define NTRK 4
#endif
enum { TR_KICK, TR_PAD, TR_MELODY, TR_BASS };   /* the tracks' roles (track 1: the kick, or the drone) */

/* HOME held: the speeds, clock divisions both ways */
enum { SP_X2, SP_X1, SP_HALF, SP_QUARTER, SP_RQUARTER, SP_RHALF, SP_RX1, SP_RX2, NUM_SPEEDS };
extern const float SPEED_VAL[NUM_SPEEDS];
extern const char *const SPEED_NAME[NUM_SPEEDS];

#define NUM_SCALES 8
typedef struct { const char *name; uint8_t n; int8_t st[7]; } Scale;
extern const Scale SCALES[NUM_SCALES];

typedef struct {
    uint32_t seed;                       /* REC's: the patch's name, and where the parts' seeds came from */
    uint32_t ph_seed, snd_seed, len_seed;   /* the phrases', the sounds', DRIFT's lengths' */
    uint8_t tempo, bars, key, scale;     /* BPM - 40; the loop at DRIFT 0 in bars (1-4); 0-11; SCALES */
    uint8_t drone, kick, kweight, ktone; /* track 1 a drone (1) or the kick (0); the kick's type, weight, tone */
    uint8_t level[NTRK], pan[NTRK];      /* HOME's levels; PANS (50 the middle) */
    uint8_t spd[NTRK];                   /* HOME held: SP_* */
    uint8_t mood, drift, move, age;      /* the macros (MOOD 50: x1) */
    uint8_t lfull[NTRK];                 /* DRIFT 100's loops, steps (DRIFT 0: bars x 16) */
    uint8_t eng[NTRK], tone[NTRK], weight[NTRK], attack[NTRK], release[NTRK];   /* the sounds (After Images' engines) */
    uint8_t ext[64];                     /* room for what comes: zero is v0.1's, so a v0.1 patch sounds as it did (EXT_*) */
} Patch;
/* the patch's later parts, in ext (v0.2): each zero in a v0.1 patch, and zero means as v0.1 had it */
#define EXT_WEIRD 0                      /* [4] each track's WEIRD on top of v0.1's 0.05 (0-100) */
#define EXT_SWEEP 4                      /* [4] each track's filter sweep on top of v0.1's (0-100) */
#define EXT_PAL 8                        /* the screen's colours: WV_PALETTES (0 the owner's sketch) */
#define EXT_STYLE 12                     /* [4] how each track plays (0 v0.1's: the kick on 1 and 3 or the root-and-fifth
                                          * drone, the pad's chord a bar, FALL, the bass's root and fifth) */
#define EXT_MOCT 16                      /* the melody's octave: 0 as v0.1, 1 up, 2 down */
#define EXT_PROG 17                      /* the chords: 0 v0.1's four, else PROGS2[n - 1] */
/* v0.4: the tape's character (FX), each stored as its value + 1, zero meaning the default (as v0.3 had it) */
#define EXT_WOW 18                       /* MOVEMENT's parts: 50 as v0.3 */
#define EXT_FLUTTER 19
#define EXT_CHORUS 20
#define EXT_BLEED 21                     /* AGE's parts: 50 as v0.3 */
#define EXT_DULL 22
#define EXT_NOISE 23                     /* hiss and dropouts */
#define EXT_GLUE 24
#define EXT_DDOES 25                     /* what DRIFT does: 0 the lengths (v0.3's), 50 lengths and level/pan, 100 level/pan */
#define EXT_MUTE 26                      /* each track muted (bits; HOME held + the bottom four white keys) */
#define EXT_MREG 27                      /* v0.4's melody register: notes kept at or under D6 (0: v0.1's, as high as they went) */
#define EXT_GLIDE 28                     /* [4] each track's legato glide (0 none, as before; 1-100: 30 to 430 ms), dealt by REC to the melody and bass */
/* the space (v0.4), all by patch_char (stored + 1; 0: the default) */
#define EXT_RVS 32                       /* [4] each track's reverb send (default SEND_DEF) */
#define EXT_ECS 36                       /* [4] each track's echo send */
#define EXT_REVERB 40                    /* the reverb's level (35) */
#define EXT_SIZE 41                      /* its size: how long it rings, how dark (55) */
#define EXT_ECHO 42                      /* the echo's level and repeats (30) */
#define EXT_ETIME 43                     /* the echo's time: ECHO_STEPS[] (2: 3/16) */
#define NUM_ETIMES 9
#define EXT_RVTYPE 45                    /* the reverb's type (v0.8, patch_char): ROOM, HALL (the default: v0.7's), SHIMMER, DARK */
#define EXT_ECTYPE 46                    /* the echo's: TAPE (the default), PING-PONG, DUB, REVERSE */
extern const char *const RVT_NAME[4], *const ECT_NAME[4];
#define EXT_SPDQ 44                      /* SPEED's steps (v0.6): 0 FREE (v0.5's), 1 NOTES (semitones), 2 OCTAVES, 3 FIFTHS (v0.19) */
#define NUM_SPDQ 4
#define EXT_RVHP 49                      /* (v0.13) the reverb's LOW CUT, + 1 (0: 50, 140 Hz as before) */
#define EXT_RVLP 50                      /* (v0.13) the reverb's HIGH CUT, + 1 (0: 50, 4.5 kHz as before) */
#define EXT_ECHP 51                      /* (v0.13) the echo's LOW CUT, + 1 (0: 50, 110 Hz as before) */
#define EXT_ECFB 48                      /* (v0.13) the echo's FEEDBACK, + 1 (0: 50, the type's own, as before) */
#define EXT_SPDPOS 47                    /* (v0.13) SPEED's place on NOTES or OCTAVES, + 1 (0: worked out from mood, as v0.6-v0.12):
                                            NOTES 0..73, -x2 reversed through -x1/4 reversed, then x1/4 up to x2, a semitone each;
                                            OCTAVES 0..7, -x2 -x1 -x1/2 -x1/4 x1/4 x1/2 x1 x2 */
extern const float ECHO_STEPS[NUM_ETIMES];
extern const uint8_t ETIME_ORDER[NUM_ETIMES];   /* (the knob's order, shortest first: the table keeps v0.4's first five where they were) */
extern const char *const ECHO_NAME[NUM_ETIMES];
extern const uint8_t SEND_DEF[2][4];     /* the sends a patch without them has: [0] reverb, [1] echo; by track */
static inline int patch_char(const Patch *p, int idx, int dflt) { return p->ext[idx] ? p->ext[idx] - 1 : dflt; }
static inline void patch_char_set(Patch *p, int idx, int v) { p->ext[idx] = (uint8_t)(v + 1); }
void patch_send_deal(Patch *p, int t, uint32_t r);
void patch_roll_fx(Patch *p, uint32_t seed);          /* FX + REC: the sends, reverb and echo dealt anew */   /* a track's reverb and echo sends, dealt */
void patch_roll_lfo(Patch *p, uint32_t seed);   /* (v0.13) MOVEMENT's and AGE's characters, the LFO pages: REC, LFO + REC */
void patch_roll_edit(Patch *p, int t, uint32_t seed);   /* (v0.13) EDIT + REC: the chosen track's EDIT pages, its phrase kept */
void patch_roll_pans(Patch *p, uint32_t seed);   /* (v0.13) ENV + REC: the pans */
#define EXT_SALT 60                      /* [4] each track's phrase salt (SEL + REC) */
/* (v0.14, the owner's "every loop sounds quite similar": REC deals a kind of tape first, and it steers the rest; each 0 in
 * an older patch, and 0 means as before) */
#define EXT_FEEL 52                      /* the kind of tape: 0 none (as v0.13), else FEEL_NAME[n - 1] */
#define EXT_SWING 53                     /* the swing: the and of each beat late by n % of a step (the sixteenths between by half) */
#define EXT_VOICE 54                     /* the pad's chords: 0 triads (as before), SUS2, SUS4, SEVENTHS, OPEN NINTHS, WIDE TENTHS */
#define EXT_HARM 55                      /* how often the chords change: 0 a bar (as before), 1 every two bars, 2 every half bar */
#define EXT_REG 56                       /* bit 0: the pad an octave up; bit 1: the bass an octave up */
#define EXT_TSPD 57                      /* (v0.16) PRINT: 0 NORMAL (16 kHz, as before), 1 LONG (8 kHz: twice the time),
                                            2 LONGER (5.33 kHz: three times); darker each */
#define NUM_FEELS 8
float patch_tape_sr(const Patch *p);     /* the rate its tape is printed at */
int patch_tape_mult(const Patch *p);     /* 1, 2, 3: how much longer than NORMAL */
extern const char *const FEEL_NAME[NUM_FEELS];
/* the PLAYS knob: a track's ways of playing; saved bytes 0-7 the old ones (wrapped by the old count), 8 on the new */
int style_count(int t, int drone);       /* all of them, old and new */
int style_of(int t, int drone, int raw); /* the byte to 0 .. style_count - 1 */
int style_raw(int t, int drone, int idx);
#define WV_NPAL 10
extern const uint8_t WV_PALETTES[WV_NPAL][4][3];
extern const char *const STYLE_NAME[4][8];
int style_n(int t, int drone);
const char *style_name(int t, int drone, int s);
#define PATCH_V1_SIZE ((int)sizeof(Patch))

void patch_default(Patch *p);
int patch_ok(const Patch *p);
void patch_fix(Patch *p);                /* (v0.11) every field brought back into range, the rest kept */
/* REC: a new patch (the tempo kept unless new_tempo; the key moved to any other unless following a clock,
 * new_key 0); fit_s: the seconds of tape a track has (the loop dealt to fit at the tempo) */
void patch_roll(Patch *p, uint32_t seed, int new_key, int new_tempo, float fit_s);
void patch_roll_sounds(Patch *p, uint32_t seed);
void patch_roll_phrases(Patch *p, uint32_t seed);
void patch_roll_lengths(Patch *p, uint32_t seed);
void patch_roll_track(Patch *p, int t, uint32_t seed);   /* one track: its sound and its phrase */
int patch_bars_fit(const Patch *p, float fit_s, float bpm);   /* the bars that fit at that tempo (1 at least) */
void patch_name(uint32_t seed, char *out);   /* two words from the seed: AMBER REEL */

/* the phrases: notes on steps (sixteenths) */
#define PH_MAX 128                        /* (v0.16: 40 lost notes from four bars of PULSE or OFFBEAT chords; 128 holds eight bars of them) */
typedef struct { uint8_t step, len; int8_t note; uint8_t vel; } PhEv;
typedef struct { PhEv ev[PH_MAX]; int n; } Phrase;
typedef struct {
    int L0;                              /* the loop, steps */
    float swing;                         /* (v0.14) the and of each beat late by this much of a step */
    Phrase ph[NTRK];
    Sound snd[NTRK];                     /* (track 1's when it's the drone) */
    uint8_t drone, kick; float kweight, ktone;
} Recipe;
void phrases_make(Recipe *r, const Patch *p, int bars);
void patch_sound(const Patch *p, int t, Sound *s);   /* a track's sound, as the print and the keys play it */
#endif
