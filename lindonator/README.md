# Lindonator (trial v0.2)

VST3 effect for FL Studio (and any VST3 host) that changes how a track *feels* to listen to.
Pick a **Lindoned** state, turn **DOSE** — the effect escalates through 5 stages.

![Lindonator](docs/screenshots/lindonator-lean-stage4.png)

Before a state is picked the plugin is a clean grey glass panel and audio passes through untouched.

| State | Look | Vibe | Default A4 |
|---|---|---|---|
| Lindoned W\*\*D | olive smoke | slowed, warm, wide, breathing reverb | 432 Hz |
| Lindoned L\*\*N | purple syrup | drugged & slowed: pitched-down slow-mo, syrupy lows, muffled top, washed reverb, chopped repeats | 432 Hz |
| Lindoned V\*\*\*A | red label on frosted glass | random detune drift, swaying pan, hiccup stutter, muffled | 440 Hz |
| Lindoned L\*D | psychedelic marble | frequency shift, phaser, morphing echoes | 432 Hz |
| Lindoned M\*\*\*Y | pastel tablets | bright, kick-pumping, chorus shimmer, huge width | 444 Hz |
| Lindoned X\*\*\*X | pharmacy box on wood | cotton-wool low-pass, heavy compression, far away | 432 Hz |

## Controls
- **STATE** — Clean + 6 states on the left.
- **DOSE** 0–100 % — 0 is bit-transparent; 1–5 buttons jump to each stage. Description of the stage is shown below.
- **REFERENCE PITCH** — AUTO (state default, fades in with dose), 432 / 440 / 442 / 444 Hz.
- **MIX**, **OUTPUT**. Built-in loudness matching keeps stages at similar level.
- 31 host programs (Clean + 6 states × 5 stages) for preset browsing in FL Studio.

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

Fonts: Manrope, Shrikhand, Lilita One, DM Serif Display, Great Vibes, Poppins, Limelight, Archivo Black (SIL Open Font License).
