# Wavers

A generative tape-loop machine for the M-VAVE FM-1, in the spirit of Reels on Norns and Eno's tape loops, built on
[fm1-base](https://github.com/charlesvestal/fm1-base) (a git submodule in `base/`, as After Images has it). The fourth
of TheGrizard's FM-1 firmwares, made to sync with [After Images](https://github.com/TheGrizard/After-Images),
[Expectation Reality](https://github.com/TheGrizard/Expectation-Reality) and
[Bubble Gardens](https://github.com/TheGrizard/Bubble-Gardens). Reuse their approaches rather than reinventing them.

## Direction from the owner (December 2026)

- Four mono tape tracks, each a recorded loop, panned into stereo. REC "prints" four new loops: a synth plays a
  phrase onto each track for one pass, in one key and scale, then the tracks loop from their recordings. Speed and
  reverse are true tape: varispeed moves the pitch with the speed, reverse is the audio backwards.
- The tracks' roles: 1 a low soft kick (its first downbeat at the very start of the tape) or, alternating, a low drone;
  2 a warm pad; 3 a simple melody (a FALL-type sequencer, a few simple notes); 4 a simple bass line.
- Tape memory: about 380 KB was the owner's figure (no reverb or echo: external effects); 4-bit ADPCM in short
  independent blocks, mono. **16 kHz** (the owner's choice on the demos: "the lower frequency tape sounds better").
  Lo-fi cassette character welcome. REC deals loop lengths that fit the memory at the tempo.
- MIDI sync: loops measured in clock steps; each track's length a whole number of steps. DRIFT 0: one shared length,
  locked. DRIFT up: each track stretched or shrunk apart (whole steps) so the rhythm disintegrates, polymeter-style but
  on the clock. DRIFT back to 0 realigns them at the next bar, smoothly. Track speeds are clock divisions. A followed
  clock's tempo change varispeeds the tape (option: reprint at the new tempo). MOVEMENT's wow and flutter wobble the
  pitch, never the timing.
- Controls: HOME K1-K4 the tracks' levels (pans dealt by REC, adjustable on a page); HOME held K1-K4 the speeds,
  quantised x2, x1, x1/2, x1/4 and the same reversed. Macros MOOD (global tape speed, clock-friendly steps when
  following a clock, a free sweep on INT), DRIFT, MOVEMENT (wow, flutter, chorus), AGE (bleed-through, softening: top
  rolling off, hiss, dropouts; glue: tape compression and saturation). REC prints four new loops; a held button + REC
  reprints one part. The keys play the chosen track's sound in the scale and can record onto it (replace, or
  sound-on-sound with the old fading by AGE).
- Saving: the recipe, not the audio (seeds, phrases, sounds, lengths, notes played on the keys, settings). Loading
  reprints the tape in one pass. Settings versioned with migration: nothing saved is ever lost.
- Sound: warm, worn, hypnotic (Music for Airports, Basinski, Boards of Canada, Reels); never muddy or clipped:
  level-matched (the owner asked for a pink-noise balance), a soft limiter, the bass mono and centred.
- Screen (the owner's sketch): concentric rings in the tracks' colours on black, the centre black; each ring a track's
  tape loop, cut by a thin black line at its loop point that stays within its own ribbon. At DRIFT 0 the four cuts
  are one vertical line at 12 o'clock. Clockwise forwards, anticlockwise reversed. MOVEMENT: the rings wobble and
  overlap. DRIFT: each ring's width its loop's length. AGE: the rings wear into small dots (never pixelated), the
  colours bleeding into each other.
- Sync and MIDI as After Images v3.10: clock INT/IN/OUT/THRU over USB and TRS, Bluetooth MIDI OFF / FIND ME / HOST
  (After Images' BLUETOOTH page), notes out on channels.

## Working rules

- Build and test in the host simulator before every push. The device build only runs on GitHub when the owner
  publishes a release.
- To release, give the owner the link https://github.com/TheGrizard/Wavers/releases/new?tag=vX.Y with the next
  version number and remind them to leave pre-release unticked. After they say "published", check the firmware build
  and the install site runs with `gh` and tell them they passed.
- Never post, comment on or close GitHub issues without asking first.
- Performance must be 100% perfect: no clicks, crackles, dropouts or CPU spikes. Measure in the simulator rather than
  guess, and say honestly if something is only proposed and not yet in the code.
- Saved patches and settings must survive every update.
- When a change affects how it sounds, render audio examples the owner can listen to before committing to it.
- Keep the manual, README and site up to date with every feature.
- Explain things in plain words; the owner is a musician, not a programmer.
