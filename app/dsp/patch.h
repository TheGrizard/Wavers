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

#define NUM_SCALES 6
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
    uint8_t ext[64];                     /* room for what comes (zero; the notes played on the keys, next) */
} Patch;
#define PATCH_V1_SIZE ((int)sizeof(Patch))

void patch_default(Patch *p);
int patch_ok(const Patch *p);
/* REC: a new patch (the tempo kept unless new_tempo; the key moved round the circle of fifths unless following a clock,
 * new_key 0); fit_s: the seconds of tape a track has (the loop dealt to fit at the tempo) */
void patch_roll(Patch *p, uint32_t seed, int new_key, int new_tempo, float fit_s);
void patch_roll_sounds(Patch *p, uint32_t seed);
void patch_roll_phrases(Patch *p, uint32_t seed);
void patch_roll_lengths(Patch *p, uint32_t seed);
void patch_roll_track(Patch *p, int t, uint32_t seed);   /* one track: its sound and its phrase */
int patch_bars_fit(const Patch *p, float fit_s, float bpm);   /* the bars that fit at that tempo (1 at least) */
void patch_name(uint32_t seed, char *out);   /* two words from the seed: AMBER REEL */

/* the phrases: notes on steps (sixteenths) */
#define PH_MAX 40
typedef struct { uint8_t step, len; int8_t note; uint8_t vel; } PhEv;
typedef struct { PhEv ev[PH_MAX]; int n; } Phrase;
typedef struct {
    int L0;                              /* the loop, steps */
    Phrase ph[NTRK];
    Sound snd[NTRK];                     /* (track 1's when it's the drone) */
    uint8_t drone, kick; float kweight, ktone;
} Recipe;
void phrases_make(Recipe *r, const Patch *p, int bars);
void patch_sound(const Patch *p, int t, Sound *s);   /* a track's sound, as the print and the keys play it */
#endif
