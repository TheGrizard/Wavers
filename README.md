# Wavers

A generative tape-loop machine for the M-VAVE FM-1, in the spirit of Eno's tape loops, Basinski and Reels on Norns.
Press REC and a synth prints four loops onto 4-bit tape (a soft kick or a low drone, a warm pad, a falling melody, a
simple bass line); then they loop from the tape, with real varispeed and reverse. DRIFT pulls the loops apart on the
clock, MOVEMENT wobbles them, AGE wears them down. Made to sync with
[After Images](https://github.com/TheGrizard/After-Images), [Expectation Reality](https://github.com/TheGrizard/Expectation-Reality)
and [Bubble Gardens](https://github.com/TheGrizard/Bubble-Gardens).

**[Install it](https://thegrizard.github.io/Wavers/)** · **[User guide](app/docs/MANUAL.md)** ·
[Play it in your browser](https://thegrizard.github.io/Wavers/emu/)

![Wavers on the FM-1's screen](docs/screen.png)

## Controls

| | |
| --- | --- |
| K1-K4 | the tracks' levels (kick or drone, bass, pad, melody); HOME held: their speeds (x2, x1, x1/2, x1/4, reversed); HOME held + the bottom four white keys (lit): mutes; HOME + REC: the chosen track's played notes cleared |
| REC | four new loops in a new kind of tape (AIRPORT, BOARDS, PULSE, LULLABY, DUB, HAZE, CHORALE, MACHINE); held: new phrases; SEL + REC: the chosen track anew; EDIT + REC: its sound alone; ENV + REC: new pans; FX + REC: new effects; LFO + REC: new MOVEMENT and AGE characters; SEQ + REC: new drift lengths |
| GLO | SPEED (the tape's, through a stop into reverse), MOVEMENT, AGE, DRIFT; again: key, scale, loop, tempo; again: SPEED's STEPS (FREE, NOTES, OCTAVES, FIFTHS), PRINT (NORMAL, LONG, LONGER), OVERDUB |
| EDIT | the chosen track's sound (38 engines: After Images' and Bubble Gardens'), ENTROPY and how it plays (PLAYS); a third time: GLIDE; SEQ: the drift lengths; ARP: MIDI clock, USB audio (MIX, or CLEAN without the reverb and echo), Bluetooth |
| FX | each track's reverb send (past halfway: all reverb); again, its echo send; again, SPACE: reverb type (ROOM, HALL, SHIMMER, DARK), SIZE, echo type (TAPE, PING-PONG, DUB, REVERSE), TIME (1/16 to 1/2, triplets too) |
| ENV | every track's pan, on one page |
| LFO | MOTION: WOW, FLUTTER, CHORUS, DRIFT DOES (lengths, level and pan, or both); again, WEAR: BLEED, DULL, NOISE, GLUE |
| PLAY | the tape winds down / spins up |
| keys | white: the chosen track's sound in the scale, through its effects, in tune with the tape's SPEED; with OVERDUB on, what you play over a loop is printed onto that track with its phrase (each pass in place of the last, or added to it with SEL held; OVERDUB off, SEL held overdubs too); black: the bass's, pad's, melody's reverb thrown in (held, as hard as you strike, full wet at full, fading back over a bar); SPEED down / up a step (in its STEPS; HOME held + either, back to x1); their echo thrown in; the loop's first HALF, first QUARTER (latching: taken up at the loop's start, lit while on; let go, it plays on from where it is); FREEZE latching into a drone |
| SAVE, ALGORITHM | sixteen patches, kept as recipes and printed again when loaded |

## How it works

- Four mono tracks of 16 kHz tape, 4-bit IMA ADPCM in independent 64-sample blocks (read forwards, backwards, at any
  speed), taking all the RAM nothing else uses. A record head prints the synth (After Images' voices, Expectation
  Reality's kick) from the next bar line; each track's play head trails it by 10 ms, so the print is heard as it
  happens. The tail is folded onto the loop's start: no seam.
- Each loop is a whole number of clock steps. Speeds are clock divisions; a followed clock's tempo varispeeds the tape
  (or reprints it). DRIFT stretches and shrinks each loop by whole steps; splices, seams and realigning are crossfaded.
- After every print the four tracks are pink-noise balanced (measured in octave bands); the bass is mono below 120 Hz;
  a soft limiter at -1 dBFS.
- Two cores: two tracks each; the tracks run at 22.05 kHz and the mix is brought up to 44.1 kHz by a halfband filter.

## Building

`./build.sh --host` builds the simulator, `sh tests/run_tests.sh` runs its checks (any compiler warning in the app
fails them), `make -C app/tools` the desktop renderer (`app/tools/render SCENE SECONDS OUT.wav`). The firmware is built
and attested on GitHub when a release is published. Built on [fm1-base](https://github.com/charlesvestal/fm1-base)
(a submodule in `base/`). Licensed MPL-2.0.
