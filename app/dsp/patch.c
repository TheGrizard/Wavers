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
    static const uint8_t DRONES[4] = { E_RUMBLE, E_BOWED, E_SINE, E_ORGAN };
    static const uint8_t PADS[5] = { E_JUNO, E_STRINGS, E_CHOIR, E_WAVES, E_JUNO };
    static const uint8_t MELS[6] = { E_EPIANO, E_MALLET, E_BOWL, E_GLASS, E_PLUCK, E_EPIANO };
    static const uint8_t BASSES[4] = { E_SUB, E_TRI, E_LADDER, E_SINE };
    p->eng[TR_KICK] = DRONES[rng_int(&g, 4)];
    p->tone[TR_KICK] = (uint8_t)(22 + rng_int(&g, 14)); p->weight[TR_KICK] = (uint8_t)(25 + rng_int(&g, 15));
    p->attack[TR_KICK] = 92; p->release[TR_KICK] = 92;
    p->eng[TR_PAD] = PADS[rng_int(&g, 5)];
    p->tone[TR_PAD] = (uint8_t)(25 + rng_int(&g, 16)); p->weight[TR_PAD] = (uint8_t)(18 + rng_int(&g, 18));
    p->attack[TR_PAD] = (uint8_t)(84 + rng_int(&g, 8)); p->release[TR_PAD] = (uint8_t)(86 + rng_int(&g, 8));
    p->eng[TR_MELODY] = MELS[rng_int(&g, 6)];
    p->tone[TR_MELODY] = (uint8_t)(38 + rng_int(&g, 18)); p->weight[TR_MELODY] = (uint8_t)(22 + rng_int(&g, 18));
    p->attack[TR_MELODY] = (uint8_t)(10 + rng_int(&g, 8)); p->release[TR_MELODY] = (uint8_t)(82 + rng_int(&g, 8));
    p->eng[TR_BASS] = BASSES[rng_int(&g, 4)];
    p->tone[TR_BASS] = (uint8_t)(24 + rng_int(&g, 12)); p->weight[TR_BASS] = (uint8_t)(30 + rng_int(&g, 15));
    p->attack[TR_BASS] = (uint8_t)(26 + rng_int(&g, 8)); p->release[TR_BASS] = (uint8_t)(58 + rng_int(&g, 10));
    static const uint8_t KICKS[8] = { KICK_808, KICK_808, KICK_808, KICK_808, KICK_THUD, KICK_THUD, KICK_TAPE, KICK_808 };
    p->kick = KICKS[rng_int(&g, 8)];
    p->kweight = (uint8_t)(45 + rng_int(&g, 20)); p->ktone = (uint8_t)(8 + rng_int(&g, 20));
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

void patch_roll_phrases(Patch *p, uint32_t seed) { p->ph_seed = seed; }

void patch_roll_track(Patch *p, int t, uint32_t seed)
{
    Patch q = *p;                                /* the track's sound from a new dealing, its phrase from a new seed's */
    patch_roll_sounds(&q, seed);
    p->eng[t] = q.eng[t]; p->tone[t] = q.tone[t]; p->weight[t] = q.weight[t]; p->attack[t] = q.attack[t]; p->release[t] = q.release[t];
    if (t == TR_KICK) { p->kick = q.kick; p->kweight = q.kweight; p->ktone = q.ktone; p->drone = (uint8_t)(seed >> 7 & 1u); }
    /* (its phrase: the phrase seed moved for this track alone, phrases_make taking each track's own from it) */
    p->ext[60 + t] = (uint8_t)(p->ext[60 + t] + 1u + (seed >> 9) % 250u);
}

void patch_roll(Patch *p, uint32_t seed, int new_key, int new_tempo, float fit_s)
{
    Rng g; rng_seed(&g, seed);
    p->seed = seed;
    if (new_tempo) p->tempo = (uint8_t)(62 + rng_int(&g, 27) - 40);   /* 62-88 BPM */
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
    for (int i = 0; i < 4; i++) p->ext[60 + i] = 0;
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
    for (int t = 0; t < NTRK; t++) rng_seed(&tg[t], p->ph_seed ^ (uint32_t)(t + 1) * 0x9E3779B9u ^ (uint32_t)p->ext[60 + t] * 0x85EBCA6Bu);
    /* 1: the kick, its downbeat at the tape's start, beat 3 softer, now and then a pickup into the loop's top; or the
     * drone: the key's root and its fifth held the whole loop, low */
    if (p->drone) {
        int dn = 36 + k12 - (k12 > 4 ? 12 : 0);
        add(&r->ph[0], 0, L0, dn, 96);
        add(&r->ph[0], 0, L0, dn + 7, 60);
    } else {
        for (int b = 0; b < bars; b++) {
            add(&r->ph[0], b * 16, 4, 33, 120);
            add(&r->ph[0], b * 16 + 8, 4, 33, 88);
        }
        if (rng_chance(&tg[0], 0.5f)) add(&r->ph[0], L0 - 2, 2, 33, 52);
    }
    /* 2: the pad: the bar's chord held across it, three notes close round middle C */
    int pbase = 48 + (k12 + 7) % 12 - 7 + 12;
    for (int b = 0; b < bars; b++) {
        int d = root[b];
        add(&r->ph[1], b * 16, 16, deg_note(sc, pbase, d), 70);
        add(&r->ph[1], b * 16, 16, deg_note(sc, pbase, d + 2), 62);
        add(&r->ph[1], b * 16, 16, deg_note(sc, pbase, d + 4), 58);
    }
    /* 3: the melody, FALL: cascades of a few notes stepping down the scale from somewhere high, an eighth or a dotted
     * eighth apart, a rest between */
    {
        Rng *m = &tg[2];
        int mbase = pbase + 12, step = rng_int(m, 3) * 2;
        while (step < L0 - 2) {
            int d = sn + 1 + rng_int(m, sn), k = 3 + rng_int(m, 3);
            for (int i = 0; i < k && step < L0 - 1; i++) {
                add(&r->ph[2], step, 2, deg_note(sc, mbase, d), 92 - 8 * i);
                d -= 1 + (rng_chance(m, 0.3f) ? 1 : 0);
                step += rng_chance(m, 0.65f) ? 2 : 3;
            }
            step += 4 + rng_int(m, 3) * 2;
        }
    }
    /* 4: the bass: the chord's root on the downbeat, held; its fifth or the octave late in the bar, simple */
    {
        int bbase = 36 + k12 - (k12 > 6 ? 12 : 0);
        for (int b = 0; b < bars; b++) {
            int d = root[b], w = rng_int(&tg[3], 3);
            add(&r->ph[3], b * 16, 6, deg_note(sc, bbase, d), 100);
            if (w == 0) add(&r->ph[3], b * 16 + 10, 4, deg_note(sc, bbase, d + (sn == 5 ? 3 : 4)), 84);
            else if (w == 1) add(&r->ph[3], b * 16 + 10, 3, deg_note(sc, bbase, d + sn), 80);
            else add(&r->ph[3], b * 16 + 12, 3, deg_note(sc, bbase, d), 78);
        }
    }
    for (int t = 0; t < NTRK; t++) patch_sound(p, t, &r->snd[t]);
}

void patch_sound(const Patch *p, int t, Sound *s)
{
    memset(s, 0, sizeof *s);
    s->engine = p->eng[t]; s->tone = (float)p->tone[t] * 0.01f; s->weight = (float)p->weight[t] * 0.01f; s->weird = 0.05f;
    s->attack = att_s(p->attack[t]); s->release = rel_s(p->release[t]);
    s->sweep = t == TR_BASS ? 0.1f : 0.0f; s->reso = 0.1f;
}
