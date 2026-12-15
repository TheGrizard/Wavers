/* SPDX-License-Identifier: MPL-2.0 */
/* Wavers: the patch and the dealing. See patch.h. */
#include "patch.h"

const float SPEED_VAL[NUM_SPEEDS] = { 2.0f, 1.0f, 0.5f, 0.25f, -0.25f, -0.5f, -1.0f, -2.0f };
const char *const SPEED_NAME[NUM_SPEEDS] = { "X2", "X1", "X1/2", "X1/4", "-X1/4", "-X1/2", "-X1", "-X2" };

/* warm, consonant scales (no harmonic minor's or Phrygian's bite: tape loops in Eno's manner) */
const Scale SCALES[NUM_SCALES] = {
    { "AEOLIAN", 7, { 0, 2, 3, 5, 7, 8, 10 } },
    { "DORIAN", 7, { 0, 2, 3, 5, 7, 9, 10 } },
    { "MINOR PENT", 5, { 0, 3, 5, 7, 10 } },
    { "MAJOR PENT", 5, { 0, 2, 4, 7, 9 } },
    { "LYDIAN", 7, { 0, 2, 4, 6, 7, 9, 11 } },
    { "MIXOLYDIAN", 7, { 0, 2, 4, 5, 7, 9, 10 } },
    { "MAJOR", 7, { 0, 2, 4, 5, 7, 9, 11 } },          /* (v0.14) */
    { "SUS PENT", 5, { 0, 2, 5, 7, 10 } },              /* (v0.14: the pentatonic with no third, neither major nor minor) */
};

/* the screen's colours, outside in: REC deals another each time (0: the owner's sketch). Each four apart in hue and
 * bright enough on black */
/* the echo's times in sixteenths (v0.8, the owner's "more echo times, 3/16 etc"): saved patches' 0-4 as they were */
const float ECHO_STEPS[NUM_ETIMES] = { 1.0f, 2.0f, 3.0f, 4.0f, 6.0f, 4.0f / 3.0f, 8.0f / 3.0f, 5.0f, 8.0f };
const uint8_t ETIME_ORDER[NUM_ETIMES] = { 0, 5, 1, 6, 2, 3, 7, 4, 8 };
const char *const RVT_NAME[4] = { "ROOM", "HALL", "SHIMMER", "DARK" }, *const ECT_NAME[4] = { "TAPE", "PING-PONG", "DUB", "REVERSE" };
const char *const ECHO_NAME[NUM_ETIMES] = { "1/16", "1/8", "3/16", "1/4", "3/8", "1/8 T", "1/4 T", "5/16", "1/2" };
const uint8_t SEND_DEF[2][4] = { { 15, 45, 40, 0 }, { 0, 10, 45, 0 } };   /* (kick or drone, pad, melody, bass) */

const uint8_t WV_PALETTES[WV_NPAL][4][3] = {   /* (v0.4, the owner's "more obvious, not all greens": four clear, far-apart
                                                  * colours each, a green in two at most) */
    { { 232, 110, 192 }, { 216, 90, 80 }, { 234, 176, 70 }, { 80, 143, 168 } },    /* pink, red, yellow, blue (the sketch) */
    { { 245, 130, 40 }, { 60, 110, 235 }, { 245, 215, 60 }, { 220, 60, 160 } },    /* orange, blue, yellow, magenta */
    { { 230, 55, 60 }, { 50, 190, 235 }, { 245, 200, 50 }, { 140, 80, 225 } },     /* red, cyan, gold, purple */
    { { 230, 70, 180 }, { 245, 150, 40 }, { 80, 170, 245 }, { 170, 220, 60 } },    /* magenta, orange, sky, lime */
    { { 245, 175, 40 }, { 150, 90, 235 }, { 245, 105, 90 }, { 40, 160, 205 } },    /* amber, violet, coral, ocean */
    { { 70, 110, 245 }, { 245, 120, 180 }, { 235, 195, 50 }, { 220, 70, 55 } },    /* blue, pink, gold, red */
    { { 150, 90, 225 }, { 230, 70, 160 }, { 245, 130, 50 }, { 245, 215, 70 } },    /* violet, magenta, orange, yellow */
    { { 215, 50, 85 }, { 40, 205, 190 }, { 245, 225, 110 }, { 95, 85, 215 } },     /* crimson, turquoise, lemon, indigo */
    { { 240, 120, 50 }, { 50, 185, 110 }, { 240, 110, 175 }, { 70, 120, 235 } },   /* orange, emerald, pink, blue */
    { { 60, 220, 245 }, { 70, 120, 245 }, { 165, 90, 245 }, { 245, 90, 200 } },    /* cyan, blue, violet, pink */
};

/* how each track plays: track 1's kick, its drone; the pad; the melody; the bass (style 0 v0.1's) */
/* (v0.14: two more each, after the old, saved as 8 and 9 so the old bytes keep their wrapping) */
const char *const STYLE_NAME[4][8] = {
    { "1 AND 3", "FOUR", "HALF TIME", "HEARTBEAT", "DOTTED", "LOOSE", "ONE", "" },
    { "HELD", "STILL", "PULSE", "ARPEGGIO", "SWELLS", "OFFBEAT", "STABS", "" },
    { "FALL", "RISE", "SPARSE", "ARPEGGIO", "MOTIF", "WANDER", "GHOST", "BELLS" },
    { "ROOT FIFTH", "PEDAL", "PULSE", "WALK", "SYNCOPATED", "SPARSE", "OCTAVES", "HELD" },
};
static const char *const DRONE_STYLE[6] = { "ROOT FIFTH", "OCTAVES", "LOW AND HIGH", "FOLLOWS", "CLUSTER", "BREATHES" };
int style_n(int t, int drone) { return t == TR_KICK ? (drone ? 4 : 5) : t == TR_PAD ? 5 : 6; }   /* the old ones (v0.2-v0.13) */
int style_count(int t, int drone) { return style_n(t, drone) + 2; }
int style_of(int t, int drone, int raw) { int n = style_n(t, drone); return raw < 8 ? raw % n : n + (raw - 8) % 2; }
int style_raw(int t, int drone, int idx) { int n = style_n(t, drone); return idx < n ? idx : 8 + (idx - n) % 2; }
const char *style_name(int t, int drone, int raw) { int i = style_of(t, drone, raw); return t == TR_KICK && drone ? DRONE_STYLE[i] : STYLE_NAME[t & 3][i]; }

/* ------------------------------------------------------------------ the kinds of tape (v0.14)
 * (the slow kinds no slower than 65 BPM: their slowness is in their notes; under ~63 only one bar fits the tape, and a
 * one-bar loop is the most alike of all)
 * REC deals one first, and it steers the rest: the tempo (when REC may move it), drone or kick, the scales, how often
 * the chords change and how they're voiced, the swing, how each track plays and which sounds it's dealt, how bright,
 * the sends. A fifth of each choice still comes from everything, so no kind is a formula. */
const char *const FEEL_NAME[NUM_FEELS] = { "AIRPORT", "BOARDS", "PULSE", "LULLABY", "DUB", "HAZE", "CHORALE", "MACHINE" };
#define SM(x) (1u << (x))
typedef struct {
    uint8_t bpm_lo, bpm_hi, drone_pct;
    uint8_t scales;                      /* SCALES, bits */
    uint8_t harm[3];                     /* weights: a bar, two bars, half a bar */
    uint8_t voice;                       /* EXT_VOICE's, bits */
    uint8_t swing_pct, swing_lo, swing_hi;
    uint8_t bars[4];                     /* weights: 1-4 bars */
    uint8_t st_kick, st_drone, st_pad, st_mel, st_bass;   /* how each plays, bits of style_of's index */
    uint8_t drones[8], pads[8], mels[8], basses[8];      /* sounds (the zeros after the last are no sound: E_SAW, 0, only ever first) */
    int8_t tone;                         /* on every tone dealt */
    uint8_t pad_fast;                    /* the pad's attack quick (its stabs heard) */
    uint8_t up_pct;                      /* the pad (and for MACHINE the bass) an octave up, by chance */
    int8_t rv; uint8_t ec;               /* on the reverb sends; the echo sends' chance and height, %, on the old */
    int8_t ectype, rvtype;               /* the echo's and the reverb's type more often (-1 any) */
    uint8_t moct;                        /* the melody's octave: bits of 0 as v0.1, 1 up, 2 down */
} Feel;
static const Feel FEELS[NUM_FEELS] = {
    /* AIRPORT: Music for Airports: slow, open chords changing rarely, a few long notes, a held low end */
    { 65, 78, 85, SM(3) | SM(4) | SM(6) | SM(7) | SM(1), { 1, 3, 0 }, SM(4) | SM(5) | SM(1) | SM(0), 0, 0, 0, { 0, 4, 1, 2 },
      SM(2) | SM(6), SM(0) | SM(1) | SM(2) | SM(5), SM(4) | SM(1) | SM(0), SM(2) | SM(6) | SM(7), SM(5) | SM(1) | SM(7),
      { E_SINE, E_BOWED, E_ORGAN, E_BREATH, E_CHOIR, E_STRINGS, E_WAVES }, { E_STRINGS, E_CHOIR, E_WAVES, E_BOWED, E_BREATH, E_VOX, E_JUNO },
      { E_EPIANO, E_BOWL, E_GLASS, E_SINE, E_MALLET, E_VOX, E_PING }, { E_SUB, E_SINE, E_TRI }, -5, 0, 0, 12, 60, -1, 1, SM(0) | SM(1) },
    /* BOARDS: Boards of Canada: a lazy beat, swung, a detuned warbling pad with sevenths, a little motif */
    { 76, 96, 25, SM(1) | SM(0) | SM(5) | SM(6) | SM(2), { 3, 1, 0 }, SM(3) | SM(4) | SM(0), 75, 16, 34, { 1, 4, 1, 2 },
      SM(0) | SM(2) | SM(3) | SM(5), SM(0) | SM(3), SM(0) | SM(4) | SM(1), SM(4) | SM(3) | SM(7) | SM(2), SM(0) | SM(4) | SM(7) | SM(5),
      { E_STRINGS, E_ORGAN, E_WAVES, E_JUNO }, { E_JUNO, E_BOARDS, E_CZ, E_SAW, E_STRINGS }, { E_EPIANO, E_FM, E_DX, E_SINE, E_SHAPES, E_BOARDS },
      { E_SUB, E_TRI, E_SINE, E_LADDER }, 0, 0, 0, 0, 100, 0, -1, SM(0) | SM(2) },
    /* PULSE: Reich's: everything on the beat, chords that hardly change, a bright arpeggio over a pulsing bass */
    { 92, 112, 40, SM(3) | SM(1) | SM(5) | SM(6) | SM(4), { 1, 3, 1 }, SM(1) | SM(2) | SM(0), 0, 0, 0, { 2, 4, 1, 1 },
      SM(1) | SM(4), SM(0) | SM(1) | SM(4), SM(2) | SM(5) | SM(3), SM(3) | SM(4) | SM(1), SM(2) | SM(6),
      { E_ORGAN, E_SINE, E_STRINGS }, { E_ORGAN, E_SAW, E_CZ, E_JUNO, E_SCANNED }, { E_MALLET, E_PLUCK, E_GLASS, E_PING, E_EPIANO, E_DX },
      { E_SUB, E_TRI, E_PLUCK, E_SQUARE }, 15, 1, 25, -6, 100, -1, 0, SM(0) | SM(1) },
    /* LULLABY: a music box: major and bright, a wandering bell over a walking bass */
    { 65, 84, 80, SM(3) | SM(6) | SM(4) | SM(7), { 3, 1, 1 }, SM(0) | SM(4) | SM(5), 30, 6, 14, { 0, 4, 1, 2 },
      SM(2) | SM(6), SM(3) | SM(0) | SM(1), SM(3) | SM(0) | SM(4), SM(5) | SM(1) | SM(7) | SM(0), SM(3) | SM(7) | SM(0),
      { E_SINE, E_ORGAN, E_STRINGS, E_WAVES }, { E_STRINGS, E_VOX, E_ORGAN, E_JUNO, E_WAVES }, { E_GLASS, E_BOWL, E_MALLET, E_BUBBLE, E_SINE, E_PLUCK, E_PING },
      { E_TRI, E_SINE, E_PLUCK, E_SUB }, 5, 0, 40, 0, 80, -1, -1, SM(0) | SM(1) },
    /* DUB: the chords on the offbeats into a long dark echo, a syncopated round bass, the kick spare */
    { 66, 82, 20, SM(0) | SM(1) | SM(2), { 2, 2, 0 }, SM(3) | SM(2) | SM(0), 50, 8, 20, { 1, 4, 0, 2 },
      SM(0) | SM(4) | SM(6) | SM(2), SM(0) | SM(2), SM(5) | SM(6), SM(2) | SM(6) | SM(4), SM(4) | SM(0) | SM(7),
      { E_ORGAN, E_SINE, E_RUMBLE }, { E_SAW, E_ORGAN, E_CZ, E_JUNO, E_BRASS }, { E_SINE, E_PULSE, E_FM, E_VOX, E_BUBBLE, E_EPIANO },
      { E_SUB, E_SINE, E_REESE }, -5, 1, 0, -8, 200, 2, -1, SM(0) | SM(2) },
    /* HAZE: Basinski's: one chord, dark and wide, a held low note, a ghost of a melody */
    { 65, 74, 100, SM(0) | SM(1) | SM(4) | SM(2) | SM(7), { 1, 3, 0 }, SM(5) | SM(3) | SM(4), 0, 0, 0, { 0, 1, 2, 4 },
      SM(2) | SM(6), SM(0) | SM(2) | SM(4) | SM(5), SM(1) | SM(4), SM(6) | SM(2), SM(1) | SM(5) | SM(7),
      { E_RUMBLE, E_BOWED, E_STRINGS, E_CHOIR, E_GRAINS, E_CHAOS, E_SCANNED, E_TERRAIN }, { E_STRINGS, E_CHOIR, E_BRASS, E_BOWED, E_GRAINS, E_SCANNED, E_TERRAIN },
      { E_BOWL, E_GLASS, E_VOX, E_SINE, E_TERRAIN }, { E_SUB, E_SINE }, -12, 0, 0, 15, 50, -1, 1, SM(0) | SM(2) },
    /* CHORALE: hymn-like: the chords moving every half bar, voices and organ, the bass following */
    { 65, 78, 60, SM(0) | SM(6) | SM(1) | SM(4) | SM(5), { 1, 0, 3 }, SM(0) | SM(3) | SM(2), 0, 0, 0, { 0, 3, 1, 2 },
      SM(2) | SM(6), SM(0) | SM(3) | SM(1), SM(0) | SM(4), SM(4) | SM(5) | SM(2), SM(7) | SM(0) | SM(3),
      { E_ORGAN, E_CHOIR, E_STRINGS }, { E_ORGAN, E_CHOIR, E_VOX, E_BRASS, E_STRINGS }, { E_VOX, E_SINE, E_TRI, E_BOWL, E_EPIANO },
      { E_SUB, E_TRI, E_SINE }, 0, 0, 10, 8, 60, -1, 1, SM(0) | SM(2) },
    /* MACHINE: bright and busy: square and bit-crushed voices, a four-on-the-floor or a dotted kick, a pulsing bass */
    { 88, 110, 20, SM(2) | SM(1) | SM(0) | SM(3), { 2, 1, 1 }, SM(0) | SM(1) | SM(2), 35, 16, 28, { 2, 4, 1, 1 },
      SM(1) | SM(4) | SM(5) | SM(0), SM(1) | SM(4), SM(2) | SM(5) | SM(6), SM(3) | SM(1) | SM(0) | SM(4), SM(2) | SM(6) | SM(4),
      { E_SAW, E_SQUARE, E_SCANNED }, { E_SAW, E_CZ, E_SQUARE, E_SCANNED, E_SYNC }, { E_BITS, E_SQUARE, E_LOGIC, E_PULSE, E_FOLD, E_SHAPES, E_SYNC },
      { E_BITS, E_SQUARE, E_LOGIC, E_LADDER, E_FM }, 20, 1, 30, -6, 120, 1, 0, SM(0) | SM(1) | SM(2) },
};
static const Feel *feel_of(const Patch *p) { int f = p->ext[EXT_FEEL]; return f >= 1 && f <= NUM_FEELS ? &FEELS[f - 1] : 0; }
static int pick_bit(Rng *g, uint32_t m, int n)   /* one of the set bits under n, at random (m 0: any) */
{
    int c = 0; for (int i = 0; i < n; i++) c += m >> i & 1u;
    if (!c) return rng_int(g, n);
    int k = rng_int(g, c);
    for (int i = 0; i < n; i++) if (m >> i & 1u && k-- == 0) return i;
    return 0;
}
static int pick_w(Rng *g, const uint8_t *w, int n)   /* by weights */
{
    int sum = 0; for (int i = 0; i < n; i++) sum += w[i];
    int k = rng_int(g, sum > 0 ? sum : 1);
    for (int i = 0; i < n; i++) { if (k < w[i]) return i; k -= w[i]; }
    return 0;
}
static int pick_eng(Rng *g, const uint8_t *l, const uint8_t *wide, int nw)   /* from the kind's list, a fifth from the role's whole family */
{
    int n = 8; while (n > 1 && !l[n - 1]) n--;
    if (rng_chance(g, 0.2f)) return wide[rng_int(g, nw)];
    return l[rng_int(g, n)];
}
/* how a track plays, dealt for a kind (a sixth of the time any of its ways); the byte saved */
static int deal_style(Rng *g, const Feel *F, int t, int drone)
{
    int n = style_count(t, drone);
    uint32_t m = !F ? 0 : t == TR_KICK ? (drone ? F->st_drone : F->st_kick) : t == TR_PAD ? F->st_pad : t == TR_MELODY ? F->st_mel : F->st_bass;
    int i = rng_chance(g, 0.16f) ? rng_int(g, n) : pick_bit(g, m, n);
    return style_raw(t, drone, i);
}

static int deg_note(const Scale *sc, int base, int d)
{
    int n = sc->n, o = d >= 0 ? d / n : -((-d + n - 1) / n), k = d - o * n;
    return base + 12 * o + sc->st[k];
}

static uint32_t mix32(uint32_t x) { x ^= x >> 16; x *= 0x7FEB352Du; x ^= x >> 15; x *= 0x846CA68Bu; x ^= x >> 16; return x; }

void patch_default(Patch *p)
{
    memset(p, 0, sizeof *p);
    p->seed = 0x5EEDu; p->ph_seed = mix32(1); p->snd_seed = mix32(2); p->len_seed = mix32(3);
    p->tempo = 80 - 40; p->bars = 2; p->key = 4; p->scale = 2;    /* (E minor pentatonic at 80: the demos' "amber") */
    p->drone = 0; p->kick = KICK_808; p->kweight = 55; p->ktone = 15;
    for (int i = 0; i < NTRK; i++) { p->level[i] = 80; p->pan[i] = 50; p->spd[i] = SP_X1; }
    p->pan[TR_PAD] = 25; p->pan[TR_MELODY] = 78;
    p->mood = 50; p->drift = 0; p->move = 30; p->age = 20;
    patch_char_set(p, EXT_DDOES, 50);
    p->ext[EXT_MREG] = 1;           /* (a new patch: DRIFT both: lengths, level and pan) */
    patch_roll_sounds(p, p->snd_seed);
    patch_roll_lengths(p, p->len_seed);
}

int patch_ok(const Patch *p)
{
    if (p->tempo > 160 || p->bars < 1 || p->bars > 8 || p->key > 11 || p->scale >= NUM_SCALES) return 0;
    if (p->drone > 1 || p->kick >= NUM_KICKS || p->kweight > 100 || p->ktone > 100) return 0;
    if (p->mood > 100 || p->drift > 100 || p->move > 100 || p->age > 100) return 0;
    for (int i = 0; i < NTRK; i++) {
        if (p->level[i] > 100 || p->pan[i] > 100 || p->spd[i] >= NUM_SPEEDS || p->eng[i] >= NUM_ENGINES) return 0;
        if (p->tone[i] > 100 || p->weight[i] > 100 || p->attack[i] > 100 || p->release[i] > 100) return 0;
        if (p->lfull[i] < 4 || p->lfull[i] > 96) return 0;
    }
    return 1;
}

/* (v0.11) a patch brought back into range, field by field, rather than every saved patch thrown away for one bad
 * value (a patch saved by a later version, a flash that lost a bit): what's in range is kept as it was */
static uint8_t cap(uint8_t v, int lo, int hi) { return (uint8_t)(v < lo ? lo : v > hi ? hi : v); }
void patch_fix(Patch *p)
{
    p->tempo = cap(p->tempo, 0, 160); p->bars = cap(p->bars, 1, 8); p->key = (uint8_t)(p->key % 12); p->scale = (uint8_t)(p->scale % NUM_SCALES);
    p->drone = cap(p->drone, 0, 1); p->kick = (uint8_t)(p->kick % NUM_KICKS); p->kweight = cap(p->kweight, 0, 100); p->ktone = cap(p->ktone, 0, 100);
    p->mood = cap(p->mood, 0, 100); p->drift = cap(p->drift, 0, 100); p->move = cap(p->move, 0, 100); p->age = cap(p->age, 0, 100);
    for (int i = 0; i < NTRK; i++) {
        p->level[i] = cap(p->level[i], 0, 100); p->pan[i] = cap(p->pan[i], 0, 100);
        if (p->spd[i] >= NUM_SPEEDS) p->spd[i] = SP_X1;
        if (p->eng[i] >= NUM_ENGINES) p->eng[i] = (uint8_t)(p->eng[i] % NUM_ENGINES);
        p->tone[i] = cap(p->tone[i], 0, 100); p->weight[i] = cap(p->weight[i], 0, 100);
        p->attack[i] = cap(p->attack[i], 0, 100); p->release[i] = cap(p->release[i], 0, 100);
        p->lfull[i] = cap(p->lfull[i], 4, 96);
    }
    if (p->ext[EXT_FEEL] > NUM_FEELS) p->ext[EXT_FEEL] = 0;   /* (v0.14) */
    p->ext[EXT_TSPD] = (uint8_t)(p->ext[EXT_TSPD] % 3);   /* (v0.16) */
    p->ext[EXT_SWING] = cap(p->ext[EXT_SWING], 0, 60); p->ext[EXT_VOICE] = (uint8_t)(p->ext[EXT_VOICE] % 6);
    p->ext[EXT_HARM] = (uint8_t)(p->ext[EXT_HARM] % 3); p->ext[EXT_REG] &= 3u;
}

int patch_bars_fit(const Patch *p, float fit_s, float bpm)
{
    (void)p;
    float bar_s = 4.0f * 60.0f / bpm;
    int b = (int)(fit_s / bar_s);
    return b < 1 ? 1 : b > 8 ? 8 : b;            /* (v0.16: up to eight bars, a slower tape's room; at NORMAL four at most fit) */
}
float patch_tape_sr(const Patch *p) { int m = p->ext[EXT_TSPD] % 3; return m == 1 ? 8000.0f : m == 2 ? 16000.0f / 3.0f : 16000.0f; }
int patch_tape_mult(const Patch *p) { return 1 + p->ext[EXT_TSPD] % 3; }

/* the sounds, each track's role its own family: track 1's drone (when it's one) dark and slow; the pad warm and slow
 * to open; the melody struck and ringing; the bass round and short */
void patch_roll_sounds(Patch *p, uint32_t seed)
{
    Rng g; rng_seed(&g, seed);
    p->snd_seed = seed;
    /* (v0.2: each role's family much wider than v0.1's, and each sound's character dealt too: its WEIRD and its filter's
     * sweep, its tone and weight across more of their range, some melodies swelling in instead of struck) */
    /* (v0.10: Bubble Gardens' sources in the families too: CHAOS, SCANNED, GRAINS, TERRAIN held; PING, BUBBLE, BITS,
     * LOGIC played) */
    static const uint8_t DRONES[12] = { E_RUMBLE, E_BOWED, E_SINE, E_ORGAN, E_BREATH, E_STRINGS, E_WAVES, E_CHOIR, E_CHAOS, E_SCANNED, E_GRAINS, E_TERRAIN };
    static const uint8_t PADS[16] = { E_JUNO, E_STRINGS, E_CHOIR, E_WAVES, E_ORGAN, E_VOX, E_BOWED, E_SAW, E_BREATH, E_BOARDS, E_CZ, E_BRASS,
                                      E_SCANNED, E_GRAINS, E_TERRAIN, E_CHAOS };
    static const uint8_t MELS[19] = { E_EPIANO, E_MALLET, E_BOWL, E_GLASS, E_PLUCK, E_DX, E_FM, E_PULSE, E_SINE, E_TRI, E_VOX, E_FOLD, E_SQUARE, E_SHAPES,
                                      E_PING, E_BUBBLE, E_BITS, E_LOGIC, E_TERRAIN };
    static const uint8_t BASSES[11] = { E_SUB, E_TRI, E_LADDER, E_SINE, E_REESE, E_FM, E_SQUARE, E_PLUCK, E_PING, E_LOGIC, E_BITS };
    p->eng[TR_KICK] = DRONES[rng_int(&g, 12)];
    p->tone[TR_KICK] = (uint8_t)(15 + rng_int(&g, 30)); p->weight[TR_KICK] = (uint8_t)(20 + rng_int(&g, 30));
    p->attack[TR_KICK] = 92; p->release[TR_KICK] = 92;
    p->eng[TR_PAD] = PADS[rng_int(&g, 16)];
    p->tone[TR_PAD] = (uint8_t)(15 + rng_int(&g, 45)); p->weight[TR_PAD] = (uint8_t)(10 + rng_int(&g, 40));
    p->attack[TR_PAD] = (uint8_t)(72 + rng_int(&g, 22)); p->release[TR_PAD] = (uint8_t)(76 + rng_int(&g, 18));
    p->eng[TR_MELODY] = MELS[rng_int(&g, 19)];
    p->tone[TR_MELODY] = (uint8_t)(25 + rng_int(&g, 50)); p->weight[TR_MELODY] = (uint8_t)(15 + rng_int(&g, 40));
    p->attack[TR_MELODY] = (uint8_t)(rng_chance(&g, 0.25f) ? 55 + rng_int(&g, 20) : 8 + rng_int(&g, 14));   /* (a quarter swelling in) */
    p->release[TR_MELODY] = (uint8_t)(62 + rng_int(&g, 30));
    p->eng[TR_BASS] = BASSES[rng_int(&g, 11)];
    p->tone[TR_BASS] = (uint8_t)(15 + rng_int(&g, 35)); p->weight[TR_BASS] = (uint8_t)(25 + rng_int(&g, 30));
    p->attack[TR_BASS] = (uint8_t)(20 + rng_int(&g, 20)); p->release[TR_BASS] = (uint8_t)(50 + rng_int(&g, 30));
    static const uint8_t KICKS[8] = { KICK_808, KICK_808, KICK_808, KICK_THUD, KICK_THUD, KICK_TAPE, KICK_TAPE, KICK_808 };
    p->kick = KICKS[rng_int(&g, 8)];
    p->kweight = (uint8_t)(35 + rng_int(&g, 35)); p->ktone = (uint8_t)(5 + rng_int(&g, 35));
    for (int t = 0; t < NTRK; t++) {
        p->ext[EXT_WEIRD + t] = (uint8_t)(rng_chance(&g, 0.5f) ? rng_int(&g, 35) : 0);
        p->ext[EXT_SWEEP + t] = (uint8_t)(rng_chance(&g, 0.4f) ? 10 + rng_int(&g, 40) : 0);
    }
    /* (v0.14) a kind of tape: its own sounds (a fifth of the time from the role's whole family), brighter or darker */
    const Feel *F = feel_of(p);
    if (F) {
        Rng h; rng_seed(&h, seed ^ 0xFEE1u);
        p->eng[TR_KICK] = (uint8_t)pick_eng(&h, F->drones, DRONES, 12);
        p->eng[TR_PAD] = (uint8_t)pick_eng(&h, F->pads, PADS, 16);
        p->eng[TR_MELODY] = (uint8_t)pick_eng(&h, F->mels, MELS, 19);
        p->eng[TR_BASS] = (uint8_t)pick_eng(&h, F->basses, BASSES, 11);
        for (int t = 0; t < NTRK; t++) {
            int v = p->tone[t] + F->tone + rng_int(&h, 21) - 10;
            p->tone[t] = (uint8_t)(v < 5 ? 5 : v > 90 ? 90 : v);
        }
        if (F == &FEELS[1]) { p->ext[EXT_WEIRD + TR_PAD] = (uint8_t)(20 + rng_int(&h, 35)); p->ext[EXT_SWEEP + TR_PAD] = (uint8_t)(15 + rng_int(&h, 30)); }   /* (BOARDS: the pad detuned, warbling) */
        if (F->pad_fast) p->attack[TR_PAD] = (uint8_t)(18 + rng_int(&h, 26));
    }
    /* (v0.14) a pad dealt to play short chords is dealt a quick attack too (a slow one never let them be heard) */
    {   int ps = style_of(TR_PAD, 0, p->ext[EXT_STYLE + TR_PAD]);
        if ((ps == 2 || ps >= 5) && p->attack[TR_PAD] > 50) p->attack[TR_PAD] = (uint8_t)(20 + (seed >> 11) % 26u);
        if ((ps == 2 || ps >= 5) && p->release[TR_PAD] > 82) p->release[TR_PAD] = (uint8_t)(60 + (seed >> 15) % 20u);
    }
}

/* DRIFT's lengths: each track stretched or shrunk apart, by its own amount (whole steps); at least one longer and one
 * shorter, none the same, so the rhythm comes apart as DRIFT rises */
void patch_roll_lengths(Patch *p, uint32_t seed)
{
    Rng g; rng_seed(&g, seed);
    p->len_seed = seed;
    int L0 = p->bars * 16, span = L0 * 35 / 100; if (span < 3) span = 3;
    int used[NTRK], longer = 0, shorter = 0;
    for (int i = 0; i < NTRK; i++) {
        int d, tries = 0;
        do {
            d = 2 + rng_int(&g, span - 1);
            int want_long = i == NTRK - 1 && !longer ? 1 : i == NTRK - 1 && !shorter ? 0 : rng_chance(&g, 0.5f);
            if (!want_long) d = -d;
            int same = 0; for (int k = 0; k < i; k++) same |= used[k] == d;
            if (!same) break;
        } while (++tries < 20);
        used[i] = d; if (d > 0) longer = 1; else shorter = 1;
        int L = L0 + d; if (L < 4) L = 4; if (L > 96) L = 96;
        p->lfull[i] = (uint8_t)L;
    }
}

void patch_roll_phrases(Patch *p, uint32_t seed)
{
    Rng g; rng_seed(&g, seed ^ 0x51A7E5u);
    p->ph_seed = seed;
    for (int t = 0; t < NTRK; t++) p->ext[EXT_STYLE + t] = (uint8_t)rng_int(&g, 6);   /* (wrapped by each track's count) */
    p->ext[EXT_MOCT] = (uint8_t)rng_int(&g, 3);
    p->ext[EXT_PROG] = (uint8_t)(1 + rng_int(&g, 8));
    /* v0.4 (the owner's: "the lead melody is often very piercing"; "legato envelopes on the pitch as a roll"): the melody
     * kept out of the ear's sharpest octave, and a glide dealt now and then (after the v0.3 dealing: its notes the same) */
    p->ext[EXT_MREG] = 1;
    static const float GL_P[NTRK] = { 0.0f, 0.0f, 0.45f, 0.35f };   /* (the melody and the bass: one note at a time; the drone and pad play chords) */
    for (int t = 0; t < NTRK; t++) p->ext[EXT_GLIDE + t] = rng_chance(&g, GL_P[t]) ? (uint8_t)(1 + rng_int(&g, 5)) : 0;   /* (v0.10, the owner's: dealt 34-50 ms at most; the knob still goes to 430) */
    /* the sends (v0.4): the pad and the melody in the room, the melody often echoed, the low end mostly dry */
    /* (v0.14) a kind of tape: how each plays, the chords, how they're voiced and how often they change, the swing, the
     * registers, all from its own dice (an older patch, no kind, is dealt as before) */
    const Feel *F = feel_of(p);
    if (F) {
        Rng h; rng_seed(&h, seed ^ 0xFEE15u);
        for (int t = 0; t < NTRK; t++) p->ext[EXT_STYLE + t] = (uint8_t)deal_style(&h, F, t, p->drone);
        p->ext[EXT_MOCT] = (uint8_t)pick_bit(&h, F->moct, 3);
        p->ext[EXT_PROG] = (uint8_t)(1 + rng_int(&h, 16));
        p->ext[EXT_HARM] = (uint8_t)pick_w(&h, F->harm, 3);
        p->ext[EXT_VOICE] = (uint8_t)pick_bit(&h, F->voice, 6);
        p->ext[EXT_SWING] = (uint8_t)(rng_chance(&h, (float)F->swing_pct * 0.01f) ? F->swing_lo + rng_int(&h, F->swing_hi - F->swing_lo + 1) : 0);
        p->ext[EXT_REG] = (uint8_t)(rng_chance(&h, (float)F->up_pct * 0.01f) ? (F == &FEELS[7] ? 1 + rng_int(&h, 3) : 1) : 0);
    } else { p->ext[EXT_HARM] = 0; p->ext[EXT_VOICE] = 0; p->ext[EXT_SWING] = 0; p->ext[EXT_REG] = 0; }
    for (int t = 0; t < NTRK; t++) patch_send_deal(p, t, rng_u32(&g));
}

/* FX + REC (v0.6, the owner's): the space dealt anew: each track's sends, the reverb's mix (under 50) and size, the echo's
 * level and time; nothing printed */
void patch_roll_fx(Patch *p, uint32_t seed)
{
    Rng g; rng_seed(&g, seed ^ 0xF00Du);
    for (int t = 0; t < NTRK; t++) patch_send_deal(p, t, rng_u32(&g));
    patch_char_set(p, EXT_RVTYPE, rng_int(&g, 4));
    patch_char_set(p, EXT_SIZE, 20 + rng_int(&g, 71));
    patch_char_set(p, EXT_ECTYPE, rng_int(&g, 4));
    patch_char_set(p, EXT_ETIME, 1 + rng_int(&g, NUM_ETIMES - 1));
    patch_char_set(p, EXT_ECFB, 35 + rng_int(&g, 36));   /* (v0.13: FEEDBACK round 12 o'clock) */
    patch_char_set(p, EXT_RVHP, 35 + rng_int(&g, 26));   /* (v0.13: the cuts round 12 o'clock, the reverb's top a little darker or open) */
    patch_char_set(p, EXT_RVLP, 35 + rng_int(&g, 36));
    patch_char_set(p, EXT_ECHP, 35 + rng_int(&g, 31));
    const Feel *F = feel_of(p);                  /* (v0.14: a kind of tape's own reverb or echo, more often) */
    if (F && F->ectype >= 0 && rng_chance(&g, 0.6f)) patch_char_set(p, EXT_ECTYPE, F->ectype);
    if (F && F->rvtype >= 0 && rng_chance(&g, 0.6f)) patch_char_set(p, EXT_RVTYPE, F->rvtype);
}

/* (v0.13, the owner's: "can the motion pages both roll with the rec?") MOVEMENT's and AGE's characters dealt, each
 * part round 12 o'clock (the sound as before) so no tape comes out far from it; DRIFT DOES mostly BOTH */
void patch_roll_lfo(Patch *p, uint32_t seed)
{
    Rng g; rng_seed(&g, seed ^ 0x1F0u);
    patch_char_set(p, EXT_WOW, 20 + rng_int(&g, 61));
    patch_char_set(p, EXT_FLUTTER, 15 + rng_int(&g, 61));
    patch_char_set(p, EXT_CHORUS, 20 + rng_int(&g, 61));
    { int r = rng_int(&g, 20); patch_char_set(p, EXT_DDOES, r < 6 ? 0 : r < 9 ? 25 : r < 15 ? 50 : r < 18 ? 75 : 100); }
    patch_char_set(p, EXT_BLEED, 25 + rng_int(&g, 51));
    patch_char_set(p, EXT_DULL, 30 + rng_int(&g, 46));
    patch_char_set(p, EXT_NOISE, 20 + rng_int(&g, 51));
    patch_char_set(p, EXT_GLUE, 30 + rng_int(&g, 51));
}

void patch_send_deal(Patch *p, int t, uint32_t r)
{
    Rng g; rng_seed(&g, r ^ 0x5EEDu);
    static const uint8_t RLO[NTRK] = { 0, 20, 15, 0 }, RHI[NTRK] = { 25, 50, 45, 12 };   /* (v0.5, the owner's: never over 50) */
    static const float EP[NTRK] = { 0.15f, 0.25f, 0.6f, 0.0f };
    static const uint8_t ELO[NTRK] = { 10, 10, 20, 0 }, EHI[NTRK] = { 30, 35, 50, 0 };   /* (v0.14: 50 at most: past it, since v0.13, the dry fades) */
    int rv = RLO[t] + rng_int(&g, RHI[t] - RLO[t] + 1);
    int ec = rng_chance(&g, EP[t]) ? ELO[t] + rng_int(&g, EHI[t] - ELO[t] + 1) : 0;
    const Feel *F = feel_of(p);                  /* (v0.14: a kind of tape wetter or drier, more echoed or less) */
    if (F && t != TR_BASS) {
        rv += F->rv; if (rv < 0) rv = 0; if (rv > 50) rv = 50;
        if (!ec && F->ec > 100 && rng_chance(&g, EP[t] * (float)(F->ec - 100) * 0.01f)) ec = ELO[t] + rng_int(&g, EHI[t] - ELO[t] + 1);
        if (ec && F->ec < 100 && !rng_chance(&g, (float)F->ec * 0.01f)) ec = 0;
        if (F->ec > 150 && ec) ec = ec + 12 > 50 ? 50 : ec + 12;
    }
    patch_char_set(p, EXT_RVS + t, rv);
    patch_char_set(p, EXT_ECS + t, ec);
}

void patch_roll_track(Patch *p, int t, uint32_t seed)
{
    Patch q = *p;                                /* the track's sound from a new dealing, its phrase from a new seed's */
    patch_roll_sounds(&q, seed);
    p->eng[t] = q.eng[t]; p->tone[t] = q.tone[t]; p->weight[t] = q.weight[t]; p->attack[t] = q.attack[t]; p->release[t] = q.release[t];
    const Feel *F = feel_of(p);
    if (t == TR_KICK) { p->kick = q.kick; p->kweight = q.kweight; p->ktone = q.ktone; p->drone = (uint8_t)(F ? (seed >> 7) % 100u < F->drone_pct : seed >> 7 & 1u); }
    p->ext[EXT_WEIRD + t] = q.ext[EXT_WEIRD + t]; p->ext[EXT_SWEEP + t] = q.ext[EXT_SWEEP + t];
    /* (its phrase: the phrase seed moved for this track alone, phrases_make taking each track's own from it; a new way
     * of playing too) */
    p->ext[EXT_SALT + t] = (uint8_t)(p->ext[EXT_SALT + t] + 1u + (seed >> 9) % 250u);
    p->ext[EXT_STYLE + t] = (uint8_t)(seed >> 17 & 7u);
    if (F) { Rng h; rng_seed(&h, seed ^ 0x57u); p->ext[EXT_STYLE + t] = (uint8_t)deal_style(&h, F, t, p->drone); }
    if (t >= TR_MELODY) p->ext[EXT_GLIDE + t] = (seed >> 21) % 100u < (t == TR_MELODY ? 45u : 35u) ? (uint8_t)(1u + (seed >> 3) % 5u) : 0;   /* (34-50 ms) */
    if (t == TR_MELODY) p->ext[EXT_MREG] = 1;
    patch_send_deal(p, t, seed * 2654435761u + 77u);
}

/* (v0.13, the owner's: "edit + rec ... roll just those settings") the chosen track's EDIT pages alone: its sound (on
 * track 1 a kick stays a kick, a drone a drone), TONE, WEIGHT, ENTROPY, ATTACK, RELEASE, how it plays, its glide; its
 * notes' phrase kept */
void patch_roll_edit(Patch *p, int t, uint32_t seed)
{
    Patch q = *p;
    patch_roll_sounds(&q, seed);
    p->eng[t] = q.eng[t]; p->tone[t] = q.tone[t]; p->weight[t] = q.weight[t]; p->attack[t] = q.attack[t]; p->release[t] = q.release[t];
    if (t == TR_KICK) { p->kick = q.kick; p->kweight = q.kweight; p->ktone = q.ktone; }
    p->ext[EXT_WEIRD + t] = q.ext[EXT_WEIRD + t]; p->ext[EXT_SWEEP + t] = q.ext[EXT_SWEEP + t];
    p->ext[EXT_STYLE + t] = (uint8_t)(seed >> 17 & 7u);
    if (feel_of(p)) { Rng h; rng_seed(&h, seed ^ 0x57u); p->ext[EXT_STYLE + t] = (uint8_t)deal_style(&h, feel_of(p), t, p->drone); }
    if (t >= TR_MELODY) p->ext[EXT_GLIDE + t] = (seed >> 21) % 100u < (t == TR_MELODY ? 45u : 35u) ? (uint8_t)(1u + (seed >> 3) % 5u) : 0;
}

/* (v0.13) ENV + REC: the pans alone, as REC deals them (the pad and the melody either side, the kick and bass near the
 * middle) */
void patch_roll_pans(Patch *p, uint32_t seed)
{
    Rng g; rng_seed(&g, seed ^ 0x9A45u);
    int side = rng_chance(&g, 0.5f) ? 1 : -1;
    p->pan[TR_KICK] = (uint8_t)(47 + rng_int(&g, 7)); p->pan[TR_BASS] = (uint8_t)(47 + rng_int(&g, 7));
    p->pan[TR_PAD] = (uint8_t)(50 - side * (12 + rng_int(&g, 16)));
    p->pan[TR_MELODY] = (uint8_t)(50 + side * (16 + rng_int(&g, 18)));
}

void patch_roll(Patch *p, uint32_t seed, int new_key, int new_tempo, float fit_s)
{
    Rng g; rng_seed(&g, seed);
    p->seed = seed;
    /* (v0.14) the kind of tape first, never the same twice running; with the tempo kept (playing, or following a clock),
     * the kinds at home near it three times as likely */
    {   int was = p->ext[EXT_FEEL], bpm = 40 + p->tempo, w[NUM_FEELS], sum = 0, f;
        for (int i = 0; i < NUM_FEELS; i++) {
            const Feel *F = &FEELS[i];
            w[i] = i + 1 == was ? 0 : !new_tempo && bpm >= F->bpm_lo - 8 && bpm <= F->bpm_hi + 8 ? 3 : 1;
            sum += w[i];
        }
        int k = rng_int(&g, sum);
        for (f = 0; f < NUM_FEELS - 1 && k >= w[f]; f++) k -= w[f];
        p->ext[EXT_FEEL] = (uint8_t)(f + 1);
    }
    const Feel *F = feel_of(p);
    if (new_tempo) p->tempo = (uint8_t)(F->bpm_lo + rng_int(&g, F->bpm_hi - F->bpm_lo + 1) - 40);
    if (new_key) p->key = (uint8_t)((p->key + 1 + rng_int(&g, 11)) % 12);   /* (v0.14: any other key; v0.1-v0.13 a fifth away, so
                                                    one tape after another shared most of its notes) */
    p->scale = (uint8_t)pick_bit(&g, F->scales, NUM_SCALES);
    int fit = patch_bars_fit(p, fit_s, (float)(40 + p->tempo));
    int b = (1 + pick_w(&g, F->bars, 4)) * patch_tape_mult(p); if (b > fit) b = fit;   /* (v0.16: a slower tape, more bars) */
    p->bars = (uint8_t)b;
    p->drone = (uint8_t)rng_chance(&g, (float)F->drone_pct * 0.01f);   /* track 1: the kick or a low drone */
    int side = rng_chance(&g, 0.5f) ? 1 : -1;
    p->pan[TR_KICK] = 50; p->pan[TR_BASS] = 50;  /* (the low end in the middle) */
    p->pan[TR_PAD] = (uint8_t)(50 - side * (12 + rng_int(&g, 16)));
    p->pan[TR_MELODY] = (uint8_t)(50 + side * (16 + rng_int(&g, 18)));
    for (int i = 0; i < 4; i++) p->ext[EXT_SALT + i] = 0;
    {   int was = p->ext[EXT_PAL], pal;         /* new colours each time (never the same twice running) */
        do pal = rng_int(&g, WV_NPAL); while (pal == was);
        p->ext[EXT_PAL] = (uint8_t)pal;
    }
    patch_roll_phrases(p, rng_u32(&g));
    patch_roll_sounds(p, rng_u32(&g));
    patch_roll_lengths(p, rng_u32(&g));
}

void patch_name(uint32_t seed, char *out)
{
    static const char *const A[16] = { "AMBER", "SLOW", "PALE", "WORN", "DUSK", "SALT", "FADED", "HOLLOW", "QUIET",
                                       "SOFT", "GREY", "WARM", "LOW", "DISTANT", "LATE", "DRIFTING" };
    static const char *const N[16] = { "REEL", "SHORE", "ROOM", "HARBOUR", "FIELD", "LOOP", "AIRPORT", "WIRE",
                                       "GLASS", "TIDE", "LANTERN", "ORCHARD", "ATTIC", "SIGNAL", "HAZE", "MORNING" };
    uint32_t h = mix32(seed);
    const char *a = A[h & 15], *n = N[(h >> 4) & 15];
    while (*a) *out++ = *a++;
    *out++ = ' ';
    while (*n) *out++ = *n++;
    *out = 0;
}

/* ------------------------------------------------------------------ the phrases */
static void add(Phrase *ph, int step, int len, int note, int vel)
{
    if (ph->n >= PH_MAX) return;
    PhEv *e = &ph->ev[ph->n++];
    e->step = (uint8_t)step; e->len = (uint8_t)(len > 255 ? 255 : len); e->note = (int8_t)note; e->vel = (uint8_t)vel;
}

static float att_s(int a) { return 0.002f * fm_exp2f((float)a * 0.1097f); }   /* 0..100: 2 ms .. 4 s */
static float rel_s(int r) { return 0.05f * fm_exp2f((float)r * 0.0632f); }    /* 0..100: 50 ms .. 4 s */

void phrases_make(Recipe *r, const Patch *p, int bars)
{
    const Scale *sc = &SCALES[p->scale % NUM_SCALES];
    int sn = sc->n, L0 = bars * 16;
    r->L0 = L0; r->drone = p->drone; r->kick = p->kick; r->kweight = p->kweight * 0.01f; r->ktone = p->ktone * 0.01f;
    r->swing = (float)(p->ext[EXT_SWING] > 60 ? 60 : p->ext[EXT_SWING]) * 0.01f;
    for (int t = 0; t < NTRK; t++) r->ph[t].n = 0;
    Rng g; rng_seed(&g, p->ph_seed);
    /* the harmony: a chord a bar, home first, then down a third or a fourth and back */
    static const int8_t PROG[4][4] = { { 0, 5, 0, 5 }, { 0, 3, 5, 0 }, { 0, 5, 3, 4 }, { 0, 0, 5, 5 } };
    int pr = rng_int(&g, 4), root[4];
    for (int b = 0; b < 4; b++) root[b] = sn == 5 ? PROG[pr][b] * 3 / 5 : PROG[pr][b];
    int k12 = p->key % 12;
    /* (each track its own dice, so one track's phrase can be dealt anew alone: patch_roll_track moves its ext byte) */
    Rng tg[NTRK];
    for (int t = 0; t < NTRK; t++) rng_seed(&tg[t], p->ph_seed ^ (uint32_t)(t + 1) * 0x9E3779B9u ^ (uint32_t)p->ext[EXT_SALT + t] * 0x85EBCA6Bu);
    /* (v0.2: other chords, dealt with the phrases; 0 keeps v0.1's; v0.14: eight more, 9-16: two-chord vamps, one chord,
     * modal turns) */
    if (p->ext[EXT_PROG]) {
        static const int8_t PROGS2[8][4] = { { 0, 5, 3, 4 }, { 0, 3, 0, 4 }, { 0, 4, 5, 3 }, { 0, -2, -3, -4 },
                                             { 0, 2, 5, 4 }, { 0, 0, 3, 3 }, { 0, 6, 5, 4 }, { 0, 5, 1, 4 } };
        static const int8_t PROGS3[8][4] = { { 0, -1, 0, -1 }, { 0, 3, 0, 3 }, { 0, 1, 0, 1 }, { 0, 2, 3, 1 },
                                             { 0, 5, 2, 6 }, { 0, -1, -2, -1 }, { 0, 0, 0, 0 }, { 0, -3, -2, -1 } };
        int v = p->ext[EXT_PROG] - 1;
        const int8_t *q = v < 8 ? PROGS2[v] : PROGS3[(v - 8) % 8];
        for (int b = 0; b < 4; b++) root[b] = sn == 5 ? (q[b] * 5 + (q[b] < 0 ? -3 : 3)) / 7 : q[b];
    }
    /* (v0.14) the chord under each half bar: a bar each (as before), two bars each, or half a bar each */
    int harm = p->ext[EXT_HARM] % 3, rt[16];     /* (v0.16: eight bars' worth; four bars as before) */
    for (int h = 0; h < 16; h++) rt[h] = harm == 1 ? root[(h >> 2) & 3] : harm == 2 ? root[h & 3] : root[(h >> 1) & 3];
#define RT(st) rt[((st) >> 3) & 15]
    int cl = harm == 1 ? 32 : harm == 2 ? 8 : 16;
    /* (v0.14) the pad's chords: triads (as before), or sus2, sus4, sevenths (no fifth), open ninths, wide tenths */
    static const int8_t VO[6][3] = { { 0, 2, 4 }, { 0, 1, 4 }, { 0, 3, 4 }, { 0, 2, 6 }, { 0, 4, 8 }, { 0, 4, 9 } };
    const int8_t *vo = VO[p->ext[EXT_VOICE] % 6];
    int dn = 36 + k12 - (k12 > 4 ? 12 : 0);
    /* 1: the kick, its downbeat at the tape's start; or the drone, low */
    if (p->drone) {
        switch (style_of(TR_KICK, 1, p->ext[EXT_STYLE + 0])) {
        case 1:                                  /* OCTAVES: the root and its octave, the fifth faint between */
            add(&r->ph[0], 0, L0, dn, 92); add(&r->ph[0], 0, L0, dn + 12, 62); add(&r->ph[0], 0, L0, dn + 7, 40);
            break;
        case 2:                                  /* LOW AND HIGH: the root low, the fifth two octaves up, faint */
            add(&r->ph[0], 0, L0, dn, 96); add(&r->ph[0], 0, L0, dn + 31, 36);
            break;
        case 3:                                  /* FOLLOWS: the chord's root a bar */
            for (int o = 0; o < L0; o += cl) add(&r->ph[0], o, L0 - o < cl ? L0 - o : cl, deg_note(sc, dn, RT(o)), 92);
            break;
        case 4:                                  /* CLUSTER (v0.14): the root, the fifth, and the second an octave up, faint */
            add(&r->ph[0], 0, L0, dn, 90); add(&r->ph[0], 0, L0, dn + 7, 54); add(&r->ph[0], 0, L0, deg_note(sc, dn + 12, 1), 38);
            break;
        case 5: {                                /* BREATHES (v0.14): the fifth held, the root swelling in and away each two bars */
            int sp = bars >= 2 ? 32 : 16;
            add(&r->ph[0], 0, L0, dn + 7, 56);
            for (int o = 0; o < L0; o += sp) add(&r->ph[0], o, sp * 3 / 4, dn, 96);
            break; }
        default:                                 /* ROOT FIFTH (v0.1's) */
            add(&r->ph[0], 0, L0, dn, 96); add(&r->ph[0], 0, L0, dn + 7, 60);
            break;
        }
    } else {
        int s = style_of(TR_KICK, 0, p->ext[EXT_STYLE + 0]);
        for (int b = 0; b < bars; b++) {
            int o = b * 16;
            switch (s) {
            case 1: add(&r->ph[0], o, 4, 33, 112); add(&r->ph[0], o + 4, 4, 33, 72); add(&r->ph[0], o + 8, 4, 33, 96); add(&r->ph[0], o + 12, 4, 33, 72); break;   /* FOUR */
            case 2: add(&r->ph[0], o, 8, 33, 118); break;                                                           /* HALF TIME */
            case 3: add(&r->ph[0], o, 2, 33, 116); add(&r->ph[0], o + 3, 4, 33, 78); break;                         /* HEARTBEAT */
            case 4: add(&r->ph[0], o, 4, 33, 116); add(&r->ph[0], o + 6, 4, 33, 86); add(&r->ph[0], o + 12, 4, 33, 92); break;   /* DOTTED */
            case 5: add(&r->ph[0], o, 4, 33, 118); add(&r->ph[0], o + 7, 2, 33, 62); add(&r->ph[0], o + 10, 4, 33, 100); break;   /* LOOSE (v0.14) */
            case 6: add(&r->ph[0], o, 4, 33, 120); break;                                                           /* ONE (v0.14) */
            default: add(&r->ph[0], o, 4, 33, 120); add(&r->ph[0], o + 8, 4, 33, 88); break;                        /* 1 AND 3 (v0.1's) */
            }
        }
        if (s == 0) { if (rng_chance(&tg[0], 0.5f)) add(&r->ph[0], L0 - 2, 2, 33, 52); }
        else if (s == 2 && rng_chance(&tg[0], 0.5f)) add(&r->ph[0], L0 - 6, 2, 33, 60);
        else if (s == 6 && bars >= 2 && rng_chance(&tg[0], 0.5f)) add(&r->ph[0], L0 - 8, 4, 33, 70);
    }
    /* 2: the pad, close round middle C (v0.14: an octave up, now and then) */
    int pbase0 = 48 + (k12 + 7) % 12 - 7 + 12, pbase = pbase0 + (p->ext[EXT_REG] & 1 ? 12 : 0);
    switch (style_of(TR_PAD, 0, p->ext[EXT_STYLE + 1])) {
    case 1:                                      /* STILL: the home chord held the whole loop, its seventh in it */
        add(&r->ph[1], 0, L0, deg_note(sc, pbase, 0), 66); add(&r->ph[1], 0, L0, deg_note(sc, pbase, 2), 60);
        add(&r->ph[1], 0, L0, deg_note(sc, pbase, 4), 56); add(&r->ph[1], 0, L0, deg_note(sc, pbase, sn == 5 ? 4 : 6), 44);
        break;
    case 2:                                      /* PULSE: the bar's chord on every beat, short */
        for (int b = 0; b < bars; b++) for (int q = 0; q < 4; q++) {
            int o = b * 16 + q * 4, d = RT(o), v = q == 0 ? 62 : 48;
            add(&r->ph[1], o, 3, deg_note(sc, pbase, d + vo[0]), v); add(&r->ph[1], o, 3, deg_note(sc, pbase, d + vo[1]), v - 6);
            add(&r->ph[1], o, 3, deg_note(sc, pbase, d + vo[2]), v - 8);
        }
        break;
    case 3:                                      /* ARPEGGIO: the chord's notes one after another, a beat each, ringing over */
        for (int b = 0; b < bars; b++) {
            static const int8_t AR[4] = { 0, 2, 4, 7 };
            for (int q = 0; q < 4; q++) add(&r->ph[1], b * 16 + q * 4, 8, deg_note(sc, pbase, RT(b * 16 + q * 4) + AR[q] * sn / 7), 60 - 4 * q);
        }
        break;
    case 4:                                      /* SWELLS: a chord every two bars, long */
        for (int b = 0; b < bars; b += 2) {
            int len = L0 - b * 16 < 32 ? L0 - b * 16 : 32, d = RT(b * 16);
            add(&r->ph[1], b * 16, len, deg_note(sc, pbase, d + vo[0]), 70); add(&r->ph[1], b * 16, len, deg_note(sc, pbase, d + vo[1]), 62);
            add(&r->ph[1], b * 16, len, deg_note(sc, pbase, d + vo[2]), 58);
        }
        break;
    case 5:                                      /* OFFBEAT (v0.14): short chords on the and of every beat */
        for (int b = 0; b < bars; b++) for (int q = 0; q < 4; q++) {
            int o = b * 16 + q * 4 + 2, d = RT(o), v = q == 0 ? 64 : 54;
            add(&r->ph[1], o, 2, deg_note(sc, pbase, d + vo[0]), v); add(&r->ph[1], o, 2, deg_note(sc, pbase, d + vo[1]), v - 4);
            add(&r->ph[1], o, 2, deg_note(sc, pbase, d + vo[2]), v - 6);
        }
        break;
    case 6:                                      /* STABS (v0.14): three short chords a bar, off the beat */
        for (int b = 0; b < bars; b++) {
            static const int8_t AT[3] = { 0, 6, 10 }, LN[3] = { 3, 2, 4 }, VL[3] = { 66, 52, 58 };
            for (int i = 0; i < 3; i++) {
                int o = b * 16 + AT[i], d = RT(o);
                add(&r->ph[1], o, LN[i], deg_note(sc, pbase, d + vo[0]), VL[i]); add(&r->ph[1], o, LN[i], deg_note(sc, pbase, d + vo[1]), VL[i] - 4);
                add(&r->ph[1], o, LN[i], deg_note(sc, pbase, d + vo[2]), VL[i] - 6);
            }
        }
        break;
    default:                                     /* HELD: the bar's chord held across it (v0.1's) */
        for (int o = 0; o < L0; o += cl) {
            int d = RT(o), len = L0 - o < cl ? L0 - o : cl;
            add(&r->ph[1], o, len, deg_note(sc, pbase, d + vo[0]), 70);
            add(&r->ph[1], o, len, deg_note(sc, pbase, d + vo[1]), 62);
            add(&r->ph[1], o, len, deg_note(sc, pbase, d + vo[2]), 58);
        }
        break;
    }
    /* 3: the melody */
    {
        Rng *m = &tg[2];
        int mbase = pbase0 + 12 + (p->ext[EXT_MOCT] == 1 ? 12 : p->ext[EXT_MOCT] == 2 ? -12 : 0);
        switch (style_of(TR_MELODY, 0, p->ext[EXT_STYLE + 2])) {
        case 1: {                                /* RISE: cascades climbing from low in the scale */
            int step = rng_int(m, 3) * 2;
            while (step < L0 - 2) {
                int d = rng_int(m, sn), k = 3 + rng_int(m, 3);
                for (int i = 0; i < k && step < L0 - 1; i++) {
                    add(&r->ph[2], step, 2, deg_note(sc, mbase, d), 70 + 7 * i);
                    d += 1 + (rng_chance(m, 0.3f) ? 1 : 0);
                    step += rng_chance(m, 0.65f) ? 2 : 3;
                }
                step += 4 + rng_int(m, 3) * 2;
            }
            break; }
        case 2: {                                /* SPARSE: a few long notes, wide apart (Eno's) */
            int n = 3 + rng_int(m, 3), step = rng_int(m, 4) * 2;
            if (bars > 4) n = n * bars / 4;      /* (v0.16: a longer tape, as many to a bar) */
            for (int i = 0; i < n && step < L0 - 2; i++) {
                int len = 6 + rng_int(m, 6);
                add(&r->ph[2], step, len, deg_note(sc, mbase, rng_int(m, sn + 3)), 74 + rng_int(m, 20));
                step += (L0 / n) + (rng_int(m, 3) - 1) * 2;
            }
            break; }
        case 3:                                  /* ARPEGGIO: the bar's chord up and down in eighths, some left out */
            for (int b = 0; b < bars; b++) {
                static const int8_t AR[8] = { 0, 2, 4, 7, 9, 7, 4, 2 };
                for (int q = 0; q < 8; q++) if (!rng_chance(m, 0.25f))
                    add(&r->ph[2], b * 16 + q * 2, 2, deg_note(sc, mbase, RT(b * 16 + q * 2) + AR[q] * sn / 7), q == 0 ? 90 : 70);
            }
            break;
        case 4: {                                /* MOTIF: three or four notes, played at each bar from its chord */
            int k = 3 + rng_int(m, 2), at[4], dg[4];
            for (int i = 0; i < k; i++) { at[i] = i == 0 ? rng_int(m, 2) * 2 : at[i - 1] + 2 + rng_int(m, 2) * 2; dg[i] = rng_int(m, 5) - 1; }
            for (int b = 0; b < bars; b++) for (int i = 0; i < k; i++) if (at[i] < 15)
                add(&r->ph[2], b * 16 + at[i], 2, deg_note(sc, mbase, RT(b * 16 + at[i]) + dg[i]), 88 - 6 * i);
            break; }
        case 5: {                                /* WANDER: a step or two up or down at a time, with rests */
            int d = rng_int(m, sn) + 2, step = 0;
            while (step < L0 - 1) {
                if (!rng_chance(m, 0.25f)) add(&r->ph[2], step, 2, deg_note(sc, mbase, d), 70 + rng_int(m, 22));
                d += rng_chance(m, 0.5f) ? (rng_chance(m, 0.3f) ? 2 : 1) : (rng_chance(m, 0.3f) ? -2 : -1);
                if (d < -2) d = -2;
                if (d > sn + 4) d = sn + 4;
                step += 2 + rng_int(m, 2) * 2;
            }
            break; }
        case 6: {                                /* GHOST (v0.14): one or two long notes in the whole loop, on the chord */
            static const int8_t CT[4] = { 0, 2, 4, 7 };
            int n = (1 + rng_int(m, 2)) * (bars > 4 ? 2 : 1);   /* (v0.16: a longer tape, one or two each four bars) */
            for (int i = 0; i < n; i++) {
                int step = i * L0 / n + rng_int(m, 3) * 2, len = 10 + rng_int(m, 8);
                if (step > L0 - 4) break;
                if (len > L0 - step - 1) len = L0 - step - 1;
                add(&r->ph[2], step, len, deg_note(sc, mbase, RT(step) + CT[rng_int(m, 4)] * sn / 7), 70 + rng_int(m, 16));
            }
            break; }
        case 7: {                                /* BELLS (v0.14): the chord's notes on the beats, ringing, some left out */
            static const int8_t CT[4] = { 0, 2, 4, 7 };
            for (int q = 0; q < L0 / 4; q++) if (!rng_chance(m, 0.35f)) {
                int o = q * 4;
                add(&r->ph[2], o, 6, deg_note(sc, mbase, RT(o) + CT[rng_int(m, 4)] * sn / 7), q % 4 == 0 ? 86 : 68 + rng_int(m, 12));
            }
            break; }
        default: {                               /* FALL (v0.1's): cascades stepping down from somewhere high */
            int step = rng_int(m, 3) * 2;
            while (step < L0 - 2) {
                int d = sn + 1 + rng_int(m, sn), k = 3 + rng_int(m, 3);
                for (int i = 0; i < k && step < L0 - 1; i++) {
                    add(&r->ph[2], step, 2, deg_note(sc, mbase, d), 92 - 8 * i);
                    d -= 1 + (rng_chance(m, 0.3f) ? 1 : 0);
                    step += rng_chance(m, 0.65f) ? 2 : 3;
                }
                step += 4 + rng_int(m, 3) * 2;
            }
            break; }
        }
    }
    if (p->ext[EXT_MREG])                        /* (v0.4: anything over D6, ~1.2 kHz, an octave down: not piercing) */
        for (int i = 0; i < r->ph[2].n; i++) while (r->ph[2].ev[i].note > 86) r->ph[2].ev[i].note -= 12;
    /* 4: the bass (v0.14: an octave up, now and then) */
    {
        int bbase = 36 + k12 - (k12 > 6 ? 12 : 0) + (p->ext[EXT_REG] & 2 ? 12 : 0);
        Rng *q = &tg[3];
        int bs = style_of(TR_BASS, 0, p->ext[EXT_STYLE + 3]);
        for (int b = 0; b < bars; b++) {
            int o = b * 16, d = RT(o);
            switch (bs) {
            case 1: add(&r->ph[3], o, 16, deg_note(sc, bbase, 0), 96); break;                                      /* PEDAL: the key's root */
            case 2: for (int e = 0; e < 8; e++) add(&r->ph[3], o + e * 2, 1, deg_note(sc, bbase, RT(o + e * 2)), e & 1 ? 62 : 86); break;   /* PULSE */
            case 3: {                                                                                             /* WALK */
                static const int8_t W[4] = { 0, 2, 4, 5 };
                for (int s = 0; s < 4; s++) {
                    int dd = harm == 2 ? RT(o + s * 4) + (s & 1 ? 2 : 0) : d + W[s] * sn / 7;
                    add(&r->ph[3], o + s * 4, 3, deg_note(sc, bbase, dd), s ? 78 : 98);
                }
                break; }
            case 4: add(&r->ph[3], o, 3, deg_note(sc, bbase, d), 98); add(&r->ph[3], o + 3, 3, deg_note(sc, bbase, d), 76);   /* SYNCOPATED */
                    add(&r->ph[3], o + 6, 4, deg_note(sc, bbase, RT(o + 6) + (sn == 5 ? 3 : 4)), 82); add(&r->ph[3], o + 10, 4, deg_note(sc, bbase, RT(o + 10)), 74); break;
            case 5: if ((b & 1) == 0) add(&r->ph[3], o, 12, deg_note(sc, bbase, d), 96); break;                    /* SPARSE */
            case 6: for (int e = 0; e < 8; e++) add(&r->ph[3], o + e * 2, 1, deg_note(sc, bbase, RT(o + e * 2)) + (e & 1 ? 12 : 0), e & 1 ? 66 : 92); break;   /* OCTAVES (v0.14) */
            case 7: for (int h = 0; h < 16; h += cl < 16 ? cl : 16) add(&r->ph[3], o + h, cl < 16 ? cl : 16, deg_note(sc, bbase, RT(o + h)), 92); break;   /* HELD (v0.14): the chord's root, legato */
            default: {                                                                                            /* ROOT FIFTH (v0.1's) */
                int w = rng_int(q, 3);
                add(&r->ph[3], o, 6, deg_note(sc, bbase, d), 100);
                if (w == 0) add(&r->ph[3], o + 10, 4, deg_note(sc, bbase, RT(o + 10) + (sn == 5 ? 3 : 4)), 84);
                else if (w == 1) add(&r->ph[3], o + 10, 3, deg_note(sc, bbase, RT(o + 10) + sn), 80);
                else add(&r->ph[3], o + 12, 3, deg_note(sc, bbase, RT(o + 12)), 78);
                break; }
            }
        }
    }
#undef RT
    /* (v0.14) a kind of tape: each note's loudness a little apart, as played */
    if (p->ext[EXT_FEEL]) {
        Rng h, h2; rng_seed(&h, p->ph_seed ^ 0xB0B0u); rng_seed(&h2, p->ph_seed ^ 0xB0B1u);
        for (int t = 0; t < NTRK; t++) for (int i = 0; i < r->ph[t].n; i++) {
            /* (v0.16: a track's notes past its first 40 (v0.14-v0.15 held no more) their own dice, so the ones before keep theirs) */
            int v = r->ph[t].ev[i].vel + rng_int(i < 40 ? &h : &h2, 15) - 7;
            r->ph[t].ev[i].vel = (uint8_t)(v < 20 ? 20 : v > 127 ? 127 : v);
        }
    }
    for (int t = 0; t < NTRK; t++) patch_sound(p, t, &r->snd[t]);
}

void patch_sound(const Patch *p, int t, Sound *s)
{
    memset(s, 0, sizeof *s);
    s->engine = p->eng[t]; s->tone = (float)p->tone[t] * 0.01f; s->weight = (float)p->weight[t] * 0.01f;
    s->weird = 0.05f + (float)p->ext[EXT_WEIRD + t] * 0.01f;
    s->attack = att_s(p->attack[t]); s->release = rel_s(p->release[t]);
    s->sweep = (t == TR_BASS ? 0.1f : 0.0f) + (float)p->ext[EXT_SWEEP + t] * 0.01f; s->reso = 0.1f;
}
