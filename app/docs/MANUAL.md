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
2. The first five minutes
3. The four tracks
4. The screen
5. HOME: levels and speeds
6. REC: printing new loops
7. GLO: SPEED, MOVEMENT, AGE, DRIFT; the scale
8. EDIT: a track's sound
9. SEQ: the drift lengths
10. FX and LFO: the reverb, the echo, and the character of MOVEMENT, AGE and DRIFT
11. ARP: MIDI, USB audio, Bluetooth
12. The keys
13. PLAY and STOP
14. Saving your patches
15. How the tape works

## 1. Quick reference

| Control | What it does |
| --- | --- |
| K1-K4 at HOME | the four tracks' levels |
| HOME held + K1-K4 | the four tracks' speeds: x2, x1, x1/2, x1/4, -x1/4, -x1/2, -x1, -x2 |
| HOME held + the bottom four white keys | mute / unmute each track |
| HOME tapped at HOME | the processor's load, the tape's length, whether saving works |
| REC | four new loops, printed from the next bar line |
| REC held (about a second) | new phrases on the same sounds |
| SEL held + REC | the chosen track alone: a new sound and a new phrase |
| EDIT held + REC | the chosen track alone, the same as SEL held + REC |
| FX held + REC | new effects: each track's reverb and echo sends, the reverb's mix and size, the echo's level and time (nothing printed) |
| SEQ held + REC | new DRIFT lengths (nothing printed) |
| HOME held + OCT- / OCT+ | back and forward through what REC replaced |
| SEL, SELECT | the chosen track (the TRACK pages) |
| PRESET | the chosen track's sound, from any page |
| ALGORITHM | your saved patches |
| SAVE | keep the patch |
| PLAY | stop (the tape winds down) / start (it spins up) |
| OCT- / OCT+ | the white keys' octave |
| white keys | the chosen track's sound (SEL) in the scale |
| black keys | each track's speed down / up a step per press (on into reverse); then WOBBLE and WEAR held, as hard as you strike them; FREEZE pressed on, pressed again off at the loop's start |
| EDIT, SEQ, GLO, FX, LFO, ARP | the pages (pressed again: the next of its pages) |
| GLO K1-K4 | SPEED, MOVEMENT, AGE, DRIFT (GLO again: SCALE; a third time: SPEED's STEPS) |
| FX K1-K4 | REVERB: each track's send (past halfway its dry fades: all reverb fully right); FX again, ECHO: each track's send; a third time, SPACE: the reverb's type, SIZE, the echo's type, TIME |
| LFO K1-K4 | MOTION: WOW, FLUTTER, CHORUS, DRIFT DOES; LFO again, WEAR: BLEED, DULL, NOISE, GLUE |
| EDIT a third time (TRACK 3) | the chosen track's GLIDE (melody and bass) |
| EDIT K4 | the chosen track's ENTROPY |
| ENV K1-K4 | PANS: every track's place in the stereo field (kick, bass, pad, melody) |

## 2. The first five minutes

1. Switch on. Wavers prints the patch it was left on (the very first time, a default one), and you hear it as it is
   printed: **PRINTING** shows at the top and REC is lit. After one pass of the loop the tape loops by itself.
2. Turn **K1-K4** to balance the four tracks.
3. Hold **HOME** and turn **K3**: the melody at half speed is an octave lower and twice as long; further, it runs
   backwards.
4. Press **GLO** and turn **K4 (DRIFT)** slowly up: the loops pull apart and the rhythm comes undone. Turn it back to
   0 and at the next bar line they lock together again.
5. Turn **K2 (MOVEMENT)** and **K3 (AGE)** up: wow, flutter and chorus; hiss, dropouts and a dulling top.
6. Press **REC** for four new loops (from the next bar line), or hold it for new phrases on the same sounds.

## 3. The four tracks

Outside to inside on the screen, K1 to K4, and the same order on the keys:

1. **KICK or DRONE**: a low, soft kick with its first downbeat at the very start of the tape, on beats 1 and 3,
   sometimes a soft pickup into the loop's top. REC deals a low **drone** instead about half the time: the key's root
   and its fifth held across the whole loop.
2. **BASS**: the chord's root on the downbeat, now and then its fifth or octave.
3. **PAD**: a warm pad holding the bar's chord.
4. **MELODY**: a few simple notes falling down the scale in short cascades, kept out of the very top (nothing above
   D6, where a tone starts to pierce).

Sometimes REC gives the melody or the bass a **glide**: its notes slide into each other, legato, the pitch bending
from one to the next, quickly (REC deals 34 to 50 ms; TRACK 3's GLIDE sets it yourself, up to 430 ms).

All four are in one key and scale. Each REC moves the key one step round the circle of fifths, a fifth up or down (unless you follow a clock), and
deals new sounds from a wide choice for each track (pads from JUNO, STRINGS, CHOIR, ORGAN, VOICE, BRASS, the VHS SYNTH,
SCANNED, GRAINS, TERRAIN and more; melodies from E.PIANO, MALLET, GLASS, BOWL, DX, FM, BLEEP, VOICE, PING, BUBBLE, BITS
and more; basses from SUB, REESE, LADDER, SINE, LOGIC and more; drones from RUMBLE, BOWED, ORGAN, CHAOS and more), new
chords, the tempo between 58 and 96 BPM when stopped, and **how each track plays**:

| Track | Its ways of playing (TRACK 2's PLAYS) |
| --- | --- |
| KICK | 1 AND 3, FOUR (every beat), HALF TIME, HEARTBEAT, DOTTED |
| DRONE | ROOT FIFTH, OCTAVES, LOW AND HIGH, FOLLOWS (the chords' roots) |
| PAD | HELD (the bar's chord), STILL (one chord the whole loop), PULSE (on every beat), ARPEGGIO, SWELLS |
| MELODY | FALL, RISE, SPARSE (a few long notes), ARPEGGIO, MOTIF (one figure at each bar), WANDER |
| BASS | ROOT FIFTH, PEDAL, PULSE (eighths), WALK, SYNCOPATED, SPARSE |

## 4. The screen

![HOME: the four rings](img/home.png)

Each ring is a track's tape loop, in its colour. The **thin black cut** across each ring is its loop point: it sits
at 12 o'clock as the loop starts and turns once round per pass, **clockwise forwards, anticlockwise reversed**,
faster or slower with the speed. At DRIFT 0 the four cuts line up into one straight line.
The rings' edges and the cuts are drawn smooth (anti-aliased), so the cuts glide round rather than stepping
from pixel to pixel.

- **DRIFT** changes each ring's width with its loop's length, and the cuts slip apart.
- **MOVEMENT** makes the rings wander off centre and their edges waver until they overlap.
- **AGE** blurs the rings: as it goes up their edges soften and their colours blend into each other, until at the top
  the four run together in one soft glow.

Each REC deals **new colours**, four clearly different ones each time (your sketch's pink, red, yellow and blue are the first set), and the screen moves to them
as the new tape starts printing. While a print runs, each ring being printed **winds on round from 12 o'clock**
behind a bright line (the record head), the tape not yet written a dark shade of its colour.

![a print winding on, in new colours](img/printing.png)

![DRIFT: the rings' widths and cuts apart](img/drift.png) ![AGE: bleeding and breaking up](img/worn.png)

On the other pages the rings sit above the page's four knobs.

## 5. HOME: levels and speeds

![levels](img/levels.png) ![speeds](img/speeds.png)

**K1-K4** set the tracks' levels. Hold **HOME** and they set the speeds instead, in clock divisions so the loops stay
on the beat: **x2, x1, x1/2, x1/4**, then the same **reversed**. A speed change takes the reel a moment, as on a
real machine (the pitch slides).

**Mutes:** hold **HOME** and the **bottom four white keys** light up: tap one to mute or unmute a track (left to
right: kick or drone, bass, pad, melody). A playing track's key is bright, a muted one's dim. The track fades out and
back in, its ring dims and HOME shows **MUTE** over its knob. The tape keeps running underneath, so it comes back in time. Mutes are saved with the patch.

The tracks' **pans** are all on one page: **ENV** (**PANS**: K1-K4 kick, bass, pad, melody). REC deals
them; the kick and bass stay near the middle.

## 6. REC: printing new loops

Pressing **REC** deals a new patch and **prints** it: the old tape dips out just before the next bar line and the new
phrases are played onto the tape from that bar line, once round the loop. Each print is **level-matched**: when it
finishes, Wavers measures each track's sound across the octaves and sets the four so the mix sits close to pink noise
(an even spread of energy from the bass to the top), the bass kept mono and in the middle, and the kick set a little
above it so it's felt. It listens as an ear does:
the octaves from 1 to 4 kHz count for more, as they sound louder than they measure, and where a part is piercing up
there it turns that part down or gently takes some of its top off.

A print plays on at the pitch it was printed at, so REC (and REC held) sets **SPEED** and every track's
speed back to **x1**; SEL + REC and EDIT + REC set only the chosen track's speed back. DRIFT stays where you left it.

The held-button versions print just a part:

- **REC held**: new phrases, the same four sounds.
- **SEL held + REC**: the chosen track alone, with a new sound and a new phrase; the other three keep playing.
- **EDIT held + REC**: the same: the chosen track anew.
- **FX held + REC**: new effects (sends, reverb, echo), dealt anew; nothing printed, so they change at once.
- **SEQ held + REC**: new DRIFT lengths; nothing is printed.

**HOME held + OCT-** goes back to the patch REC replaced (printing it again), **OCT+** forward again.

The loop is one to four bars, as long as fits on the tape at the tempo (about 8 seconds a track: at 80 BPM, up to two and a half bars). Tap **HOME** at HOME to
see how many seconds of tape a track has.

## 7. GLO: the macros and the scale

![MACROS](img/macros.png)

K1 to K4: **SPEED**, **MOVEMENT**, **AGE**, **DRIFT** (where the siblings have MOOD, ACTIVITY, EVOLVE, DRIFT).

- **SPEED** (K1): the whole tape's speed (and so its pitch). 12 o'clock is x1; to the right up to x2; to the left down through x1/2 and x1/4
  to a stop, then into reverse, -x2 at the far left. On its own clock (INT) it sweeps smoothly; following or leading a
  MIDI clock it steps through the clock-friendly speeds only.
- **DRIFT** (K4): at 0 every loop is the same length, locked together. Turning it up stretches some loops and shrinks
  others, a step at a time, so they phase against each other and the rhythm disintegrates, still on the clock. Back
  at 0 they realign at the next bar line, with a crossfade, never a jump.
- **MOVEMENT** (K2): wow (a slow pitch wander), flutter (a fast wobble) and a chorus. It wobbles the pitch, never the
  timing.
- **AGE** (K3): the tape wearing: hiss, dropouts, the top rolling off, a little crosstalk between the tracks, tape
  compression and saturation gluing them together, and, when you print over it, a faint ghost of what was on the
  tape before.

GLO again: **SCALE**: **KEY**, **SCALE** (Aeolian, Dorian, minor or major pentatonic, Lydian, Mixolydian), **LOOP**
(bars) and **TEMPO**. Changing any of them prints the tape again once you let go of the knob.

GLO a third time: **SPEED** (the page): **STEPS** (K1) says how the SPEED macro moves, and K2 is SPEED itself.
**FREE**: a smooth sweep (when you follow or lead a clock, the clock-friendly steps). **NOTES**: whole semitones only,
so the tape stays in tune with other instruments: +7 is a fifth up, -12 an octave down (the screen shows it in
semitones; reversed it says REV). **OCTAVES**: x2, x1, x1/2, x1/4 and the same reversed, the pitch always an octave
apart, so the loop stays in its key.

## 8. EDIT: a track's sound

![TRACK](img/track.png)

**SEL** or **SELECT** chooses the track. **TRACK**: **SOUND** (After Images' sound engines, then eight from Bubble
Gardens: PING, a struck resonance; BUBBLE, a sine blooping into its note; BITS, a lo-fi crushed square or saw; SCANNED,
a ring of masses on springs that settles as it sounds; CHAOS, two sines bending each other, gurgling; GRAINS, a cloud of
short grains on the note, its octaves and fifth; LOGIC, two pulses multiplied, a CMOS buzz; TERRAIN, a wave whose colour
is always turning. TONE is their shape: how long PING rings, how far BUBBLE bloops, how crushed BITS is, how short the
GRAINS. On track 1 the kick's
three, 808, THUD and TAPE, then the engines as a drone), **TONE**, **WEIGHT**, **ENTROPY** (After Images' ENTROPY: from a clean,
steady sound towards an unstable, wandering one; the kick's three drums don't have it, a drone does). **TRACK 2**: **ATTACK**,
**RELEASE**, **PLAYS** (how it plays: the table in section 3), **SPEED**. **TRACK 3**: **GLIDE** (the melody's or the
bass's notes sliding into each other, from 34 ms to 430 ms; REC deals 34 to 50 ms; OFF for none). A change to the sound, to PLAYS
or to GLIDE prints that track again a moment after you let go. Beside the track's name, four blobs in the tracks'
colours show which one is chosen.

## 9. SEQ: the drift lengths

![LENGTHS](img/lengths.png)

Each track's loop length at DRIFT 100, in steps (sixteenths). DRIFT moves each loop from the shared length towards
its own, step by step.

## 10. FX and LFO: the reverb, the echo, and the character of MOVEMENT, AGE and DRIFT

**FX** is the space: **REVERB** (each track's send into the reverb, K1-K4 kick, bass, pad, melody), FX again **ECHO**
(each track's send into the tape echo), and a third time **SPACE** (below). The sends say how much of each track goes
in. A reverb send up to halfway adds reverb under the track; **past halfway the track's own dry sound fades away**, so
fully right that track is **all reverb** (kept about as loud as it was). REC deals the sends: the pad and the melody in
the room, the kick a little, the bass dry so the low end stays clean, the melody often echoed; never past halfway:
going all wet is yours to do.

![REVERB sends](img/fx_reverb.png) ![MOTION](img/fx_motion.png) ![WEAR](img/fx_wear.png)

**LFO** is the character of the macros: GLO's say **how much**, these say **what kind**. Every knob here is at
**12 o'clock** for the sound of earlier versions (patches saved before keep that sound).

**MOTION** (LFO):

- **WOW** (K1): how much of MOVEMENT is the slow, seasick pitch wander.
- **FLUTTER** (K2): how much is the fast, fluttery wobble.
- **CHORUS** (K3): how much is the chorus widening it.
- **DRIFT DOES** (K4): what DRIFT moves. Fully left, **LENGTHS**: the loops stretch and shrink apart (as before).
  Fully right, **LEVEL+PAN**: the loops stay locked together but each track's level and place in the stereo field
  wander slowly, on their own. **12 o'clock, BOTH**: both at once, each at full. In between, more of one than the
  other. New patches start at BOTH; patches saved before start at LENGTHS.

**WEAR** (LFO again), the parts of AGE:

- **BLEED** (K1): crosstalk between the tracks, and the ghost of the old recording under a new print.
- **DULL** (K2): how much the top end rolls off (towards the top of AGE, a long way: an old, muffled tape).
- **NOISE** (K3): hiss and dropouts (far more towards the top of AGE).
- **GLUE** (K4): tape compression and saturation holding the tracks together.

Turn one fully left to take that part out of AGE altogether; fully right doubles it.

**SPACE** (FX a third time): a **reverb** and a **tape echo**.

- **REVERB** (K1): the reverb's type. **ROOM**: small and close. **HALL** (as before): long and smooth. **SHIMMER**:
  a hall whose tail rings an octave up (and a little an octave down), climbing as it rings. **DARK**: a muffled, old
  plate, the top rolled right off.
- **SIZE** (K2): how long it rings, from short to a long wash.
- **ECHO** (K3): the echo's type. **TAPE** (as before): repeats getting darker and softer. **PING-PONG**: the repeats
  bouncing left and right. **DUB**: many repeats, darker each time, building up and saturating like an old tape echo
  pushed hard, wobbling more. **REVERSE**: each repeat played backwards.
- **TIME** (K4): the echo's time, in step with the tempo: 1/16, 1/8 T (triplet), 1/8, 1/4 T, 3/16, 1/4, 5/16, 3/8,
  1/2 (at a slow tempo, a time longer than the echo can hold plays at half). Changing it bends the repeats' pitch on
  the way, as a tape echo does.

FX held + REC deals new types, a new size and time, and new sends.

The reverb and the echo take some of the tape's memory, so each track has about 8 seconds of tape where it had 9.
Notes you play on the keys go into the reverb and the echo by their track's sends too, and are muted with their track.

## 11. ARP: MIDI, USB audio, Bluetooth

![MIDI](img/midi.png)

- **CLOCK**: INT (its own), IN (following a clock over USB, the TRS jack or Bluetooth), OUT (leading), THRU (following
  and passing the clock on).
- **TEMPO MOVES**: when a followed clock changes tempo, **VARISPEED** speeds or slows the tape to stay in sync (the
  pitch moving with it, like real tape); **REPRINT** prints the tape again at the new tempo once it has settled.
- **CC IN**: CC 20-23 set SPEED, MOVEMENT, AGE and DRIFT.
- **BRIGHT**: the screen.

ARP again: **USB AUDIO** (the recording's level) and **BLUETOOTH** (OFF, FIND ME, HOST, as After Images).

## 12. The keys

The **white keys** play the **chosen track's** sound (choose it with **SEL** or **SELECT**) in the patch's key and
scale: bottom to top, the scale's notes from the key's root, each track in its own register (the bass and drone low,
the pad in the middle, the melody above; the kick tuned up the scale). **OCT-** and **OCT+** move them by octaves.
They play **through that track's effects**, as if they were on its tape: its level, pan and mute, its reverb and
echo sends (a send past halfway fades their dry too), AGE's dulling, dropouts and glue, and MOVEMENT's chorus.

They also **follow the tape's tuning**, so whatever you play stays in the same key as the loops: turn SPEED (in
semitones on NOTES, or freely on FREE) or let a followed clock change the tempo, and the keys move with the tape, held
notes bending along with it. They stay in their own register, though: when the tape has gone an octave or more up or
down, the keys follow it only within an octave (OCT- and OCT+ are there if you want them lower or higher), and each
track's own speed changes, all whole octaves, leave them where they are. Near SPEED's stop point the tape crawls below
a quarter speed; there the keys stop following. The tape's wow isn't on them, so they stay steady under your hands.
(Recording them onto a track is coming in a later version.)

The **black keys**, left to right:

| Black keys | What they do |
| --- | --- |
| 1 and 2 | **KICK** (or DRONE): its speed **down** a step and **up** a step, each press |
| 3 and 4 | **BASS**: down and up |
| 5 and 6 | **PAD**: down and up |
| 7 and 8 | **MELODY**: down and up |
| 9 | **WOBBLE**, held: MOVEMENT turned up |
| 10 | **WEAR**, held: AGE turned up |
| 11 | **FREEZE**: press once and the tape holds where it is as a drone; press again and it plays on when the loop comes round |

Each press of a speed key's **down** halves the track's speed (an octave lower), each **up** doubles it, through x2,
x1, x1/2, x1/4 and on **into reverse** (-x1/4, -x1/2, -x1, -x2). The new speed **stays** (it's the same as HOME held
+ the track's knob, and it's saved with the patch); the track stays **in time with the clock** (a short crossfade once
its reel is up to speed). Only the last three keys, WOBBLE, WEAR and FREEZE, are effects that come back.

WOBBLE and WEAR **follow how hard you strike them**: a light touch nudges the macro a little way up from where the
knob is, a hard strike takes it all the way. Let go and it **fades back over a bar**. (They're on the keyboard's top
row, which senses how hard a key lands but not how hard it's held, so it's the strike that counts.)

**FREEZE** latches: press it and each track keeps playing grains of about three quarters of a second from the tape
around where it was, each fading in over half a second as the last fades out, from a different place each time, so the
loop becomes a smooth **drone** (the kick, if it's a kick,
drops out; a drone has no beat). Its key stays lit. Press it again and the key dims: when the loop next comes round to
its start, everything plays on **in time**, as if the tape had kept running underneath. (Press a third time before
then and it stays frozen.) You can still turn every knob while it's frozen: SPEED, AGE and MOVEMENT play the drone.

## 13. PLAY and STOP

**STOP** is a tape machine stopping: the reels wind down over about a second, the pitch diving, then the sound fades.
**PLAY** spins them up again from the top of the loop. A clock's Start and Stop do the same when following.

## 14. Saving your patches

**SAVE** keeps the patch in one of sixteen slots; **ALGORITHM** steps through them. A patch is the **recipe**, not the
audio: the seeds of the phrases, the sounds, the lengths, the levels, speeds, pans and macros. Loading one prints it
again in one pass. The patch you were on is kept too, and printed at power-on. Saved patches and settings are kept
through every update.

## 15. How the tape works

Each track is about 8 seconds of mono tape at 16 kHz, stored as 4-bit ADPCM in short blocks so it can be read forwards,
backwards and at any speed. The synth's notes stop at the loop's end and their tails are folded onto the loop's start,
so the loop has no seam. A play head reads each track a few milliseconds behind the record head while it prints (as a
real tape deck's playback head sits after its record head), so you hear the print as it happens and it carries
straight on into the loop.
