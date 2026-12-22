/* SPDX-License-Identifier: MPL-2.0 */
/* Wavers: a generative tape-loop machine for the M-VAVE FM-1. REC prints four loops onto 4-bit tape (a soft kick or a
 * low drone, a warm pad, a falling melody, a simple bass line) and they loop from the tape: varispeed, reverse, DRIFT
 * stretching and shrinking them apart on the clock, MOVEMENT wobbling them, AGE wearing them. Part of fm1-base's unity
 * build (device/unity.c, host/plat_host.c): gfx.c and announce.c are in scope. Bubble Gardens' app (Expectation
 * Reality's and After Images' before it), its pages, its saving and its clock, made over for the tape.
 *
 * Controls
 *   K1-K4              at HOME the tracks' levels; HOME held + K1-K4 their speeds (x2, x1, x1/2, x1/4, and reversed);
 *                      on the other pages, their four settings
 *   HOME EDIT SEQ GLO FX LFO ENV ARP   the pages: HOME, TRACK (EDIT again: TRACK 2, TRACK 3), LENGTHS, MACROS (GLO
 *                      again: SCALE), FX: the reverb's sends, the echo's, SPACE; LFO: MOTION, WEAR; MIDI (ARP again:
 *                      USB AUDIO, BLUETOOTH)
 *   HOME held + the bottom four white keys   each track muted or not
 *   HOME tapped at HOME   the processor's load, the tape's length, whether saving works
 *   SELECT, SEL        the track the TRACK pages and the keys play
 *   PRESET             the chosen track's sound;   ALGORITHM   your saved patches
 *   REC                four new loops; held: new phrases, the same sounds; SEL held + REC: the chosen track anew;
 *                      EDIT held + REC: new sounds, the same phrases; SEQ held + REC: new DRIFT lengths (no print)
 *   SAVE               keep the patch (the recipe: loading prints it again); PLAY start (the tape spinning up) / stop
 *                      (winding down); HOME held + OCT- / OCT+ back and forward through what REC replaced;
 *                      OCT- / OCT+ the keys' octave
 *   white keys         the melody's sound in the scale; black keys, left to right: each track DOWN and UP (a pair
 *                      a track, a step along the speeds each press, on into reverse), then WOBBLE, WEAR, SCATTER held */
#include "fastmath.h"
#include "dsp/engine.h"
#include "btdev.h"

#ifdef PLAT_HOST
#include "audit_host.h"                    /* (the layout check: tests/layout.txt) */
#endif

static Engine eng PLAT_POOL;

/* the tape: on the FM-1 every byte of RAM nothing else is linked into (device/app_packed.ld: _pool_end .. _sram_end,
 * 8 KiB kept spare: 320,804 bytes in v0.1's build, 9.2 s a track; v0.4 ~278 KB, 7.9 s, the space taking ~40 KB); the
 * simulator the same */
#ifdef PLAT_HOST
static uint8_t tape_ram[261700u];            /* (as the FM-1's: v0.18 262,716 B; v0.18.1's own whispers in the filters ~0.55 KB more; v0.20's balance search ~0.2 KB) */
static uint8_t *tape_mem(uint32_t *n) { *n = sizeof tape_ram; return tape_ram; }
#else
extern uint32_t _pool_end[], _sram_end[];
static uint8_t *tape_mem(uint32_t *n)
{
    uintptr_t a = ((uintptr_t)_pool_end + 15u) & ~(uintptr_t)15u, b = (uintptr_t)_sram_end - 8192u;
    *n = b > a ? (uint32_t)(b - a) : 0u;
    return (uint8_t *)a;
}
#endif

/* ------------------------------------------------------------------ settings */
#define SET_MAGIC 0x57415631u            /* "WAV1" */
#define SET_VER 2                        /* the settings' version: each update that adds to them moves this on, and
                                          * settings_load brings an older one's forward (nothing saved is ever lost) */
#define NSAVED 16
enum { FOLLOW_VARI, FOLLOW_REPRINT };
typedef struct {
    uint32_t magic;
    uint8_t ver, slot, nsaved, playing;  /* slot: the saved patch playing (255: none) */
    uint8_t sync, cc_in, bt_on, usb_full; /* CLOCK INT / IN / OUT; CC IN; BT MIDI (bits 0-1 OFF, FIND ME, HOST; bit 2 CLOCK
                                          * THRU); USB AUDIO's CONTROL (bit 0: FIXED) and OUTPUT
                                          * (bit 1: CLEAN, v0.17) */
    uint8_t usb_lvl, bright, follow, overdub;  /* its GAIN; the screen's BRIGHT; a followed tempo moving: VARISPEED or REPRINT;
                                          * (v0.18) OVERDUB on GLO's SPEED page */
    uint8_t spare[8];
    Patch cur;
    Patch saved[NSAVED];
    /* (v0.18, settings 2) OVERDUB's notes, kept with the patch they were played on: the playing one's [0] and each saved
     * one's [1 + slot], each track's count, the notes packed four bytes each into one pool in that order */
    uint8_t dub_n[NSAVED + 1][NTRK];
    uint32_t dub_pool[384];
} settings_t;
#define SET_V1_SIZE __builtin_offsetof(settings_t, dub_n)   /* (settings 1: v0.1-v0.17's, the same but for the notes) */
#define DUB_POOL 384
_Static_assert(sizeof(settings_t) <= PLAT_STORE_MAX, "the settings must fit one stored object");

static settings_t set;
static void dub_fetch(int k);
static uint8_t set_dirty, save_over;
static int store_ok = 1;
static uint32_t autosave_at, stopped_at, xr_seen, xr_saves, save_end;
#define AUTOSAVE_MS 8000u
enum { SYNC_INT, SYNC_IN, SYNC_OUT, NSYNC };
static const char *const SYNC_NAME[NSYNC + 1] = { "INT", "IN", "OUT", "THRU" };
#define CLK_IN (set.sync == SYNC_IN)
#define CLK_OUT (set.sync == SYNC_OUT)
#define CLK_THRU (set.sync == SYNC_IN && (set.bt_on >> 2 & 1u))
#define BT_MODE (set.bt_on & 3u)

static void settings_defaults(void)
{
    memset(&set, 0, sizeof set);
    set.magic = SET_MAGIC; set.ver = SET_VER; set.slot = 255;
    set.sync = SYNC_INT; set.cc_in = 1; set.usb_lvl = 80; set.bright = 80; set.follow = FOLLOW_VARI;
    patch_default(&set.cur);
}

static int settings_ok(void)
{
    if (set.magic != SET_MAGIC || set.ver < 1 || set.ver > SET_VER || set.nsaved > NSAVED || (set.slot != 255 && set.slot >= set.nsaved)) return 0;
    if (set.sync >= NSYNC || set.cc_in > 1 || set.usb_full > 3 || set.usb_lvl > 100 || set.bright > 100 || set.follow > 1 || set.overdub > 1) return 0;
    {   int tot = 0;
        for (int k = 0; k <= NSAVED; k++) for (int t = 0; t < NTRK; t++) { if (set.dub_n[k][t] > DUB_MAX) return 0; tot += set.dub_n[k][t]; }
        if (tot > DUB_POOL) return 0;
    }
    if (!patch_ok(&set.cur)) return 0;
    for (int i = 0; i < set.nsaved; i++) if (!patch_ok(&set.saved[i])) return 0;
    return 1;
}

/* the settings kept: this version's own, or (in later versions) an older one brought forward, case by case, never
 * dropping one; or nothing usable (another firmware's, a first start): the defaults */
static void settings_load(void)
{
    /* (v0.18: read in place, no second copy of them in RAM: anything there comes out of the tape) */
    int n = plat_store_load(OBJ_SETTINGS, &set, sizeof set);
    if (n >= 5 && set.magic == SET_MAGIC && set.ver == 1 && n == (int)SET_V1_SIZE) {   /* (v0.1-v0.17's: every patch and setting
                                                    kept, no notes played on yet) */
        memset((uint8_t *)&set + SET_V1_SIZE, 0, sizeof set - SET_V1_SIZE);
        set.ver = SET_VER; set.overdub = 0;
    } else if (!(n == (int)sizeof set && set.magic == SET_MAGIC && set.ver == SET_VER)) n = -1;
    if (set.bt_on > 7u || (set.bt_on & 3u) > 2u) set.bt_on = 0;
    if (n >= 0 && !settings_ok()) {              /* (v0.11: one value out of range no longer throws every saved patch away:
                                                    each brought back into range, the rest kept) */
        if (set.sync >= NSYNC) set.sync = SYNC_INT;
        if (set.cc_in > 1) set.cc_in = 1;
        if (set.usb_full > 3) set.usb_full &= 3u;
        if (set.usb_lvl > 100) set.usb_lvl = 80;
        if (set.bright > 100) set.bright = 80;
        if (set.follow > 1) set.follow = FOLLOW_VARI;
        if (set.overdub > 1) set.overdub = 0;
        {   int tot = 0; for (int k = 0; k <= NSAVED; k++) for (int t = 0; t < NTRK; t++) tot += set.dub_n[k][t] > DUB_MAX ? 999 : set.dub_n[k][t];
            if (tot > DUB_POOL) memset(set.dub_n, 0, sizeof set.dub_n); }   /* (the notes alone dropped, never a patch) */
        if (set.nsaved > NSAVED) set.nsaved = NSAVED;
        if (set.slot != 255 && set.slot >= set.nsaved) set.slot = 255;
        patch_fix(&set.cur);
        for (int i = 0; i < set.nsaved; i++) patch_fix(&set.saved[i]);
    }
    if (n < 0 || !settings_ok()) {
        settings_defaults();
        store_ok = plat_store_save(OBJ_SETTINGS, &set, sizeof set) == 0;
    }
    set.playing = 1;
}

/* ------------------------------------------------------------------ history: the patches REC replaced */
#define NHIST 12
static Patch hist[NHIST];
static int hist_n, hist_at;
static void hist_push(void)
{
    if (hist_at < hist_n) hist_n = hist_at;
    if (hist_n == NHIST) { for (int i = 1; i < NHIST; i++) hist[i - 1] = hist[i]; hist_n--; }
    hist[hist_n++] = set.cur;
    hist_at = hist_n;
}

/* ------------------------------------------------------------------ sound */
#define LIM_CEIL 0.891f                  /* the output's ceiling: -1 dBFS */
static float lim_g = 1.0f;
static volatile int muted, save_hold;
static float gain_now;
static volatile uint32_t key_events;
static int two_cores;
static volatile uint32_t c2_late;

static inline float soft(float x)
{
    float a = fm_fabsf(x);
    if (a < 0.944f) return x;
    float y = 0.944f + 0.056f * fm_tanhf((a - 0.944f) / 0.056f);
    return x < 0 ? -y : y;
}

/* the sound comes out later than it's made: a block with fm1.toml's audio_ahead. A followed clock allows for it */
#if defined(FM1B_AUDIO_AHEAD) && FM1B_AUDIO_AHEAD
#define LATE_BLOCKS 1.0f
#else
#define LATE_BLOCKS 0.0f
#endif
#define LATE_BEATS(bpm) (LATE_BLOCKS * (float)BLKN / SR * (bpm) / 60.0f)
#if defined(FM1B_BLE) && FM1B_BLE
#define MIDI_TO (TO_USB | TO_BLE)
#else
#define MIDI_TO TO_USB
#endif
static void midi_send(uint32_t pkt) { plat_midi_send(pkt, MIDI_TO); }
static void cc_set(uint8_t *v, uint32_t x) { *v = (uint8_t)(x * 100u / 127u); }

/* MIDI in: the clock followed (locked to the leader's beat and bar, start and stop obeyed), CCs 20-23 the macros.
 * Bubble Gardens' own, made over */
static volatile float ext_bpm; static volatile uint32_t ext_at, ext_last, cc_moved;   /* (cc_moved: a CC set a macro: kept, as a turn is) */
static uint32_t clk_n;
static int shown_bpm(void) { return eng.ext_bpm > 20.0f ? (int)(eng.ext_bpm + 0.5f) : 40 + set.cur.tempo; }

static void midi_in(void)
{
    uint32_t pkt; int port;
    while (plat_midi_in(&pkt, &port)) {
        uint32_t st = (pkt >> 8) & 0xFFu, d1 = (pkt >> 16) & 0x7Fu, d2 = pkt >> 24 & 0x7Fu, ty = st & 0xF0u;
        if (CLK_THRU && (st == 0xF8u || st == 0xFAu || st == 0xFBu || st == 0xFCu || st == 0xF2u)) {
            uint32_t to = MIDI_TO & ~plat_midi_in_from();
            if (to) plat_midi_send(pkt & ~0xF0u, to);
        }
        if (st == 0xF8u) {
            static uint32_t count, bt[9]; static int bn, odd;
            uint32_t now = plat_ms(), age = 0;
            if (port == PORT_BLE) {
                age = (plat_ticks24() - plat_midi_in_t24()) / (PLAT_TICKS_PER_US * 1000u);
                if (age > 60u) age = 0;
                now -= age;
            }
            if ((int32_t)(now - ext_last) > 500) { count = 0; bn = 0; }
            ext_last = now;
            if (count++ % 24u == 0) {
                if (bn == 9) { for (int i = 0; i < 8; i++) bt[i] = bt[i + 1]; bn = 8; }
                bt[bn++] = now;
                if (CLK_IN && bn >= 2) {
                    uint32_t one = bt[bn - 1] - bt[bn - 2], all = bt[bn - 1] - bt[0];
                    float b1 = one ? 60000.0f / (float)one : 0.0f, b = 60000.0f * (float)(bn - 1) / (float)(all ? all : 1u);
                    if (ext_bpm > 0 && b1 > 0 && fm_fabsf(b1 - ext_bpm) > 0.04f * ext_bpm && bn > 2) {
                        if (++odd >= 2) { bt[0] = bt[bn - 2]; bt[1] = bt[bn - 1]; bn = 2; b = b1; odd = 0; }
                    } else odd = 0;
                    if (b >= 20.0f && b <= 300.0f) ext_bpm = b;
                }
            }
            if (CLK_IN && set.playing && ++clk_n % 24u == 0) {
                float beat = eng.step * 0.25f;
                float err = (float)(clk_n / 24u) + (float)age * eng.bpm * (1.0f / 60000.0f) - beat;
                err += LATE_BEATS(eng.bpm);
                err -= 4.0f * fm_floorf(err * 0.25f + 0.5f);
                eng.beat_adj = err;
            }
            if (CLK_IN) ext_at = now;
        } else if ((st == 0xFAu || st == 0xFBu) && CLK_IN) {
            eng.playing = set.playing = 1;
            if (st == 0xFAu) { eng.sync_req = 1; clk_n = 0; }
            else clk_n = (uint32_t)(eng.step * 0.25f + 0.5f) * 24u;
        }
        else if (st == 0xFCu && CLK_IN) { eng.playing = set.playing = 0; engine_all_off(&eng); stopped_at = plat_ms(); }
        else if (ty == 0xB0u && set.cc_in) {
            uint8_t *g[4] = { &set.cur.mood, &set.cur.move, &set.cur.age, &set.cur.drift };   /* (CC 20-23 in the knobs' order) */
            if (d1 >= 20u && d1 < 24u) {
                cc_set(g[d1 - 20u], d2); cc_moved++;
                int md = set.cur.ext[EXT_SPDQ] % NUM_SPDQ;   /* (v0.13: on NOTES or OCTAVES CC 20 picks the place, end to end) */
                if (d1 == 20u && md) set.cur.ext[EXT_SPDPOS] = (uint8_t)(1 + ((int)d2 * (spd_npos(md) - 1) + 63) / 127);
            }
        }
    }
    if (ext_bpm > 0 && plat_ms() - ext_at > 1000u) ext_bpm = 0;
    eng.ext_bpm = CLK_IN ? ext_bpm : 0.0f;
}

/* the two cores: tracks 1 and 2 (their play heads, and their record heads while printing) on the second, 3 and 4 here */
static void tracks_job(uint32_t a) { (void)a; engine_block_track(&eng, 0, BLKN); engine_block_track(&eng, 1, BLKN); }

static volatile int vol_ready, audio_in;
static uint32_t dg_mixnan, dg_blocks; static float dg_mixpk;   /* (the test build's: the mix's NaNs and peak, before the limiter) */
void app_render(int32_t *lr, uint32_t n, uint32_t master_q12)
{
    static float L[BLKN], R[BLKN];
    float mq = (float)master_q12 < 6.0f ? 0.0f : ((float)master_q12 - 6.0f) / (4096.0f - 6.0f);
    float g = muted || save_hold ? 0.0f : mq;
    static uint32_t since_boot, since_ok;   /* (power-on: silent until the volume knob has really been read, then faded in) */
    if (since_ok < (uint32_t)(0.3f * SR)) {
        if (since_boot < (uint32_t)(0.8f * SR)) since_boot += n; else if (vol_ready) since_ok += n;
        g *= clamp01((float)since_ok / (0.3f * SR));
    } else audio_in = 1;
    if (set.usb_full & 1) { float u = (float)set.usb_lvl * 0.01f; g *= u * u; }
    {   /* (v0.11) USB AUDIO's CONTROL switched: MASTER moves between here and the platform (after the render, FIXED) at
         * once, so the level carried across, then glided: it stepped by the volume knob's share, a click */
        static float m_last = 1.0f; static int full_was;
        int full = (set.usb_full & 1) && master_q12 >= 4096u;
        if (!full) m_last = fm_maxf(mq, 0.01f);
        if (full != full_was) { gain_now = full ? gain_now / m_last : gain_now * m_last; full_was = full; }
    }
    midi_in();
    eng.midi_clock = CLK_OUT; eng.quant = 0;   /* (v0.15, the owner's "FREE seems to be octaves": a clock no longer forces SPEED's FREE into
                                                  * octave steps; OCTAVES is there for that, and the engine follows the clock at any speed) */
    {   static int was_out = -1; int out = CLK_OUT;
        if (was_out >= 0 && out != was_out && set.playing) { if (out) eng.sync_req = 1; plat_midi_send(0x0Fu | (out ? 0xFAu : 0xFCu) << 8, MIDI_TO); }
        was_out = out;
    }
    engine_block_begin(&eng, BLKN);
    int sent = two_cores && plat_cpu2_on() && plat_cpu2_run(tracks_job, 0u);
    engine_block_track(&eng, 2, BLKN); engine_block_track(&eng, 3, BLKN);
    if (sent && plat_cpu2_wait() != 0) { c2_late++; tracks_job(0u); }
    if (!sent) tracks_job(0u);
    engine_block_mix(&eng, L, R, BLKN);
    {   float pk = 0; for (int j = 0; j < BLKN; j++) { if (L[j] != L[j] || R[j] != R[j]) { dg_mixnan++; break; } float a = fm_fabsf(L[j]); if (a > pk) pk = a; }
        dg_mixpk = pk; dg_blocks++; }
    uint32_t frames = n < BLKN ? n : BLKN;
    for (uint32_t i = 0; i < frames; i++) {
        gain_now += (g - gain_now) * 0.002f;     /* (~10 ms) */
        /* the limiter: both sides together held under -1 dBFS (a peak turned down at once, let back up over ~80 ms) */
        float l = L[i] * gain_now, r = R[i] * gain_now, pk = fm_maxf(fm_fabsf(l), fm_fabsf(r));
        if (pk * lim_g > LIM_CEIL) lim_g = LIM_CEIL / pk; else lim_g += (1.0f - lim_g) * 0.00028f;
        lr[2 * i] = (int32_t)(soft(l * lim_g) * 8388000.0f);
        lr[2 * i + 1] = (int32_t)(soft(r * lim_g) * 8388000.0f);
    }
}

void app_panic(void) { muted = 1; gain_now = 0; }

void app_init(void)
{
    dsp_init();
    settings_load();
    save_end = plat_ms() | 1u;
    uint32_t tb; uint8_t *tm = tape_mem(&tb);
    engine_init(&eng, &set.cur, tm, tb);
    dub_fetch(0);                                /* (v0.18) the notes played on it, printed with it */
    eng.clock = plat_ticks24;
    eng.midi = midi_send;
    eng.playing = set.playing;
    engine_print(&eng, 0xFu, 1);                 /* (the patch it was left on, printed again: the recipe, not the audio) */
    two_cores = plat_cpu2_set(1) == 0;
}

/* ------------------------------------------------------------------ text */
static void text_cat(char *d, const char *s) { while (*d) d++; while (*s) *d++ = *s++; *d = 0; }
static int str_same(const char *a, const char *b) { while (*a && *a == *b) { a++; b++; } return *a == *b; }   /* (no strcmp on the FM-1) */
static int strlen_(const char *s) { int n = 0; while (s[n]) n++; return n; }
static void int_text(int32_t v, char *b)
{
    char t[12]; int n = 0; uint32_t u = (uint32_t)(v < 0 ? -v : v);
    do t[n++] = (char)('0' + u % 10u); while ((u /= 10u) && n < 11);
    if (v < 0) *b++ = '-';
    while (n) *b++ = t[--n];
    *b = 0;
}
static const char *const NOTE_NAME[12] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
static const char *const TRK_NAME[NTRK] = { "KICK", "PAD", "MELODY", "BASS" };
static const char *trk_name(int t) { return t == TR_KICK && set.cur.drone ? "DRONE" : TRK_NAME[t & 3]; }

/* ------------------------------------------------------------------ the pages */
enum { PG_HOME, PG_TRACK, PG_TRACK2, PG_LENGTHS, PG_MACROS, PG_SCALE, PG_MIDI, PG_USB, PG_BT, PG_MOTION, PG_WEAR, PG_TRACK3, PG_SPACE, PG_RVSEND, PG_ECSEND, PG_TUNE, PG_PANS, PG_REPEATS, NPAGES };   /* (new pages at the end: the tests' numbers kept) */
static const char *const PAGE_NAME[NPAGES] = { "HOME", "TRACK", "TRACK 2", "LENGTHS", "MACROS", "SCALE", "MIDI", "USB AUDIO", "BLUETOOTH", "MOTION", "WEAR", "TRACK 3", "REVERB", "REVERB SENDS", "ECHO SENDS", "SPEED", "PANS", "ECHO" };
static const uint8_t PAGE_BTN[NPAGES] = { B_HOME, B_EDIT, B_EDIT, B_SEQ, B_GLO, B_GLO, B_ARP, B_ARP, B_ARP, B_LFO, B_LFO, B_EDIT, B_FX, B_FX, B_FX, B_GLO, B_ENV, B_FX };   /* (v0.5, the owner's: MOTION and WEAR on LFO) */
enum { K_NONE, K_PCT, K_HZ, K_RVT, K_ECT, K_SPDQ, K_GLIDE, K_ETIME, K_CHAR, K_DDOES, K_STYLE, K_SOUND, K_PAN, K_SPEED, K_LEN, K_KEY, K_SCALE, K_BARS, K_TEMPO, K_ONOFF, K_CLOCK, K_FOLLOW, K_TSPD,
       K_REC, K_ROUTE, K_ULVL, K_MOOD, K_BT, K_BTDEV, K_BTLINK };   /* (Bluetooth's last: from K_BT on, knob_turn treats a knob as Bluetooth's) */
/* where: 0 the patch, 1 the chosen track's (an array of NTRK), 2 the settings, 3 a track by the knob (an array) */
typedef struct { const char *name; uint8_t kind, where; uint16_t off; } Knob;
#define PO(f) (uint16_t)__builtin_offsetof(Patch, f)
#define SO(f) (uint16_t)__builtin_offsetof(settings_t, f)
static const Knob PAGES[NPAGES][4] = {
    { { "", K_PCT, 3, PO(level) }, { "", K_PCT, 3, PO(level) }, { "", K_PCT, 3, PO(level) }, { "", K_PCT, 3, PO(level) } },
    { { "SOUND", K_SOUND, 1, PO(eng) }, { "TONE", K_PCT, 1, PO(tone) }, { "WEIGHT", K_PCT, 1, PO(weight) }, { "ENTROPY", K_PCT, 1, PO(ext) + EXT_WEIRD } },   /* (v0.7, the owner's: After Images' ENTROPY where PAN was; the pans on ENV) */
    { { "ATTACK", K_PCT, 1, PO(attack) }, { "RELEASE", K_PCT, 1, PO(release) }, { "PLAYS", K_STYLE, 1, PO(ext) + EXT_STYLE }, { "SPEED", K_SPEED, 1, PO(spd) } },
    { { "KICK", K_LEN, 3, PO(lfull) }, { "BASS", K_LEN, 3, PO(lfull) }, { "PAD", K_LEN, 3, PO(lfull) }, { "MELODY", K_LEN, 3, PO(lfull) } },
    { { "SPEED", K_MOOD, 0, PO(mood) }, { "MOVEMENT", K_PCT, 0, PO(move) }, { "AGE", K_PCT, 0, PO(age) }, { "DRIFT", K_PCT, 0, PO(drift) } },   /* (the siblings' order: MOOD, ACTIVITY, EVOLVE, DRIFT; the owner's: DRIFT on the right, and MOOD called SPEED) */
    { { "KEY", K_KEY, 0, PO(key) }, { "SCALE", K_SCALE, 0, PO(scale) }, { "LOOP", K_BARS, 0, PO(bars) }, { "TEMPO", K_TEMPO, 0, PO(tempo) } },
    { { "CLOCK", K_CLOCK, 2, SO(sync) }, { "TEMPO MOVES", K_FOLLOW, 2, SO(follow) }, { "CC IN", K_ONOFF, 2, SO(cc_in) }, { "BRIGHT", K_PCT, 2, SO(bright) } },
    { { "OUTPUT", K_ROUTE, 2, SO(usb_full) }, { "", K_NONE, 2, 0 }, { "CONTROL", K_REC, 2, SO(usb_full) }, { "GAIN", K_ULVL, 2, SO(usb_lvl) } },
    { { "BT MIDI", K_BT, 2, SO(bt_on) }, { "DEVICE", K_BTDEV, 2, 0 }, { "", K_NONE, 2, 0 }, { "CONNECT", K_BTLINK, 2, 0 } },
    /* FX (the owner's): the character of MOVEMENT and AGE, and what DRIFT does; 12 o'clock as v0.3 */
    { { "WOW", K_CHAR, 0, PO(ext) + EXT_WOW }, { "FLUTTER", K_CHAR, 0, PO(ext) + EXT_FLUTTER }, { "CHORUS", K_CHAR, 0, PO(ext) + EXT_CHORUS }, { "DRIFT DOES", K_DDOES, 0, PO(ext) + EXT_DDOES } },
    { { "BLEED", K_CHAR, 0, PO(ext) + EXT_BLEED }, { "DULL", K_CHAR, 0, PO(ext) + EXT_DULL }, { "NOISE", K_CHAR, 0, PO(ext) + EXT_NOISE }, { "GLUE", K_CHAR, 0, PO(ext) + EXT_GLUE } },
    /* TRACK 3 (EDIT a third time; the owner's legato): the melody's or the bass's notes sliding into each other */
    { { "GLIDE", K_GLIDE, 1, PO(ext) + EXT_GLIDE }, { "", K_NONE, 1, 0 }, { "", K_NONE, 1, 0 }, { "", K_NONE, 1, 0 } },
    /* SPACE (FX a third time; the owner's reverb and delay): the returns, the reverb's size, the echo's time */
    { { "TYPE", K_RVT, 0, PO(ext) + EXT_RVTYPE }, { "SIZE", K_CHAR, 0, PO(ext) + EXT_SIZE }, { "LOW CUT", K_HZ, 0, PO(ext) + EXT_RVHP }, { "HIGH CUT", K_HZ, 0, PO(ext) + EXT_RVLP } },   /* (v0.13: the reverb's alone; was SPACE, with the echo's) */
    /* (v0.5, the owner's: FX the sends, a page each, then SPACE's settings) each track's share into the reverb, the echo */
    { { "KICK", K_CHAR, 3, PO(ext) + EXT_RVS }, { "BASS", K_CHAR, 3, PO(ext) + EXT_RVS }, { "PAD", K_CHAR, 3, PO(ext) + EXT_RVS }, { "MELODY", K_CHAR, 3, PO(ext) + EXT_RVS } },
    { { "KICK", K_CHAR, 3, PO(ext) + EXT_ECS }, { "BASS", K_CHAR, 3, PO(ext) + EXT_ECS }, { "PAD", K_CHAR, 3, PO(ext) + EXT_ECS }, { "MELODY", K_CHAR, 3, PO(ext) + EXT_ECS } },
    /* SPEED (GLO a third time; v0.6, the owner's): how SPEED moves: freely, in semitones (in tune with other synths) or octaves */
    { { "STEPS", K_SPDQ, 0, PO(ext) + EXT_SPDQ }, { "SPEED", K_MOOD, 0, PO(mood) }, { "PRINT", K_TSPD, 0, PO(ext) + EXT_TSPD }, { "OVERDUB", K_ONOFF, 2, SO(overdub) } },   /* (v0.18, the owner's: OVERDUB, the keys onto the tape) */   /* (v0.16: PRINT, the owner's: the tape slower, longer and darker) */
    /* PANS (ENV; v0.7, the owner's: "an all up panner"): every track's place, kick, bass, pad, melody */
    { { "KICK", K_PAN, 3, PO(pan) }, { "BASS", K_PAN, 3, PO(pan) }, { "PAD", K_PAN, 3, PO(pan) }, { "MELODY", K_PAN, 3, PO(pan) } },
    /* REPEATS (FX a fourth time, v0.13, the owner's "no feedback on the delay?") */
    { { "TYPE", K_ECT, 0, PO(ext) + EXT_ECTYPE }, { "TIME", K_ETIME, 0, PO(ext) + EXT_ETIME }, { "FEEDBACK", K_CHAR, 0, PO(ext) + EXT_ECFB }, { "LOW CUT", K_HZ, 0, PO(ext) + EXT_ECHP } }
};
/* the default of an FX value kept by patch_char (0 stored: this) */
static int ext_def(int idx)
{
    if (idx >= EXT_RVS && idx < EXT_RVS + NTRK) return SEND_DEF[0][idx - EXT_RVS];
    if (idx >= EXT_ECS && idx < EXT_ECS + NTRK) return SEND_DEF[1][idx - EXT_ECS];
    return idx == EXT_REVERB ? 35 : idx == EXT_SIZE ? 55 : idx == EXT_ECHO ? 30 : idx == EXT_ETIME ? 2 : 50;
}
/* a page's place among its button's (the owner's: SPACE first on FX; the rest in the enum's order, which the tests use) */
/* (v0.13, the owner's: the reverb's and the echo's settings apart: FX the reverb's sends, its settings, the echo's sends,
 * its settings) */
static int page_rank(int pg) { return pg == PG_RVSEND ? 200 : pg == PG_SPACE ? 201 : pg == PG_ECSEND ? 202 : pg == PG_REPEATS ? 203 : 2 * pg; }
static int page_has_trk(int pg) { return pg == PG_TRACK || pg == PG_TRACK2 || pg == PG_TRACK3; }

#define C_TXT RGB(232, 232, 232)
#define C_SUB RGB(150, 150, 160)
#define C_RULE RGB(40, 40, 48)
#define C_WELL RGB(30, 30, 36)
#define C_RED RGB(255, 90, 78)
/* the tracks' colours: the patch's palette (patch.c WV_PALETTES: 0 the owner's sketch, pink, red, yellow, blue, outside in),
 * a new one each REC; the screen moving to it as the new tape starts printing, over half a second */
/* the tracks in the order the controls and the rings show them (the owner's): the kick or drone, the bass, the pad,
 * the melody; inside, the tracks keep their numbers (0 kick, 1 pad, 2 melody, 3 bass: saved patches unchanged) */
static const uint8_t ORD[NTRK] = { TR_KICK, TR_BASS, TR_PAD, TR_MELODY };
static int slot_of(int t) { for (int s = 0; s < NTRK; s++) if (ORD[s] == t) return s; return 0; }
static float TRK_RGB[NTRK][3];
static uint16_t TRK_C[NTRK];
static int pal_shown = -1; static float pal_from[NTRK][3], pal_k = 1.0f;
static void colours_step(float dt)
{
    int want = (eng.prints ? eng.pp.ext[EXT_PAL] : set.cur.ext[EXT_PAL]) % WV_NPAL;
    if (pal_shown < 0) { pal_shown = want; pal_k = 1.0f; }
    if (want != pal_shown) { memcpy(pal_from, TRK_RGB, sizeof pal_from); pal_shown = want; pal_k = 0.0f; }
    pal_k = fm_minf(pal_k + dt * 2.0f, 1.0f);
    float br = 0.35f + 0.65f * (float)set.bright * 0.01f;
    for (int t = 0; t < NTRK; t++) {
        for (int c = 0; c < 3; c++) TRK_RGB[t][c] = pal_k >= 1.0f ? (float)WV_PALETTES[pal_shown][t][c] : pal_from[t][c] + ((float)WV_PALETTES[pal_shown][t][c] - pal_from[t][c]) * pal_k;
        TRK_C[t] = RGB((int)(TRK_RGB[t][0] * br), (int)(TRK_RGB[t][1] * br), (int)(TRK_RGB[t][2] * br));
    }
}

static struct {
    uint32_t btn, keys;
    int page, sel;
    int last_knob; uint32_t knob_at;
    char pop_t[28], pop_s[28], pop_3[64]; uint16_t pop_c; uint32_t pop_until;
    uint32_t list_until;
    uint32_t rec_t; int rec_used, sel_used, home_used;
    int oct_used[2];
    uint32_t panel_until; int panel_kind;
    uint32_t last_view, last_head;
    float t;
    uint32_t splash_t0; int splash_on, touched;
    int oct;
    int8_t key_note[32]; uint8_t key_trk[32]; uint32_t key_on;   /* (key_on: the keys whose note is sounding: let go
                                                    whatever's held, HOME too, it's released) */   /* (each key's note and the track it played: SEL may move while it's held) */
    uint32_t reprint_at; uint32_t reprint_mask; int relayout;   /* a sound, key or loop changed: printed again soon */
    uint32_t follow_since;
} ui;

static void settings_apply(void);
static const Knob *knob_of(int pg, int k) { return &PAGES[pg][k]; }
static uint8_t *knob_ptr(int pg, int k)
{
    const Knob *kn = knob_of(pg, k);
    switch (kn->where) {
    case 1: return (uint8_t *)&set.cur + kn->off + ui.sel;
    case 2: return (uint8_t *)&set + kn->off;
    case 3: return (uint8_t *)&set.cur + kn->off + ORD[k];
    default: return (uint8_t *)&set.cur + kn->off;
    }
}

enum { BT_OFF, BT_FINDME, BT_HOST };
#define BT_ON (BT_MODE != BT_OFF)
int app_ble_load(struct plat_ble_rec *r) { (void)r; return 0; }
int app_ble_save(const struct plat_ble_rec *r) { (void)r; return 1; }
int app_bt_at_boot(void) { return FM1B_BLE && BT_ON; }

static const char *bt_hint(void)                 /* the line under the page's name (After Images' and Bubble Gardens') */
{
    static char s[40];
    static const char hex[] = "0123456789ABCDEF";
    const uint8_t *u = plat_chip_uid();
    uint32_t h = 0, i = 1;
    while (u && i < 16u && u[i] == u[0]) i++;
    s[0] = 0;
    if (!FM1B_BLE) { text_cat(s, "NO BLUETOOTH IN THIS BUILD"); return s; }
    if (!BT_ON) { text_cat(s, "OFF: THE RADIO QUIET"); return s; }
    int st = plat_ble_state();
    if (st != BLE_READY) { text_cat(s, st == BLE_FAILED ? "BLUETOOTH FAILED TO START" : "STARTING"); return s; }
    if (BT_MODE == BT_HOST) {
        btdev_title(s);
        for (char *c = s; *c; c++) if (*c >= 'a' && *c <= 'z') *c = (char)(*c - 32);
        return s;
    }
    text_cat(s, "FM-1 ");
    if (u && i < 16u) {
        char nm[5];
        h = 2166136261u;
        for (i = 0; i < 16u; i++) h = (h ^ u[i]) * 16777619u;
        h ^= h >> 16;
        for (i = 0; i < 4u; i++) nm[i] = hex[h >> (12u - 4u * i) & 15u];
        nm[4] = 0; text_cat(s, nm);
    }
    text_cat(s, plat_ble_connected() ? ": CONNECTED" : plat_ble_linked() ? ": LINKED" : ": WAITING");
    return s;
}

static void bt_dev_text(char *s)
{
    char nm[21];
    if (BT_MODE != BT_HOST) { text_cat(s, "-"); return; }
    if (btdev_busy()) { text_cat(s, btdev_name()); return; }
    if (btdev_found(btdev_pick(), nm, 0)) { text_cat(s, nm); return; }
    text_cat(s, plat_ble_state() == BLE_READY ? "SEARCHING" : "-");
}

/* the chosen track's SOUND: track 1 the kick's three, then After Images' engines (a drone); the others the engines */
static int sound_pos(int t) { return t == TR_KICK ? (set.cur.drone ? NUM_KICKS + set.cur.eng[0] : set.cur.kick) : set.cur.eng[t]; }
static int sound_n(int t) { return t == TR_KICK ? NUM_KICKS + NUM_ENGINES : NUM_ENGINES; }

static void knob_text(int pg, int k, char *s)
{
    const Knob *kn = knob_of(pg, k); uint8_t *pp = knob_ptr(pg, k); uint8_t v = pp ? *pp : 0;
    s[0] = 0;
    switch (kn->kind) {
    case K_NONE: break;
    case K_REC: text_cat(s, v & 1 ? "FIXED" : "MASTER"); break;
    case K_ROUTE: text_cat(s, v >> 1 & 1 ? "CLEAN" : "MIX"); break;   /* (the owner's: CLEAN, the reverb and echo out) */
    case K_SOUND: { int q = sound_pos(ui.sel);
        if (ui.sel == TR_KICK && q < NUM_KICKS) { text_cat(s, "KICK "); text_cat(s, KICK_NAME[q]); }
        else text_cat(s, ENGINE_NAME[(ui.sel == TR_KICK ? q - NUM_KICKS : q) % NUM_ENGINES]);
        break; }
    case K_PAN: if (v >= 49 && v <= 51) text_cat(s, "C"); else { text_cat(s, v < 50 ? "L" : "R"); int_text(v < 50 ? 50 - v : v - 50, s + 1); } break;
    case K_SPEED: text_cat(s, SPEED_NAME[v % NUM_SPEEDS]); break;
    case K_STYLE: text_cat(s, style_name(ui.sel, set.cur.drone, v)); break;
    case K_CHAR: int_text(v ? v - 1 : ext_def((int)(knob_ptr(pg, k) - set.cur.ext)), s); break;
    case K_HZ: {                                 /* (v0.13: a cut, in Hz or kHz) */
        int idx = (int)(knob_ptr(pg, k) - set.cur.ext);
        float hz = cut_hz(idx == EXT_RVHP ? 0 : idx == EXT_RVLP ? 1 : 2, (float)(v ? v - 1 : 50) * 0.01f); char t[8];
        if (hz >= 1000.0f) { int d = (int)(hz / 100.0f + 0.5f); int_text(d / 10, t); text_cat(s, t); text_cat(s, "."); t[0] = (char)('0' + d % 10); t[1] = 0; text_cat(s, t); text_cat(s, " KHZ"); }
        else { int_text((int)(hz + 0.5f), t); text_cat(s, t); text_cat(s, " HZ"); }
        break; }
    case K_ETIME: text_cat(s, ECHO_NAME[(v ? v - 1 : 2) % NUM_ETIMES]); break;
    case K_RVT: text_cat(s, RVT_NAME[(v ? v - 1 : RV_HALL) & 3]); break;
    case K_ECT: text_cat(s, ECT_NAME[(v ? v - 1 : EC_TAPE) & 3]); break;
    case K_GLIDE: if (ui.sel < TR_MELODY) text_cat(s, "MELODY, BASS"); else if (!v) text_cat(s, "OFF"); else { int_text(30 + 4 * v, s); text_cat(s, " MS"); } break;
    case K_DDOES: { int d = v ? v - 1 : 0;      /* (0 lengths, 12 o'clock both, 100 level and pan) */
        text_cat(s, d <= 2 ? "LENGTHS" : d >= 98 ? "LEVEL+PAN" : d >= 46 && d <= 54 ? "BOTH" : d < 50 ? "MOSTLY LEN" : "MOSTLY L+P"); break; }
    case K_LEN: int_text(v * eng.T.L0 / (set.cur.bars * 16), s); break;
    case K_KEY: text_cat(s, NOTE_NAME[v % 12]); break;
    case K_SCALE: text_cat(s, SCALES[v % NUM_SCALES].name); break;
    case K_BARS: int_text(v, s); text_cat(s, v == 1 ? " BAR" : " BARS"); break;
    case K_TEMPO: if (eng.ext_bpm > 20.0f) { int_text(shown_bpm(), s); text_cat(s, " IN"); } else int_text(40 + v, s); break;
    case K_SPDQ: { static const char *const N[NUM_SPDQ] = { "FREE", "NOTES", "OCTAVES", "FIFTHS" }; text_cat(s, N[v % NUM_SPDQ]); break; }
    case K_TSPD: { static const char *const N[3] = { "NORMAL", "LONG", "LONGER" }; text_cat(s, N[v % 3]); break; }
    case K_MOOD: {                               /* (the speed it gives: x1 at 12 o'clock) */
        float sp = patch_speed(&set.cur, eng.quant); (void)v;
        if (fm_fabsf(sp) < 0.02f) { text_cat(s, "STOP"); break; }
        if (set.cur.ext[EXT_SPDQ] % NUM_SPDQ == 1 || set.cur.ext[EXT_SPDQ] % NUM_SPDQ == 3) {   /* (NOTES and FIFTHS: in semitones, reversed marked) */
            int st = (int)fm_floorf(12.0f * fm_log2f(fm_fabsf(sp)) + 0.5f); char t[8];
            if (sp < 0) text_cat(s, "REV ");
            if (st > 0) text_cat(s, "+");
            int_text(st, t); text_cat(s, t); text_cat(s, " ST"); break;
        }
        if (sp < 0) text_cat(s, "-");
        int c = (int)(fm_fabsf(sp) * 100.0f + 0.5f); char t[8]; text_cat(s, "X"); int_text(c / 100, t); text_cat(s, t);
        if (c % 100) { text_cat(s, "."); t[0] = (char)('0' + c % 100 / 10); t[1] = (char)('0' + c % 10); t[2] = 0; text_cat(s, t); }
        break; }
    case K_ONOFF: text_cat(s, v ? "ON" : "OFF"); break;
    case K_CLOCK: text_cat(s, SYNC_NAME[CLK_THRU ? NSYNC : v % NSYNC]); break;
    case K_FOLLOW: text_cat(s, v ? "REPRINT" : "VARISPEED"); break;
    case K_ULVL: int_text(v, s); break;
    case K_BT: text_cat(s, BT_MODE == BT_HOST ? "HOST" : BT_MODE == BT_FINDME ? "FIND ME" : "OFF"); break;
    case K_BTDEV: bt_dev_text(s); break;
    case K_BTLINK: text_cat(s, BT_MODE != BT_HOST ? "-" : btdev_ready() ? "ON" : btdev_busy() ? "WAIT" : "OFF"); break;
    default: int_text(v, s); break;
    }
}

static float knob_frac(int pg, int k)
{
    const Knob *kn = knob_of(pg, k); uint8_t *pp = knob_ptr(pg, k); uint8_t v = pp ? *pp : 0;
    switch (kn->kind) {
    case K_NONE: return 0.0f;
    case K_REC: return (float)(v & 1);
    case K_ROUTE: return (float)(v >> 1 & 1);
    case K_SOUND: return (float)sound_pos(ui.sel) / (float)(sound_n(ui.sel) - 1);
    case K_SPEED: return (float)v / (NUM_SPEEDS - 1);
    case K_STYLE: { int n = style_count(ui.sel, set.cur.drone); return (float)style_of(ui.sel, set.cur.drone, v) / (float)(n - 1); }
    case K_SPDQ: return (float)(v % NUM_SPDQ) * (1.0f / (NUM_SPDQ - 1));
    case K_TSPD: return (float)(v % 3) * 0.5f;
    case K_CHAR: return (float)(v ? v - 1 : ext_def((int)(knob_ptr(pg, k) - set.cur.ext))) / 100.0f;
    case K_HZ: return (float)(v ? v - 1 : 50) / 100.0f;
    case K_ETIME: { int ix = (v ? v - 1 : 2) % NUM_ETIMES, o = 0; for (int q = 0; q < NUM_ETIMES; q++) if (ETIME_ORDER[q] == ix) o = q; return (float)o / (float)(NUM_ETIMES - 1); }
    case K_RVT: return (float)((v ? v - 1 : RV_HALL) & 3) / 3.0f;
    case K_ECT: return (float)((v ? v - 1 : EC_TAPE) & 3) / 3.0f;
    case K_GLIDE: return ui.sel < TR_MELODY ? 0.0f : (float)v / 100.0f;
    case K_DDOES: return (float)(v ? v - 1 : 0) / 100.0f;
    case K_LEN: return (float)(v - 4) / 92.0f;
    case K_KEY: return (float)v / 11.0f;
    case K_SCALE: return (float)v / (NUM_SCALES - 1);
    case K_BARS: return (float)(v - 1) / 7.0f;   /* (v0.16: up to eight bars) */
    case K_TEMPO: return (float)v / 160.0f;
    case K_ONOFF: case K_FOLLOW: return v ? 1.0f : 0.0f;
    case K_CLOCK: return (float)(CLK_THRU ? NSYNC : v) / NSYNC;
    case K_BT: return (float)BT_MODE * 0.5f;
    case K_BTDEV: { int n = btdev_count(); return n > 1 ? (float)btdev_pick() / (float)(n - 1) : (float)(n > 0); }
    case K_BTLINK: return btdev_ready() ? 1.0f : btdev_busy() ? 0.5f : 0.0f;
    default: return (float)v / 100.0f;
    }
}

/* ------------------------------------------------------------------ messages */
static void say_text(const char *a, const char *b)
{
    if (!ann_on()) return;
    char t[72] = "";
    text_cat(t, a); text_cat(t, " "); text_cat(t, b);
    ann_say(t, 0, ANN_NOW);
}
void app_say(const char *a, const char *b)
{
    int i;
    for (i = 0; i < 27 && a && a[i]; i++) ui.pop_t[i] = a[i];
    ui.pop_t[i] = 0;
    for (i = 0; i < 27 && b && b[i]; i++) ui.pop_s[i] = b[i];
    ui.pop_s[i] = 0;
    ui.pop_3[0] = 0; ui.pop_c = C_TXT;
    ui.pop_until = plat_ms() + 1500u;
    ui.list_until = 0;
    say_text(ui.pop_t, ui.pop_s);
}
static void pop(const char *a, const char *b, uint16_t c) { app_say(a, b); ui.pop_c = c; }

/* ------------------------------------------------------------------ actions */
static void changed(void) { set_dirty = 1; autosave_at = plat_ms() + AUTOSAVE_MS; }

/* (v0.18) OVERDUB's notes in the settings' pool: k 0 the playing patch's, 1 + slot a saved one's. Four bytes a note: where
 * (11 bits, sixteenths of a step), how long (10, eighths), the note (7), how hard (4) */
static uint32_t dub_pack(const DubEv *d)
{
    uint32_t len = (uint32_t)(d->len + 1u) >> 1; if (len > 1023u) len = 1023u;
    return ((uint32_t)d->pos & 2047u) | len << 11 | ((uint32_t)d->note & 127u) << 21 | (uint32_t)(d->vel >> 3) << 28;
}
static void dub_unpack(uint32_t w, DubEv *d)
{
    d->pos = (uint16_t)(w & 2047u); d->len = (uint16_t)((w >> 11 & 1023u) << 1);
    d->note = (int8_t)(w >> 21 & 127u); d->vel = (uint8_t)((w >> 28 & 15u) << 3 | 4u);
}
static int dub_at(int k) { int a = 0; for (int j = 0; j < k; j++) for (int t = 0; t < NTRK; t++) a += set.dub_n[j][t]; return a; }
static int dub_cnt(int k) { int a = 0; for (int t = 0; t < NTRK; t++) a += set.dub_n[k][t]; return a; }
/* the engine's notes into place k (the newest kept if the pool's full: the notes left out returned) */
static int dub_store(int k)
{
    int at = dub_at(k), old = dub_cnt(k), total = dub_at(NSAVED + 1), room = DUB_POOL - (total - old);
    int n[NTRK], want = 0, left = 0;
    for (int t = 0; t < NTRK; t++) { n[t] = eng.ndub[t] > DUB_MAX ? DUB_MAX : eng.ndub[t]; want += n[t]; }
    while (want > room) for (int t = 0; t < NTRK && want > room; t++) if (n[t]) { n[t]--; want--; left++; }
    int tail = total - (at + old);               /* (the places after it, moved along) */
    if (want > old) for (int j = tail - 1; j >= 0; j--) set.dub_pool[at + want + j] = set.dub_pool[at + old + j];
    else if (want < old) for (int j = 0; j < tail; j++) set.dub_pool[at + want + j] = set.dub_pool[at + old + j];
    int w = at;
    for (int t = 0; t < NTRK; t++) {
        for (int q = eng.ndub[t] - n[t]; q < eng.ndub[t]; q++) set.dub_pool[w++] = dub_pack(&eng.dub[t][q]);   /* (the newest) */
        set.dub_n[k][t] = (uint8_t)n[t];
    }
    return left;
}
static void dub_fetch(int k)                     /* place k's notes into the engine (a patch loaded) */
{
    int w = dub_at(k);
    for (int t = 0; t < NTRK; t++) {
        int c = set.dub_n[k][t] > DUB_MAX ? DUB_MAX : set.dub_n[k][t];
        for (int q = 0; q < c; q++) dub_unpack(set.dub_pool[w++], &eng.dub[t][q]);
        eng.ndub[t] = (uint8_t)c;
    }
}
static int dub_same(int a, int b)
{
    for (int t = 0; t < NTRK; t++) if (set.dub_n[a][t] != set.dub_n[b][t]) return 0;
    int pa = dub_at(a), pb = dub_at(b), c = dub_cnt(a);
    for (int q = 0; q < c; q++) if (set.dub_pool[pa + q] != set.dub_pool[pb + q]) return 0;
    return 1;
}
static void patch_label(char *t)
{
    patch_name(set.cur.seed, t);
    if (set.slot != 255 && (memcmp(&set.cur, &set.saved[set.slot], sizeof(Patch)) || !dub_same(0, 1 + set.slot))) text_cat(t, "*");
}
/* a print of the patch as it is now: every track (relayout: the loop's length, tempo or harmony anew) or some */
static void print_now(uint32_t mask, int relayout) { engine_print(&eng, mask, relayout); ui.reprint_at = 0; ui.reprint_mask = 0; ui.relayout = 0; }
static void print_soon(uint32_t mask, int relayout)   /* (after the knob's been still a moment) */
{
    ui.reprint_mask |= mask; ui.relayout |= relayout; ui.reprint_at = plat_ms() + 1200u;
}
static float fit_s(void) { return engine_fit_s(&eng); }

enum { ROLL_ALL, ROLL_PHRASES, ROLL_TRACK, ROLL_SOUNDS, ROLL_LENGTHS, ROLL_FX, ROLL_LFO, ROLL_EDIT, ROLL_PANS };
static void roll(int kind)
{
    hist_push();
    uint32_t seed = (set.cur.seed * 1664525u + 1013904223u) ^ plat_ms() * 2654435761u ^ plat_ticks24();
    Patch np = set.cur;
    static const char *const WHAT[9] = { "NEW LOOPS", "NEW PHRASES", "NEW TRACK", "NEW SOUNDS", "NEW LENGTHS", "NEW FX", "NEW CHARACTER", "NEW SOUND", "NEW PANS" };
    switch (kind) {
    case ROLL_PHRASES: patch_roll_phrases(&np, seed); break;
    case ROLL_TRACK: patch_roll_track(&np, ui.sel, seed); break;
    case ROLL_SOUNDS: patch_roll_sounds(&np, seed); break;
    case ROLL_LENGTHS: patch_roll_lengths(&np, seed); break;
    case ROLL_FX: patch_roll_fx(&np, seed); break;
    case ROLL_LFO: patch_roll_lfo(&np, seed); break;
    case ROLL_EDIT: patch_roll_edit(&np, ui.sel, seed); break;
    case ROLL_PANS: patch_roll_pans(&np, seed); break;
    default: patch_roll(&np, seed, !CLK_IN, !set.playing && !CLK_IN, fit_s());
        patch_roll_fx(&np, seed * 747796405u + 1u); patch_roll_lfo(&np, seed * 2891336453u + 7u);   /* (v0.13, the owner's: the
                                                    SPACE page and the LFO pages dealt by REC too) */
        break;
    }
    /* a print plays on at the pitch it was printed at: SPEED and the tracks' speeds back to x1 (the owner's: else the
     * pitch jumped as the print ended); one track printed, only its own speed */
    int quiet = kind == ROLL_LENGTHS || kind == ROLL_FX || kind == ROLL_LFO || kind == ROLL_PANS;   /* (nothing printed) */
    if (kind == ROLL_TRACK || kind == ROLL_EDIT) np.spd[ui.sel] = SP_X1;
    else if (!quiet) { np.mood = 50; np.ext[EXT_SPDPOS] = 0; for (int t = 0; t < NTRK; t++) np.spd[t] = SP_X1;
        np.move = 30; np.age = 20; np.drift = 0; eng.lf_req = 0;   /* (v0.21: HALF, QUARTER let go too) */
        for (int t = 0; t < NTRK; t++) np.level[t] = 80; }   /* (and the four levels back to 80, the owner's: the balance underneath
                                                  * then matches them) */   /* (v0.15, the owner's: every macro back to its start with REC: MOVEMENT 30,
                                                  * AGE 20, DRIFT 0, as a new patch has them) */
    set.cur = np; set.slot = 255; changed();
    if (kind == ROLL_ALL || kind == ROLL_PHRASES) engine_dub_clear(&eng, 0xFu, 0);   /* (v0.18: new phrases, no notes played on them yet) */
    else if (kind == ROLL_TRACK) engine_dub_clear(&eng, 1u << ui.sel, 0);
    if (kind == ROLL_ALL || kind == ROLL_PHRASES || kind == ROLL_SOUNDS) print_now(0xFu, kind == ROLL_ALL);
    else if (kind == ROLL_TRACK || kind == ROLL_EDIT) print_now(1u << ui.sel, 0);
    char nm[32]; patch_name(np.seed, nm);
    char t[32] = ""; text_cat(t, kind == ROLL_ALL && np.ext[EXT_FEEL] ? FEEL_NAME[(np.ext[EXT_FEEL] - 1) % NUM_FEELS] : WHAT[kind]);   /* (v0.14: REC's popup headed by its kind of tape: DUB, NEXT BAR) */
    if (!quiet) text_cat(t, set.playing ? ", NEXT BAR" : ", ON PLAY");
    int one = kind == ROLL_TRACK || kind == ROLL_EDIT;
    pop(t, one ? trk_name(ui.sel) : nm, one ? TRK_C[ui.sel] : TRK_C[(seed >> 3) % NTRK]);
    if (kind == ROLL_ALL) {
        text_cat(ui.pop_3, NOTE_NAME[np.key % 12]); text_cat(ui.pop_3, " "); text_cat(ui.pop_3, SCALES[np.scale % NUM_SCALES].name);
        char b[8]; text_cat(ui.pop_3, "  "); int_text(np.bars, b); text_cat(ui.pop_3, b); text_cat(ui.pop_3, np.bars == 1 ? " BAR" : " BARS");
        text_cat(ui.pop_3, np.drone ? ", DRONE" : ", KICK");
    }
}

static void hist_step(int d)
{
    char nm[32];
    Patch np;
    if (d < 0) {
        if (hist_at == 0) { pop("HISTORY", "THE FIRST", C_SUB); return; }
        if (hist_at == hist_n) { hist_push(); hist_at = hist_n - 1; }
        np = hist[--hist_at];
    } else {
        if (hist_at + 1 >= hist_n) { pop("HISTORY", "THE LATEST", C_SUB); return; }
        np = hist[++hist_at];
    }
    set.cur = np; set.slot = 255; changed();
    engine_dub_clear(&eng, 0xFu, 0);             /* (v0.18: the history keeps patches, not the notes played on them) */
    print_now(0xFu, 1);
    patch_name(np.seed, nm);
    pop(d < 0 ? "BACK TO" : "FORWARD TO", nm, C_TXT);
}

/* SAVE while it plays: the flash's erase stops the sound for tens of ms, so it fades out, saves and comes back */
static int save_pending, dub_left; static uint32_t save_t;
static int store_save(void) { int ok = plat_store_save(OBJ_SETTINGS, &set, sizeof set) == 0; save_end = plat_ms() | 1u; return ok; }
static uint32_t drops(void) { return plat_xruns() - xr_saves; }
static void store_now(int slot)
{
    store_ok = store_save();
    char s[24] = "SLOT ", n[4]; int_text(slot + 1, n); text_cat(s, n);
    if (store_ok && save_over) { save_over = 0; text_cat(s, ": OVER IT"); pop("ALL 16 FULL", s, C_RED); }
    else if (store_ok) pop("SAVED", s, C_TXT);
    if (store_ok && dub_left) { char m[8]; int_text(dub_left, m); text_cat(ui.pop_3, m); text_cat(ui.pop_3, " PLAYED NOTES LEFT OUT: FULL"); }
    else pop("NOT SAVED", "UNTIL POWER OFF", C_RED);
}
static void save_patch(void)
{
    save_over = set.slot == 255 && set.nsaved >= NSAVED;
    int slot = set.slot != 255 ? set.slot : set.nsaved < NSAVED ? set.nsaved++ : NSAVED - 1;
    set.saved[slot] = set.cur; set.slot = (uint8_t)slot;
    dub_left = dub_store(1 + slot);              /* (v0.18) the notes played on it, with it */
    set_dirty = 0; autosave_at = 0;
    if (set.playing) { save_pending = slot + 1; save_hold = 1; save_t = plat_ms(); return; }
    store_now(slot);
}
static void load_step(int d)
{
    if (!set.nsaved) { pop("NO PATCHES", "SAVE ONE FIRST", C_SUB); return; }
    int cur = set.slot;
    int at = cur == 255 ? (d > 0 ? 0 : set.nsaved - 1) : (cur + d % set.nsaved + set.nsaved) % set.nsaved;
    if (set.slot == 255) hist_push();
    set.cur = set.saved[at]; set.slot = (uint8_t)at;
    dub_fetch(1 + at); dub_store(0);             /* (v0.18) its notes played on */
    print_soon(0xFu, 1); ui.reprint_at = plat_ms() + 600u;   /* (turning through them: printed once it settles) */
    ui.list_until = plat_ms() + 2000u; ui.pop_until = 0;
    char nm[32]; patch_name(set.cur.seed, nm); say_text("PATCH", nm);
}

static void play_toggle(void)
{
    set.playing = (uint8_t)!set.playing;
    if (!set.playing) stopped_at = plat_ms();
    if (set.playing) eng.sync_req = 1;
    eng.playing = set.playing;
    if (CLK_OUT) midi_send(0x0Fu | (set.playing ? 0xFAu : 0xFCu) << 8);
    if (!set.playing) engine_all_off(&eng);
    pop(set.playing ? "PLAY" : "STOP", "", C_TXT);
}

static void info(void)
{
    char s[28] = "CPU ", n[8];
    int_text((int32_t)plat_cpu_pct(), n); text_cat(s, n); text_cat(s, "%");
    char hd[32] = "WAVERS";                     /* (v0.17: the rare ones up here, the third line kept to what fits) */
    if (c2_late) { char m[12]; text_cat(hd, ", "); int_text((int32_t)(c2_late > 999u ? 999u : c2_late), m); text_cat(hd, m); text_cat(hd, " LATE"); }
    if (!store_ok) text_cat(hd, ", NO SAVING");
    pop(hd, s, store_ok ? C_TXT : C_RED);
    text_cat(ui.pop_3, two_cores && plat_cpu2_on() ? "2 CORES" : "1 CORE");
    {   char m[12]; text_cat(ui.pop_3, "  "); int_text((int32_t)drops(), m); text_cat(ui.pop_3, m); text_cat(ui.pop_3, " DROPS"); }
    {   char m[12]; int d = (int)(fit_s() * 10.0f + 0.5f); text_cat(ui.pop_3, "  TAPE "); int_text(d / 10, m); text_cat(ui.pop_3, m);
        text_cat(ui.pop_3, "."); m[0] = (char)('0' + d % 10); m[1] = 0; text_cat(ui.pop_3, m); text_cat(ui.pop_3, " S"); }
    ui.pop_until = plat_ms() + 3500u;
}

static void select_trk(int s)                    /* s: a place in the shown order (ORD) */
{
    ui.sel = ORD[(s % NTRK + NTRK) % NTRK];
    pop("TRACK", trk_name(ui.sel), TRK_C[ui.sel]);
}

static void knob_turn(int k, int d)
{
    const Knob *kn = knob_of(ui.page, k); uint8_t *p = knob_ptr(ui.page, k);
    if (kn->kind == K_NONE) return;
    if (kn->kind >= K_BT) {                      /* Bluetooth: BT MIDI (kept), DEVICE, CONNECT (After Images') */
        if (kn->kind == K_BT) {
            int m = (int)BT_MODE + (d > 0) - (d < 0);
            m = m < BT_OFF ? BT_OFF : m > BT_HOST ? BT_HOST : m;
            if (m != (int)BT_MODE) { set.bt_on = (uint8_t)((set.bt_on & ~3u) | (unsigned)m); autosave_at = plat_ms() + AUTOSAVE_MS; settings_apply(); }
        }
        if (kn->kind == K_BTDEV && BT_MODE == BT_HOST && !btdev_busy()) btdev_choose(btdev_pick() + d);
        if (kn->kind == K_BTLINK && BT_MODE == BT_HOST && (d > 0) != (btdev_busy() != 0)) {
            int ev = btdev_save();
            if (ev == BTDEV_NO_DEVICE) app_say("BT MIDI", "NO DEVICE FOUND");
        }
        ui.last_knob = k; ui.knob_at = plat_ms(); ui.pop_until = 0;
        if (ann_on()) { char s[24]; knob_text(ui.page, k, s); say_text(kn->name, s); }
        return;
    }
    if (kn->kind == K_SOUND) {                   /* the chosen track's sound: printed again once the knob settles */
        int t = ui.sel, v = sound_pos(t) + d, n = sound_n(t);
        v = (v % n + n) % n;
        if (t == TR_KICK) {
            int was = set.cur.drone;
            set.cur.drone = (uint8_t)(v >= NUM_KICKS);
            if (v < NUM_KICKS) set.cur.kick = (uint8_t)v; else set.cur.eng[0] = (uint8_t)(v - NUM_KICKS);
            if (was != set.cur.drone) ui.relayout |= 0;   /* (kick to drone: its phrase anew, the same loop) */
        } else set.cur.eng[t] = (uint8_t)v;
        print_soon(1u << t, 0);
        changed();
        ui.last_knob = k; ui.knob_at = plat_ms(); ui.pop_until = 0;
        if (ann_on()) { char s[24]; knob_text(ui.page, k, s); say_text(kn->name, s); }
        return;
    }
    int v = *p, lo = 0, hi = 100, step = 2, wrap = 0;
    if (kn->kind == K_REC) v = *p & 1;
    if (kn->kind == K_ROUTE) v = *p >> 1 & 1;
    if (kn->kind == K_CLOCK && CLK_THRU) v = NSYNC;
    switch (kn->kind) {
    case K_REC: case K_ROUTE: case K_ONOFF: case K_FOLLOW: hi = 1; step = 1; break;
    case K_ULVL: step = 5; break;
    case K_PAN: step = 2; break;
    case K_MOOD: {                               /* (on NOTES a click is a semitone, on OCTAVES an octave: v0.13) */
        int mode = set.cur.ext[EXT_SPDQ] % NUM_SPDQ;
        if (!mode) { step = 1; break; }
        int n = spd_npos(mode), pos = set.cur.ext[EXT_SPDPOS] ? set.cur.ext[EXT_SPDPOS] - 1 : spd_pos_of(mode, patch_speed(&set.cur, eng.quant));
        pos += d > 0 ? 1 : -1; pos = pos < 0 ? 0 : pos >= n ? n - 1 : pos;
        set.cur.ext[EXT_SPDPOS] = (uint8_t)(pos + 1);
        set.cur.mood = (uint8_t)mood_of_speed(spd_pos_speed(mode, pos));   /* (the bar, and FREE taken up near it) */
        goto stored; }
    case K_SPEED: hi = NUM_SPEEDS - 1; step = 1; break;
    case K_STYLE: {                              /* (v0.14: the old ways saved 0-7, the new 8 on) */
        int n = style_count(ui.sel, set.cur.drone), i = style_of(ui.sel, set.cur.drone, v) + (d > 0 ? 1 : -1);
        i = (i % n + n) % n;
        *p = (uint8_t)style_raw(ui.sel, set.cur.drone, i); goto stored; }
    case K_CHAR: case K_HZ: v = v ? v - 1 : ext_def((int)(p - set.cur.ext)); step = 2; break;
    case K_ETIME: {                              /* (stepped in length order; stored by the table's index) */
        int ix = (v ? v - 1 : 2) % NUM_ETIMES, o = 0; for (int q = 0; q < NUM_ETIMES; q++) if (ETIME_ORDER[q] == ix) o = q;
        o += d > 0 ? 1 : -1; o = o < 0 ? 0 : o >= NUM_ETIMES ? NUM_ETIMES - 1 : o;
        *p = (uint8_t)(ETIME_ORDER[o] + 1); goto stored; }
    case K_RVT: v = v ? v - 1 : RV_HALL; hi = 3; step = 1; break;
    case K_ECT: v = v ? v - 1 : EC_TAPE; hi = 3; step = 1; break;
    case K_GLIDE: if (ui.sel < TR_MELODY) return; step = 2; break;   /* (the melody's and the bass's: one note at a time) */
    case K_SPDQ: {                               /* (a new mode takes up the speed nearest the one playing) */
        float now = patch_speed(&set.cur, eng.quant);
        v = v % NUM_SPDQ + (d > 0 ? 1 : -1); v = v < 0 ? 0 : v > NUM_SPDQ - 1 ? NUM_SPDQ - 1 : v;
        *p = (uint8_t)v;
        if (v) set.cur.ext[EXT_SPDPOS] = (uint8_t)(spd_pos_of(v, now) + 1);
        else { set.cur.ext[EXT_SPDPOS] = 0; set.cur.mood = (uint8_t)mood_of_speed(now); }
        goto stored; }
    case K_DDOES: v = v ? v - 1 : 0; step = 2; break;
    case K_LEN: lo = 4; hi = 96; step = 1; break;
    case K_KEY: hi = 11; step = 1; wrap = 1; break;
    case K_SCALE: hi = NUM_SCALES - 1; step = 1; wrap = 1; break;
    case K_BARS: lo = 1; hi = patch_bars_fit(&set.cur, fit_s(), (float)shown_bpm()); step = 1; break;
    case K_TSPD: {                               /* (v0.16) PRINT: the loop as many times longer (as fits), every track printed again */
        int was = v % 3, now = was + (d > 0 ? 1 : -1);
        if (now < 0 || now > 2) return;
        *p = (uint8_t)now;
        int b = set.cur.bars * (now + 1) / (was + 1), fit = patch_bars_fit(&set.cur, fit_s(), (float)shown_bpm());
        set.cur.bars = (uint8_t)(b < 1 ? 1 : b > fit ? fit : b);
        /* (v0.16.1, the owner's: a new print speed starts clean, as REC does: the screen simple while the long print runs) */
        set.cur.mood = 50; set.cur.ext[EXT_SPDPOS] = 0; set.cur.move = 30; set.cur.age = 20; set.cur.drift = 0;
        for (int t = 0; t < NTRK; t++) set.cur.spd[t] = SP_X1;
        print_soon(0xFu, 1);
        goto stored; }
    case K_TEMPO: hi = 160; step = 1; break;
    case K_CLOCK: hi = NSYNC; step = 1; break;
    default: break;
    }
    v += d * step;
    if (wrap) v = ((v - lo) % (hi - lo + 1) + (hi - lo + 1)) % (hi - lo + 1) + lo;
    else v = v < lo ? lo : v > hi ? hi : v;
    if (kn->kind == K_REC) *p = (uint8_t)((*p & 2u) | (unsigned)v);
    else if (kn->kind == K_ROUTE) *p = (uint8_t)((*p & 1u) | (unsigned)v << 1);
    else if (kn->kind == K_CHAR || kn->kind == K_HZ || kn->kind == K_DDOES || kn->kind == K_RVT || kn->kind == K_ECT) *p = (uint8_t)(v + 1);   /* (stored + 1: zero is the default) */
    else if (kn->kind == K_CLOCK) { set.sync = (uint8_t)(v == NSYNC ? SYNC_IN : v); set.bt_on = (uint8_t)((set.bt_on & 3u) | (v == NSYNC ? 4u : 0u)); }
    else *p = (uint8_t)v;
stored:
    /* what it changes on the tape: a sound's TONE, WEIGHT, ATTACK, RELEASE that track printed again; the key, the scale,
     * the loop, the tempo every track (the loop laid out anew); the rest the play heads take as they go */
    if (ui.page == PG_TRACK && k >= 1) print_soon(1u << ui.sel, 0);   /* (TONE, WEIGHT, ENTROPY) */
    if (ui.page == PG_TRACK2 && k < 3) print_soon(1u << ui.sel, 0);   /* (ATTACK, RELEASE, PLAYS) */
    if (ui.page == PG_TRACK3 && k == 0) print_soon(1u << ui.sel, 0);   /* (GLIDE: printed again) */
    if (ui.page == PG_SCALE && !(k == 3 && CLK_IN)) print_soon(0xFu, 1);
    if (kn->where == 2) { autosave_at = plat_ms() + AUTOSAVE_MS; settings_apply(); }
    else changed();
    ui.last_knob = k; ui.knob_at = plat_ms(); ui.pop_until = 0;
    if (ann_on()) { char s[24]; knob_text(ui.page, k, s); say_text(kn->name, s); }
}

static void settings_apply(void)
{
    {   static int bt_was = -1;
        if ((int)BT_MODE != bt_was) {
            if (bt_was == BT_HOST && btdev_busy()) btdev_save();
            if (FM1B_BLE && bt_was >= 0 && (BT_MODE != 0) != (bt_was != 0)) plat_ble_enable(BT_MODE != 0);
            bt_was = (int)BT_MODE;
        }
    }
    plat_usb_audio_full(set.usb_full & 1);
    eng.clean = set.usb_full >> 1 & 1;            /* (v0.17, the owner's) OUTPUT CLEAN: the reverb and the echo out */
    eng.overdub = set.overdub;                    /* (v0.18) OVERDUB */
    colours_step(0.0f);
}

/* HOME: K1-K4 the tracks' levels; HOME held, their speeds */
static void home_turn(int k, int d, int speeds)
{
    int t = ORD[k];
    if (speeds) { int v = (int)set.cur.spd[t] - (d > 0 ? 1 : -1); set.cur.spd[t] = (uint8_t)(v < 0 ? 0 : v >= NUM_SPEEDS ? NUM_SPEEDS - 1 : v); }
    else { int v = set.cur.level[t] + 2 * d; set.cur.level[t] = (uint8_t)(v < 0 ? 0 : v > 100 ? 100 : v); }
    changed();
    ui.panel_kind = speeds ? 1 : 0; ui.panel_until = plat_ms() + 2000u; ui.last_knob = k; ui.knob_at = plat_ms(); ui.pop_until = 0;
    if (ann_on()) { char n[8] = ""; if (speeds) text_cat(n, SPEED_NAME[set.cur.spd[t]]); else int_text(set.cur.level[t], n); say_text(trk_name(t), n); }
}

static void page_to(int pg)
{
    ui.page = pg; ui.knob_at = 0; ui.pop_until = 0;
    if (ann_on()) say_text(PAGE_NAME[pg], page_has_trk(pg) ? trk_name(ui.sel) : "");
}

/* ------------------------------------------------------------------ the keys (the owner's): the white keys the
 * melody's sound in the patch's key and scale, bottom to top its degrees from the key's root (OCT- / OCT+ by octaves);
 * the black keys: see keys_input (v0.21). (v0.4-v0.20: each track's speed DOWN and UP, then WOBBLE, WEAR, FREEZE; a
 * track's speed is on HOME held + K still) */
/* SPEED a step down or up from the black keys (v0.21): in its STEPS' places, kept, as the knob. On FREE (whose sweep
 * can't land on x1/2 exactly) the keys move STEPS to OCTAVES first: a key's step always lands in tune */
static void speed_step(int dir)
{
    if (set.cur.ext[EXT_SPDQ] % NUM_SPDQ == 0) { set.cur.ext[EXT_SPDQ] = 2; set.cur.ext[EXT_SPDPOS] = 0; }
    int m = set.cur.ext[EXT_SPDQ] % NUM_SPDQ, n = spd_npos(m);
    int pos = set.cur.ext[EXT_SPDPOS] ? set.cur.ext[EXT_SPDPOS] - 1 : spd_pos_of(m, patch_speed(&set.cur, eng.quant));
    pos += dir; pos = pos < 0 ? 0 : pos >= n ? n - 1 : pos;
    set.cur.ext[EXT_SPDPOS] = (uint8_t)(pos + 1);
    set.cur.mood = (uint8_t)mood_of_speed(spd_pos_speed(m, pos));
    changed();
    char v[24]; knob_text(PG_MACROS, 0, v);
    pop("SPEED", v, C_TXT); ui.pop_until = plat_ms() + 900u;
    if (ann_on()) say_text("SPEED", v);
}
/* SPEED back to x1, the tape at its own pitch (v2.3: HOME held + a SPEED key), in its STEPS' place for x1 (FREE: 50) */
static void speed_unity(void)
{
    int m = set.cur.ext[EXT_SPDQ] % NUM_SPDQ;
    if (m) set.cur.ext[EXT_SPDPOS] = (uint8_t)(spd_pos_of(m, 1.0f) + 1); else set.cur.ext[EXT_SPDPOS] = 0;
    set.cur.mood = 50;
    changed();
    char v[24]; knob_text(PG_MACROS, 0, v);
    pop("SPEED", v, C_TXT); ui.pop_until = plat_ms() + 900u;
    if (ann_on()) say_text("SPEED", v);
}
static void keys_input(uint32_t keys)
{
    static const uint8_t WK[16] = PLAT_WHITE_KEYS, BK[11] = PLAT_BLACK_KEYS;
    const Scale *sc = &SCALES[set.cur.scale % NUM_SCALES];
    int home = ui.btn >> B_HOME & 1u;
    for (int i = 0; i < 16; i++) {
        int kk = WK[i]; uint32_t b = 1u << kk;
        if (kk >= NKEYS) continue;
        int down = (keys & b) && !(ui.keys & b), up = !(keys & b) && (ui.keys & b);
        if (up && (ui.key_on & b)) { engine_key(&eng, 0, ui.key_trk[kk], ui.key_note[kk], 0); ui.key_on &= ~b; continue; }   /* (v0.11: a note
                                                    held as HOME went down rang on 30 s: its key's up was taken as a mute's) */
        if (home && i < 4) {                     /* HOME held: the bottom four white keys each track's mute (the owner's) */
            if (down) {
                int t = ORD[i];
                set.cur.ext[EXT_MUTE] ^= (uint8_t)(1u << t); changed(); ui.home_used = 1;
                pop(set.cur.ext[EXT_MUTE] >> t & 1u ? "MUTE" : "UNMUTE", trk_name(t), TRK_C[t]); ui.pop_until = plat_ms() + 800u;
            }
            continue;
        }
        if (home && down) continue;
        if (down) {
            /* the chosen track's sound (the owner's: "the keyboard should play the track selected"), each in its own
             * register: the kick tuned up the scale from its printed pitch, the drone and the bass low, the pad in the
             * middle, the melody above */
            static const uint8_t BASE[NTRK] = { 36, 60, 72, 36 };   /* (by track: kick or drone, pad, melody, bass) */
            int t = ui.sel & 3, vel = touch_vel((uint32_t)kk); if (vel <= 0) vel = 96;
            int base = t == TR_KICK && !set.cur.drone ? 57 : BASE[t];   /* (the kick: note + 3 its pitch, 60 printed: v0.13) */
            int note = base + set.cur.key % 12 + 12 * (i / sc->n + ui.oct) + sc->st[i % sc->n];
            note = note < 12 ? 12 : note > 108 ? 108 : note;
            ui.key_note[kk] = (int8_t)note; ui.key_trk[kk] = (uint8_t)t; ui.key_on |= b;
            if ((set.overdub || (ui.btn >> B_SEL & 1u)) && eng.frozen && set.playing) pop("OVERDUB", "UNFREEZE TO OVERDUB", C_SUB);   /* (v0.18, the owner's:
                                                    frozen, the notes heard but not caught) */
            if (ui.btn >> B_SEL & 1u) ui.sel_used = 1;   /* (v0.18: SEL held, OVERDUB adds: the chosen track kept when it's let go) */
            engine_key(&eng, 1, t, note, vel); key_events++;
        }
    }
    /* (v0.21, the owner's) the black keys, left to right: the bass's, the pad's and the melody's reverb punched in (held,
     * as hard as struck, full wet at full; let go, back over a bar); SPEED down and up a step (in its STEPS: a fifth on
     * FIFTHS, an octave on OCTAVES and FREE, a semitone on NOTES), kept; the bass's, pad's and melody's echo punched in;
     * the loop's first HALF, its first QUARTER (latching: pressed again, the whole loop back at the next bar); FREEZE */
    float pk[2][NTRK] = { { 0 } };
    for (int i = 0; i < 11; i++) {
        int kk = BK[i]; uint32_t b = 1u << kk;
        if (kk >= NKEYS || !(keys & b)) continue;
        int fresh = !(ui.keys & b);
        if (i < 3 || (i >= 5 && i < 8)) {        /* a send punched in */
            int fxk = i >= 5, t = ORD[1 + (fxk ? i - 5 : i)];
            float v = (float)touch_vel((uint32_t)kk) / 127.0f, pr = (float)touch_pressure((uint32_t)kk) / 127.0f;
            if (v <= 0.0f) v = 1.0f;
            pk[fxk][t] = clampf(fm_maxf(v, pr), 0.15f, 1.0f);
            if (fresh) { pop(fxk ? "ECHO" : "REVERB", trk_name(t), TRK_C[t]); ui.pop_until = plat_ms() + 700u; key_events++; }
            continue;
        }
        if (!fresh) continue;
        if (i == 3 || i == 4) {                  /* (v2.3, the owner's) HOME held + either: back to the tape's own pitch */
            if (home) { speed_unity(); ui.home_used = 1; } else speed_step(i == 4 ? 1 : -1);
            key_events++; continue;
        }
        if (i == 8 || i == 9) {                  /* the first half, the first quarter: latching */
            int want = i == 8 ? 1 : 2;
            eng.lf_req = (uint8_t)(eng.lf_req == want ? 0 : want);
            pop(eng.lf_req == 1 ? "HALF" : eng.lf_req == 2 ? "QUARTER" : "WHOLE LOOP", eng.lf_req ? "AT THE LOOP'S START" : "PLAYS ON", C_TXT); ui.pop_until = plat_ms() + 900u; key_events++;
            continue;
        }
        if (i == 10) {                           /* FREEZE (v0.6, the owner's): a press holds the tape as a drone; pressed again,
                                                    it plays on when the loop comes round */
            engine_freeze(&eng);
            pop("FREEZE", eng.frozen ? (eng.frz_rel ? "STAYS" : "AT THE LOOP") : "ON", C_TXT); ui.pop_until = plat_ms() + 900u; key_events++;
        }
    }
    for (int k = 0; k < 2; k++) for (int t = 0; t < NTRK; t++) eng.pk_amt[k][t] = pk[k][t];
    eng.fx = 0;
}

/* ------------------------------------------------------------------ input */
static int32_t enc(int e) { int32_t d = plat_enc(e); if (d) ui.touched = 1; return d; }

static void input(void)
{
    uint32_t btn = plat_buttons(), keys;
    touch_poll();
    keys = touch_keys();
    uint32_t down = btn & ~ui.btn, up = ui.btn & ~btn;
    int32_t d;
    int home = btn >> B_HOME & 1u;
    if (down || (keys & ~ui.keys)) ui.touched = 1;
    {   /* a page's button: its page; pressed again, the next of its pages (held with REC: a part dealt anew, not a page) */
        static const uint8_t BTNS[7] = { B_EDIT, B_SEQ, B_GLO, B_ARP, B_FX, B_LFO, B_ENV };
        static uint32_t held_used;
        for (int b = 0; b < 7; b++) {
            uint32_t m = 1u << BTNS[b];
            if (down & m) held_used &= ~m;
            if (!(up & m) || (held_used & m)) continue;
            int first = -1, next = -1, here = PAGE_BTN[ui.page] == BTNS[b];
            for (int pg = 1; pg < NPAGES; pg++) if (PAGE_BTN[pg] == BTNS[b]) {   /* (by page_rank) */
                if (first < 0 || page_rank(pg) < page_rank(first)) first = pg;
                if (here && page_rank(pg) > page_rank(ui.page) && (next < 0 || page_rank(pg) < page_rank(next))) next = pg;
            }
            page_to(here ? (next >= 0 ? next : first) : first);
        }
        if (down >> B_REC & 1u) held_used |= btn & (1u << B_EDIT | 1u << B_SEQ | 1u << B_FX | 1u << B_LFO | 1u << B_ENV);
    }
    if (down >> B_HOME & 1u) { ui.home_used = ui.page != PG_HOME; if (ui.page != PG_HOME) page_to(PG_HOME); }
    if ((up >> B_HOME & 1u) && !ui.home_used) info();
    if (down >> B_SEL & 1u) ui.sel_used = 0;
    if ((up >> B_SEL & 1u) && !ui.sel_used) select_trk(slot_of(ui.sel) + 1);
    if (down >> B_REC & 1u) {
        if (btn >> B_SEL & 1u) { roll(ROLL_TRACK); ui.sel_used = 1; ui.rec_t = 0; }
        else if (home) {                         /* (v0.18, the owner's: HOME + REC, the chosen track's notes played on cleared, it
                                                    printed again at the next loop's start with its own phrase alone) */
            engine_dub_clear(&eng, 1u << ui.sel, 1); ui.home_used = 1; ui.rec_t = 0;
            pop(set.playing ? "NOTES CLEARED, NEXT LOOP" : "NOTES CLEARED", trk_name(ui.sel), TRK_C[ui.sel]);
        }
        else if (btn >> B_EDIT & 1u) { roll(ROLL_EDIT); ui.rec_t = 0; }    /* (v0.13, the owner's: EDIT + REC the chosen track's EDIT pages
                                                    alone, its phrase kept; SEL + REC the whole track anew) */
        else if (btn >> B_FX & 1u) { roll(ROLL_FX); ui.rec_t = 0; }        /* (FX + REC: new sends, reverb, echo; nothing printed) */
        else if (btn >> B_SEQ & 1u) { roll(ROLL_LENGTHS); ui.rec_t = 0; }
        else if (btn >> B_LFO & 1u) { roll(ROLL_LFO); ui.rec_t = 0; }     /* (v0.13: LFO + REC, MOVEMENT's and AGE's characters; nothing printed) */
        else if (btn >> B_ENV & 1u) { roll(ROLL_PANS); ui.rec_t = 0; }    /* (v0.13: ENV + REC, the pans; nothing printed) */
        else { ui.rec_t = plat_ms(); ui.rec_used = 0; }
    }
    if (ui.rec_t && (btn >> B_REC & 1u) && !ui.rec_used && plat_ms() - ui.rec_t >= 900u) { roll(ROLL_PHRASES); ui.rec_used = 1; }
    if (ui.rec_t && (up >> B_REC & 1u)) { if (!ui.rec_used) roll(ROLL_ALL); ui.rec_t = 0; }
    if (down >> B_SAVE & 1u) save_patch();
    if (down >> B_PLAY & 1u) play_toggle();
    for (int k = 0; k < 2; k++) {                /* OCT- / OCT+: the keys' octave; HOME held: back and forward through history */
        int bt = k ? B_OCTUP : B_OCTDN;
        if (down >> bt & 1u) { ui.oct_used[k] = 0; if (home) { hist_step(k ? 1 : -1); ui.home_used = 1; ui.oct_used[k] = 1; } }
        if ((up >> bt & 1u) && !ui.oct_used[k]) {
            ui.oct = clamp(ui.oct + (k ? 1 : -1), -2, 2);
            char o[6]; if (ui.oct > 0) { o[0] = '+'; int_text(ui.oct, o + 1); } else int_text(ui.oct, o);
            pop("KEYS' OCTAVE", o, C_TXT); ui.pop_until = plat_ms() + 700u;
        }
    }
    eng.dub_add = (int)(btn >> B_SEL & 1u);     /* (v0.18) OVERDUB: SEL held, a pass added to the last */
    keys_input(keys);
    {   uint32_t m = eng.dub_done;               /* (v0.18) a pass kept, or notes cleared: into the patch's place, kept */
        if (m) { eng.dub_done &= ~m; dub_store(0); changed(); }
    }
    for (int k = 0; k < 4; k++) {
        if ((d = enc(EN_K1 + k)) == 0) continue;
        if (ui.page != PG_HOME) knob_turn(k, (int)d);
        else { home_turn(k, (int)d, home); if (home) ui.home_used = 1; }
    }
    if (home && ui.page == PG_HOME) { ui.panel_kind = 1; ui.panel_until = plat_ms() + 300u; }
    if ((d = enc(EN_SELECT)) != 0) select_trk(slot_of(ui.sel) + (int)d);
    if ((d = enc(EN_ALGO)) != 0) load_step((int)d);
    if ((d = enc(EN_PRESET)) != 0) {             /* the chosen track's SOUND, from any page */
        int pg = ui.page, lk = ui.last_knob; uint32_t ka = ui.knob_at;
        ui.page = PG_TRACK; knob_turn(0, (int)d); ui.page = pg;
        if (pg != PG_TRACK) { ui.last_knob = lk; ui.knob_at = ka; char s[24]; knob_text(PG_TRACK, 0, s); pop(trk_name(ui.sel), s, TRK_C[ui.sel]); }
    }
    ui.btn = btn; ui.keys = keys;
    {   /* the lights: the page's button lit, the others that do something glowing; SAVE lit while unsaved; PLAY green */
        uint32_t used = 1u << B_SEL | 1u << B_REC | 1u << B_SAVE | 1u << B_OCTDN | 1u << B_OCTUP | 1u << B_PLAY;
        for (int pg = 0; pg < NPAGES; pg++) used |= 1u << PAGE_BTN[pg];
        uint32_t lit = (btn & used) | 1u << PAGE_BTN[ui.page] | (set_dirty ? 1u << B_SAVE : 0u) | (set.playing ? LED_PLAY_GREEN : 0u)
                     | (eng.pstate ? 1u << B_REC : 0u);   /* (REC lit while it prints) */
        uint32_t klit = keys, kmid = 0;
        {   static const uint8_t BK3[11] = PLAT_BLACK_KEYS;   /* FREEZE's key lit while frozen, at half while it waits to let go */
            if (BK3[10] < NKEYS && eng.frozen) { if (eng.frz_rel) kmid |= 1u << BK3[10]; else klit |= 1u << BK3[10]; }
            /* (v0.21/v0.22) HALF or QUARTER lit while it plays, as FREEZE; at half while it waits for the loop's start */
            if (eng.lf_req && BK3[7 + eng.lf_req] < NKEYS) { if (eng.lfrac == eng.lf_req) klit |= 1u << BK3[7 + eng.lf_req]; else kmid |= 1u << BK3[7 + eng.lf_req]; }
        }
        if (btn >> B_HOME & 1u) {                /* HOME held: the bottom four white keys lit, the mutes (the owner's):
                                                    a track playing bright, a muted one at half */
            static const uint8_t WK4[16] = PLAT_WHITE_KEYS;
            for (int i = 0; i < 4; i++) {
                if (WK4[i] >= NKEYS) continue;
                if (set.cur.ext[EXT_MUTE] >> ORD[i] & 1u) kmid |= 1u << WK4[i]; else klit |= 1u << WK4[i];
            }
        }
        plat_lights(lit, klit, used | LED_PLAY_GREEN, 0x7FFFFFFu, 1);
        plat_lights_mid(0, kmid);
    }
}

void app_input_only(void) { input(); }

/* ------------------------------------------------------------------ the view: the tape loops as vrings (the owner's
 * sketch). Four concentric vrings in the tracks' colours on black, the centre black, outside in tracks 1-4; each cut by a
 * thin black line at its loop point (its play head's place: 12 o'clock as its loop starts), turning clockwise forwards,
 * anticlockwise reversed. DRIFT: each ring's width its loop's length; MOVEMENT: the vrings wander off centre and their
 * edges waver, overlapping; AGE: their edges blur and bleed into each other, breaking up into black at the extreme */
#define HEAD_H 30
static int full_now(void) { return ui.page == PG_HOME; }
#define VIEW_Y (full_now() ? 0 : HEAD_H)
#define VIEW_H (240 - VIEW_Y)
#define PANEL_H 110
#define PANEL_TOP (VIEW_H - PANEL_H)

static uint16_t mixc(int a, int b, float k, float br)   /* a track's colour leaning k towards another's */
{
    float r = (TRK_RGB[a][0] * (1 - k) + TRK_RGB[b][0] * k) * br, g = (TRK_RGB[a][1] * (1 - k) + TRK_RGB[b][1] * k) * br, bl = (TRK_RGB[a][2] * (1 - k) + TRK_RGB[b][2] * k) * br;
    return RGB((int)r, (int)g, (int)bl);
}

typedef struct { float cx, cy, ro, ri, wa, wph; uint16_t col; float cut; float pux, puy; uint8_t prt; uint16_t blank; } VRing;   /* (prt: printing, 1 under half written, 2 over; the record head's direction pux, puy) */
static VRing vrings[NTRK];

static float vring_edge(const VRing *g, float r, float ang, int outer)   /* a ring's edge at an angle: wavering with MOVEMENT */
{
    float w = g->wa * (0.65f * sine_c(3.0f * ang + g->wph) + 0.35f * sine_c(7.0f * ang - 1.7f * g->wph));
    return r * (1.0f + (outer ? w : -w));
}

static uint16_t dimc(uint16_t c, float k)
{
    if (k >= 1) return c;
    if (k <= 0) return C_BLACK;
    uint32_t r = (c >> 11) & 31u, g = (c >> 5) & 63u, b = c & 31u;
    return (uint16_t)(((uint32_t)((float)r * k) << 11) | ((uint32_t)((float)g * k) << 5) | (uint32_t)((float)b * k));
}

static void vrings_step(int vis_h)
{
    const Patch *p = &set.cur;
    float mv = (float)p->move * 0.01f, ag = (float)p->age * 0.01f, br = 0.35f + 0.65f * (float)set.bright * 0.01f, t = ui.t;
    float vh = (float)vis_h, top = full_now() ? 30.0f : 4.0f, cx0 = 120.0f, cy0 = top + (vh - top) * 0.5f;   /* (in what's showing: under
                                                  * HOME's name, above a panel) */
    float rmax = fm_minf((vh - top) * 0.5f - 6.0f, 104.0f), hole = rmax * 0.19f, sum = 0;
    for (int i = 0; i < NTRK; i++) sum += eng.ui_len[i];
    float r = rmax;
    static const float WP[NTRK][3] = { { 0.1f, 1.3f, 2.2f }, { 2.4f, 0.7f, 3.9f }, { 4.1f, 2.9f, 0.5f }, { 5.3f, 4.4f, 1.8f } };
    for (int q = 0; q < NTRK; q++) {             /* outside in, in the shown order */
        int i = ORD[q];
        VRing *g = &vrings[i];
        float w = (rmax - hole) * eng.ui_len[i] / (sum > 0 ? sum : 1.0f);   /* DRIFT: its width its loop's length */
        g->ro = r; g->ri = r - w; r -= w;
        g->cx = cx0 + mv * (9.0f * sine_c(t * 0.11f + WP[i][0]) + 1.5f * sine_c(t * 1.45f + WP[i][1]));
        g->cy = cy0 + mv * (7.0f * sine_c(t * 0.084f + WP[i][1]) + 1.5f * sine_c(t * 1.8f + WP[i][2]));
        g->wa = mv * 0.06f; g->wph = t * 0.37f + WP[i][2];
        float bl = 0.35f * ag * (0.5f + 0.5f * sine_c(t * 0.2f + (float)i * 0.25f));
        g->col = mixc(i, ORD[(q + 1) % NTRK], bl, br * (set.cur.ext[EXT_MUTE] >> i & 1u ? 0.28f : 1.0f));   /* (muted: dim) */
        g->cut = eng.ui_ph[i];                   /* (a turn of the loop: clockwise as it plays forwards) */
        {   float pr = eng.ui_rec[i];            /* (v0.15) printing: the tape not yet written drawn in the ring itself, as it wavers */
            g->prt = (uint8_t)(pr >= 0.0f && pr < 1.0f ? (pr > 0.5f ? 2 : 1) : 0);
            if (eng.pnodip) g->prt = 0;          /* (v0.18: an overdub's print: the tape's still there under it, not drawn dark;
                                                    the record head's line only) */
            if (g->prt) { g->pux = sine_c(pr); g->puy = -sine_c(pr + 0.25f); g->blank = dimc(g->col, 0.16f); }
        }
    }
}


/* AGE's wear (v0.4, the owner's: "more of a bleeding/blurring with breakup into black background at extreme", not
 * dots): the rings' edges soften and run into each other like wet ink, ragged where a slow noise pushes them, and from
 * ~70 the worn tape breaks up, soft holes of black spreading through them. Drawn in 2 px cells, each its own blend of
 * the rings it's near (soft enough not to look like squares) */
static float cheap_ang(float dx, float dy)       /* an angle in turns, near enough for the edges' waver */
{
    float ax = fm_fabsf(dx), ay = fm_fabsf(dy), q = ax + ay > 1e-4f ? ay / (ax + ay) * 0.25f : 0.0f;
    return dx >= 0 ? (dy >= 0 ? q : -q) : (dy >= 0 ? 0.5f - q : 0.5f + q);
}

/* (v0.10, the owner's: "the play heads not that smoothly rendered", "pixely round the edges"): drawing with
 * coverage. A pixel blended a share (0..256) of the way to a colour, over what's drawn there */
static inline void cv_blend(int32_t x, int32_t y, uint16_t c, int a)
{
    y += cv_oy;
    if (a <= 0 || (uint32_t)x >= cv_w || y < cv_y0 || y >= cv_y1) return;
    uint16_t *px = &cv_px[(uint32_t)y * cv_w + (uint32_t)x];
    if (a >= 256) { *px = swap16(c); return; }
    uint32_t o = swap16(*px), b = 256u - (uint32_t)a;
    uint32_t r = (((c >> 11) & 31u) * (uint32_t)a + ((o >> 11) & 31u) * b) >> 8, g = (((c >> 5) & 63u) * (uint32_t)a + ((o >> 5) & 63u) * b) >> 8,
             bl = ((c & 31u) * (uint32_t)a + (o & 31u) * b) >> 8;
    *px = swap16((uint16_t)(r << 11 | g << 5 | bl));
}

/* (v0.15) a run of pixels on row y all blended the same share (0..256) of the way to c: no geometry per pixel */
static void cv_blend_run(int32_t x0, int32_t x1, int32_t y, uint16_t c, int a)
{
    y += cv_oy;
    if (a <= 0 || y < cv_y0 || y >= cv_y1) return;
    if (x0 < 0) x0 = 0;
    if (x1 > (int32_t)cv_w - 1) x1 = (int32_t)cv_w - 1;
    if (x1 < x0) return;
    uint16_t *px = &cv_px[(uint32_t)y * cv_w + (uint32_t)x0];
    uint32_t cr = ((c >> 11) & 31u) * (uint32_t)a, cg = ((c >> 5) & 63u) * (uint32_t)a, cb = (c & 31u) * (uint32_t)a, b = 256u - (uint32_t)(a > 256 ? 256 : a);
    for (int32_t x = x0; x <= x1; x++, px++) {
        uint32_t o = swap16(*px);
        *px = swap16((uint16_t)((((o >> 11) & 31u) * b + cr) >> 8 << 11 | (((o >> 5) & 63u) * b + cg) >> 8 << 5 | ((o & 31u) * b + cb) >> 8));
    }
}

/* a line of width w, its ends square, every pixel it touches blended by how much of it it covers: it glides between
 * pixels instead of stepping */
static void aa_line(float xa, float ya, float xb, float yb, float w, uint16_t c, int top, int bot)
{
    float dx = xb - xa, dy = yb - ya, len = fm_sqrtf(dx * dx + dy * dy);
    if (len < 0.01f) return;
    float ux = dx / len, uy = dy / len, hw = 0.5f * w;
    int x0 = (int)fm_floorf(fm_minf(xa, xb) - hw - 1.0f), x1 = (int)(fm_maxf(xa, xb) + hw + 1.0f);
    int y0 = (int)fm_floorf(fm_minf(ya, yb) - hw - 1.0f), y1 = (int)(fm_maxf(ya, yb) + hw + 1.0f);
    if (y0 < top) y0 = top;
    if (y1 >= bot) y1 = bot - 1;
    if (x0 < 0) x0 = 0;
    if (x1 > 239) x1 = 239;
    for (int y = y0; y <= y1; y++) {
        float py = (float)y + 0.5f - ya;
        for (int x = x0; x <= x1; x++) {
            float px = (float)x + 0.5f - xa, along = px * ux + py * uy, across = fm_fabsf(px * uy - py * ux);
            float ca = clamp01(hw + 0.5f - across), cl = clamp01(fm_minf(along + 0.5f, len - along + 0.5f));
            float cv = ca * cl;
            if (cv > 0.004f) cv_blend(x, y, c, (int)(cv * 256.0f));
        }
    }
}

/* (v0.15) a wavering edge along one row: worked out every 8 px and drawn straight between (the waver's slowest bend is
 * far wider than 8 px), not at every pixel: two sines and a division saved at seven pixels in eight */
typedef struct { const VRing *g; float r, dy; int outer, xa, xb; float ea, eb, k; } EdgeWalk;
static float ew_edge(const EdgeWalk *w, int x) { return vring_edge(w->g, w->r, cheap_ang((float)x + 0.5f - w->g->cx, w->dy), w->outer); }
static inline float ew_at(EdgeWalk *w, int x, int xend)
{
    if (x < w->xa || x > w->xb) {
        if (x == w->xb + 1 && w->xb > w->xa) { w->xa = w->xb; w->ea = w->eb; } else { w->xa = x; w->ea = ew_edge(w, x); }
        w->xb = w->xa + 8 > xend ? xend : w->xa + 8;
        if (w->xb < x) w->xb = x;
        w->eb = w->xb > w->xa ? ew_edge(w, w->xb) : w->ea;
        w->k = w->xb > w->xa ? (w->eb - w->ea) / (float)(w->xb - w->xa) : 0.0f;
    }
    return w->ea + w->k * (float)(x - w->xa);
}

/* a disc on row y (its centre y + 0.5), its edge soft over s px (1: just smooth), blended over what's under it: the
 * inside a solid run, only the pixels near the edge worked out one by one */
static void aa_disc_row(const VRing *g, float r, int outer, int y, float s, uint16_t c, float hole)
{
    /* (v0.20, the owner's "laggy when printing": hole, the radius round the disc's centre that what's drawn after it
     * covers solidly (the next ring in, the black centre): its solid run not drawn there. Every ring had filled its whole
     * disc, each painted over again by the next: four discs' worth of pixels a row for one) */
    float fy = (float)y + 0.5f, dy = fy - g->cy, hs = 0.5f * s + 0.5f, reach = r * (1.0f + g->wa) + hs;
    if (dy * dy >= reach * reach) return;
    float ady = fm_fabsf(dy), inv = 1.0f / s;
    float q = 0.25f * ady / (fm_sqrtf(fm_maxf(r * r - dy * dy, 0.0f)) + ady + 1e-4f), sq = dy >= 0 ? q : -q;   /* (as cheap_ang) */
    int C = (int)-fm_floorf(0.5f - g->cx);         /* the first pixel whose centre is right of the disc's */
    for (int side = 0; side < 2; side++) {       /* the right half, then the left: each its own edge (MOVEMENT's waver) */
        float e = g->wa > 0.0f ? vring_edge(g, r, side ? 0.5f - sq : sq, outer) : r;
        float ex = g->wa > 0.0f ? fm_minf(r * g->wa * 0.6f, 4.0f) : 0.0f;   /* (wavering: the edge's place worked out at each pixel
                                                  * near it, not once for the row: the row's guess was off near the top and bottom) */
        float eo = e + hs + ex, ei = e - hs - ex;
        if (dy * dy >= eo * eo) continue;
        float xo = fm_sqrtf(eo * eo - dy * dy), xi = ei > ady ? fm_sqrtf(ei * ei - dy * dy) : 0.0f;
        int s0, s1, b0, b1;                      /* the solid run, then the soft edge's pixels */
        if (!side) { s0 = C; s1 = xi > 0.0f ? (int)fm_floorf(g->cx + xi - 0.5f) : C - 1; b0 = s1 + 1; b1 = (int)fm_floorf(g->cx + xo); }
        else { s1 = C - 1; s0 = xi > 0.0f ? (int)-fm_floorf(xi + 0.5f - g->cx) : C; b1 = s0 - 1; b0 = (int)fm_floorf(g->cx - xo); }
        if (hole > ady) {                        /* (the covered middle: out of the solid run) */
            float xh = fm_sqrtf(hole * hole - dy * dy);
            if (!side) { int h0 = (int)-fm_floorf(-(g->cx + xh - 0.5f)); if (h0 > s0) s0 = h0; }
            else { int h1 = (int)-fm_floorf(-(g->cx - xh - 0.5f)) - 1; if (h1 < s1) s1 = h1; }
        }
        int a0 = s0 < 0 ? 0 : s0, a1 = s1 > 239 ? 239 : s1, wd = outer && g->prt;
        /* (v0.15, the owner's "when printing ... the screen really glitches": the tape not yet written was a hard-edged,
         * unwavering disc laid over the rings afterwards. Now each of the ring's own pixels takes the dark shade when it
         * lies between 12 o'clock and the record head (V = 12 o'clock, U the head; cross > 0: clockwise of)) */
#define WEDGE(dx) (g->prt == 2 ? (g->pux * dy - g->puy * (dx) >= 0.0f && (dx) <= 0.0f) : !((dx) >= 0.0f && (dx) * g->puy - dy * g->pux >= 0.0f))
        if (a1 >= a0 && !wd) cv_rect(a0, y, a1 - a0 + 1, 1, c);
        else if (a1 >= a0) {                     /* (v0.20: the wedge's two edges are lines through the centre, so along a row
                                                    it changes at most where dx = 0 and where the record head's line crosses:
                                                    the run cut there, each piece one colour, not every pixel tested) */
            float cut[2]; int nc = 0;
            cut[nc++] = g->cx - 0.5f;            /* (dx = 0: the pixel x whose centre is the disc's) */
            if (fm_fabsf(g->puy) > 1e-6f) cut[nc++] = g->cx + g->pux * dy / g->puy - 0.5f;
            if (nc == 2 && cut[1] < cut[0]) { float t = cut[0]; cut[0] = cut[1]; cut[1] = t; }
            int x = a0;
            for (int k = 0; k <= nc && x <= a1; k++) {
                int xe = k < nc ? (int)fm_floorf(cut[k]) : a1;   /* (this piece: x .. xe, then the boundary pixel alone) */
                if (xe > a1) xe = a1;
                if (xe >= x) { float mx = 0.5f * (float)(x + xe) + 0.5f - g->cx; cv_rect(x, y, xe - x + 1, 1, WEDGE(mx) ? g->blank : c); x = xe + 1; }
                if (k < nc && x <= a1) { cv_rect(x, y, 1, 1, WEDGE((float)x + 0.5f - g->cx) ? g->blank : c); x++; }
            }
        }
        if (b0 < 0) b0 = 0;
        if (b1 > 239) b1 = 239;
        EdgeWalk ew = { g, r, dy, outer, 1, 0, 0, 0, 0 };
        float dy2 = dy * dy;
        for (int x = b0; x <= b1; x++) {
            float dx = (float)x + 0.5f - g->cx, d2 = dx * dx + dy2;
            uint16_t cc = wd && WEDGE(dx) ? g->blank : c;
            float ep = ex > 0.0f ? ew_at(&ew, x, b1) : e;
            /* (v0.15: ep - d as (ep^2 - d^2) / 2 ep, near enough within the few pixels of a soft edge: no root a pixel) */
            float cv = clamp01((ep * ep - d2) * (0.5f / fm_maxf(ep, 1.0f)) * inv + 0.5f);
            if (cv > 0.004f) cv_blend(x, y, cc, (int)(cv * 256.0f + 0.5f));
        }
    }
#undef WEDGE
}

/* a ghost's visible part on row y (PRINT-THROUGH): the disc of radius r, soft over s px, a share al of the way to its
 * colour, only from rin out (inside that its own ring covers it, drawn next: no work spent there) */
static void ghost_row(const VRing *g, float r, float rin, int y, float s, uint16_t c, float al)
{
    float fy = (float)y + 0.5f, dy = fy - g->cy, hs = 0.5f * s + 0.5f, reach = r * (1.0f + g->wa) + hs;
    if (dy * dy >= reach * reach || al <= 0.004f) return;
    float ady = fm_fabsf(dy), inv = 1.0f / s, dy2 = dy * dy, xo = fm_sqrtf(reach * reach - dy2), xi = rin > ady ? fm_sqrtf(rin * rin - dy2) : 0.0f;
    /* (v0.15, the owner's "jerky with MOVEMENT and AGE up": most of a ghost lies wholly inside its softened, wavering edge,
     * the same share everywhere: that run is blended without any geometry; only the band its edge can reach is worked
     * out pixel by pixel. Inside r (1 - wa) - hs the share is al exactly, as before) */
    float rs = r * (1.0f - g->wa) - hs, xs = rs > ady ? fm_sqrtf(rs * rs - dy2) : 0.0f;
    int aal = (int)(al * 256.0f + 0.5f);
    for (int side = 0; side < 2; side++) {
        int C = (int)-fm_floorf(0.5f - g->cx);   /* (the first pixel right of the centre: each pixel on one side only) */
        int x0 = side ? (int)fm_floorf(g->cx + xi) : (int)fm_floorf(g->cx - xo), x1 = side ? (int)(g->cx + xo) : (int)fm_floorf(g->cx - xi);
        if (side && x0 < C) x0 = C;
        if (!side && x1 > C - 1) x1 = C - 1;
        if (x0 < 0) x0 = 0;
        if (x1 > 239) x1 = 239;
        int f0 = 1, f1 = 0;                      /* (the solid run's pixels: their centres inside rs and outside rin) */
        if (xs > xi + 1.0f) {
            if (side) { f0 = (int)-fm_floorf(-(g->cx + xi - 0.5f)); f1 = (int)fm_floorf(g->cx + xs - 0.5f); }
            else { f0 = (int)-fm_floorf(-(g->cx - xs - 0.5f)); f1 = (int)fm_floorf(g->cx - xi - 0.5f); }
            if (f0 < x0) f0 = x0;
            if (f1 > x1) f1 = x1;
            if (f1 >= f0) cv_blend_run(f0, f1, y, c, aal);
        }
        EdgeWalk ew = { g, r, dy, 1, 1, 0, 0, 0, 0 };
        for (int x = x0; x <= x1; x++) {
            if (x == f0 && f1 >= f0) { x = f1; continue; }
            float dx = (float)x + 0.5f - g->cx, d2 = dx * dx + dy2;
            if (rin > 0.0f && d2 < rin * rin) continue;
            float e = g->wa > 0.0f ? ew_at(&ew, x, x1) : r;
            float cv = clamp01((e * e - d2) * (0.5f / fm_maxf(e, 1.0f)) * inv + 0.5f) * al;   /* (no root a pixel, as aa_disc_row) */
            if (cv > 0.004f) cv_blend(x, y, c, (int)(cv * 256.0f + 0.5f));
        }
    }
}

/* AGE's look (v0.12, the owner's pick of four: "print-through ghosts"): as tape stored wound up for years prints a faint
 * copy of itself onto the next layer, each ring grows a soft ghost of itself, a little bigger, drifted a few pixels and
 * lagging (its waver behind the ring's), stronger with AGE and its BLEED; the rings themselves only a little softer.
 * Each row: ring by ring outside in, the ghost of the next one in over it, then that ring over its own ghost */
static uint32_t rings_drawn;                     /* (a test hook: frames whose rings were drawn) */
static void draw_rings(int top, int h, int vh)
{
    rings_drawn++;
    float ag = (float)set.cur.age * 0.01f, s_age = 1.0f + 3.0f * ag * ag;
    float kb = (float)patch_char(&set.cur, EXT_BLEED, 50) * 0.02f;   /* (WEAR's BLEED: 1 at 12 o'clock, 2 fully right) */
    float gal = fm_minf(0.55f * ag * (0.4f + 0.6f * kb), 0.8f), gsoft = 2.0f + 3.0f * ag, grow = 1.5f + 4.0f * ag;
    VRing gh[NTRK]; float gin[NTRK];
    for (int i = 0; i < NTRK; i++) {
        gh[i] = vrings[i];
        float a = ui.t * 0.13f + 0.27f * (float)i, d = (1.5f + 5.0f * ag) * fm_minf(0.4f + 0.6f * kb, 1.5f);
        gh[i].cx += d * sine_c(a + 0.25f); gh[i].cy += d * sine_c(a); gh[i].wph -= 0.35f;   /* (drifted; its waver lagging) */
        gin[i] = vrings[i].ro * (1.0f - vrings[i].wa) - d - 2.0f;   /* (inside that, the ring itself covers its ghost) */
    }
    /* (v0.20) each ring's middle left to what's drawn over it: the next ring's solid inside (and, under it, only that ring's
     * ghost from gin out); the innermost's to the black centre, drawn whole. Each hole a pixel smaller, less the centres'
     * distance apart, so no pixel is left as it was */
    float hole[NTRK + 1], hs = 0.5f * s_age + 0.5f;
    for (int q = 0; q <= NTRK; q++) {
        const VRing *g = &vrings[ORD[q < NTRK ? q : NTRK - 1]];
        if (q == NTRK) { hole[q] = 0.0f; continue; }   /* (the centre: drawn whole, black over whatever the rings left there) */
        int k = q + 1 < NTRK ? ORD[q + 1] : -1;
        const VRing *n = k >= 0 ? &vrings[k] : g;
        float rr = k >= 0 ? n->ro : g->ri, ex = fm_minf(rr * n->wa * 0.6f, 4.0f), solid = rr * (1.0f - n->wa) - hs - ex;
        if (k >= 0 && gal > 0.004f) solid = fm_minf(solid, gin[k]);
        float dx = n->cx - g->cx, dy = n->cy - g->cy;
        hole[q] = solid - fm_sqrtf(dx * dx + dy * dy) - 1.0f;
    }
    for (int y = top; y < top + h && y < vh; y++) {
        for (int q = 0; q < NTRK; q++) {
            int i = ORD[q];
            if (q == 0 && gal > 0.004f) ghost_row(&gh[i], gh[i].ro + grow, gin[i], y, gsoft, gh[i].col, gal);   /* (onto the black) */
            aa_disc_row(&vrings[i], vrings[i].ro, 1, y, s_age, vrings[i].col, hole[q]);
            if (q + 1 < NTRK && gal > 0.004f) { int k = ORD[q + 1]; ghost_row(&gh[k], gh[k].ro + grow, gin[k], y, gsoft, gh[k].col, gal); }
        }
        aa_disc_row(&vrings[ORD[NTRK - 1]], vrings[ORD[NTRK - 1]].ri, 0, y, s_age, C_BLACK, hole[NTRK]);   /* the centre */
    }
    /* REC printing: a ring being printed winds on round from 12 o'clock as its record head writes it (as the opening
     * does): the tape not yet written a dark shade of its colour (drawn with the ring itself, aa_disc_row's WEDGE, so it
     * wavers and softens with it), the record head a bright line */
    for (int i = 0; i < NTRK; i++) {
        float pr = eng.ui_rec[i];
        if (pr < 0.0f || pr >= 1.0f || eng.pnodip) continue;   /* (v0.20, the owner's "a new white playhead": an overdub's record
                                                  * head isn't drawn: it writes at the tape's own pace from the loop's start while
                                                  * the play head goes round at the tape's speed, two lines that didn't agree) */
        const VRing *g = &vrings[i];
        float aa = pr - 0.25f, c = sine_c(aa + 0.25f), sn = sine_c(aa);
        float ro = vring_edge(g, g->ro, aa, 1), ri = vring_edge(g, g->ri, aa, 0);
        aa_line(g->cx + ri * c, g->cy + ri * sn, g->cx + ro * c, g->cy + ro * sn, 2.0f, C_WHITE, top, top + (h < vh - top ? h : vh - top));
    }
    /* the cuts: each ring's loop point, a thin black line across its own ribbon only */
    for (int i = 0; i < NTRK; i++) {
        const VRing *g = &vrings[i];
        float a = g->cut - 0.25f, c = sine_c(a + 0.25f), s = sine_c(a);
        float ro = vring_edge(g, g->ro, a, 1), ri = vring_edge(g, g->ri, a, 0);
        /* (a little past both edges, so it cuts the soft edge too; it glides between pixels) */
        aa_line(g->cx + (ri - 0.6f) * c, g->cy + (ri - 0.6f) * s, g->cx + (ro + 0.6f) * c, g->cy + (ro + 0.6f) * s, 2.2f, C_BLACK, top, top + (h < vh - top ? h : vh - top));
    }
}

static int panel_on_(void) { return ui.page != PG_HOME || plat_ms() < ui.panel_until; }
static void frame_box(int x, int y, int w, int h, uint16_t c)
{
    cv_rect(x, y, w, h, C_BLACK);
    cv_rect(x, y, w, 2, c); cv_rect(x, y + h - 2, w, 2, c); cv_rect(x, y, 2, h, c); cv_rect(x + w - 2, y, 2, h, c);
}
static void draw_popup(void)
{
    /* (v0.17, the owner's "the text overlaps": a line too wide for the box takes a smaller font, never runs past it) */
    const felucca_font_t *ft = text_w(&FONT_S, ui.pop_t) <= 212 ? &FONT_S : &FONT_XS;
    const felucca_font_t *fs = text_w(&FONT_M, ui.pop_s) <= 212 ? &FONT_M : text_w(&FONT_B, ui.pop_s) <= 212 ? &FONT_B : &FONT_XS;
    const felucca_font_t *f3 = text_w(&FONT_S, ui.pop_3) <= 212 ? &FONT_S : &FONT_XS;
    int wt = text_w(ft, ui.pop_t), ws = text_w(fs, ui.pop_s), w3 = ui.pop_3[0] ? text_w(f3, ui.pop_3) : 0;
    int w = wt > ws ? wt : ws; if (w3 > w) w = w3;
    w = clamp(w + 24, 120, 236);
    int h = ui.pop_3[0] ? 78 : 58, y0 = ((panel_on_() ? PANEL_TOP : VIEW_H) - h) / 2 + 4;
    frame_box(120 - w / 2, y0, w, h, ui.pop_c);
    cv_text(120 - wt / 2, y0 + 7, ft, ui.pop_t, ui.pop_c);
    cv_text(120 - ws / 2, y0 + (fs == &FONT_M ? 25 : 29), fs, ui.pop_s, C_TXT);
    if (ui.pop_3[0]) cv_text(120 - w3 / 2, y0 + 54 + (f3 == &FONT_XS ? 2 : 0), f3, ui.pop_3, C_SUB);
#ifdef PLAT_HOST
    if (wt > 212 || ws > 212 || w3 > 212) aud_note("popup too wide", ui.pop_t, ui.pop_s, ui.pop_3);
#endif
}
static void draw_list(void)
{
    int n = set.nsaved, cur = set.slot == 255 ? 0 : set.slot, rows = 4;
    int first = clamp(cur - rows / 2, 0, n > rows ? n - rows : 0);
    frame_box(6, 4, 228, 94, C_TXT);
    cv_text(14, 6, &FONT_S, "PATCHES", C_TXT);
    for (int i = 0; i < rows && first + i < n; i++) {
        char t[40], nm[32]; int y = 26 + i * 18;
        int_text(first + i + 1, t); text_cat(t, "  "); patch_name(set.saved[first + i].seed, nm); text_cat(t, nm);
        if (first + i == cur) { cv_rect(10, y - 1, 220, 18, C_TXT); cv_text(16, y, &FONT_S, t, C_BLACK); }
        else cv_text(16, y, &FONT_S, t, C_SUB);
    }
}
static void draw_panel_rows(int y0);

/* (v0.16.3's test numbers; from v0.17 hidden: HOME held 3 s shows them, to see where the sound went if it ever goes
 * silent again. Their counters in tape_track and app_render still run, as v0.16.3's did, which played) */
static void dg_num(char *s, float v, int scale)
{
    char t[16];
    if (v != v) { text_cat(s, "NAN"); return; }
    if (v > 1e9f || v < -1e9f) { text_cat(s, v > 0 ? "INF" : "-INF"); return; }
    int_text((int32_t)(v * (float)scale), t); text_cat(s, t);
}
static void dg_int(char *s, uint32_t v) { char t[16]; int_text((int32_t)(v > 99999u ? 99999u : v), t); text_cat(s, t); }
static void diag_draw(void)
{
    char s[64]; int y = 30;
    cv_rect(0, y - 2, 240, 7 * 10 + 4, C_BLACK);
    s[0] = 0; text_cat(s, "SR "); dg_num(s, eng.T.sr, 1); text_cat(s, " AA "); dg_int(s, (uint32_t)eng.T.aa_n);
    text_cat(s, " NB "); dg_int(s, (uint32_t)eng.T.nband); text_cat(s, " C2 "); dg_int(s, (uint32_t)two_cores);
    text_cat(s, "/"); dg_int(s, c2_late); text_cat(s, "/"); dg_int(s, (uint32_t)plat_cpu2_gave_up());
    text_cat(s, " P"); dg_int(s, (uint32_t)eng.pstate);
    cv_text(2, y, &FONT_XS, s, C_TXT); y += 10;
    for (int i = 0; i < NTRK; i++) {
        const Track *t = &eng.T.t[i];
        s[0] = 0; dg_int(s, (uint32_t)i); text_cat(s, " G"); dg_num(s, t->gain, 100); text_cat(s, " GN"); dg_num(s, t->gain_now, 100);
        text_cat(s, " R"); dg_num(s, t->rms, 10000); text_cat(s, " PK"); dg_num(s, t->dg_pk, 1);
        text_cat(s, " X"); dg_num(s, t->dg_x, 1); text_cat(s, " D"); dg_num(s, t->dg_d, 10);
        text_cat(s, " N"); dg_int(s, t->dg_n[0]); text_cat(s, ","); dg_int(s, t->dg_n[1]); text_cat(s, ","); dg_int(s, t->dg_n[2]); text_cat(s, " H"); dg_int(s, t->dg_heal);
        text_cat(s, t->locked ? " L" : " U");
        cv_text(2, y, &FONT_XS, s, C_TXT); y += 10;
    }
    s[0] = 0; text_cat(s, "MIX "); dg_num(s, dg_mixpk, 1000); text_cat(s, " NAN "); dg_int(s, dg_mixnan);
    text_cat(s, " BLK "); dg_int(s, dg_blocks); text_cat(s, " INC "); dg_num(s, eng.T.inc0, 1000);
    text_cat(s, " SPS "); dg_num(s, eng.T.sps, 1);
    cv_text(2, y, &FONT_XS, s, C_TXT); y += 10;
    s[0] = 0; text_cat(s, "BAL "); for (int i = 0; i < NTRK; i++) { dg_num(s, eng.T.t[i].bal_db, 10); text_cat(s, " "); }
    text_cat(s, "OUT "); dg_num(s, eng.T.out_lvl, 1000);
    cv_text(2, y, &FONT_XS, s, C_TXT);
}

/* a track's meter as shown (v0.17, the owner's "nothing on the meters": its level was drawn straight, a tenth of the bar
 * at an ordinary level): in decibels, -42 dB at the bottom, full scale at the top */
static float meter_shown(int s)
{
    float m = eng.meter[s];
    if (!(m > 0.008f)) return 0.0f;              /* (under -42 dB; NaN too) */
    return fm_minf((6.0206f * fm_log2f(m) + 42.0f) * (1.0f / 42.0f), 1.0f);
}
static void draw_view(void)
{
    uint32_t now = plat_ms();
    static uint32_t home_at; int diag_on = 0;   /* (HOME held 3 s: the test numbers) */
    if (ui.btn >> B_HOME & 1u) { if (!home_at) home_at = now | 1u; diag_on = now - home_at >= 3000u; } else home_at = 0;
    int panel = panel_on_();
    int vh = panel ? PANEL_TOP : VIEW_H;
    vrings_step(vh);
    for (int top = 0; top < VIEW_H; top += 60) {
        int h = VIEW_H - top < 60 ? VIEW_H - top : 60;
        cv_begin(240, (uint32_t)h, C_BLACK);
        cv_oy = -top; cv_y0 = 0; cv_y1 = h;
        if (top < vh) draw_rings(top, h, vh);
        if (full_now() && top == 0) {            /* HOME: the name and the tempo over the vrings */
            char name[40], t[24]; patch_label(name);
            cv_text(4, 2, &FONT_B, name, C_TXT);
            int_text(shown_bpm(), t); text_cat(t, eng.ext_bpm > 20.0f ? " BPM IN" : " BPM");
            if (eng.pstate) text_cat(t, eng.pnodip ? "  OVERDUB" : "  PRINTING");
            cv_text(4, 17, &FONT_XS, t, eng.pstate ? C_RED : C_SUB);
        }
        if (diag_on) diag_draw();
        if (!set.playing) { int w = text_w(&FONT_M, "STOPPED"); int yy = vh / 2 - 12; cv_rect(120 - w / 2 - 6, yy - 3, w + 12, 28, C_BLACK); cv_text(120 - w / 2, yy, &FONT_M, "STOPPED", C_SUB); }
        if (panel && top + h > PANEL_TOP) { cv_rect(0, PANEL_TOP, 240, PANEL_H, C_BLACK); draw_panel_rows(PANEL_TOP); }
        if (now < ui.list_until) draw_list();
        else if (now < ui.pop_until) draw_popup();
        cv_blit(0, (uint32_t)(VIEW_Y + top));
    }
}

static void draw_header(void)
{
    char name[40];
    patch_label(name);
    cv_begin(240, HEAD_H, C_BLACK);
    cv_text(4, 2, &FONT_B, name, C_TXT);
    {
        char t[24]; int_text(shown_bpm(), t); text_cat(t, eng.ext_bpm > 20.0f ? " BPM IN" : " BPM");
        cv_text(4, 17, &FONT_XS, t, C_SUB);
        int x = 4 + text_w(&FONT_XS, t) + 10;
        for (int k = 0; k < NTRK; k++) { int s = ORD[k]; cv_rect(x, 19, 6, 6, dimc(TRK_C[s], 0.3f + 0.7f * meter_shown(s))); x += 10; }
    }
    if (eng.pstate) { const char *pw = eng.pnodip ? "OVERDUB" : "PRINTING"; cv_text(236 - text_w(&FONT_XS, pw), 17, &FONT_XS, pw, C_RED); }
    cv_rect(0, HEAD_H - 1, 240, 1, C_RULE);
    cv_blit(0, 0);
}

static void draw_home_panel(int y0, int speeds)  /* HOME: the four levels (HOME held: their speeds) */
{
    cv_rect(0, y0, 240, 1, C_RULE);
    for (int k = 0; k < NTRK; k++) {
        int s = ORD[k], cx = 30 + 60 * k, top = y0 + 26, h = 54, hot = ui.knob_at && plat_ms() - ui.knob_at < 2000u && ui.last_knob == k;
        if (hot) cv_rect(60 * k + 1, y0 + 1, 58, PANEL_H - 1, RGB(20, 20, 26));
        const char *nm = set.cur.ext[EXT_MUTE] >> s & 1u ? "MUTE" : trk_name(s);
        cv_text(cx - text_w(&FONT_XS, nm) / 2, y0 + 8, &FONT_XS, nm, set.cur.ext[EXT_MUTE] >> s & 1u ? C_SUB : TRK_C[s]);
        cv_rect(cx - 9, top, 18, h, C_WELL);
        char v[8];
        {   int m = (int)(meter_shown(s) * (float)h);   /* (its level, behind: v0.17, the speeds' page too) */
            cv_rect(cx - 7, top + h - m, 14, m, dimc(TRK_C[s], speeds ? 0.4f : 0.65f)); }
        if (speeds) {
            int sp = set.cur.spd[s], my = top + 2 + sp * (h - 4) / (NUM_SPEEDS - 1);   /* (x2 at the top, -x2 at the bottom) */
            cv_rect(cx - 13, my - 1, 26, 3, C_WHITE);
            v[0] = 0; text_cat(v, SPEED_NAME[sp]);
        } else {
            int lv = set.cur.level[s], my = top + h - lv * h / 100;
            cv_rect(cx - 13, my - 1, 26, 3, C_WHITE);
            int_text(lv, v);
        }
        cv_text(cx - text_w(&FONT_B, v) / 2, top + h + 5, &FONT_B, v, hot ? C_WHITE : C_TXT);
    }
    if (speeds) cv_text(6, y0 + PANEL_H - 12, &FONT_T, "SPEEDS", C_SUB);
}

static void draw_panel_rows(int y0)
{
    int pg = ui.page, lay = page_has_trk(pg);
    uint16_t pc = lay ? TRK_C[ui.sel] : C_TXT;
    if (pg == PG_HOME) { draw_home_panel(y0, ui.panel_kind == 1); return; }
    cv_rect(0, y0, 240, lay ? 2 : 1, lay ? pc : C_RULE);
    int tx = cv_text(6, y0 + 4, &FONT_B, PAGE_NAME[pg], lay ? pc : C_TXT);
    {
        int n = 0, at = 0;
        for (int q = 1; q < NPAGES; q++) if (PAGE_BTN[q] == PAGE_BTN[pg]) { if (page_rank(q) < page_rank(pg)) at++; n++; }
        for (int d = 0; n > 1 && d < n && !lay; d++) cv_rect(tx + 8 + d * 8, y0 + 10, 5, 5, d == at ? C_TXT : C_RULE);   /* (not on
                                                    the track pages: their dots read as the tracks; the blobs say it) */
    }
    if (lay) {                                   /* the chosen track's name, and the four tracks as blobs in their
                                                    colours beside it (the owner's: the page's three dots read as the
                                                    tracks; the chosen one lit) */
        const char *n = trk_name(ui.sel); int nx = 234 - text_w(&FONT_B, n);
        cv_text(nx, y0 + 4, &FONT_B, n, pc);
        for (int k = 0; k < NTRK; k++) {
            int t = ORD[k], on = t == ui.sel, bx = nx - 10 - (NTRK - k) * 9;
            cv_rect(bx, y0 + (on ? 8 : 9), on ? 7 : 5, on ? 7 : 5, dimc(TRK_C[t], on ? 1.0f : 0.5f));
        }
    }
    int focus = ui.knob_at && plat_ms() - ui.knob_at < 2500u;
    if (focus) {
        char v[24]; knob_text(pg, ui.last_knob, v);
        int x = cv_text(6, y0 + 24, &FONT_S, knob_of(pg, ui.last_knob)->name, C_SUB);
        cv_text(x + 10, y0 + 20, &FONT_M, v, pc);
    } else {
        static const char *const HINT[NPAGES] = { "", "SELECT CHOOSES THE TRACK", "SELECT CHOOSES THE TRACK", "EACH LOOP AT DRIFT 100, STEPS",
            "THE TAPE: SPEED, WOBBLE, WEAR, DRIFT", "THE HARMONY, THE LOOP, THE TEMPO", "SYNC WITH ITS SIBLINGS", "MIX OR CLEAN; THE RECORDING'S LEVEL", "",
            "MOVEMENT'S PARTS; WHAT DRIFT MOVES", "AGE'S PARTS", "HOW ITS NOTES SLIDE", "THE REVERB: TYPE, SIZE, ITS CUTS", "EACH TRACK INTO THE REVERB", "EACH TRACK INTO THE ECHO", "SPEED: STEPS; PRINT: LONGER, DARKER", "EVERY TRACK'S PLACE, LEFT TO RIGHT", "THE ECHO: TYPE, TIME, REPEATS, CUT" };
        const char *h = pg == PG_BT ? bt_hint() : HINT[pg];
        cv_text(6, y0 + 26, &FONT_XS, h, dimc(C_SUB, 0.8f));
    }
    for (int k = 0; k < 4; k++) {
        int cx = 60 * k + 30, y = y0 + 50, hot = focus && k == ui.last_knob;
        const char *nm = knob_of(pg, k)->name;
        uint16_t nc = PAGES[pg][k].where == 3 ? TRK_C[ORD[k]] : hot ? pc : C_SUB;
        {   char w1[16]; int sp = -1;
            for (int j = 0; nm[j] && j < 15; j++) if (nm[j] == ' ') { sp = j; break; }
            if (sp > 0 && text_w(&FONT_XS, nm) > 56) {
                for (int j = 0; j < sp; j++) w1[j] = nm[j];
                w1[sp] = 0;
                cv_text(cx - text_w(&FONT_XS, w1) / 2, y - 10, &FONT_XS, w1, nc);
                cv_text(cx - text_w(&FONT_XS, nm + sp + 1) / 2, y, &FONT_XS, nm + sp + 1, nc);
            } else { int tx2 = cx - text_w(&FONT_XS, nm) / 2; cv_text(tx2 < 4 ? 4 : tx2, y, &FONT_XS, nm, nc); }
        }
        char v[24]; knob_text(pg, k, v);
        int room = k < 3 && knob_of(pg, k + 1)->kind == K_NONE ? 110 : 53;   /* (v0.17: a gap kept between the columns' values) */
        const felucca_font_t *f = text_w(&FONT_M, v) <= room ? &FONT_M : text_w(&FONT_B, v) <= room ? &FONT_B : &FONT_XS;
        if (f == &FONT_XS && text_w(f, v) > room + 4) {   /* (v0.17, the owner's "the text overlaps": a value too wide for
             * its column goes on two lines, MINOR / PENT, PING- / PONG, MIXO- / LYDIAN, rather than running into the next
             * column or being cut short) */
            static const char *const HYPH[][2] = { { "MIXOLYDIAN", "MIXO-LYDIAN" }, { "SYNCOPATED", "SYNCO-PATED" } };
            char w2[28]; int n = 0;
            for (; v[n] && n < 27; n++) w2[n] = v[n];
            w2[n] = 0;
            for (unsigned h = 0; h < sizeof HYPH / sizeof *HYPH; h++) if (str_same(v, HYPH[h][0])) { n = 0; for (; HYPH[h][1][n]; n++) w2[n] = HYPH[h][1][n]; w2[n] = 0; }
            int cut = -1, keep = 0;
            for (int j = 0; w2[j]; j++) { if (w2[j] == ' ') { cut = j; keep = 0; break; } if ((w2[j] == '-' || w2[j] == '+') && cut < 0) { cut = j; keep = 1; } }
            if (cut > 0) {
                char a2[28], b2[28]; int j = 0;
                for (; j < cut + keep; j++) a2[j] = w2[j];
                a2[j] = 0;
                for (j = 0; w2[cut + 1 + j]; j++) b2[j] = w2[cut + 1 + j];
                b2[j] = 0;
                const felucca_font_t *f2 = text_w(&FONT_B, a2) <= room && text_w(&FONT_B, b2) <= room ? &FONT_B : &FONT_XS;
                if (text_w(f2, a2) <= room + 4 && text_w(f2, b2) <= room + 4) {
                    int y2 = f2 == &FONT_B ? y + 12 : y + 15, dy = f2 == &FONT_B ? 14 : 12;
                    cv_text(cx - text_w(f2, a2) / 2, y2, f2, a2, hot ? C_WHITE : C_TXT);
                    cv_text(cx - text_w(f2, b2) / 2, y2 + dy, f2, b2, hot ? C_WHITE : C_TXT);
                    goto bar;
                }
            }
#ifdef PLAT_HOST
            if (aud_on) aud_note("value cut short", v, 0, 0);
#endif
            v[9] = 0;
        }
        int vcx = room > 56 && text_w(f, v) > 56 ? cx + 30 : cx;   /* (a wide value beside an empty knob: centred over the two, not
                                                    run into its left neighbour's: the owner's "the text overlaps") */
        int vx = vcx - text_w(f, v) / 2; if (vx < 4) vx = 4; if (vx + text_w(f, v) > 236) vx = 236 - text_w(f, v);
        if (knob_of(pg, k)->kind == K_BTDEV) vx = cx - 26;
        cv_text(vx, y + (f == &FONT_M ? 14 : 18), f, v, hot ? C_WHITE : C_TXT);
    bar:
        if (knob_of(pg, k)->kind == K_NONE) continue;
        int bw = 48, fill = (int)(knob_frac(pg, k) * (float)bw + 0.5f);
        cv_rect(cx - bw / 2, y + 44, bw, 4, C_WELL);
        cv_rect(cx - bw / 2, y + 44, fill, 4, dimc(PAGES[pg][k].where == 3 ? TRK_C[ORD[k]] : pc, hot ? 1.0f : 0.7f));
    }
}

static void speak(void)
{
    if (ann_on() && ann_where()) {
        char t[160] = "", n[40];
        patch_label(n); text_cat(t, n); text_cat(t, ". ");
        text_cat(t, PAGE_NAME[ui.page]); text_cat(t, " page");
        if (page_has_trk(ui.page)) { text_cat(t, ", "); text_cat(t, trk_name(ui.sel)); }
        for (int k = 0; k < 4; k++) {
            char v[24];
            if (ui.page == PG_HOME) { int_text(set.cur.level[k], v); text_cat(t, ". "); text_cat(t, trk_name(k)); }
            else { knob_text(ui.page, k, v); text_cat(t, ". "); text_cat(t, knob_of(ui.page, k)->name); }
            text_cat(t, " "); text_cat(t, v);
        }
        ann_say(t, 0, ANN_NOW);
    }
    ann_tick(plat_ms());
}

/* ------------------------------------------------------------------ the opening: the vrings winding on, the name */
#define SPLASH_MS 2400u
void app_splash(void) { lcd_fill(0, 0, 240, 240, C_BLACK); }
static void splash_frame(uint32_t ms)
{
    float k = clampf((float)ms / 1600.0f, 0.0f, 1.0f), fade = 1.0f - clampf(((float)ms - 1900.0f) / 500.0f, 0.0f, 1.0f);
    for (int top = 0; top < 240; top += 60) {
        cv_begin(240, 60, C_BLACK);
        cv_oy = -top; cv_y0 = 0; cv_y1 = 60;
        for (int i = 0; i < NTRK; i++) {         /* each ring drawn round as the tape winds on, one after another */
            float r = 100.0f - 19.0f * (float)i, a = clampf(k * 1.6f - 0.2f * (float)i, 0.0f, 1.0f);
            int n = (int)(a * 96.0f); uint16_t c = dimc(TRK_C[ORD[i]], fade);
            for (int q = 0; q < n; q++) {
                float a0 = (float)q / 96.0f - 0.25f, a1 = (float)(q + 1) / 96.0f - 0.25f;
                for (int w = 0; w < 14; w += 2) {
                    float rr = r - (float)w;
                    cv_line(120 + (int)(rr * sine_c(a0 + 0.25f)), 120 + (int)(rr * sine_c(a0)), 120 + (int)(rr * sine_c(a1 + 0.25f)), 120 + (int)(rr * sine_c(a1)), c);
                }
            }
        }
        if (k >= 1.0f) { const char *a = "WAVERS"; int w = text_w(&FONT_L, a); cv_rect(120 - w / 2 - 8, 104, w + 16, 34, C_BLACK); cv_text(120 - w / 2, 106, &FONT_L, a, dimc(C_TXT, fade)); }
        cv_blit(0, (uint32_t)top);
    }
}
static void splash_end(void) { ui.splash_on = 0; lcd_fill(0, 0, 240, 240, C_BLACK); ui.last_view = plat_ms(); }

void app_ui_init(void)
{
    touch_on(1);
    ui.sel = TR_MELODY;
    settings_apply();
    ui.page = PG_HOME;
    lcd_fill(0, 0, 240, 240, C_BLACK);
    app_splash();
    ui.splash_on = 1; ui.splash_t0 = plat_ms(); ui.touched = 0;
}

void app_frame(void)
{
    if (!vol_ready) {
        static uint32_t last_m = 0xFFFFFFFFu; static int calm, passes;
        uint32_t m = plat_master();
        if (last_m != 0xFFFFFFFFu && (m > last_m ? m - last_m : last_m - m) <= 4u) calm++; else calm = 0;
        last_m = m; passes++;
        if ((passes >= 20 && calm >= 12) || plat_ms() > 5000u) vol_ready = 1;
    }
    uint32_t now = plat_ms();
    {   uint32_t xr = plat_xruns();
        if (xr != xr_seen) { if (!audio_in || (save_end && now - save_end < 500u)) xr_saves += xr - xr_seen; xr_seen = xr; }
    }
    input();
    {   static uint32_t cc_seen;                 /* (v0.11: a macro moved by a CC was never saved, nor starred) */
        if (cc_moved != cc_seen) { cc_seen = cc_moved; changed(); }
    }
    {   int ev;
        btdev_page(ui.page == PG_BT && BT_MODE == BT_HOST);
        while ((ev = btdev_event()) != BTDEV_NONE)
            if (ev != BTDEV_COMPUTER && ev != BTDEV_COMPUTER_GONE) app_say("BT MIDI", btdev_word(ev));
    }
    speak();
    /* a sound, the key, the loop or the tempo changed: printed again once the knob has been still (and no print running) */
    if (ui.reprint_at && (int32_t)(now - ui.reprint_at) >= 0 && !eng.pstate && !eng.preq) print_now(ui.reprint_mask, ui.relayout);
    /* a followed clock's tempo moved and stayed (TEMPO MOVES: REPRINT): the tape printed again at it */
    if (set.follow == FOLLOW_REPRINT && CLK_IN && eng.ext_bpm > 20.0f && fm_fabsf(eng.ext_bpm / eng.print_bpm - 1.0f) > 0.015f) {
        if (!ui.follow_since) ui.follow_since = now | 1u;
        else if (now - ui.follow_since > 2000u && !eng.pstate) { print_now(0xFu, 1); ui.follow_since = 0; }
    } else ui.follow_since = 0;
    if (ui.splash_on) {
        static uint32_t last;
        if (ui.touched || now - ui.splash_t0 >= SPLASH_MS) splash_end();
        else { if (now - last >= 30u) { last = now; splash_frame(now - ui.splash_t0); } return; }
    }
    if (now - ui.last_view >= 30u) {   /* (v0.10: ~33 frames a second, was 25: the heads glide) */
        float dt = (float)(now - ui.last_view) / 1000.0f;
        if (dt > 0.2f) dt = 0.2f;
        ui.last_view = now; ui.t += dt;
        colours_step(dt);
        draw_view();
    }
    if (save_pending && (gain_now < 0.004f || now - save_t > 250u)) { store_now(save_pending - 1); save_pending = 0; save_hold = 0; }
    /* the settings kept (8 s after a change), only while stopped and the tape wound down: erasing the flash stops the
     * audio for tens of ms. It waits for the keys to have been still 8 s */
    static uint32_t key_seen, key_at;
    if (key_events != key_seen) { key_seen = key_events; key_at = now; }
    if (autosave_at && (int32_t)(now - autosave_at) >= 0 && !set.playing && now - stopped_at >= 3000u && !save_pending
        && now - key_at >= 8000u && eng.T.out_lvl < 0.002f) {
        autosave_at = 0;
        save_hold = 1;
        store_ok = store_save();
        save_hold = 0;
    }
    if (now - ui.last_head >= 100u && !full_now()) { ui.last_head = now; draw_header(); }
}

#ifdef PLAT_HOST
static Patch mark_p;                             /* (the tests': a patch noted, to see which parts a roll kept) */
#ifdef PLAT_HOST
#define AUDIT_PART2
#include "audit_host.h"
#endif

int app_expect(const char *what, int *got)
{
    if (!strcmp(what, "markall")) { mark_p = set.cur; *got = 0; return 1; }
    if (!strcmp(what, "sameseed")) { *got = set.cur.seed == mark_p.seed; return 1; }
    if (!strcmp(what, "samephrases")) { *got = set.cur.ph_seed == mark_p.ph_seed && !memcmp(set.cur.ext + 60, mark_p.ext + 60, 4); return 1; }
    if (!strcmp(what, "samesounds")) { *got = !memcmp(set.cur.eng, mark_p.eng, sizeof mark_p.eng) && !memcmp(set.cur.tone, mark_p.tone, sizeof mark_p.tone) && set.cur.snd_seed == mark_p.snd_seed; return 1; }
    if (!strcmp(what, "keyev")) { *got = (int)key_events; return 1; }
    if (!strcmp(what, "kvon")) { int k = 0; for (int i = 0; i < KEY_POLY; i++) k += eng.kv[i].on; *got = k; return 1; }
    if (!strncmp(what, "keyson", 6)) { int t = atoi(what + 6) & 3, k = 0; for (int i = 0; i < KEY_POLY; i++) k += eng.kv[i].on && eng.kv[i].hold > 0.0f && eng.kv_trk[i] == t; *got = k; return 1; }
    if (!strncmp(what, "keynote", 7)) { int t = atoi(what + 7) & 3, k = -1; for (int i = 0; i < KEY_POLY; i++) if (eng.kv[i].on && eng.kv[i].hold > 0.0f && eng.kv_trk[i] == t) k = eng.kv[i].note; *got = k; return 1; }
    if (!strcmp(what, "fx")) { *got = (int)eng.fx; return 1; }
    if (!strcmp(what, "mutes")) { *got = set.cur.ext[EXT_MUTE]; return 1; }
    if (!strncmp(what, "ext", 3)) { *got = set.cur.ext[atoi(what + 3) & 63]; return 1; }
    if (!strncmp(what, "flags", 5)) { int i = atoi(what + 5) & 3; *got = eng.resync[i] * 100 + eng.pret[i] * 10 + (eng.poff[i] != 0); return 1; }
    if (!strncmp(what, "bspd", 4)) { *got = (int)(eng.base_spd[atoi(what + 4) & 3] * 1000.0f); return 1; }
    if (!strncmp(what, "tcorr", 5)) { *got = (int)(eng.T.t[atoi(what + 5) & 3].corr * 100000.0f); return 1; }
    if (!strncmp(what, "pel", 3)) { *got = (int)eng.pel[atoi(what + 3) & 3]; return 1; }
    if (!strncmp(what, "pan", 3) && what[3] >= '0' && what[3] <= '3') { *got = set.cur.pan[what[3] - '0']; return 1; }
    if (!strcmp(what, "moodspd")) { *got = (int)(eng.mood_spd * 1000.0f + (eng.mood_spd < 0 ? -0.5f : 0.5f)); return 1; }
    if (!strcmp(what, "frozen")) { *got = eng.frozen * 10 + eng.frz_rel; return 1; }
    if (!strncmp(what, "tfrz", 4)) { *got = eng.T.t[atoi(what + 4) & 3].frz; return 1; }
    if (!strncmp(what, "pspd", 4)) { *got = engine_speed_now(&eng, atoi(what + 4) & 3); return 1; }
    if (!strncmp(what, "glide", 5)) { *got = set.cur.ext[EXT_GLIDE + (atoi(what + 5) & 3)]; return 1; }
    if (!strncmp(what, "fxamt", 5)) { *got = (int)(eng.fx_amt[atoi(what + 5) & 3] * 100.0f + 0.5f); return 1; }
    if (!strncmp(what, "tmute", 5)) { *got = (int)(eng.T.mute_now[atoi(what + 5) & 3] * 100.0f + 0.5f); return 1; }
    if (!strncmp(what, "char", 4)) { *got = patch_char(&set.cur, atoi(what + 4), -1); return 1; }
    if (!strcmp(what, "tage")) { *got = (int)(eng.T.age * 100.0f + 0.5f); return 1; }
    if (!strcmp(what, "tmovement")) { *got = (int)(eng.T.movement * 100.0f + 0.5f); return 1; }
    if (!strncmp(what, "tlevel", 6)) { *got = (int)(eng.T.level[atoi(what + 6) & 3] * 100.0f + 0.5f); return 1; }
    if (!strncmp(what, "pkrv", 4)) { *got = (int)(eng.pk_env[0][atoi(what + 4) & 3] * 100.0f + 0.5f); return 1; }
    if (!strncmp(what, "pkec", 4)) { *got = (int)(eng.pk_env[1][atoi(what + 4) & 3] * 100.0f + 0.5f); return 1; }
    if (!strcmp(what, "lfrac")) { *got = eng.lfrac; return 1; }
    if (!strncmp(what, "uiph", 4)) { *got = (int)(eng.ui_ph[atoi(what + 4) & 3] * 1000.0f); return 1; }
    if (!strcmp(what, "lfreq")) { *got = eng.lf_req; return 1; }
    if (!strncmp(what, "lensteps", 8)) { *got = eng.T.len_steps[atoi(what + 8) & 3]; return 1; }
    if (!strcmp(what, "L0")) { *got = eng.T.L0; return 1; }
    if (!strncmp(what, "hip", 3)) { *got = (int)eng.T.t[atoi(what + 3) & 3].h.ip; return 1; }
    if (!strcmp(what, "pstate")) { *got = eng.pstate; return 1; }
    if (!strncmp(what, "headspd", 7)) { *got = (int)(eng.T.t[atoi(what + 7) & 3].h.spd * 100.0f); return 1; }
    if (!strncmp(what, "syncerr", 7)) {          /* (how far a head is from where the clock says, ms) */
        int i = atoi(what + 7) & 3; const Track *t = &eng.T.t[i];
        float per = (float)t->len0 / (float)eng.T.L0, len = (float)t->h.len, want = eng.tp[i] * per, have = (float)t->h.ip + t->h.fp, d = want - have;
        if (d > len * 0.5f) d -= len; else if (d < -len * 0.5f) d += len;
        *got = (int)(fm_fabsf(d) / (float)TAPE_SR * 1000.0f); return 1;
    }
    if (!strcmp(what, "samepal")) { *got = set.cur.ext[EXT_PAL] == mark_p.ext[EXT_PAL]; return 1; }
    if (!strncmp(what, "style", 5)) { *got = set.cur.ext[EXT_STYLE + (atoi(what + 5) & 3)]; return 1; }
    if (!strcmp(what, "samelengths")) { *got = !memcmp(set.cur.lfull, mark_p.lfull, sizeof mark_p.lfull); return 1; }
    if (!strcmp(what, "drifted")) { int k = 0; for (int i = 0; i < NTRK; i++) k += eng.T.len_steps[i] != eng.T.L0; *got = k; return 1; }
    if (!strcmp(what, "clockbpm")) { *got = (int)(eng.bpm + 0.5f); return 1; }
    if (!strcmp(what, "beatlag")) {
        float err = ((float)clk_n / 24.0f) - eng.step * 0.25f; err -= 4.0f * fm_floorf(err * 0.25f + 0.5f);
        *got = (int)(err * 100.0f + (err < 0 ? -0.5f : 0.5f)); return 1;
    }
#ifdef PLAT_HOST
    if (!strcmp(what, "audit")) { *got = audit_all(); return 1; }
#endif
    if (!strcmp(what, "page")) *got = ui.page;
    else if (!strcmp(what, "clean")) *got = eng.clean * 10 + (set.usb_full & 1);   /* (v0.17: OUTPUT CLEAN, tens; CONTROL FIXED, units) */
    else if (!strcmp(what, "rv_now")) *got = (int)(eng.T.rv_now * 1000.0f);
    else if (!strcmp(what, "sel")) *got = ui.sel;
    else if (!strcmp(what, "nsaved")) *got = set.nsaved;
    else if (!strcmp(what, "saved")) *got = set.slot == 255 ? -1 : set.slot;
    else if (!strcmp(what, "playing")) *got = set.playing;
    else if (!strcmp(what, "dirty")) *got = set_dirty;
    else if (!strcmp(what, "seed")) *got = (int)(set.cur.seed & 0x7FFFFFFF);
    else if (!strcmp(what, "phseed")) *got = (int)(set.cur.ph_seed & 0x7FFFFFFF);
    else if (!strcmp(what, "sndseed")) *got = (int)(set.cur.snd_seed & 0x7FFFFFFF);
    else if (!strcmp(what, "lenseed")) *got = (int)(set.cur.len_seed & 0x7FFFFFFF);
    else if (!strcmp(what, "tempo")) *got = 40 + set.cur.tempo;
    else if (!strcmp(what, "bars")) *got = set.cur.bars;
    else if (!strcmp(what, "mood")) *got = set.cur.mood;
    else if (!strcmp(what, "drift")) *got = set.cur.drift;
    else if (!strcmp(what, "frames")) *got = (int)rings_drawn;
    else if (!strcmp(what, "move")) *got = set.cur.move;
    else if (!strcmp(what, "age")) *got = set.cur.age;
    else if (!strcmp(what, "drone")) *got = set.cur.drone;
    else if (!strcmp(what, "printed")) *got = (int)eng.printed;
    else if (!strcmp(what, "ndub")) *got = eng.ndub[0] + eng.ndub[1] + eng.ndub[2] + eng.ndub[3];   /* (v0.18) OVERDUB's notes kept */
    else if (!strcmp(what, "dubkept")) *got = dub_cnt(0);   /* (in the settings' place) */
    else if (!strcmp(what, "ncap")) *got = eng.ncap[0] + eng.ncap[1] + eng.ncap[2] + eng.ncap[3];
    else if (!strcmp(what, "overdub")) *got = set.overdub;
    else if (!strcmp(what, "ms")) *got = (int)plat_ms();
    else if (!strcmp(what, "dubnote")) *got = eng.ndub[ui.sel] ? eng.dub[ui.sel][0].note : -1;
    else if (!strcmp(what, "dubpos")) *got = eng.ndub[ui.sel] ? eng.dub[ui.sel][0].pos : -1;
    else if (!strcmp(what, "dublen")) *got = eng.ndub[ui.sel] ? eng.dub[ui.sel][0].len : -1;
    else if (what[0] == 't' && what[1] == 's' && what[2] == 'p' && what[3] == 'd' && what[4] >= '0' && what[4] <= '3' && !what[5]) *got = (int)(eng.T.spd[what[4] - '0'] * 1000.0f);   /* (the tape's speed) */
    else if (!strcmp(what, "prints")) *got = (int)eng.prints;
    else if (!strcmp(what, "pstate")) *got = eng.pstate;
    else if (!strcmp(what, "sync")) *got = set.sync;
    else if (!strcmp(what, "thru")) *got = CLK_THRU;
    else if (!strcmp(what, "bt_on")) *got = (int)BT_MODE;
    else if (!strcmp(what, "hist")) *got = hist_n;
    else if (!strcmp(what, "keyoct")) *got = ui.oct;
    else if (!strcmp(what, "setver")) *got = set.ver;
    else if (!strcmp(what, "follow")) *got = set.follow;
    else if (!strcmp(what, "level0dB")) *got = (int)(eng.T.t[0].bal_db);
    else if (!strncmp(what, "level", 5)) *got = set.cur.level[atoi(what + 5) & 3];
    else if (!strncmp(what, "spd", 3)) *got = set.cur.spd[atoi(what + 3) & 3];
    else if (!strncmp(what, "lfull", 5)) *got = set.cur.lfull[atoi(what + 5) & 3];
    else if (!strncmp(what, "eng", 3)) *got = set.cur.eng[atoi(what + 3) & 3];
    else if (!strncmp(what, "lensteps", 8)) *got = eng.T.len_steps[atoi(what + 8) & 3];
    else if (!strncmp(what, "meter", 5)) *got = (int)(eng.meter[atoi(what + 5) & 3] * 1000.0f);
    else if (!strcmp(what, "tape_ms")) *got = (int)(engine_fit_s(&eng) * 1000.0f);
    else if (!strcmp(what, "tape_sr")) *got = (int)TAPE_SR;   /* (v0.16: the rate the tape playing was printed at) */
    else if (!strcmp(what, "loop_ms")) *got = (int)((float)eng.T.t[0].len0 / TAPE_SR * 1000.0f);
    else return 0;
    return 1;
}
#endif
