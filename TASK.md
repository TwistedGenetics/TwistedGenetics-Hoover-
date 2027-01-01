TwistedGenetics-Hoover-

TASK: Port Hoover/Reese to my Akai MPC Sample as a synth plugin for MPC SXL.

- Repo: TwistedGenetics/TwistedGenetics-Hoover-. Keep the existing microKORG 2 build working.
- Akai's stock firmware doesn't run instruments on the MPC Sample, so this targets MPC SXL.
- First read the MPC Sample ports in TwistedGenetics/Rollers_Bass (if finished) and TwistedGenetics/Crafty-Synth. Reuse the same plugin format, build, packaging and screen layout.
- Reuse the Hoover DSP. Don't rewrite the sound.
- Add what the synth supplied around the oscillator: amp envelope, filter, glide, mono/legato, velocity and pitch bend. Include a pitch envelope for the hoover swoop.
- Screen: big, high-contrast text, three controls per page matched to K1/K2/K3. Page 1 = Hoover/Reese character, detune/movement, filter cutoff.
- Reese: keep the sub solid and mono, and avoid harsh top end.
- Include 16 presets: 8 hoovers, 8 Reeses.
- Check: no clicks, no stuck notes, correct tuning, mono compatibility, safe output level, CPU use.
- Build on GitHub-hosted runners. I don't install compilers on my MacBook.

UPDATE 2026-12-31: plan and pages approved; use the band-limited saws (bandlimited-osc) for the MPC version only.

Build it and give me a test release with SD card install steps and a short test checklist. Don't claim it works on hardware until I've tested it.
