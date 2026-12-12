# Wavers

**A generative tape-loop machine for the M-VAVE FM-1**, in the spirit of Eno's tape loops, Basinski and Reels. Press
REC and a synth prints four loops onto 4-bit tape, then they loop from the tape: slowing, reversing, drifting apart and
wearing down. Made to sync with [After Images](https://TheGrizard.github.io/After-Images/),
[Expectation Reality](https://TheGrizard.github.io/Expectation-Reality/) and
[Bubble Gardens](https://TheGrizard.github.io/Bubble-Gardens/).

![Wavers on the FM-1's screen: four coloured rings, each a tape loop, cut at its loop point](img/screen.png)

**Version {{VERSION}}** · **[Install it](install/)** · **[User guide](manual/)** · [Play it in your browser](emu/) ·
[Source](https://github.com/TheGrizard/wavers)

## What it does

- **Four tape loops:** a low soft kick (its first downbeat at the tape's start) or a low drone, a warm pad, a falling
  melody of a few simple notes, a simple bass line, each printed onto its own track of 16 kHz, 4-bit tape.
- **REC prints:** four new loops from the next bar; held, new phrases; SEL held, one track anew; EDIT held, new
  sounds; SEQ held, new drift lengths.
- **Real tape:** each track's speed x2, x1, x1/2, x1/4 or reversed, the pitch moving with it; STOP winds the reels
  down, PLAY spins them up.
- **DRIFT:** the loops stretched and shrunk apart, step by step, so the rhythm comes apart on the clock; back to 0,
  they realign at the bar.
- **MOVEMENT and AGE:** wow, flutter and chorus; hiss, dropouts, a softening top, crosstalk, the old recording under
  the new, glue.
- **Balanced:** the four tracks pink-noise balanced after every print, the bass mono, a soft limiter.
- **The recipe, not the audio:** sixteen saved patches, each printed again when loaded.
- **Sync:** MIDI clock in, out or thru over USB, TRS or Bluetooth.
