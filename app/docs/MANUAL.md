# User guide

Wavers turns the M-VAVE FM-1 into a **generative tape-loop machine**, in the spirit of Brian Eno's tape loops,
William Basinski and Reels on Norns. Press **REC** and a synth plays a short phrase onto each of four tape tracks,
once, then stops: from then on what you hear is the **tape**, looping. Because they really are recordings, slowing a
track down lowers its pitch, reversing it plays the sound backwards, and the tape wears as you push AGE.

It is made to sync with its siblings, [After Images](https://TheGrizard.github.io/After-Images/),
[Expectation Reality](https://TheGrizard.github.io/Expectation-Reality/) and
[Bubble Gardens](https://TheGrizard.github.io/Bubble-Gardens/): every loop is a whole number of clock steps, so it
stays on the beat.

## Contents

1. Quick reference
2. Installing
3. The first five minutes
4. How the tape works
5. The screen
6. HOME: levels, speeds and mutes
7. EDIT: a track's sound
8. SEQ: the drift lengths
9. ENV: the pans
10. FX: the reverb and the echo
11. LFO: the character of MOVEMENT and AGE
12. GLO: the macros, the scale and the speed
13. ARP: MIDI, USB audio, Bluetooth
14. REC: printing new loops
15. The keys
16. PLAY and STOP
17. Saving your patches
18. Playing with After Images, Expectation Reality and Bubble Gardens
19. MIDI reference
20. Keeping it safe: loudness, clicks, the processor
21. When something's not right
22. Words used in this guide

---

## 1. Quick reference

| Control | What it does |
|---|---|
| K1 to K4 at home | the four tracks' levels: kick (or drone), bass, pad, melody |
| HOME held + K1 to K4 | the four tracks' speeds: x2, x1, x1/2, x1/4, then the same reversed |
| HOME held + the bottom four white keys | mute and unmute each track (they light while HOME is held) |
| HOME tapped at home | the FM-1's health: processor, cores, drops, seconds of tape, saving |
| HOME on any other page | back home |
| REC | four new loops, printed from the next bar line: a new kind of tape (AIRPORT, BOARDS, PULSE, LULLABY, DUB, HAZE, CHORALE, MACHINE) |
| REC held (about a second) | new phrases on the same four sounds |
| SEL held + REC | the chosen track alone: a new sound and a new phrase |
| HOME held + REC | the notes you played onto the chosen track (OVERDUB) cleared: it prints again with its own phrase |
| EDIT held + REC | the chosen track's EDIT pages alone: a new sound, envelope, way of playing and glide, its notes kept |
| ENV held + REC | new pans (nothing printed) |
| FX held + REC | new reverb and echo: types, size, time and sends (nothing printed) |
| LFO held + REC | new characters for MOVEMENT and AGE: the MOTION and WEAR pages (nothing printed) |
| SEQ held + REC | new DRIFT lengths (nothing printed) |
| HOME held + OCT- / OCT+ | back and forward through the patches REC replaced |
| OCT- / OCT+ | the white keys' octave |
| SAVE | keep the patch (16 places) |
| ALGORITHM knob | step through your saved patches |
| PLAY | stop (the tape winds down) and start (it spins up) |
| SEL, or the SELECT knob | choose the track (for the EDIT pages and the keys) |
| PRESET knob | the chosen track's sound, from any page |
| white keys | play the chosen track's sound in the scale, through its effects; with OVERDUB on, printed onto it |
| SEL held while you play | OVERDUB: added to the notes already there, not in place of them (with OVERDUB off too) |
| black keys 1, 2, 3 | the bass's, pad's and melody's reverb thrown in, held; back over a bar when let go |
| black keys 4, 5 | SPEED down and up a step; with HOME held, either one back to x1 |
| black keys 6, 7, 8 | the bass's, pad's and melody's echo thrown in, held; back over a bar |
| black keys 9, 10 | the loop's first HALF, first QUARTER, latching |
| black key 11 | FREEZE, latching |

The pages, one button each, pressed again for the next:

| Button | Pages |
|---|---|
| EDIT | TRACK, TRACK 2, TRACK 3 |
| SEQ | LENGTHS |
| ENV | PANS |
| FX | REVERB SENDS, REVERB, ECHO SENDS, ECHO |
| LFO | MOTION, WEAR |
| GLO | MACROS, SCALE, SPEED |
| ARP | MIDI, USB AUDIO, BLUETOOTH |

## 2. Installing

You need a computer with **Chrome or Edge** and a USB cable for the FM-1.

1. Open the [installer](../install/) and plug the FM-1 in.
2. Follow the page: it finds the FM-1, checks it, and installs.
3. When it restarts, Wavers prints its first tape and plays.

To go back to the original firmware, or to After Images, Expectation Reality or Bubble Gardens, install that the same
way. Each firmware keeps its own settings, so switching back and forth loses nothing.

You can also try it without an FM-1 in the [browser emulator](../emu/).

## 3. The first five minutes

1. **Listen.** Wavers prints the patch it was left on (the very first time, a default one), and you hear it as it is
   printed: **PRINTING** shows at the top, REC is lit, and the rings wind on round from 12 o'clock. After one pass
   the tape loops by itself.
2. **Turn K1 to K4** to balance the four tracks.
3. **Hold HOME and turn K4**: the melody at half speed is an octave lower and twice as long; further, it runs
   backwards. Or press black keys 4 and 5: the whole tape a step down and up.
4. **Press GLO and turn K4 (DRIFT)** slowly up: the loops pull apart and the rhythm comes undone. Turn it back to 0
   and at the next bar line they lock together again.
5. **Turn K2 (MOVEMENT) and K3 (AGE)** up: wow, flutter and chorus; then hiss, dropouts and a dulling top, the
   rings on the screen wobbling and blurring with them.
6. **Press REC** for four new loops from the next bar line. Hold it for new phrases on the same sounds.
7. **Play the white keys**: the chosen track's sound (SEL chooses), in the key, through the same tape effects.
8. **SAVE** a patch you like. Stop with **PLAY** before switching off, and wait a few seconds: it keeps your settings.

## 4. How the tape works

Wavers has **four mono tape tracks**, each a loop:

| Track | What REC puts on it |
|---|---|
| 1 **KICK** or **DRONE** | a low, soft kick with its first downbeat at the very start of the tape; or, about half the time, a low drone holding the key's root and fifth |
| 2 **BASS** | a simple bass line on the chords' roots |
| 3 **PAD** | a warm pad holding the chords |
| 4 **MELODY** | a few simple notes, falling down the scale in short cascades (the FALL sequencer) |

Outside to inside on the screen, K1 to K4, and in the same order on the keys: kick or drone, bass, pad, melody.

**A print.** When you press REC, a synth plays a phrase onto each track for **one pass** of the loop, in one key and
scale, and then stops. A play head follows a few milliseconds behind the record head (as on a real tape deck), so
you hear the print as it happens and it carries straight on into the loop. The notes still ringing at the loop's end
are folded onto its start, so the loop has no seam.

**Real tape.** Each track is about **8 seconds of mono tape at 16 kHz**, stored in a lo-fi 4-bit format in short
blocks, so it can be read forwards, backwards and at any speed. A track at half speed is an octave lower and twice as
long; reversed, it plays the recording backwards. Changing speed takes the reel a moment, so the pitch slides.

**On the clock.** Every loop is a whole number of steps (sixteenths), one to eight bars, as long as fits on the tape
at the tempo (at 80 BPM, two bars; with PRINT on LONG or LONGER, on GLO's SPEED page, twice or three times that). The play heads are kept to where the clock says they should be:
nudged gently, or spliced with a short crossfade when they're far off. So even with the tracks at different speeds,
or drifting apart, the loops stay on the beat.

**Level-matched.** When a print finishes, Wavers measures each track across the octaves and sets the four so the mix
sits close to **pink noise** (an even spread of energy from the bass to the top), the bass mono and in the middle,
the kick a little above so it's felt. It listens as an ear does: the octaves from 1 to 4 kHz count for more, and a
part that pierces up there is turned down, or has some of its top gently taken off.

**The recipe, not the audio.** A saved patch is the recipe for the tape (the seeds of the phrases, the sounds, the
lengths, the settings), and loading one prints it again in one pass.

## 5. The screen

![HOME: the four rings](img/home.png)

Each **ring** is a track's tape loop, in its colour. The **thin black cut** across each ring is its loop point: it
sits at 12 o'clock as the loop starts and turns once round per pass, **clockwise forwards, anticlockwise reversed**,
faster or slower with the speed. At DRIFT 0 the four cuts line up into one straight line. The rings' edges and the
cuts are drawn smooth, so the cuts glide round rather than stepping from pixel to pixel.

- **DRIFT** changes each ring's width with its loop's length, and the cuts slip apart.
- **MOVEMENT** makes the rings wander off centre and their edges waver until they overlap.
- **AGE** gives each ring a **print-through ghost**, as old tape stored wound up prints a faint copy of itself onto
  the next layer: a soft, slightly bigger copy of the ring, drifted a few pixels and lagging behind it, stronger as AGE
  rises (and with WEAR's BLEED). The rings' edges soften a little and their colours bleed into each other.
- A **muted** track's ring dims.

![DRIFT: the rings' widths and cuts apart](img/drift.png) ![AGE: print-through ghosts](img/worn.png)

Each REC deals **new colours**, four clearly different ones each time, and the screen moves to them as the new tape
starts printing. While a print runs, each ring being printed **winds on round from 12 o'clock** behind a bright line
(the record head), the tape not yet written a dark shade of its colour:

![a print winding on, in new colours](img/printing.png)

On the other pages the rings sit above the page's four knobs, under the **header**: the patch's name (a star when
you've changed it since saving), its tempo (**IN** when following a clock), **PRINTING** while a print runs, and four
lights in the tracks' colours. The bottom shows the page's four settings, a bar under each; the one you turned last
shows big. On the EDIT pages four blobs beside the track's name show which track is chosen.

Stopped, the screen says so:

![Stopped](img/stopped.png)

## 6. HOME: levels, speeds and mutes

![Levels](img/levels.png)

At home, **K1 to K4** are the four tracks' **levels**, 0 to 100. Turning one shows the four together, with a meter of
how loud each is right now (in decibels: the bottom is very quiet, the top full); the panel goes again after a moment.
The four small squares at the top left glow with the same meters all the time.

**Hold HOME** and K1 to K4 are the four **speeds**, in clock divisions so the loops stay on the beat (the meters dimmer behind them):

![Speeds](img/speeds.png)

| Speed | What you hear |
|---|---|
| **X2** | an octave up, the loop twice round in the time of one |
| **X1** | as printed |
| **X1/2** | an octave down, half as fast |
| **X1/4** | two octaves down, a quarter as fast |
| **-X1/4, -X1/2, -X1, -X2** | the same, reversed: the recording backwards |

The new speed **stays** (it's saved with the patch), and the track stays **in time with the clock**: once its reel is
up to speed, it's spliced to the right place with a short crossfade. TRACK 2's SPEED sets the same thing.

**Mutes.** Hold **HOME** and the **bottom four white keys** light up: tap one to mute or unmute a track (left to
right: kick or drone, bass, pad, melody). A playing track's key is bright, a muted one's dim. The track fades out and
back in, its ring dims and HOME shows **MUTE** over its knob. The tape keeps running underneath, so it comes back in
time, and the notes you play on the keys for that track are muted with it. Mutes are saved with the patch.

![Mutes](img/mutes.png)

**Tap HOME** at home for the FM-1's health: the processor's load, **2 CORES** (both working, as they should), any
**DROPS** (moments the sound couldn't keep up), how many seconds of **TAPE** each track has, and **NO SAVING** if the
memory can't be written:

![Info](img/info.png)

## 7. EDIT: a track's sound

Choose the track with **SEL** (kick or drone, bass, pad, melody in turn) or the **SELECT** knob. Its name shows for a
moment in its colour:

![Choosing a track](img/select.png)

A change to a sound, its envelope, how it plays or its glide **prints that track again** a moment after you let go of
the knob (at the next bar line, the other three playing on).

### TRACK (EDIT)

![TRACK](img/track.png)

| Knob | Setting | Range |
|---|---|---|
| K1 | **SOUND** (also the PRESET knob, from any page) | the sounds below |
| K2 | **TONE**: brighter or darker; for some sounds, their shape (below) | 0 to 100 |
| K3 | **WEIGHT**: thin to heavy, driven | 0 to 100 |
| K4 | **ENTROPY** (After Images'): from a clean, steady sound to an unstable, wandering one | 0 to 100 |

On track 1, SOUND goes through the kick's three drums first, **KICK 808**, **KICK THUD** and **KICK TAPE**
(Expectation Reality's soft ones), then on into the sounds below **as a drone**. ENTROPY does nothing on the three
kick drums; it does on a drone.

**The sounds.** After Images' thirty, then eight from Bubble Gardens:

| Sound | What it is |
|---|---|
| **DRIFT SAW** | two detuned saws, low-passed |
| **FM** | two operators with feedback |
| **STRING** | a plucked string |
| **DX** | four-operator FM, its tone moving as each operator fades at its own pace |
| **BLEEP** | a pulse, its width moving |
| **GLASS** | a struck glass: four partials |
| **BREATH** | noise through a tuned resonance |
| **VOICE** | a pulse through two formants, a vowel |
| **FOLD** | a sine folded back on itself |
| **SUB** | a sine with its octave, driven |
| **STRINGS** | a string machine, its three saws wandering in pitch |
| **E.PIANO** | an 80s FM electric piano |
| **TRIANGLE** | soft; WEIGHT folds it |
| **SINE** | pure; WEIGHT warms it |
| **SQUARE** | plain and warm, through its filter |
| **CZ** | 80s phase distortion: sine to saw, or a resonant sweep |
| **SYNC** | a hard-synced saw sweeping down |
| **SHAPES** | unusual waves: rectified, half, trapezoid, sine of sine |
| **VHS SYNTH** | a saw and a square, a dark filter opening slowly on each note, a slow vibrato |
| **REESE** | two saws beating, into a 24 dB low-pass, a sub under |
| **ORGAN** | drawbars and a rotary speaker's swirl |
| **BOWL** | a singing bowl, struck or rubbed |
| **MALLET** | marimba, vibes or kalimba |
| **WAVES** | a wavetable scanned through as the note sounds |
| **CHOIR** | three voices through two formants, aah to ooh |
| **JUNO** | an 80s poly's pad: two pulses swaying, a square sub |
| **LADDER** | a saw and a square into a resonant 24 dB ladder filter |
| **BRASS** | soft synth brass swelling open |
| **BOWED** | a bowed string, its vibrato coming late |
| **RUMBLE** | pitched wind: dark noise through two tuned resonances |
| **PING** | a resonance struck, ringing down: TONE how long it rings |
| **BUBBLE** | a sine that bloops into its note, down or up: TONE how far |
| **BITS** | a square or a saw at fewer samples and fewer bits: TONE how crushed |
| **SCANNED** | a ring of masses on springs, struck and read round as the wave: it settles as it sounds |
| **CHAOS** | two sines bending each other, breathing with a chaotic attractor: in tune, gurgling |
| **GRAINS** | a cloud of short grains on the note, its octaves and fifth: TONE how short |
| **LOGIC** | two pulses multiplied: a CMOS buzz |
| **TERRAIN** | a wave read off a folded surface, its colour always turning |

REC deals each track from its own family: drones from RUMBLE, BOWED, SINE, ORGAN, BREATH, STRINGS, WAVES, CHOIR,
CHAOS, SCANNED, GRAINS and TERRAIN; pads from JUNO, STRINGS, CHOIR, WAVES, ORGAN, VOICE, BOWED, DRIFT SAW, BREATH, the
VHS SYNTH, CZ, BRASS, SCANNED, GRAINS, TERRAIN and CHAOS; melodies from E.PIANO, MALLET, BOWL, GLASS, STRING, DX, FM,
BLEEP, SINE, TRIANGLE, VOICE, FOLD, SQUARE, SHAPES, PING, BUBBLE, BITS, LOGIC and TERRAIN; basses from SUB, TRIANGLE,
LADDER, SINE, REESE, FM, SQUARE, STRING, PING, LOGIC and BITS. With SOUND you can put any of them on any track.

### TRACK 2 (EDIT again)

![TRACK 2](img/track2.png)

| Knob | Setting | Range |
|---|---|---|
| K1 | **ATTACK**: how the notes come in | 0 to 100 |
| K2 | **RELEASE**: how long they ring on | 0 to 100 |
| K3 | **PLAYS**: how the track plays (below) | its ways |
| K4 | **SPEED**: the track's speed (as HOME held + its knob) | X2 to -X2 |

| Track | Its ways of playing |
|---|---|
| KICK | **1 AND 3**, **FOUR** (every beat), **HALF TIME**, **HEARTBEAT**, **DOTTED**, **LOOSE** (1, a ghost, a late 3), **ONE** (the downbeat alone) |
| DRONE | **ROOT FIFTH**, **OCTAVES**, **LOW AND HIGH**, **FOLLOWS** (the chords' roots), **CLUSTER** (root, fifth and a ninth), **BREATHES** (the root swelling in and away every two bars over a held fifth) |
| BASS | **ROOT FIFTH**, **PEDAL**, **PULSE** (eighths), **WALK**, **SYNCOPATED**, **SPARSE**, **OCTAVES** (eighths, low and high), **HELD** (each chord's root, legato) |
| PAD | **HELD** (the chord held), **STILL** (one chord the whole loop), **PULSE** (every beat), **ARPEGGIO**, **SWELLS**, **OFFBEAT** (short chords on the and of each beat), **STABS** (three short chords a bar, off the beat) |
| MELODY | **FALL**, **RISE**, **SPARSE** (a few long notes), **ARPEGGIO**, **MOTIF** (one figure at each bar), **WANDER**, **GHOST** (one or two long notes in the whole loop), **BELLS** (the chord's notes on the beats, ringing) |

The chords, the swing and the voicing come with the kind of tape (REC), not from a knob: a pad may play sus chords,
sevenths, open ninths or wide tenths, the chords may change every half bar or every two bars, and the and of each beat
may come late (swing).

### TRACK 3 (EDIT three times)

![TRACK 3](img/track3.png)

| Knob | Setting | Range |
|---|---|---|
| K1 | **GLIDE**: the melody's or the bass's notes sliding into each other, legato, the pitch bending from one to the next | OFF, 34 to 430 ms |

GLIDE is for the melody and the bass (one note at a time); on the kick, drone and pad it shows MELODY, BASS. Now and
then REC deals a glide to the melody or the bass, quick: 34 to 50 ms.

## 8. SEQ: the drift lengths

![LENGTHS](img/lengths.png)

**LENGTHS** shows each track's loop length at **DRIFT 100**, in steps (sixteenths), K1 to K4 kick, bass, pad,
melody, 4 to 96 steps. DRIFT moves each loop from the shared length towards its own, a whole step at a time, so they
fall out of phase and come back round together (polymeter, but on the clock). REC deals them so at least one loop is
longer and one shorter, none the same. **SEQ held + REC** deals new ones.

## 9. ENV: the pans

![PANS](img/pans.png)

**PANS**: every track's place in the stereo field, K1 to K4 kick, bass, pad, melody, from **L50** through **C** to
**R50**. REC deals them, the kick and the bass near the middle. Whatever the pans, the lowest bass is always kept mono
and in the middle (section 20).

## 10. FX: the reverb and the echo

FX goes through four pages: the reverb's sends, the reverb itself, the echo's sends, the echo itself.

### REVERB SENDS (FX)

![REVERB SENDS](img/fx_reverb.png)

Each track's **send** into the reverb, K1 to K4 kick, bass, pad, melody, 0 to 100. Up to halfway the reverb is added
under the track. **Past halfway the track's own dry sound fades away**, so fully right that track is **all reverb**
(kept about as loud as it was). REC deals the sends: the pad and the melody in the room, the kick a little, the bass
dry so the low end stays clean; never past halfway: going all wet is yours to do.

### REVERB (FX again)

![REVERB](img/fx_reverb_set.png)

| Knob | Setting | Choices |
|---|---|---|
| K1 | **TYPE** | **ROOM**: small and close. **HALL**: long and smooth. **SHIMMER**: a hall with a bright octave up ringing over its tail (and a little an octave down), wide across the stereo, fed back in so it climbs as it rings. **DARK**: a muffled old plate, the top rolled right off |
| K2 | **SIZE**: how long it rings | short to a long wash; it stays about as loud, only longer |
| K3 | **LOW CUT**: the lows kept out of the reverb | 30 Hz to 1.2 kHz (12 o'clock 140 Hz, as before) |
| K4 | **HIGH CUT**: how bright its tail is | 400 Hz to 5 kHz (12 o'clock 4.5 kHz, as before) |

### ECHO SENDS (FX three times)

![ECHO SENDS](img/fx_echo.png)

Each track's send into the tape echo, 0 to 100. As with the reverb, up to halfway the echo is added under the track;
**past halfway the track's own dry sound fades away**, so fully right that track is **all echo**, its repeats brought up
to about where the dry was. REC often echoes the melody, sometimes the pad (never past halfway).

### ECHO (FX four times)

![ECHO](img/fx_echo_set.png)

| Knob | Setting | Choices |
|---|---|---|
| K1 | **TYPE** | **TAPE**: repeats getting darker and softer. **PING-PONG**: bouncing left and right. **DUB**: many repeats, darker each time, saturating like an old tape echo pushed hard, wobbling more. **REVERSE**: each repeat backwards |
| K2 | **TIME**: in step with the tempo | 1/16, 1/8 T, 1/8, 1/4 T, 3/16, 1/4, 5/16, 3/8, 1/2 |
| K3 | **FEEDBACK**: how many times it repeats | 12 o'clock each type's own; fully left a single repeat; fully right the repeats ring on and on (DUB nearly for ever, its saturation holding it) |
| K4 | **LOW CUT**: the lows taken out of the repeats | 30 Hz to 1.5 kHz (12 o'clock 110 Hz, as before) |

Changing TIME bends the repeats' pitch on the way, as a tape echo does. At a slow tempo a time longer than the echo
can hold plays at half. REC deals all of these with every new patch (the cuts and FEEDBACK round 12 o'clock);
**FX held + REC** deals new types, size, time, cuts, feedback and sends on their own.

Notes you play on the keys go into the reverb and the echo by their track's sends too.

## 11. LFO: the character of MOVEMENT and AGE

GLO's macros say **how much**; these pages say **what kind**. REC deals them with every new patch, each part somewhere
around 12 o'clock so no tape comes out far from the usual sound; **LFO held + REC** deals them on their own, at once. Every knob here is at **12 o'clock** (50) for the
sound of earlier versions, and patches saved before keep that sound. Turn one fully left to take that part out of
its macro altogether; fully right doubles it.

### MOTION (LFO)

![MOTION](img/fx_motion.png)

| Knob | Setting |
|---|---|
| K1 | **WOW**: how much of MOVEMENT is the slow, seasick pitch wander |
| K2 | **FLUTTER**: how much is the fast, fluttery wobble |
| K3 | **CHORUS**: how much is the chorus widening it |
| K4 | **DRIFT DOES**: what DRIFT moves |

**DRIFT DOES**: fully left, **LENGTHS**: the loops stretch and shrink apart. Fully right, **LEVEL+PAN**: the loops
stay locked together but each track's level and place in the stereo field wander slowly, on their own. **12 o'clock,
BOTH**: both at once, each at full. In between, more of one than the other (MOSTLY LEN, MOSTLY L+P). New patches start
at BOTH; patches saved before v0.3 at LENGTHS.

### WEAR (LFO again)

![WEAR](img/fx_wear.png)

The parts of AGE:

| Knob | Setting |
|---|---|
| K1 | **BLEED**: crosstalk between the tracks, and the ghost of the old recording under a new print (on the screen, the rings' print-through ghosts) |
| K2 | **DULL**: how much the top end rolls off (towards the top of AGE a long way: an old, muffled tape) |
| K3 | **NOISE**: hiss and dropouts (far more towards the top of AGE) |
| K4 | **GLUE**: tape compression and saturation holding the tracks together, and, as AGE rises, the gritty top of tape driven hard (each track saturating by its own level, so quiet parts get dirty too) |

## 12. GLO: the macros, the scale and the speed

### MACROS (GLO)

![MACROS](img/macros.png)

| Knob | Macro | What it does |
|---|---|---|
| K1 | **SPEED** | the whole tape's speed, and so its pitch |
| K2 | **MOVEMENT** | wow, flutter and chorus |
| K3 | **AGE** | the tape wearing |
| K4 | **DRIFT** | the loops pulling apart |

(Where the siblings have MOOD, ACTIVITY, EVOLVE, DRIFT; MIDI CC 20 to 23 the same order.)

- **SPEED**: 12 o'clock is x1; to the right up to x2; to the left down through x1/2 and x1/4 to a stop at about a
  quarter of the way, then on **into reverse**, -x2 at the far left. It sweeps smoothly, on its own clock or with a
  MIDI clock (the tape stays in time at any speed). The SPEED page, below, makes it move in semitones, or in octaves:
  the clock-friendly speeds x2, x1, x1/2, x1/4 and reversed.
- **MOVEMENT**: a slow pitch wander (wow), a fast wobble (flutter) and a chorus. It wobbles the pitch, never the
  timing: the loops stay on the beat.
- **AGE**: hiss, dropouts, the top rolling off, a little crosstalk between the tracks, tape compression and
  saturation gluing them together, and, when you print over the tape, a faint ghost of what was on it before. Towards
  the top it goes a long way: a muffled, noisy old tape.
- **DRIFT**: at 0 every loop is the same length, locked together. Turning it up stretches some loops and shrinks
  others, a step at a time, so they phase against each other and the rhythm comes undone, still on the clock. Back at
  0 they realign at the next bar line, with a crossfade, never a jump. (DRIFT DOES, on LFO's MOTION page, can make it
  move the levels and pans instead.)

### SCALE (GLO again)

![SCALE](img/scale.png)

| Knob | Setting | Range |
|---|---|---|
| K1 | **KEY** | C to B |
| K2 | **SCALE** | AEOLIAN, DORIAN, MINOR PENT, MAJOR PENT, LYDIAN, MIXOLYDIAN, MAJOR, SUS PENT (no third: neither major nor minor) |
| K3 | **LOOP**: the loop's length | 1 to 8 bars, as many as fit on the tape at the tempo (more with PRINT LONG or LONGER) |
| K4 | **TEMPO** | 40 to 200 BPM (following a clock: the clock's, shown IN) |

Changing any of them prints the tape again once you let go of the knob. (Following a clock, TEMPO is the clock's.)

### SPEED (GLO three times)

![SPEED](img/tune.png)

| Knob | Setting | Choices |
|---|---|---|
| K1 | **STEPS**: how the SPEED macro moves | FREE, NOTES, OCTAVES, FIFTHS |
| K2 | **SPEED**: the macro itself, here too | |
| K3 | **PRINT**: how fast the tape runs while it's printed | NORMAL, LONG, LONGER |
| K4 | **OVERDUB**: what you play on the keys printed onto the tape | OFF, ON |

- **FREE**: a smooth sweep, with or without a clock.
- **NOTES**: each click of the knob transposes the tape by **one semitone**, so it stays in tune with other
  instruments: from +12 (an octave up) at the right, down through 0, -12 and -24 (two octaves down), then on into
  reverse from -24 back up to +12 at the far left. +7 is a fifth up. The screen shows it in semitones (ST); reversed it
  says REV.
- **OCTAVES**: each click an octave: x2, x1, x1/2, x1/4, then the same reversed, so the loop stays in its key.
- **FIFTHS**: only the jumps that always sound good. Each click moves the tape to the key's **root, fourth or fifth**
  in some octave: +12, +7, +5, 0, -5, -7, -12, -17, -19, -24 (two octaves down), then the same reversed at the left.
  The jumps move like a song's chords do (home, the fourth, the fifth), and each new key shares six of its seven notes
  with the original, so it still sits well with anything else playing in the original key (another synth, your other
  FM-1s). You can jump about freely while playing. (A real circle of fifths would keep walking the tape away through
  all twelve keys, so it's just the fourth and fifth either side.) The screen shows it in semitones, as NOTES does.

**PRINT** is the old tape machine's trick: run the tape slower and the same reel holds more. The tape is printed at a
slower speed and played back the same way, so nothing changes pitch, but each track holds more time and the sound gets
darker, as a cassette at long-play does:

| PRINT | Time a track | Loops (at 80 BPM) | The top end |
|---|---|---|---|
| **NORMAL** | about 7.6 s | up to 2 bars | about 5 kHz, as before |
| **LONG** | about 15 s | up to 5 bars | about 2.4 kHz: darker, warmer |
| **LONGER** | about 23 s | up to 7 bars (8 at most, at faster tempos) | about 1.6 kHz: muffled, far away |

Turning it makes the loop as many times longer as fits (two bars become four) and prints every track again, so the
melodies have room to run on rather than repeat. A slower tape filters the synth more steeply on the way in, so the
lower rate doesn't fold the high notes back as harsh digital aliasing. PRINT is saved with the patch, and REC keeps it:
choose LONG and every new tape is a long one, with longer loops dealt. Back on NORMAL, the loop shortens to fit. Turning
PRINT also sets SPEED, MOVEMENT, AGE and DRIFT back to their starts, as REC does, so the long print runs with the
screen at its simplest.

**OVERDUB** puts what you play on the keys onto the tape: see section 15, The keys. It's a setting of the FM-1's,
not of the patch, so it stays as you left it whatever you load.

## 13. ARP: MIDI, USB audio, Bluetooth

### MIDI (ARP)

![MIDI](img/midi.png)

| Knob | Setting | Choices |
|---|---|---|
| K1 | **CLOCK** | INT, IN, OUT, THRU |
| K2 | **TEMPO MOVES** | VARISPEED, REPRINT |
| K3 | **CC IN** | ON, OFF |
| K4 | **BRIGHT**: the screen's brightness | 0 to 100 |

- **CLOCK INT**: its own tempo. **IN**: following another clock over USB, the TRS jack or Bluetooth, locked to its
  beats and bars, not just its tempo; Start and Stop obeyed. **OUT**: leading: clock, Start and Stop out. **THRU**:
  following, and passing the clock on (never back where it came from).
- **TEMPO MOVES**: when a followed clock changes tempo, **VARISPEED** speeds or slows the tape to stay in sync, the
  pitch moving with it, like real tape; **REPRINT** prints the tape again at the new tempo once it has settled for two
  seconds.
- **CC IN**: CC 20 to 23 set SPEED, MOVEMENT, AGE and DRIFT (section 19).

### USB AUDIO (ARP twice)

![USB AUDIO](img/usb.png)

Plugged into a computer, the FM-1 is a stereo audio input: record the tape straight in.

| Knob | Setting |
|---|---|
| K1 | **OUTPUT**: MIX (all of it), or CLEAN (the tape without the reverb and the echo, for your own effects; the speaker hears the same). Switched while playing, the reverb and echo already sounding ring out |
| K3 | **CONTROL**: MASTER (the volume knob sets the recording's level too), or FIXED (GAIN does; the volume knob is only the speaker's) |
| K4 | **GAIN**: the recording's level, when FIXED |

### BLUETOOTH (ARP three times)

![BLUETOOTH](img/bt.png)

As After Images' and its siblings':

| Knob | Setting |
|---|---|
| K1 | **BT MIDI**: OFF (the default: the radio quiet), FIND ME (found by an iPad, a Mac or another FM-1), HOST (it connects to a device itself) |
| K2 | **DEVICE**: on HOST, the device to connect to (turn to choose) |
| K4 | **CONNECT**: on HOST, turn right to connect, left to let go |

One connection at a time; nothing to pair. Connected, it works like USB: clock, Start and Stop, and CCs. The line
under the page's name says what it's doing (its name on FIND ME, WAITING, CONNECTED).

## 14. REC: printing new loops

![REC](img/rec.png)

Pressing **REC** deals a new patch and **prints** it: the old tape dips out just before the next bar line and the new
phrases are played onto the tape from that bar line, once round the loop. Stopped, the print waits for PLAY. The
popup is headed by the new kind of tape (DUB, NEXT BAR) and shows the patch's name, key and scale, its length, and
KICK or DRONE.

| Press | What's new | What's kept |
|---|---|---|
| **REC** | the kind of tape, and with it: the sounds, the phrases, how each track plays, the chords (how often they change and how they're voiced), the swing, the glides, the key (any other) and scale, the loop's length, kick or drone, the drift lengths, the pans, the sends, the reverb's and echo's types, size and time, the LFO pages' characters, the colours; when stopped, the tempo (65 to 112 BPM, as the kind likes) | the mutes, the tempo while playing |
| **REC held** (about a second) | the phrases, how each track plays, the chords, the swing, the glides, the sends (in the same kind of tape) | the four sounds, the kind, the key, the loop and everything else |
| **SEL held + REC** | the chosen track: a new sound, a new phrase and way of playing (and no notes played onto it) | the other three, playing on |
| **HOME held + REC** | the chosen track's notes played onto it (OVERDUB) cleared: it prints again at the next loop's start with its own phrase alone | everything else |
| **EDIT held + REC** | the chosen track's EDIT pages: its SOUND, TONE, WEIGHT, ENTROPY, ATTACK, RELEASE, PLAYS and GLIDE (a kick stays a kick, a drone a drone) | its notes, and the other three, playing on |
| **ENV held + REC** | the pans (the pad and the melody either side, the kick and bass near the middle; nothing printed: at once) | everything else |
| **FX held + REC** | the reverb's and the echo's types, the size, the echo's time, every track's sends (nothing printed: at once) | everything else |
| **SEQ held + REC** | the DRIFT lengths (nothing printed) | everything else |
| **LFO held + REC** | MOVEMENT's and AGE's characters, the MOTION and WEAR pages (nothing printed: at once) | everything else |

**Kinds of tape.** REC first deals a kind of tape, never the same one twice running, and the kind steers everything
else: the tempo (when REC may change it), kick or drone, the scales, how often the chords change and how they're
voiced, the swing, how each track plays, which sounds it's dealt and how bright they are, and how wet. About a fifth of
every choice still comes from anywhere, so two tapes of the same kind aren't alike.

| Kind | What it's like |
|---|---|
| **AIRPORT** | Music for Airports: open chords that hardly change, a few long notes, a held low end, mostly a drone, wetter |
| **BOARDS** | Boards of Canada: a lazy, swung beat, a detuned, warbling pad with sevenths and ninths, a small motif or bells |
| **PULSE** | Steve Reich: everything on the beat, chords that barely move, a bright arpeggio over a pulsing or octave bass |
| **LULLABY** | a music box: major and bright, a wandering bell or glass melody over a walking bass |
| **DUB** | short chords on the offbeats into a long dark echo, a syncopated round bass, a spare kick |
| **HAZE** | Basinski: one wide dark chord, a held low note, a ghost of a melody, always a drone |
| **CHORALE** | a hymn: voices and organ, the chords moving every half bar, the bass following |
| **MACHINE** | bright and busy: square and bit-crushed voices, a four-on-the-floor or dotted kick, a pulsing bass |

While it plays (or follows a clock) REC keeps the tempo, so it leans towards the kinds at home near it. Each REC
moves to any other key (before v0.14 a fifth away, so one tape after another shared most of its notes); following a
clock, REC keeps the key. A patch saved before v0.14 has no kind, and plays exactly as it did.

**A new tape starts clean.** REC (and REC held) sets every macro back to its start: **SPEED** x1 (so the print plays on
at the pitch it was printed at), **MOVEMENT** 30, **AGE** 20, **DRIFT** 0, and every track's speed back to x1. SEL + REC
and EDIT + REC set only the chosen track's speed back and leave the macros alone. REC and REC held also set the four
HOME levels back to 80; underneath them each print is balanced afresh (the pink-noise balance), so the new tape comes
out with its four tracks matched.

**HOME held + OCT-** goes back to the patch REC replaced (printing it again), **OCT+** forward again, through the last
twelve.

Tap **HOME** at home to see how many seconds of tape a track has: about 8.

## 15. The keys

**The white keys** play the **chosen track's** sound (SEL or SELECT) in the patch's key and scale: bottom to top, the
scale's notes from the key's root, each track in its own register (the bass and drone low, the pad in the middle, the
melody above; on the kick track the kick tuned up the scale). **OCT-** and **OCT+** move them by octaves, -2 to +2:

![The keys' octave](img/keysoct.png)

They play **through that track's effects**, as if they were on its tape: its level, pan and mute, its reverb and echo
sends (a send past halfway fades their dry too), AGE's dulling, dropouts and glue, and MOVEMENT's chorus.

They also **follow the tape's tuning**, so whatever you play stays in the same key as the loops: turn SPEED (in
semitones on NOTES, or freely on FREE) or let a followed clock change the tempo, and the keys move with the tape, held
notes bending along with it. They stay in their own register: when the tape has gone an octave or more up or down,
the keys follow it only within an octave, and each track's own speed changes, all whole octaves, leave them where
they are. Near SPEED's stop point the tape crawls below a quarter speed; there the keys stop following. The tape's wow
isn't on them, so they stay steady under your hands.

**The black keys**, left to right:

| Black keys | What they do |
|---|---|
| 1, 2, 3 | **REVERB** thrown in, held: the **BASS**'s, the **PAD**'s, the **MELODY**'s |
| 4 and 5 | **SPEED** down a step and up a step, each press: the whole tape. **HOME held + either**: back to x1, the tape's own pitch |
| 6, 7, 8 | **ECHO** thrown in, held: the bass's, the pad's, the melody's |
| 9 | **HALF**: the loop's first half, over and over (latching) |
| 10 | **QUARTER**: the loop's first quarter (latching) |
| 11 | **FREEZE**: press once and the tape holds where it is as a drone; press again and it plays on when the loop comes round |

**REVERB and ECHO follow how hard you strike them**: a light touch pushes the track's send a little way up from where
it is, a hard strike takes it **all the way: full wet**, the track's dry sound gone into the reverb or the echo. Let go
and it **fades back over a bar**, in time with the loop, leaving the tail ringing. (They're on the keyboard's top row,
which senses how hard a key lands but not how hard it's held, so it's the strike that counts.)

**SPEED down and up** move the macro a step in its **STEPS** (GLO's third page): a fifth or fourth on **FIFTHS**, an
octave on **OCTAVES**, a semitone on **NOTES**, on through x1/4 and **into reverse** at the bottom. It stays, as if
you'd turned the knob. On **FREE** the first press sets STEPS to OCTAVES, so a key always lands in tune. Each track's
own speed is on HOME held + its knob.

**HALF and QUARTER** latch: press HALF (and let go) and its key glows at half brightness, waiting; when the loop next
comes round to its **start**, every track plays just its **first half** and skips back to the start at the halfway
point, round and round, and the key lights fully, as FREEZE's does. On the screen each ring's black line goes from 12
o'clock to 6 o'clock and skips back (on QUARTER, to 3 o'clock). QUARTER the same with the first quarter (a two-bar
loop: a two-beat stutter). Press QUARTER while HALF plays and it takes over when the half next comes round to its
start. Press the lit key again and the loop **plays on from wherever it is**, out into the whole loop, with no jump;
the key goes out. Everything waits for a start, so it always lands in time.

**FREEZE** latches: press it and each track keeps playing grains of about three quarters of a second from the tape
around where it was, each fading in over half a second as the last fades out, from a different place each time, so
the loop becomes a smooth **drone** (the kick, if it's a kick, drops out; a drone has no beat). Its key stays lit.
Press it again and the key dims: when the loop next comes round to its start, everything plays on **in time**, as if
the tape had kept running underneath. (Press a third time before then and it stays frozen.) Every knob still works
while it's frozen: SPEED, AGE and MOVEMENT play the drone.

![FREEZE](img/freeze.png)

### OVERDUB: playing onto the tape

Turn **OVERDUB** on (GLO three times, K4) and what you play on the white keys goes onto the tape:

1. Play over the loop. You hear your notes as you play them, as always; the FM-1 notes where each one falls in the loop,
   which note, how long and how hard.
2. A loop's length after your first note, that **pass** is kept, and when the loop next comes round the chosen track
   **prints again**: its own phrase plus your notes, onto the tape, played back from then on like everything else
   (through its speed, wow, AGE and effects). There's no dip: the tape plays on into the new print, the old one
   crossfading into it over the first quarter second.
3. Play another pass and it takes the place of the last one. A wrong note, or too many: just play the pass again.
4. **Hold SEL while you play** and the pass is **added** to the notes already there instead, so it keeps building, as
   long as you like. Let go of SEL and play to go back to a single simple pass.
5. **HOME + REC** clears the chosen track's notes: it prints again at the next loop's start with its own phrase alone.

With **OVERDUB off**, holding SEL while you play overdubs all the same (adding, as in 4): the keys stay free to play
along without recording, and SEL is the record button when you want it. While a pass prints, the top line says
**OVERDUB**; the ring isn't wiped round, since the tape plays on.

A pass is a loop's length from its first note, so a phrase that runs over the loop's start is kept whole. A note
played just before the loop's start lands on its downbeat. A track holds up to 48 of your notes; past that the oldest
go as new ones come.

What's kept is the **notes, not the audio**: each pass prints the track again from scratch, the phrase and every note,
into the same tape it already had, so the loop never needs more room however much you add. AGE's bleed lets a ghost of
the old pass through under the new one, as sound-on-sound on a real tape machine.

Your notes are **saved with the patch** (SAVE) and come back with it, and the patch playing keeps them through a power
off. REC (a new tape) and SEL + REC (a new track) start clean; EDIT + REC and the sound knobs keep them, printed with
the new sound.

OVERDUB works **at any speed, reversed, and drifting**. Each note goes onto the tape where the track's head was when you
played it, so it comes back where you heard it, and the tape's speed is taken off its pitch before it's printed (on a
track at x2 it goes on an octave down, which the tape lifts back), so it comes back at the note you played. The track
keeps its speed, direction, drift and wobble while it prints again. On a **reversed** track the note goes on so the
tape plays it backwards: it swells up and ends with its attack just as you played it, as on a real tape turned over. A
pass is a loop's length of time, or once round the tape if it runs faster.

While the tape's **frozen**, the keys play but nothing's caught: the screen says **UNFREEZE TO OVERDUB**. A print
happens only after a pass you played in, and it's one track's worth of work (as SEL + REC), so the processor takes it
easily.

## 16. PLAY and STOP

**STOP** is a tape machine stopping: the reels wind down over about a second, the pitch diving, then the sound fades.
**PLAY** spins them up again from the top of the loop. A followed clock's Start and Stop do the same. The keys still
play while it's stopped.

If you press PLAY while a print is waiting or under way, the print starts again from its top, the old tape dipping
out first.

## 17. Saving your patches

- **SAVE** keeps the patch: its sounds, phrases, lengths, levels, speeds, pans, mutes, macros and effects. Up to
  **16**; when all 16 are full, SAVE writes over the last (the popup says so).
- **ALGORITHM** steps through them, showing the list; the one you land on is printed once the knob settles.
- The header's name shows a **star** when you've changed the patch since saving it.
- A patch is the **recipe**, not the audio: loading one prints it again in one pass, exactly as it was, with any notes
  you played onto it (OVERDUB). Going back through the history (HOME held + OCT-) gets the patches without them.
- **Your settings and the patch playing are kept by themselves** once you stop: three seconds after the tape has
  wound down, when the keys have been still for 8 seconds. Writing to the FM-1's memory interrupts the sound for a
  moment, so it never does it while playing. SAVE while playing fades out for a moment, saves, and comes back.
- The patch you were on is printed again at power-on.
- **Updates keep everything**: your saved patches and settings survive every update, sounding as they did. (From
  v0.11, a saved value that's somehow out of range is brought back into range rather than losing anything.)

## 18. Playing with After Images, Expectation Reality and Bubble Gardens

Wavers is the slow, worn bed under its siblings: the loops underneath, After Images' layers or Bubble Gardens'
tangles in the middle, Expectation Reality's drums on top.

**One clock.** On one machine set ARP's **CLOCK** to **OUT** (it leads); on the others **IN** (they follow). Connect
them over **Bluetooth** (one on FIND ME, the other on HOST, connected), through a computer or iPad over USB, or with
TRS MIDI cables. A machine in the middle of a chain can be on **THRU**: following and passing the clock on.

Following, Wavers locks to the leader's beats and bars: its loops start on the leader's bar lines, PLAY and STOP
follow the leader's Start and Stop, and SPEED steps through the clock-friendly speeds. When the leader's tempo moves,
TEMPO MOVES says what the tape does: **VARISPEED** (the tape speeds up or slows down, its pitch with it) or
**REPRINT** (printed again at the new tempo once it settles).

**One key.** Wavers doesn't send its notes yet, so set the key by hand: REC's popup and the SCALE page show Wavers'
key and scale; set the others to match, or set Wavers' KEY to theirs. Following a clock, REC keeps the key, so it
stays put while you deal new loops. With SPEED's STEPS on **NOTES**, any SPEED keeps the tape in tune with them.

**Room for each other.** Wavers' kick is low and soft and its bass mono in the middle. Next to Expectation Reality,
mute Wavers' kick (HOME held + the first white key) or turn it down, or deal a drone instead (REC until the popup says
DRONE, or choose a sound past the kicks on track 1).

## 19. MIDI reference

| Message | In | Out |
|---|---|---|
| Clock, Start, Stop | CLOCK IN or THRU (THRU passes them on) | CLOCK OUT |
| CC 20, 21, 22, 23 | SPEED, MOVEMENT, AGE, DRIFT (with CC IN on, any channel) | |

Notes in don't play the keys yet, and Wavers doesn't send notes out yet: both are planned.

## 20. Keeping it safe: loudness, clicks, the processor

- **Loudness.** Every print is level-matched to pink noise (section 4), and at the very end a soft limiter holds the
  output under -1 dBFS: neither the speaker, the line out nor a recorder is ever driven past full scale.
- **The low end.** The bass is kept mono and in the middle whatever the pans (the sides are high-passed at about
  120 Hz), and the reverb's send has its lows taken out, so the bass and kick stay clean underneath.
- **Clicks.** Every speed change takes the reel a moment; every jump of a play head is a short crossfade (a splice);
  mutes fade; the old tape dips out before a print; the keys' notes fade in over 2 ms at least; every setting glides.
- **The tape's grain.** The 4-bit tape's grain is kept under its top, and the play heads' top follows the speed, so a
  fast or slow tape doesn't alias.
- **The processor.** The four tracks are played two on each of the FM-1's two cores. Tap HOME at home to see the load
  and whether anything dropped.

## 21. When something's not right

- **No sound**: is it stopped? Press PLAY. Are the levels up? Is something muted (HOME held shows which)? Is the FM-1's
  volume up?
- **It says PRINTING and nothing changes**: a print starts at the next bar line, and if it's stopped it waits for PLAY.
  Following a clock, it waits for the leader's Start.
- **A track is silent at first**: its first note may come later in the loop (a sparse melody, a bass that waits).
- **The keys sound out of tune with the tape**: set SPEED's STEPS to NOTES, OCTAVES or FIFTHS; on FREE, near the stop point the
  keys can't follow the tape.
- **Too muddy or too harsh**: turn AGE down (or WEAR's DULL), or turn down the reverb sends; a piercing melody, REC it
  again or turn its TONE down.
- **Too static**: turn DRIFT and MOVEMENT up, press REC held for new phrases, or play the speed keys.
- **Following a clock and nothing plays**: with CLOCK IN it waits for the leader's Start.
- **The tape is short**: tap HOME at home: each track has about 8 seconds; at a fast tempo that's more bars, at a slow
  one fewer.
- **The installer says "not an FM-1 package"**: reload the install page in a private window; the site may have been
  part way through updating.
- **Crackles or drops**: tap HOME at home. It shows the processor's load, any drops, and 2 CORES or 1 CORE. Power off
  and on for both cores. Tell me what it shows, and the patch.
- **It goes silent on its own, the meters still**: hold HOME for three seconds. Lines of numbers appear over the rings;
  take a photo of them and send it, with what you were doing. Then power off and on.

## 22. Words used in this guide

- **Print**: the synth playing a phrase onto a track's tape, once round the loop.
- **Tape loop**: a length of tape joined end to end, playing round and round.
- **Play head, record head**: where the tape is read, and where it's written.
- **Varispeed**: changing a tape's speed, its pitch moving with it.
- **Wow and flutter**: a tape's pitch wandering slowly (wow) and wobbling quickly (flutter).
- **Splice**: a cut from one place on the tape to another, here a short crossfade.
- **Polymeter**: loops of different lengths playing together, drifting apart and meeting again.
- **Pink noise**: noise with the same energy in every octave: the balance the four tracks are matched to.
- **Send**: how much of a track goes into the reverb or the echo.
- **Dry and wet**: a track's own sound, and its reverb or echo.
- **Drone**: a held sound, without a beat.
- **ADPCM**: the compact 4-bit format the tape is kept in (lo-fi, like a cassette).

Wavers is free and open source (MPL-2.0), by TheGrizard, built on fm1-base by Charles Vestal.
