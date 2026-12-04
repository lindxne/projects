# Lindonator (trial v0.1)

VST3 effect for FL Studio (and any VST3 host) that changes how a track *feels* to listen to.
Pick a **Lindoned** state, turn **DOSE** — the effect escalates through 5 stages.

![Lindonator](docs/screenshots/lindonator-green-stage2.png)

| State | Vibe | Default A4 |
|---|---|---|
| Lindoned Green | slowed, warm, wide, breathing reverb | 432 Hz |
| Lindoned Drunk | random detune drift, swaying pan, hiccup stutter, muffled | 440 Hz |
| Lindoned Pills | cotton-wool low-pass, heavy compression, far away | 432 Hz |
| Lindoned Molly | bright, kick-pumping, chorus shimmer, huge width | 444 Hz |
| Lindoned Trip | frequency shift, phaser, morphing echoes | 432 Hz |
| Lindoned K | deep pitch-down, dark endless space, frozen fragments | 432 Hz |
| Lindoned Rush | faster/higher, bright, compressed, short slap echo | 444 Hz |
| Lindoned Gas | pulsing "wah-wah" tremolo, ringing echo | 440 Hz |

## Controls
- **STATE** — 8 tiles on the left.
- **DOSE** 0–100 % — 0 is bit-transparent; 1–5 buttons jump to each stage. Description of the stage is shown below.
- **REFERENCE PITCH** — AUTO (state default, fades in with dose), 432 / 440 / 442 / 444 Hz.
- **MIX**, **OUTPUT**. Built-in loudness matching keeps stages at similar level.
- 40 host programs (8 states × 5 stages) for preset browsing in FL Studio.

## Install (Windows / FL Studio)
1. Download `Lindonator-windows` from the GitHub Actions run, unzip.
2. Copy `Lindonator.vst3` to `C:\Program Files\Common Files\VST3\`.
3. FL Studio → Options → Manage plugins → Find plugins. Add it to the Mixer as an effect.

macOS: copy `Lindonator.vst3` to `~/Library/Audio/Plug-Ins/VST3/` (unsigned: `xattr -dr com.apple.quarantine <file>`).

## Build
```
cmake -S lindonator -B lindonator/build -DCMAKE_BUILD_TYPE=Release   # add -DJUCE_DIR=... to use a local JUCE
cmake --build lindonator/build --config Release
lindonator/build/LindonatorTest_artefacts/Release/LindonatorTest          # offline stress test
lindonator/build/LindonatorShots_artefacts/Release/LindonatorShots docs  # render UI screenshots
```

Fonts: Unbounded and Manrope (SIL Open Font License).
