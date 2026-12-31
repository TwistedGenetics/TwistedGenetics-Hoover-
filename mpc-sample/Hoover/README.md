# Hoover for the Akai MPC Sample

The Hoover / Reese oscillator as a playable synth for [MPC SXL](https://mpcsxl.com). (Akai's stock firmware takes effect plugins only.)

**Status: test release. Passes Akai's simulator and our own tests; not yet confirmed on a real MPC Sample.**

Install steps: [INSTALL.txt](INSTALL.txt) (also in the zip). The package has the same layout as Crafty Synth's MPC Sample zip.

## Pages

| Page | K1 | K2 | K3 |
|---|---|---|---|
| 1 MAIN | Character | Detune | Cutoff |
| 2 SWOOP | Dive | Dive Time | Glide |
| 3 MOVEMENT | PWM | PWM Rate | Chorus |
| 4 BODY | Sub | Drive | Drift |
| 5 FILTER | Reso | Env Amt | Env Decay |
| 6 AMP | Attack | Decay | Sustain |
| 7 AMP 2 | Release | Velocity | Volume |
| 8 PLAY | Play | Bend | Filter |
| 9 PRESET | Preset | Octave | Fine |

- **Character**: HOOVER, MENTASM, REESE, RAVE.
- **Dive** and **Dive Time** are the hoover swoop: the pitch starts up to 24 semitones off and slides to the note.
- In **REESE** the sub goes round Drive and the filter, so it stays clean, mono and at one level. The other characters keep the synth's own sound, with the sub through Drive.
- **Play**: MONO, LEGATO (overlapping notes glide) or POLY (4 notes, for stabs; no glide).
- Presets 1-8 are hoovers, 9-16 Reeses, 17-24 Reeses with LFOs.
- **Velocity** sets how much playing harder raises the level and opens the filter. Pitch bend, sustain pedal and all-notes-off are supported.
- The output is mono (left and right identical) and can't go over full scale.

**Engine**: the microKORG 2 engine with the clean band-limited saws from the `bandlimited-osc` branch (`engine/hoover_dsp.h`), fed the same 64-sample blocks as the synth so its drift moves at the same speed. Changes: the sample rate, and the sub can be taken out on its own. The microKORG 2 unit doesn't use this copy and is unchanged. Envelopes, filter, glide and presets are in `shared/sxl_synth.h`, the same file for Rollers and Hoover.

## LFOs and mod matrix

| Page | K1 | K2 | K3 |
|---|---|---|---|
| 10 LFO 1, 11 LFO 2 | Shape | Rate | Run |
| 12 LFO EXTRA | L1 Phase | L2 Phase | Fade In |
| 13 DRAW | Step | Level | Pen |
| 14 DRAW SHAPE | Template | Steps | Smooth |
| 15 DRAW SPEED | D Rate | D Run | D Phase |
| 16-21 MATRIX 1-6 | Source | Dest | Amount |

Nothing moves until a MATRIX page has a source, a destination and an amount. Presets 17-24 are set up already.

**Run**, for each LFO:

| | Speed | Starts |
|---|---|---|
| FREE | Hz | never restarts |
| TRIG | Hz | with each note |
| ONE SHOT | Hz | once per note, then holds |
| SYNC | beats | locked to the song position; keeps moving at the tempo when stopped |
| SYNC TRG | beats | with each note |
| SYNC ONE | beats | once per note, then holds |

- **Rate**: 0.02 to 40 Hz, or 8 bars to 1/64 with dotted and triplet times.
- **Shapes**: SINE, TRI, SAW UP, SAW DOWN, SQUARE, S+H, RANDOM (smooth), PLUCK.
- **Drawing**: Step picks one of up to 32 steps, Level sets it. With **Pen** on DRAW, turning Step paints the current Level into every step it passes. Or start from a Template and change it. Smooth slides between steps.
- **Sources**: LFO 1, LFO 2, DRAWN, FILT ENV, AMP ENV, VELOCITY, KEY, WHEEL, PRESSURE, RANDOM (new for each note).
- **Destinations**: CUTOFF, RESO, PITCH, VOLUME, the three LFO speeds (not in SYNC, which keeps to the beat), DETUNE, DIVE, PWM, CHORUS, SUB, DRIVE.
- In LEGATO, overlapping notes don't restart anything.
- Projects saved with v0.1.0 sound the same.

## Test checklist (on the MPC Sample)

Save your project first.

- [ ] **Loads** in SXL's instrument selector.
- [ ] **Screen**: three big controls a page. Do K1, K2 and K3 move the three shown? Then CHOP + B1 for the plain pages: same three per page?
- [ ] **Tuning** against a sample you know is in tune.
- [ ] **Presets**: step through all 24 (page 9, K1). Similar loudness, no clicks between them.
- [ ] **Swoop**: Classic Hvr: each note swoops up and lands in tune.
- [ ] **Reese sub**: Dark Reese, turn Drive and Cutoff end to end: the sub stays put.
- [ ] **Poly**: Rave Stab, 4-note chord: no dropouts.
- [ ] **No stuck notes**: play fast overlapping pads, then let go of everything.
- [ ] **LFO**: preset Wobble 1/8, then Slow Sweep with the song playing: in time?
- [ ] **Drawing**: preset Drawn Growl, page 13: is the drawing shown? Pen DRAW, turn Step: does it paint?
- [ ] **21 pages**: can you reach MATRIX 6?
- [ ] **CPU**: a full pattern with the busiest preset: no crackles.
- [ ] **Save and reload** the project: an edited sound comes back as you left it.

## CPU

At most 0.6 % of real time on a Cortex-A78. The MPC Sample's processor is much slower; only the hardware test gives the real figure.

## Building

GitHub Actions (`.github/workflows/mpc-sample.yml`) builds, tests and packages it, and publishes a pre-release when `version` in `plugin.json` changes.
