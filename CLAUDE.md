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

## The design as built (v0.1-v0.2, December 2026)

- `app/dsp/tape.c`: four tracks of 16 kHz IMA ADPCM, 64-sample blocks of 35 bytes, each with its first sample and step
  (independent: any direction, any speed), a 4-block decode cache per track, Hermite reads. The tape is every byte of
  RAM nothing is linked into: `ram_layout = "packed"`, `_pool_end .. _sram_end` less 8 KiB (`app.c tape_mem`); the
  v0.1's device build: SRAM 146,140 B used of 475,136, free 328,996 B, so the tape 320,804 B: 9.2 s a track (3 bars at
  80 BPM). The simulator and tools/render use the same. Watch build.py's "SRAM ... free" note on each release: anything
  added to RAM comes out of the tape.
- The record head (`print_track`, per track, either core): anti-alias, resample, tape saturation, encode; the tail
  (2.5 s) folded onto the loop's start (decoded, added, encoded again) so the loop has no seam; AGE leaks the old
  recording under the new (`bleed`). The play heads trail it by `TAPE_LAG` (10 ms) and are `locked` (x1, the
  recording's loop, no wow) through the first pass and the fold. While printing, each track is level-matched as it
  goes; at the end the pink balance (`print_end`: octave bands 63 Hz-4 kHz, PINK_TILT -1 dB/oct, each track within
  -9/+6 dB of the others' middle).
- The play heads (`tape_track`, at HR = 22.05 kHz): speed with the reel's inertia (~20 ms), wow and flutter displacing
  the read point (never the timing), a tone filter following the speed and AGE, DC blocked, dropouts, hiss; splices
  (40 ms equal power, one at a time) for DRIFT lengths, realigning and far clock corrections; loops longer than the
  recording run on into its start, the seam crossfaded (`TAPE_SEAM` 50 ms). `tape_steer`: each block the head is
  nudged (at most 3%, 6% when far) towards where the clock says (`engine.tp`), or spliced if 0.25 s off. `tape_mix`:
  levels x pans (constant power) x balance, AGE's crosstalk and glue (saturation, a slow 2:1 bus compressor), MOVEMENT's
  chorus, the sides high-passed at 120 Hz (bass mono), then a 31-tap halfband up to 44.1 kHz and a soft clip.
- `app/dsp/engine.c`: the clock in steps (sixteenths), single precision only (the FM-1 has no doubles: the build
  refuses soft-double), wrapped by 1536 steps. A print starts at the next bar line (`porigin`): the printed tracks dip
  out over 30 ms first, the synth starts 10 ms early (`psmp`), the heads start exactly on the downbeat (`tape_start`
  `wait`). One track can be printed while the others play (SEL + REC, a sound edit). STOP winds the tape down (the
  ratio to 0 over ~0.5-1 s, then a fade), PLAY spins it up from the top (~0.15 s). MOOD (`mood_speed`): x1 at 50, x2 at
  100, through a stop at 25 to -x1 at 0; quantised to -1, -1/2, -1/4, 1/4, 1/2, 1, 2 when a clock is followed or led.
  A followed clock's tempo varispeeds the tape (`T.ratio`), or TEMPO MOVES REPRINT prints again after 2 s settled.
- `app/dsp/patch.c`: the Patch (128 bytes: seeds for phrases, sounds and DRIFT lengths; key, scale, bars, tempo; kick
  or drone; levels, pans, speeds; the macros; DRIFT 100's lengths; the sounds; `ext[64]` spare, `ext[60..63]` each
  track's phrase salt for SEL + REC). Phrases from the seed: kick on beats 1 and 3 (downbeat at the tape's start), or a
  drone (root and fifth held); pad chords a bar; FALL melody cascades; bass root, fifth or octave. Track 1's kick is
  Expectation Reality's `drums.c` (808/THUD/TAPE, renamed DRUM_* beside After Images' engines, behind `kick.c`).
- The browser emulator (the site's) compiles app.c into one file with base/web/emu/emu_web.c: no file-scope name of
  ours may meet one of its (v0.1's `ring_r` did; the site failed). tests/run_tests.sh checks it with clang.
- MACROS (GLO): K1-K4 SPEED (the owner renamed MOOD), MOVEMENT, AGE, DRIFT (DRIFT on the right, as the siblings'
  MOOD, ACTIVITY, EVOLVE, DRIFT); CC 20-23 the same order. The Patch field is still `mood`.
- v0.2 (the owner: "all coming out sounding quite similar"): wider sound families per role, each sound's WEIRD and
  sweep dealt; how each track plays (`EXT_STYLE`: kick 1 AND 3 / FOUR / HALF TIME / HEARTBEAT / DOTTED; drone ROOT
  FIFTH / OCTAVES / LOW AND HIGH / FOLLOWS; pad HELD / STILL / PULSE / ARPEGGIO / SWELLS; melody FALL / RISE / SPARSE /
  ARPEGGIO / MOTIF / WANDER; bass ROOT FIFTH / PEDAL / PULSE / WALK / SYNCOPATED / SPARSE), TRACK 2's PLAYS knob; 8 more
  chord progressions (`EXT_PROG`), the melody's octave (`EXT_MOCT`), 58-96 BPM. All in `Patch.ext`, zero meaning
  v0.1's: a v0.1 patch makes the same notes and sounds (checked on 200 random patches against v0.1's patch.c).
- The screen's colours: `WV_PALETTES` (10; 0 the owner's sketch), a new one each REC (`EXT_PAL`), crossfaded as the
  new print's synth starts. A print winds its rings on from 12 o'clock behind a white record-head line (`ui_rec`).
  AGE's dots (the owner: "destroys the visuals too much"): from AGE 45, the solid dimming to no less than 40%, a
  quarter of the dots worn at most.
- A track silent at a print's start (its first note later) still moves its head (v0.1 froze it: the melody was late
  through the first pass, then spliced into place).
- v0.3 (the owner's): a REC that prints sets SPEED (`mood` 50) and the tracks' speeds back to x1 (only the chosen
  track's for SEL + REC): the print plays on at its own pitch, no jump at its end. DRIFT kept.
- The keys (the owner's): white keys the melody's sound in the patch's scale (16 degrees from 72 + key; OCT- / OCT+),
  `engine_key(on, trk, note, vel)`, 8 key voices each mixed at its track's pan and level; a note's up releases a voice
  whose `hold` is running (v0.1-v0.2 matched `rel == 0`: a key held past its attack rang 30 s). The black keys
  (owner's layout, left to right): each track's DOWN (x1/2) and UP (x2) in pairs (both of a pair: reversed), then STOP
  (the tape braking: `Track.glide` 0.0004, spinning up at 0.0011), WOBBLE (MOVEMENT full), SCATTER (DRIFT full), held
  (`Engine.fx`, `FX_*`). While held a head isn't steered; let go, once its reel is back to speed it's spliced to the
  clock's place (`resync`, `tape_jump`); the clock's place (`tp`) goes on at the speed without the effects
  (`base_spd`). SCATTER let go with DRIFT at 0 realigns at once. MOVEMENT glides (~90 ms, `Track.mv`, `ch_mv`) and the
  chorus always runs: a jump in MOVEMENT (WOBBLE) clicked before.
- `app/app.c`: Bubble Gardens' app made over. Settings v1 (`SET_MAGIC` "WAV1"), 16 saved patches, history of 12.
- Measured (callgrind on tools/render, MOVEMENT and AGE 100): playing ~34 M instructions a second; printing adds
  ~58 M (the synth) and ~27 M (the record heads) for one pass, split over the two cores. Device % unmeasured yet.
- v0.3, the FX pages (the owner's: B_FX, `PG_MOTION`/`PG_WEAR` at the end of the page enum): MOTION WOW, FLUTTER,
  CHORUS, DRIFT DOES; WEAR BLEED, DULL, NOISE, GLUE. Kept in `Patch.ext` 18..25 by `patch_char` (stored v+1, 0 = 50,
  the v0.2 sound) into `Tape.k_*` (x2 at 100). DRIFT DOES 0 lengths, 100 each track's level (x2^±) and pan wandering
  (a new target every 3-9 s; kick and bass kept near the centre), 50 both at full; new patches 50, old ones 0. HOME
  held + the bottom four white keys toggle `ext[EXT_MUTE]` (26), faded ~23 ms in `tape_mix`. The macro black keys'
  strength (`Engine.fx_amt`) from `touch_vel` (they're on the top row: velocity from the probe, no pressure): MOVEMENT
  or DRIFT pushed that fraction of the way to full; STOP brakes quicker. FX_WEAR is in the engine, not on a key.
  tests/fx.txt.
- v0.4 (the owner's, all at once): the controls' order kick/drone, BASS, PAD, MELODY (`app.c ORD[]`, `slot_of`: HOME
  knobs and panel, LENGTHS, the black-key pairs, the mute keys, the rings outside in, SEL; the tracks keep their
  numbers inside, so patches are unchanged). The speed keys step and stay (a press = HOME held + K's step, on into
  reverse); STOP's key gone, WEAR (AGE) on it: WOBBLE, WEAR, SCATTER (`fx_amt` 1, 3, 2). A track's speed changed
  (`Engine.last_spd`) is spliced back to the clock once its reel's there (`resync`), not steered for seconds. HOME held
  lights the bottom four white keys (muted ones `plat_lights_mid`). Palettes bolder, four far-apart hues each. AGE's
  look (no dots): `draw_rings` per 2 px cell, soft disc edges (1 + 8 AGE^2 px) pushed by a value noise (`wnoise`), from
  72 soft black holes; under AGE 8 the old crisp spans. The melody's register: `EXT_MREG` (27) folds notes over D6 (86)
  down (new deals; old patches keep theirs). The pink balance weights 1/2/4 kHz +1/+3/+4 dB (`LOUD_DB`) and may give a
  track a top cut (`Track.shelf_db`, 0..-9 dB from ~1.5 kHz, a one-pole shelf in `tape_track`). Glide: `EXT_GLIDE`
  28..31 (0 none; dealt to melody 45%, bass 35%), `voice_glide` (the pitch sliding, `pg_k`), the print playing a note
  that comes while the last sounds as a slide (`pv_last`); TRACK 3 (EDIT x3): GLIDE, REVERB, ECHO sends.
- The space (v0.4, `app/dsp/space.c`): After Images' 8-line FDN reverb at HR/2 (11.025 kHz, 16-bit, lines 0.35 of
  AI's) and a tape echo (a 16-bit line at HR/2, 1.2 s; repeats high- and low-passed and saturated; L at the time, R at
  1.5x; the time glides, bending the pitch). In `tape_mix` after the glue, before the bus squeeze; sends post-fader
  (`snd_rv`, `snd_ec` from `EXT_RVS` 32.., `EXT_ECS` 36..), SPACE page (FX x3): REVERB 40, SIZE 41, ECHO 42, TIME 43
  (`ECHO_STEPS`: 1, 2, 3, 4, 6 steps); defaults by `patch_char` (old patches get them too). Memory 39,244 B out of the
  tape (v0.4 device: free 285,300 B, the tape 277,108 B; host `tape_ram` 277,100: 7.9 s a track); callgrind ~11 M instructions a second (playback was ~34 M).
- v0.5 (the owner's): FX the reverb sends (`PG_RVSEND`, `where` 3 by `ORD`), the echo sends (`PG_ECSEND`), then SPACE
  (`page_rank` orders a button's pages; the enum and the tests' page numbers kept); MOTION and WEAR on LFO; TRACK 3
  GLIDE alone. REVERB is a mix: up to 50 the sends as dealt (`RV_W` 0.5 at 50), past it every send pushed to full and
  the dry faded (equal power, `rv_dry`), the return made up to the dry's level (`env_dry`/`env_wet`, `Space.ret`). REC
  deals the mix 15-49 and sends at most 50. The white keys play the chosen track (`ui.sel`, `key_trk`; kick 57, drone
  and bass 36, pad 60, melody 72); the keys' notes muted with their track and into the space by its sends (decimated
  [1 3 3 1]/8 into `Tape.key_rv`/`key_ec`, a block late). The speed keys a performance (`engine_perf_speed`,
  `Engine.poff`): back at the shared loop's start a bar or more after the last press, the reel easing (`pret`, glide
  0.00018), the head's place set as if never moved and spliced once there. WOBBLE/WEAR/SCATTER `fx_env`: up in ~0.1 s,
  down over a bar. SPEED fully left -x2 (25-50 as before; -2 in the quantised set). The kick 3 dB over the balance
  (`Tape.lift_db`). AGE's sound: the top `1 - (0.45 a^2 + 0.47 a^4) DULL`, down to 500 Hz; hiss `0.0007 a^2 + 0.0026
  a^4`. AGE's look (v0.5b, the owner's: "just blurry, blend everything together"): only the edges' softness, 1 + 16
  AGE^2 px, on a 2 px grid eased per pixel; no fading, no wear, no holes (`wear`, `rag` 0, `wnoise` unused then). Track pages: four track blobs by the name, no page dots.
- The tape's grain (v0.5, the owner's "faint crunchy aliasing"): each ADPCM block had started afresh at its exact first
  sample, the error jumping back every 64 samples: a 250 Hz buzz and sidebands on every bright sound (a 3.3 kHz tone:
  -4.8 dB of junk). Now the encoder carries its value and step block to block (`rpred`/`rstep`, the fold its own
  `fpred`/`fstep` from the loop's end): -18.5 dB, the format and decoder unchanged. Also the record top 5.3 kHz (was
  6.9), the play heads' top a 4-pole Butterworth at 0.31 x 16 kHz x speed, and the space's sends low-passed at 3.8 kHz
  before its half rate (aliasing there was audible). A lookahead encoder was tried: +0.3 dB once the blocks joined,
  not kept.
- v0.6 (the owner's): SPEED's STEPS (`EXT_SPDQ` 44: 0 FREE as before, 1 NOTES semitones, 2 OCTAVES; `mood_speed(mood,
  quant, mode)`), on GLO's third page (`PG_TUNE`: STEPS, SPEED). FREEZE in SCATTER's key place (latching:
  `engine_freeze`, `frozen`/`frz_rel`; `tape_freeze`: each head round `frz_a`, 0.45 s of tape, returned by a 160 ms
  splice (`splice_n`) jittered by up to 12%; the kick (not drone) muted while frozen; not steered; pressed again, let go
  at the shared loop's start with every head resynced). The freeze's splice is done before the sample's reads (after
  them it counted the old head twice: +23 dB clicks). EDIT + REC the chosen track (as SEL + REC); FX + REC
  `patch_roll_fx` (sends, REVERB 15-49, SIZE 20-90, ECHO 10-60, TIME), nothing printed. v0.5's device build: free
  281,540 B, the tape 273,348 B (host `tape_ram` 273,300, render KB 267). SCATTER (`FX_SCATTER`) stays in the engine,
  on no key.
- v0.6.1: the crash at every start (the owner's photo: SAFE MODE, PC 0201CF8C = `tape_mix` + 2, its prologue): the
  render runs in the audio interrupt (`fm1_alnk0_irq`), on the interrupts' stack (~7.9 KB, the most `irq_stack`
  allows). v0.5 put 3 KB more of buffers on it (the keys' sends) beside the keys' 4 KB: it overflowed as `tape_mix`
  began. Now the keys' tracks use `pbuf` (free once the tracks are printed), the sends and `tape_mix`'s `hl`/`hr`
  are static. Rule: no block-sized arrays as locals on the audio path; check with `stack_check = true` (a debug branch's
  CI run: the JieLi toolchain isn't reachable here) and name a crash's PC with `nm` on the CI's ELF.
- v0.7 (the owner's): PANS on ENV (`PG_PANS`, `where` 3 by `ORD`); the TRACK page's K4 ENTROPY (After Images' name for
  the voices' `weird`: `ext[EXT_WEIRD + t]`, 0-100, printed again on a change; nothing on the kick's drums).
- v0.8 (the owner's): SPACE's knobs types, not levels (`EXT_RVTYPE` 45: ROOM, HALL default, SHIMMER, DARK;
  `EXT_ECTYPE` 46: TAPE default, PING-PONG, DUB, REVERSE; `space_types`); EXT_REVERB/EXT_ECHO (40, 42) no longer read.
  Full wet per track: a reverb send past 50 fades its own dry (`Tape.rv_dry[i]`, equal power; the return made up by
  the furthest send's push). SHIMMER: After Images' shifter (two heads a direction, 46 ms, Hann) on the reverb's last
  output at its half rate, +12 (and a quarter -12) fed back at 0.3 with a limiter (`sh_env`). Echo: PING-PONG taps d
  (L) and 2d (R), fed back from R; DUB fb 0.72, darker, drive 1.8, wow 9; REVERSE four Hann heads reading backwards
  over windows of d. Echo times (`ECHO_STEPS`, floats, sixteenths): v0.7's five kept at 0-4 (1, 2, 3, 4, 6), then 4/3,
  8/3, 5, 8; `ETIME_ORDER` the knob's shortest-first order. FX + REC deals types, size, time, sends. FREEZE smoother:
  grains of 0.75 s from +-0.6 s around the freeze point, 0.55 s crossfades. AGE's look on a 4 px grid once its edges
  are soft (s >= 6), the waver only when MOVEMENT wavers (the owner: "laggy when AGE is up").
- v0.9 (the owner's): the speed keys step and stay again (`set.cur.spd`, as HOME held + K; the owner: "should move to
  the new speed and lock it"; `engine_perf_speed`/`poff` no longer used by the keys). Only WOBBLE, WEAR (and FREEZE's
  release) come back. Found on the way: `tape_steer`'s correction scales the head's speed (`inc0 * (1 + corr)`), so a
  reversed track's was the wrong way round: it drifted (~12 ms a second at -x1/2) until the quarter-second splice. Now
  signed by the direction and divided by the speed (at most 3%, 6% far, of the speed).
- v0.10 (the owner's: "effects ... not added to the stuff I play on the keyboard"): the keys go through their track.
  `engine_block_begin` starts the key events; `engine_block_track` renders track i's key voices (and live kicks) and
  decimates them ([1 4 6 4 1]/16) into `Track.kin` (HR), `kin_on` until their tail is gone; `tape_track` gives them
  AGE's top as at x1 (`ktone`) and the dropouts into `kout` (also on a track silent so far); `tape_mix` adds `kout` at
  their own gains (`kg_l/kg_r`: 0.55 level^2 pan mute, not the balance or the fade) before the glue: sends, full-wet
  dry fade, chorus, glue and bass-mono all on them. Not the speed or the wow. The old key sends path (`key_rv/key_ec`)
  unused. render KEYTEST=1 (silent tapes) / 2 (over the tape) / 3 (a phrase in the key from 10 s).
  The keys follow the tape's tuning (the owner's, v0.10): `Engine.key_st` semitones = 12 log2(|mood_spd| clamped
  0.25..2 x bpm/print_bpm), eased ~20 ms, held while stopped; each note keeps the octave nearest at its start
  (`kv_oct`) and bends by `Voice.pm` (otherwise unused in Wavers) each block; the live kick's pitch at its start.
  Measured: NOTES +2/+3, -8 (folded to +4), FREE 57 +1.68 exactly as the tape.
  Bubble Gardens' sources as voices (the owner's: "take any sound engines ... which we don't have"): E_PING, E_BUBBLE,
  E_BITS, E_SCANNED, E_CHAOS, E_GRAINS, E_LOGIC, E_TERRAIN at the enum's end (saved patches' engines unchanged); TONE
  their SHAPE, the variant from the seed; GRAINS on octaves and fifths (a voice has no scale); their state in a union
  with `ks` (Voice's size unchanged); PING's ring-out zeroed under 1e-9 (denormals: 8.9 ms a second before, ~1 after).
  In the families: drones +CHAOS/SCANNED/GRAINS/TERRAIN, pads +SCANNED/GRAINS/TERRAIN/CHAOS, melodies +PING/BUBBLE/BITS/
  LOGIC/TERRAIN, basses +PING/LOGIC/BITS (new deals only). Not taken: their cross-modulation (Wavers' voices are one
  source each). tools/render ENG=track:engine.
  The screen (the owner's: "play heads not that smoothly rendered", "pixely round the edges"): rings drawn with
  coverage (`aa_disc_row`: a solid run each half, the edge's pixels blended by `cv_blend` on `cv_px`, the waver's edge
  worked out per pixel near it) while AGE's softness s < 4 (AGE < ~43), the grid blur above; the cuts and the record
  head `aa_line` (2.2 px, sub-pixel). Frames every 30 ms (was 40). callgrind: draw_rings 1.5 M instructions a frame at
  the default AGE 20 (the grid path's 4.6 M before).
  v0.10's device build: free 274,000 B, the tape 265,808 B (host `tape_ram` 265,800, render KB 259).
  Glide dealt 1-5 (34-50 ms, the owner's: no more than 50 ms dealt; was 10-89, 70-386 ms); saved patches keep theirs.
- v0.11's bug sweep (the owner's "deep bug sweep"; four random 3-minute sessions in the simulator, stepped and spiked
  samples hunted, tools in /tmp only): a print's start clicked (`tape_start` now empties the play filters: they held
  the dipped-out tape, back at full gain on the downbeat); PLAY while a print waited or ran threw the heads to the top
  at full level (a print running goes back to waiting; one waiting with the old tape still audible starts the clock
  just before the bar, as at power-on); the print's glide skipped the sounding voice's samples before the slide in that
  step (rendered first now); a stolen print voice (all four busy) was the next in turn, however loud (a pad's release
  cut at up to -15 dB: now the quietest, faded out over the samples before the new note; the keys the quietest too);
  a key held as HOME went down rang 30 s (`ui.key_on`: released whatever's held); CC 20-23 never marked the patch
  changed (`cc_moved`); USB AUDIO's CONTROL switched stepped the level (the gain carried across); the keys' `kout`
  replayed stale samples through a print's wait; one out-of-range value threw every saved patch away (`patch_fix`
  brings each back into range); `Kick` 2,560 B to 1,696 B (`Hit` is 1,644: 3.5 KB back to the tape).
- v0.11's manual rebuilt in Bubble Gardens' shape (22 sections, a page each with its knobs' table and picture, the
  sounds' table, REC's table, MIDI reference, keeping it safe, troubleshooting, words); its new pictures copied by hand
  from the tests' shots and /tmp scripts (usb, select, rec, keysoct). GitHub Pages refuses more than ~10 deploys an hour
  ("Deployment failed, try again later"), and a refused one can leave the live site half copied (v0.10's blank
  installer, "not an FM-1 package (too short)"): every push touching app/** rebuilds the site, so between releases push
  with [skip ci] in the message, and fix a broken site by re-running "Install site" once (a fresh gh-pages commit).
  v0.11's device build: free 277,440 B, the tape 269,248 B (host `tape_ram` 269,200, render KB 262). The release's tag
  sat on a [skip ci] commit, so its build never started (run by hand: `gh workflow run release.yml --ref v0.11`).
  Rule: before giving the release link, the last commit on main must not carry [skip ci] (a commit touching only
  CLAUDE.md, outside app/**, rebuilds nothing).
- v0.12 (the owner's pick of four AGE looks shown as simulator GIFs: sun-bleached, print-through ghosts, dropout
  smudges with grain, worn grooves; "print through ghosts the best, I don't like the others"): `draw_rings` is the AA
  path always (softness 1 + 3 AGE^2 px; the v0.5-v0.11 grid blur gone), each ring a ghost (`ghost_row`: its disc ro +
  1.5 + 4 AGE, soft 2 + 3 AGE px, at 0.55 AGE x (0.4 + 0.6 BLEED/50) opacity, centre drifted (1.5 + 5 AGE) px round a
  slow circle, its waver lagging) drawn after the ring outside it and before itself, only from where its own ring stops
  covering it. callgrind ~3.2 M instructions a frame at AGE 75, MOVEMENT 40 (the old grid's 4.6 M at AGE 20).
- v0.13 (the owner's): SPEED on NOTES a semitone a click ("I thought it would just be transposing by a note": the FREE
  curve below x1 is linear, a click there over a semitone, -12 and -24 had no place), on OCTAVES an octave a click:
  `EXT_SPDPOS` 47 (place + 1; 0 = from mood, so v0.6-v0.12 patches keep their speed), `patch_speed`, `spd_pos_*`,
  `mood_of_speed` (the bar, and FREE taken up near it; STEPS switched takes up the nearest place); CC 20 picks the place
  end to end; REC sets it back to 0. The kick was tuned for Expectation Reality's drums wrongly since v0.1: they tune
  from note 60 (`semis(note - 60)`), the print gave 33 (its body at 8-14 Hz, 92% of its energy under 20 Hz, the owner's
  "virtually inaudible"); now 60 (body ~46-50 Hz) and the keys' kick note + 3. REC also deals the SPACE page
  (`patch_roll_fx`) and the LFO pages (`patch_roll_lfo`: each part 15-80 round 50, DRIFT DOES mostly BOTH); LFO + REC
  (`ROLL_LFO`) those alone. EDIT + REC (`ROLL_EDIT`, `patch_roll_edit`): the chosen track's EDIT pages only (sound,
  tone, weight, entropy, sweep, attack, release, style, glide; a kick stays a kick), its salt kept; SEL + REC still the
  whole track. ENV + REC (`ROLL_PANS`, `patch_roll_pans`). SHIMMER rebuilt (the owner's "really cheap"): the shifter
  moved from the reverb's half rate (its octave up past 5.5 kHz folded back, out of tune) to the full rate after the
  reverb's output (`SP_SHIM` 2048 at HR, +2 KB from the tape), its input low-passed at 4.5 kHz, three Hann heads a
  direction over 82 ms (two over 46 ms fluttered), L and R a sixth of a window apart, heard at 0.55 on top of the
  reverb and fed back at 0.4 through `aa_c` (`sh_acc`) into its input. The echo full wet as the reverb (the owner's):
  an echo send past 50 fades the track's dry too (`rv_dry` the two fades multiplied), the echo's input made up by
  1 + 1.8 x the furthest push (`ec_push`, glided `ec_now_push`). FEEDBACK (`EXT_ECFB` 48, + 1; 12 o'clock the type's
  `FB[]`, left to 0, right to 0.92) on a new FX page REPEATS (`PG_REPEATS` 17, after SPACE by `page_rank`); dealt
  35-70 by `patch_roll_fx`.
  Then (the owner's, still v0.13): the reverb and the echo's settings apart (FX: REVERB SENDS `PG_RVSEND`, REVERB
  `PG_SPACE` TYPE/SIZE/LOW CUT/HIGH CUT, ECHO SENDS `PG_ECSEND`, ECHO `PG_REPEATS` TYPE/TIME/FEEDBACK/LOW CUT; `page_rank`
  200-203; the enum's numbers kept); `K_HZ` (`cut_hz`: 12 o'clock as before, reverb low 30 Hz-140-1.2 kHz, high 400 Hz-
  4.5-5 kHz, echo low 30 Hz-110-1.5 kHz; `EXT_RVHP` 49, `EXT_RVLP` 50, `EXT_ECHP` 51; `space_cuts`). The reverb's
  return: a 4-pole Butterworth (`lp_c`, at the HIGH CUT) at the full rate in place of the one-pole: the half rate's
  images were -23 dB of the return (the owner's "top end aliasing"), now -57; SHIMMER's input 4 poles at 4 kHz. SIZE
  kept level (`sz_g` = sqrt(2 s / rt60), in tape_mix's `ret` under the full-wet make-up): was +12-14 dB from 0 to 100,
  now within 2 (ROOM 6). The echo twice as loud (`ec_amt` 0.7; its full-wet make-up 1 + 0.6 push). GLUE's dirt (the
  owner's "more dirt at the top end like overdriven tape"): per track, its sound pre-emphasised (+9 dB over ~2.5 kHz),
  driven by its own level (`gd_env`, quick up, slow down) into a biased rational tanh, two one-pole high-passes and a
  ~6 kHz softening (`gd_*`), added at 0.75 glue x level: 3-8 kHz +4.5 dB at AGE 70, +10 dB GLUE full.
- v0.14 (the owner's "despite the engines and different sequencers every loop sounds quite similar"): the causes found:
  REC moved the key a fifth each time (one tape after the next shared six of seven notes), every tape the same band
  (pad a triad a bar, a melody of eighths, a bass every bar), slow pads dealt to short-chord styles (inaudible), one
  bar at slow tempos. Now REC deals a kind of tape first (`EXT_FEEL` 52, `FEEL_NAME`, `FEELS[]` in patch.c: AIRPORT,
  BOARDS, PULSE, LULLABY, DUB, HAZE, CHORALE, MACHINE; never the same twice running; tempo kept: kinds near it x3)
  steering tempo (65-112, the slow kinds >= 65 so two bars fit), drone chance, scales, bars, how often the chords
  change (`EXT_HARM` 55: a bar / two bars / half a bar; `rt[8]` half-bar roots, `RT(step)`, identical for 0), voicing
  (`EXT_VOICE` 54: triad, sus2, sus4, 7th no 5th, open 9th, wide 10th; 3 notes so 4 voices never steal a held chord),
  swing (`EXT_SWING` 53: the and of a beat late by n% of a step, odd 16ths by half: `Recipe.swing`, print_synth), the
  pad or bass an octave up (`EXT_REG` 56), styles, engine lists (a fifth from the old whole family: `pick_eng`), tone
  offsets, the pad's attack, sends, reverb/echo types; each note's velocity +-7. New ways of playing, two a track,
  saved as bytes 8/9 (`style_of`/`style_raw`/`style_count`; bytes 0-7 wrap by the old count as before): kick LOOSE,
  ONE; drone CLUSTER, BREATHES; pad OFFBEAT, STABS; melody GHOST, BELLS; bass OCTAVES, HELD. Scales MAJOR, SUS PENT
  (NUM_SCALES 8). Progressions 9-16 (`PROGS3`: vamps, one chord). Any other key on REC. Echo sends dealt at most 50
  (past 50 the dry fades since v0.13). A short-chord pad style deals a quick attack in every kind. Old patches (FEEL
  0): phrases_make checked identical on 3000 random v0.13 patches (/tmp harness against HEAD's patch.c). REC's popup
  headed by the kind (DUB, NEXT BAR). tools/render REC=1 deals as the machine (FX and LFO pages too) and prints the kind.
  Found on the way (old bugs): three delay-line reads (the echo's EC_TAP, SHIMMER's heads, the chorus) wrapped a hair
  under 0 to exactly the line's length in float and read one past the end: a lone impulse (0.2 peak) into the echo
  every so often, worst with REVERSE; now masked.
- Releases: v0.12 and v0.13 were given as links but never published (GitHub's latest is v0.11); v0.14 carries them all.
  v0.14's device build: free 278,076 B, the tape 269,884 B (host `tape_ram` 269,800, render KB 263).
- v0.15 (the owner's: "jerky when MOVEMENT and AGE are up", "when printing ... the screen really glitches out and lags";
  device load ~43%): the screen measured with callgrind on the host (app_frame's instructions a simulated second, /tmp
  script toggling app_frame): default 210 M, MOVEMENT/AGE 100 377 M, and printing 412 M; ghost_row half of it (a root,
  a division and two sines per pixel across each ghost's whole band). Now: a ghost's inside (within r (1 - wa) - hs,
  outside rin) blended as one run (`cv_blend_run`); the wavering edge worked out every 8 px and drawn straight between
  (`EdgeWalk`, `ew_at`) in ghost_row and aa_disc_row; e - d as (e^2 - d^2) / 2e (no root a pixel). 154 / ~265 M.
  Pictures checked against v0.14's (mean difference 0.09 of 255). The tape not yet written while printing was a
  hard-edged, unwavering disc painted over the rings after them (the "glitch"): now each ring's own pixels take its dark
  shade between 12 o'clock and the record head (`VRing.prt/pux/puy/blank`, `WEDGE` in aa_disc_row), wavering and soft
  with it. Test hook `frames` (rings_drawn). FREE no longer forced to octaves by a clock (`eng.quant` 0: the owner's
  "FREE seems to be octaves"; v0.1-v0.14 quantised FREE whenever CLOCK was IN or OUT; OCTAVES does that now). REC (and
  REC held) sets MOVEMENT 30, AGE 20, DRIFT 0 as well as SPEED (the owner's "all the macros reset with a rec");
  SEL/EDIT + REC leave them. REC and REC held also set the four levels back to 80 (the owner's). tests/keep.txt.
  v0.15's device build: free 278,028 B, the tape 269,836 B (host `tape_ram` 269,800 still under it).
- v0.16 (the owner's: "the tape machine technique of playing the tape slower to get a longer recording time", "a glo
  menu for print speed", "a low pass filter on it to cut out the digital aliasing"): PRINT on GLO's SPEED page (K3,
  `K_TSPD`, `EXT_TSPD` 57: 0 NORMAL 16 kHz as before, 1 LONG 8 kHz, 2 LONGER 5.333 kHz; `patch_tape_sr`,
  `patch_tape_mult`). TAPE_SR is now `tape_sr` (a global, tape.h), set only as a whole print starts
  (`print_synth_start`: every track dipped out; a mask-0xF print at another rate relayouts) or at `engine_init`;
  `engine_fit_s` at the patch's rate. A slower tape: the record's anti-alias eight poles Butterworth at 0.30 x rate (four
  biquads, `aa_c[4]`, `aa_n`; NORMAL's two at 0.33 unchanged), the play heads' top six poles (`tone3`). Record aliasing
  measured on clean saws (/tmp/var/lp/alias.py, the same filters and resampler in numpy): LONG -34..-44 dB to -55..-64,
  LONGER -37..-42 to -59..-65 (NORMAL as before, -42..-52: the steeper filter would give -49..-60, not applied). The
  playback's images already at the noise floor (-49.5 dB above the tape's Nyquist, either way). The pink balance's
  bands only those under 0.36 x rate (`nband`, `mix_nb`). Loops up to 8 bars (`patch_bars_fit`, patch_ok/fix, LOOP's
  arc /7); REC deals the kind's bars x the multiple (capped by the fit); the knob scales the bars by the multiple and
  reprints all. `PH_MAX` 40 to 128: four bars of PULSE or OFFBEAT chords (48 notes) had lost their last; the
  humanised velocities of notes past the old 40 from their own dice (`h2`), so a saved patch's other notes keep theirs
  (checked: 3000 random patches, every old note identical, only the lost ones added). `rt[16]` (eight bars of chords;
  identical under four). SPARSE and GHOST scale their counts past four bars. CPU: printing ~+3 M instructions a second
  (two more biquads a track), playing unchanged; a LONG print lasts twice as long. Host `tape_ram` 268,000 (render KB
  261) for the ~1.7 KB more RAM. tests/print.txt (hooks `tape_sr`, `loop_ms`). Renders: BOARDS and LULLABY at all three.
  v0.16's device build: free 276,392 B, the tape 268,200 B (host `tape_ram` 268,000 under it).
- v0.16.1 (the owner's: v0.16 "not getting any sound out of FM1 ... it works in browser"; "when it first powered up I
  got sound but now nothing", HOME's meters still; v0.15 fine): v0.16 made the tape's rate a file-scope float
  (`tape_sr`) read by `tape_track`/`print_track`, which run on the second core for tracks 1-2. Sound through the first
  pass (locked: no wow), silence once unlocked: the wow's displacement is MOVEMENT x depth x TAPE_SR, so a wrong rate
  read there made the read point garbage, NaN into the mix, all silent (the device turns NaN into 0; host and browser
  read the right value). Not reproducible off the device; the likeliest mechanism small (4-byte) globals not read
  right on the second core. Now the rate lives in the Tape (`Tape.sr`, set with the global by `tape_set_rate`),
  tape.c and engine.c read it through T / e->T (`#define TAPE_SR` re-pointed in each), mix_err takes its band count as
  an argument, and the other two small globals the second core's code read are gone from it (voice.c `g_voice_floor`
  -> `VOICE_FLOOR`; drums.c `drums_level_raw`, never set here). Host renders bit-identical. Rule: code that can run
  on the second core (engine_block_track and all it calls: voices, kick/drums, tape_track, print_track) reads no
  file-scope variable but tables filled at boot (g_sine); state goes in the structs it is handed. Also: turning PRINT
  sets SPEED, MOVEMENT, AGE, DRIFT and the tracks' speeds back, as REC (the owner's: the screen simple while a long
  print runs, which takes the load to ~90%).
  v0.16.1's device build: free 276,392 B, the tape 268,200 B, as v0.16.
- v0.16.1 still silent (the owner's: "a little blast of audio at power on and then its silent when printing with no
  levels on meters", on NORMAL too, v0.15 fine on the same FM-1, the browser fine). So the Tape.sr theory was wrong or
  not all of it. v0.16.2 puts app/ back exactly as v0.15 (6a8f8ce: dsp, app.c, render, tests, manual; PRINT gone for
  now) so the owner has sound. v0.16's PRINT work is in git (32e3236, 40f78b3) to bring back piece by piece, each
  piece on the FM-1 before the next. Not yet found what in it silences the device on NORMAL: candidates are the
  bigger structs (Track: aa[4][2], tone3; Tape: aa_c[4][5], aa_n, nband; Recipe: PH_MAX 40 -> 128, +1.4 KB in
  Engine), print_track's aa loop, print_begin's band loop, tape_track's rate branch.
- v0.16.3, a test build for the owner's second FM-1 (old board, also silent on v0.16.1: "started playing for a few
  seconds then clicked and went silent": at the first pass's end): v0.16.1's app/ (91289dd) with numbers drawn over the
  rings (`diag_draw`): the tape's rate, aa_n, nband, the second core (on / late / given up), per track its gain,
  gain_now, rms, this block's peak out, the first read x and wow d, NaN counts (read, after the tone, out:
  `Track.dg_n`), locked; the mix's peak and NaN blocks before the limiter (`dg_mixnan`), inc0, sps, the balances. The
  main FM-1 stays on v0.16.2 (v0.15's code).
- v0.16.3 on the main FM-1 (the owner's photo): it plays, every number healthy (no NaN, the second core on, gains
  fine, ~10 minutes of blocks). So v0.16.1 plus the numbers works where v0.16.1 went silent: layout- or timing-
  sensitive (the Track struct +24 B, tape_track's code, app.c's), not a wrong value. Ruled out on the host: ASan and
  UBSan over every test (v0.16.1's tree), gcc -Wall -Wextra on the dsp (clean). The owner asked to REC, SEL + REC and
  PRINT LONG on v0.16.3 to catch it with the numbers up. HOME held shows the speeds (no meters): by design.
- Branch `next` (from v0.16.2, i.e. v0.15's code; not on main yet): v0.17's USB AUDIO OUTPUT (K1: MIX, or CLEAN: the
  reverb and the echo out, `Engine.clean`, `set.usb_full` bit 1 as the siblings'; their sends 0 and every dry 1, glided,
  tails ring out; render CLEAN=1/2; tests/clean.txt), the meters in decibels (`meter_shown`: -42 dB..0) and behind the
  speeds when HOME is held.
- v0.17 (the owner's pick: "With PRINT, numbers hidden", told it might go silent again): main's v0.16.3 (PRINT, the
  diag counters in tape_track and app_render kept running) + branch next's CLEAN and meters; `diag_draw` only while
  HOME is held 3 s (manual 21: photo it if it goes silent). If it goes silent: v0.16.2/v0.16.3 are the fallbacks.
  v0.17's device build: free 276,276 B, the tape 268,084 B (host `tape_ram` 268,000 under it).
  On the owner's main FM-1: "It works!" (sound, PRINT, numbers hidden). The root cause is still unknown.
- v0.17.1 (the owner's "on some of the menus the text overlaps"): `app/audit_host.h` (host only, included twice by
  app.c: the FM-1's compiler has no stdio) records every `cv_text` box; `expect audit` (tests/layout.txt) walks every
  page x knob x value (turned and not, each track), HOME's panel, the popups at their widest and every patch name, and
  fails on texts closer than 3 px, off the screen or cut short. Found and fixed: SPEED's PRINT value (room 112 beside an
  empty knob, but centred on its own column) ran into SPEED's; REVERB's LOW/HIGH CUT values touched; MINOR PENT,
  MIXOLYDIAN, SYNCOPATED, PING-PONG, LEVEL+PAN cut at 9 letters (now two lines: at a space, after - or +, or `HYPH[]`);
  the info popup's LATE and NO SAVING moved to its title; popup lines too wide take a smaller font.
  v0.17.1's FM-1 build failed (`strcmp` in draw_panel_rows: the FM-1 has no C library; host and browser have one):
  `str_same` instead, and tests/run_tests.sh now fails on str* calls in app.c outside #ifdef PLAT_HOST. Released as
  v0.17.2 (v0.17.1's release has no files). v0.17.2's device build passed: free 276,276 B, as v0.17.
- v0.18 (the owner's): OVERDUB (GLO's SPEED page K4, `set.overdub`, settings: was `spare0`). `dub_key` (engine_block_begin,
  core 0) catches each key note while `dub_listens` (OVERDUB, playing, not frozen, |speed| > 0.05: the owner's "good for
  live": any speed, reversed, drifting) as a `DubEv` at the track head's place on the tape (`h.ip` mod len0, in 1/16
  steps of the recording), the note as heard less the tape's speed (`key_st - ko - 12 log2|spd x ratio|`: x2 an
  octave down), its length the tape it covered (x |speed|); reversed it goes on forwards from there (played back as a
  swell ending on its attack); a pass is a loop's length of time from its first note, or once round the tape if faster
  (`cap_s0[t]` per track; forwards, a note within `DUB_LEAD_S` 0.09 s of the loop's start lands on 0); `dub_keep` then keeps it in
  `dub` (in place of the last, or appended with SEL held: `dub_add`, `cap_add`; oldest dropped past `DUB_MAX` 48) and sets
  `dub_req`; the print starts at the next shared-loop start (`porigin` += k L0) with `pnodip`: no dip (`fade_t` kept),
  `tape_start_soft` (nothing stopped or locked: the head plays on at its speed, direction, drift and wow; `tp` not reset;
  where it crosses the edge of what's written, old/new or folded/not, `Track.ovd` + `dk_c` take the step out over ~2 ms;
  checked at x2, x1/2, -x1, AGE 70: no spikes or steps), its level kept (`Track.keepg`: no
  running gain), and `tape_xfade`: the first ~0.25 s (`xfb` blocks, `XF_BLK` 64) written as old x w + new x (1 - w), the
  pure new ADPCM'd into `Tape.xbuf` for the fold to add its tail onto (the synth starts cold: a ~25 dB, ~100 ms gap
  before). print_synth plays `pdub` (copied at print_synth_start) after the phrase's events (no swing on them). The ring
  isn't shaded dark while an overdub prints (`eng.pnodip`). HOME + REC: `engine_dub_clear(mask, 1)` (cleared in the
  audio's time, `dub_clr`; printed again); REC/REC held/history clear all, SEL + REC its track; EDIT + REC and sound
  knobs keep them. Saved: settings 2 (`SET_VER` 2): `dub_n[17][4]` + `dub_pool[384]` (4 B a note: pos 11 bits, len/2
  10, note 7, vel/8 4) for the playing patch [0] and each saved one [1+slot] (`dub_store`/`dub_fetch`/`dub_same`; the
  header's * counts them); settings 1 (v0.1-v0.17) brought forward in place (`SET_V1_SIZE`), checked with a v0.17
  flash dump; settings_load reads into `set` directly (its 2.2 KB `raw` copy gone). RAM: Engine +5.8 KB, settings
  +1.6 KB, raw -2.2 KB: the tape ~5.3 KB shorter (host `tape_ram` 262,800, render KB 256). tests/overdub.txt,
  overdub_speed.txt (hooks `dubnote`/`dubpos`/`dublen`, `tspdN`). Frozen with OVERDUB on, a key pops UNFREEZE TO OVERDUB.
  v0.18's device build: free 270,908 B, the tape 262,716 B (host `tape_ram` 262,700 under it).
- v0.18.1 (the owner's: v0.18 silent from power-on; the numbers' photo: every track's read finite, NaN after the tape's
  tone filters (`dg_n[1]` 9999), all four; printing ran): dsp.h's denormal whisper `dn()` was one file-scope float
  (`dn_v`, per file) that every svf_run and op_lp wrote, on both cores. Read wrong once on the second core (the units
  that misread shared RAM) it stays wrong for good (-NaN is NaN) and every filter in that file gives NaN: the same
  layout-sensitive silence as v0.16.1. Now each Svf and OnePole keeps its own (`w`, `dn_w`: anything but +1e-18 comes
  back as +1e-18, so it heals itself); the voices' four uses `v->lp.w`. A safety net in tape_track: a track's output
  NaN or over 1e6 empties its filters (`dg_heal`, H in the numbers). Renders bit-identical to v0.18. RAM ~0.55 KB
  (host `tape_ram` 262,000, render KB 255). Rule (the second core): no file-scope variable written on the audio path,
  in headers too (a `static` in a .h is one per file, still shared by both cores). The speed keys' popup names the
  track (BASS / SPEED X1/2; the owner's).
  v0.18.1's device build: free 270,348 B, the tape 262,156 B (host `tape_ram` 262,000 under it).
- v0.19 (the owner's: "an extra speed mode that is musical like circle of fifths ... so the jumps are easy to sound
  good"): STEPS FIFTHS (`EXT_SPDQ` 3, `NUM_SPDQ` 4; `% 3` was `% NUM_SPDQ` everywhere): 20 places (`spd_npos` 3), the
  tape at -24, -19, -17, -12, -7, -5, 0, +5, +7, +12 semitones (`FIFTHS[]`), reversed first (+12 at 0 to -24 at 9),
  then forwards; shown in semitones as NOTES. Every place puts the tape on the key's root, fourth or fifth: jumps as I-IV-V, each
  key sharing six notes with the original, so other gear in the key still fits (a true circle of fifths would wander
  through every key: not taken).
  FIFTHS with no place saved takes the nearest to mood's (`patch_speed`). tests/fifths.txt; render scenes `fifths` and
  `notesjumps` (the same walk on NOTES with clashing semitones, to compare).
  v0.19's device build: free 270,348 B, the tape 262,156 B, as v0.18.1.
- v0.20 (the owner's: "visuals a little bit laggy still when printing", "crackling when printing", "crackling when
  overdubbing", on FIFTHS: "when I print notes it jumps the loop back", "a new white playhead ... different to the black
  one"; "with overdub off ... hold select ... do an overdub"). Measured per block on the host (render BLKPROF=file: each
  block's begin, tracks, mix and pstate; FTZ=1 flushes denormals, to see what they cost): the print's last block (the
  pink balance's search, ~500 mix tries in one block) took 2.3-3x a normal block on core 0: a dropout at the end of every
  print and every overdub. Now `print_end_step` searches 4 pairs a block (`bal_*` in Tape; the same tries in the same
  order: the same balance, a few tens of blocks later; pstate 0 once it's found). Denormals in the record head (its
  anti-alias and band states between a kick's hits or under a rung-out STRING; `old_lp`; squares of near-zero): 4-5x
  print_track's work on the host. Now a whisper in (`Track.aa_w`, dn_w), `old_lp` flushed, no squares under 1e-12; STRING's
  `ks_e` flushed. Kick track while printing 48 -> 11 us a block (host), a STRING pad 61 -> 22. The screen: each ring's
  solid run skips the middle the next ring (and the black centre, drawn whole) covers (`hole[]` in draw_rings, less the
  centres' distance, gin[k] for its ghost), the printing wedge's run cut where its two lines cross the row (not tested a
  pixel): pixel-identical, a print's frames -14% (aa_disc_row -40%); ghost_row now the largest. An overdub's record head
  (white line) isn't drawn (`eng.pnodip`: it writes at x1 from the loop's start while the play head runs at the tape's
  speed, FIFTHS' +7 say); the header says OVERDUB. OVERDUB off, SEL held overdubs, adding (`dub_listens`: overdub ||
  dub_add). tests/overdub_sel.txt. Host test hooks `hip<t>`, `pstate`. The "jumps back" not reproduced in the simulator
  (the heads never move at an overdub's start or end at x1, x1/2, x1.5, after STOP/PLAY): likely the white line.
  Host `tape_ram` 261,700 for ~0.2 KB more.
  v0.20's device build: free 270,160 B, the tape 261,968 B (host `tape_ram` 261,700 under it).
- v0.21 (the owner's: the black keys made over, left to right): the bass's, pad's, melody's REVERB thrown in (held;
  `Engine.pk_amt[0][t]` from the strike, 0.15-1; `pk_env` up ~0.1 s, down over a bar; the send pushed that far to full
  in the sends loop, so full wet at full: the dry faded by the v0.8 rule), SPEED down / up a step (`speed_step`: a place
  in its STEPS, kept as the knob; FREE switched to OCTAVES first: its sweep can't land on x1/2), the same three's ECHO
  (`pk_amt[1]`), HALF and QUARTER (latching, `Engine.lfrac` 1/2: every track's loop length / 2 or / 4 in the DRIFT block,
  so tape_set_len splices a head past it to the same place in the first part, and letting go realigns at the next bar
  as DRIFT back at 0; lit while on; REC lets go), FREEZE as before. Gone from the keys: each track's speed pairs (HOME
  held + K still), WOBBLE, WEAR (`eng.fx` 0; the engine's FX code kept). Hooks `pkrv<t>`, `pkec<t>`, `lfrac`,
  `lensteps<t>`, `L0`; tests/keys.txt and fx.txt rewritten for them. render scene `punch` (the pad's reverb 12-14 s,
  the melody's echo 20-22 s, HALF 28-36 s, QUARTER 36-42 s): no clicks or steps (spike.py, step.py). Owner's choices:
  the SPEED keys step and stay; the throws full wet.
  Released as v2.0 (the owner's: "Can we call it v2.0?"; release.yml takes any vX.Y; the code's notes keep v0.21).
  v2.0's device build: free 270,092 B, the tape 261,900 B (host `tape_ram` 261,700 under it).
- v2.1 (the owner's: HALF and QUARTER "latches the loop on so when it come to the start it plays to half and then skips
  back to the start ... When I press the key again it carries on playing from wherever it is", "for timing sake don't
  skip back the moment I press"): the keys set `Engine.lf_req`; the engine takes it up (`lfrac`) as the shared loop, or
  the half or quarter playing, next comes round to its start (`wrapf(mpos, seg)` wrapping: the heads there, nothing
  spliced); let go (`lf_req` 0), at once, `porigin` moved by whole parts of the loop so the shared loop's place is where
  the heads are (they play on into the whole loop; the realign at the next bar finds them already there). Key lit while
  it plays, at half while waiting (`plat_lights_mid`). (A first v2.1 jumped every head to the start at the press: the
  owner's clarification replaced it before release.) Hooks `lfreq`. render punch: no clicks or steps.
  v2.1's device build: free 270,092 B, the tape 261,900 B, as v2.0.
- v2.2 (the owner's: "the play head line to skip back to 12 o'clock when it hits 6 o'clock for half time and for the
  quarter it should go to 3", not round faster): `Engine.ldiv[t]` (2 or 4, set in the DRIFT block once the length is
  applied) and `ui_ph` = the head's place over its loop x ldiv: round the whole loop's circle. Hook `uiph<t>`.
  v2.2's device build: free 270,088 B, the tape 261,896 B (host `tape_ram` 261,700 under it).
- v2.3 (the owner's: "home and press to either of them to return to unity pitch"): HOME held + black key 4 or 5
  (`speed_unity`: mood 50, the STEPS' place for x1, FREE's 0; `home_used` so HOME's info doesn't open). tests/keys.txt.
  v2.3's device build: free 270,088 B, the tape 261,896 B, as v2.2.
- Proposed, not yet built: notes out on MIDI channels, record pre-emphasis to quieten the 4-bit grain.
