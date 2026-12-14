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
const char *const STYLE_NAME[4][6] = {
    { "1 AND 3", "FOUR", "HALF TIME", "HEARTBEAT", "DOTTED", "" },
    { "HELD", "STILL", "PULSE", "ARPEGGIO", "SWELLS", "" },
    { "FALL", "RISE", "SPARSE", "ARPEGGIO", "MOTIF", "WANDER" },
    { "ROOT FIFTH", "PEDAL", "PULSE", "WALK", "SYNCOPATED", "SPARSE" },
};
static const char *const DRONE_STYLE[4] = { "ROOT FIFTH", "OCTAVES", "LOW AND HIGH", "FOLLOWS" };
int style_n(int t, int drone) { return t == TR_KICK ? (drone ? 4 : 5) : t == TR_PAD ? 5 : 6; }
const char *style_name(int t, int drone, int s) { return t == TR_KICK && drone ? DRONE_STYLE[s % 4] : STYLE_NAME[t & 3][s % style_n(t, drone)]; }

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
    if (p->tempo > 160 || p->bars < 1 || p->bars > 4 || p->key > 11 || p->scale >= NUM_SCALES) return 0;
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
    p->tempo = cap(p->tempo, 0, 160); p->bars = cap(p->bars, 1, 4); p->key = (uint8_t)(p->key % 12); p->scale = (uint8_t)(p->scale % NUM_SCALES);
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
}

int patch_bars_fit(const Patch *p, float fit_s, float bpm)
{
    (void)p;
    float bar_s = 4.0f * 60.0f / bpm;
    int b = (int)(fit_s / bar_s);
    return b < 1 ? 1 : b > 4 ? 4 : b;
}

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
    static const uint8_t ELO[NTRK] = { 10, 10, 20, 0 }, EHI[NTRK] = { 30, 35, 70, 0 };
    patch_char_set(p, EXT_RVS + t, RLO[t] + rng_int(&g, RHI[t] - RLO[t] + 1));
    patch_char_set(p, EXT_ECS + t, rng_chance(&g, EP[t]) ? ELO[t] + rng_int(&g, EHI[t] - ELO[t] + 1) : 0);
}

void patch_roll_track(Patch *p, int t, uint32_t seed)
{
    Patch q = *p;                                /* the track's sound from a new dealing, its phrase from a new seed's */
    patch_roll_sounds(&q, seed);
    p->eng[t] = q.eng[t]; p->tone[t] = q.tone[t]; p->weight[t] = q.weight[t]; p->attack[t] = q.attack[t]; p->release[t] = q.release[t];
    if (t == TR_KICK) { p->kick = q.kick; p->kweight = q.kweight; p->ktone = q.ktone; p->drone = (uint8_t)(seed >> 7 & 1u); }
    p->ext[EXT_WEIRD + t] = q.ext[EXT_WEIRD + t]; p->ext[EXT_SWEEP + t] = q.ext[EXT_SWEEP + t];
    /* (its phrase: the phrase seed moved for this track alone, phrases_make taking each track's own from it; a new way
     * of playing too) */
    p->ext[EXT_SALT + t] = (uint8_t)(p->ext[EXT_SALT + t] + 1u + (seed >> 9) % 250u);
    p->ext[EXT_STYLE + t] = (uint8_t)(seed >> 17 & 7u);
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
    if (new_tempo) p->tempo = (uint8_t)(58 + rng_int(&g, 39) - 40);   /* 58-96 BPM */
    if (new_key) p->key = (uint8_t)((p->key + (rng_chance(&g, 0.5f) ? 7 : 5)) % 12);   /* round the circle of fifths */
    static const uint8_t SC[10] = { 0, 0, 1, 2, 2, 3, 3, 4, 5, 1 };
    p->scale = SC[rng_int(&g, 10)];
    int fit = patch_bars_fit(p, fit_s, (float)(40 + p->tempo));
    static const uint8_t BARS[8] = { 2, 2, 2, 2, 3, 4, 4, 1 };
    int b = BARS[rng_int(&g, 8)]; if (b > fit) b = fit;
    p->bars = (uint8_t)b;
    p->drone = (uint8_t)rng_chance(&g, 0.5f);    /* track 1: the kick or a low drone, by the dice (the owner's) */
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
    /* (v0.2: other chords, dealt with the phrases; 0 keeps v0.1's) */
    if (p->ext[EXT_PROG]) {
        static const int8_t PROGS2[8][4] = { { 0, 5, 3, 4 }, { 0, 3, 0, 4 }, { 0, 4, 5, 3 }, { 0, -2, -3, -4 },
                                             { 0, 2, 5, 4 }, { 0, 0, 3, 3 }, { 0, 6, 5, 4 }, { 0, 5, 1, 4 } };
        const int8_t *q = PROGS2[(p->ext[EXT_PROG] - 1) % 8];
        for (int b = 0; b < 4; b++) root[b] = sn == 5 ? (q[b] * 5 + (q[b] < 0 ? -3 : 3)) / 7 : q[b];
    }
    int dn = 36 + k12 - (k12 > 4 ? 12 : 0);
    /* 1: the kick, its downbeat at the tape's start; or the drone, low */
    if (p->drone) {
        switch (p->ext[EXT_STYLE + 0] % 4) {
        case 1:                                  /* OCTAVES: the root and its octave, the fifth faint between */
            add(&r->ph[0], 0, L0, dn, 92); add(&r->ph[0], 0, L0, dn + 12, 62); add(&r->ph[0], 0, L0, dn + 7, 40);
            break;
        case 2:                                  /* LOW AND HIGH: the root low, the fifth two octaves up, faint */
            add(&r->ph[0], 0, L0, dn, 96); add(&r->ph[0], 0, L0, dn + 31, 36);
            break;
        case 3:                                  /* FOLLOWS: the chord's root a bar */
            for (int b = 0; b < bars; b++) add(&r->ph[0], b * 16, 16, deg_note(sc, dn, root[b]), 92);
            break;
        default:                                 /* ROOT FIFTH (v0.1's) */
            add(&r->ph[0], 0, L0, dn, 96); add(&r->ph[0], 0, L0, dn + 7, 60);
            break;
        }
    } else {
        int s = p->ext[EXT_STYLE + 0] % 5;
        for (int b = 0; b < bars; b++) {
            int o = b * 16;
            switch (s) {
            case 1: add(&r->ph[0], o, 4, 33, 112); add(&r->ph[0], o + 4, 4, 33, 72); add(&r->ph[0], o + 8, 4, 33, 96); add(&r->ph[0], o + 12, 4, 33, 72); break;   /* FOUR */
            case 2: add(&r->ph[0], o, 8, 33, 118); break;                                                           /* HALF TIME */
            case 3: add(&r->ph[0], o, 2, 33, 116); add(&r->ph[0], o + 3, 4, 33, 78); break;                         /* HEARTBEAT */
            case 4: add(&r->ph[0], o, 4, 33, 116); add(&r->ph[0], o + 6, 4, 33, 86); add(&r->ph[0], o + 12, 4, 33, 92); break;   /* DOTTED */
            default: add(&r->ph[0], o, 4, 33, 120); add(&r->ph[0], o + 8, 4, 33, 88); break;                        /* 1 AND 3 (v0.1's) */
            }
        }
        if (s == 0) { if (rng_chance(&tg[0], 0.5f)) add(&r->ph[0], L0 - 2, 2, 33, 52); }
        else if (s == 2 && rng_chance(&tg[0], 0.5f)) add(&r->ph[0], L0 - 6, 2, 33, 60);
    }
    /* 2: the pad, close round middle C */
    int pbase = 48 + (k12 + 7) % 12 - 7 + 12;
    switch (p->ext[EXT_STYLE + 1] % 5) {
    case 1:                                      /* STILL: the home chord held the whole loop, its seventh in it */
        add(&r->ph[1], 0, L0, deg_note(sc, pbase, 0), 66); add(&r->ph[1], 0, L0, deg_note(sc, pbase, 2), 60);
        add(&r->ph[1], 0, L0, deg_note(sc, pbase, 4), 56); add(&r->ph[1], 0, L0, deg_note(sc, pbase, sn == 5 ? 4 : 6), 44);
        break;
    case 2:                                      /* PULSE: the bar's chord on every beat, short */
        for (int b = 0; b < bars; b++) for (int q = 0; q < 4; q++) {
            int d = root[b], o = b * 16 + q * 4, v = q == 0 ? 62 : 48;
            add(&r->ph[1], o, 3, deg_note(sc, pbase, d), v); add(&r->ph[1], o, 3, deg_note(sc, pbase, d + 2), v - 6);
            add(&r->ph[1], o, 3, deg_note(sc, pbase, d + 4), v - 8);
        }
        break;
    case 3:                                      /* ARPEGGIO: the chord's notes one after another, a beat each, ringing over */
        for (int b = 0; b < bars; b++) {
            static const int8_t AR[4] = { 0, 2, 4, 7 };
            for (int q = 0; q < 4; q++) add(&r->ph[1], b * 16 + q * 4, 8, deg_note(sc, pbase, root[b] + AR[q] * sn / 7), 60 - 4 * q);
        }
        break;
    case 4:                                      /* SWELLS: a chord every two bars, long */
        for (int b = 0; b < bars; b += 2) {
            int len = L0 - b * 16 < 32 ? L0 - b * 16 : 32;
            add(&r->ph[1], b * 16, len, deg_note(sc, pbase, root[b]), 70); add(&r->ph[1], b * 16, len, deg_note(sc, pbase, root[b] + 2), 62);
            add(&r->ph[1], b * 16, len, deg_note(sc, pbase, root[b] + 4), 58);
        }
        break;
    default:                                     /* HELD: the bar's chord held across it (v0.1's) */
        for (int b = 0; b < bars; b++) {
            int d = root[b];
            add(&r->ph[1], b * 16, 16, deg_note(sc, pbase, d), 70);
            add(&r->ph[1], b * 16, 16, deg_note(sc, pbase, d + 2), 62);
            add(&r->ph[1], b * 16, 16, deg_note(sc, pbase, d + 4), 58);
        }
        break;
    }
    /* 3: the melody */
    {
        Rng *m = &tg[2];
        int mbase = pbase + 12 + (p->ext[EXT_MOCT] == 1 ? 12 : p->ext[EXT_MOCT] == 2 ? -12 : 0);
        switch (p->ext[EXT_STYLE + 2] % 6) {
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
                    add(&r->ph[2], b * 16 + q * 2, 2, deg_note(sc, mbase, root[b] + AR[q] * sn / 7), q == 0 ? 90 : 70);
            }
            break;
        case 4: {                                /* MOTIF: three or four notes, played at each bar from its chord */
            int k = 3 + rng_int(m, 2), at[4], dg[4];
            for (int i = 0; i < k; i++) { at[i] = i == 0 ? rng_int(m, 2) * 2 : at[i - 1] + 2 + rng_int(m, 2) * 2; dg[i] = rng_int(m, 5) - 1; }
            for (int b = 0; b < bars; b++) for (int i = 0; i < k; i++) if (at[i] < 15)
                add(&r->ph[2], b * 16 + at[i], 2, deg_note(sc, mbase, root[b] + dg[i]), 88 - 6 * i);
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
    /* 4: the bass */
    {
        int bbase = 36 + k12 - (k12 > 6 ? 12 : 0);
        Rng *q = &tg[3];
        for (int b = 0; b < bars; b++) {
            int d = root[b], o = b * 16;
            switch (p->ext[EXT_STYLE + 3] % 6) {
            case 1: add(&r->ph[3], o, 16, deg_note(sc, bbase, 0), 96); break;                                      /* PEDAL: the key's root */
            case 2: for (int e = 0; e < 8; e++) add(&r->ph[3], o + e * 2, 1, deg_note(sc, bbase, d), e & 1 ? 62 : 86); break;   /* PULSE */
            case 3: {                                                                                             /* WALK */
                static const int8_t W[4] = { 0, 2, 4, 5 };
                for (int s = 0; s < 4; s++) add(&r->ph[3], o + s * 4, 3, deg_note(sc, bbase, d + W[s] * sn / 7), s ? 78 : 98);
                break; }
            case 4: add(&r->ph[3], o, 3, deg_note(sc, bbase, d), 98); add(&r->ph[3], o + 3, 3, deg_note(sc, bbase, d), 76);   /* SYNCOPATED */
                    add(&r->ph[3], o + 6, 4, deg_note(sc, bbase, d + (sn == 5 ? 3 : 4)), 82); add(&r->ph[3], o + 10, 4, deg_note(sc, bbase, d), 74); break;
            case 5: if ((b & 1) == 0) add(&r->ph[3], o, 12, deg_note(sc, bbase, d), 96); break;                    /* SPARSE */
            default: {                                                                                            /* ROOT FIFTH (v0.1's) */
                int w = rng_int(q, 3);
                add(&r->ph[3], o, 6, deg_note(sc, bbase, d), 100);
                if (w == 0) add(&r->ph[3], o + 10, 4, deg_note(sc, bbase, d + (sn == 5 ? 3 : 4)), 84);
                else if (w == 1) add(&r->ph[3], o + 10, 3, deg_note(sc, bbase, d + sn), 80);
                else add(&r->ph[3], o + 12, 3, deg_note(sc, bbase, d), 78);
                break; }
            }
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
