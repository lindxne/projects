# Lindonator (trial v0.3)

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
| Lindoned ORIGIN | black holographic chrome | authored: reverse-chop gravity, downward frequency-shift spiral, dark echo, huge space | 432 Hz |

## Controls
- **STATE** — Clean + 7 states on the left.
- **PRESETS** — browser in the header (arrows / click for the list): named presets such as Lindoned Signature, Rewind Ritual, Houston Screw, Chopped Not Slopped, Glitch Prayer, Tape Slowed. A `*` means the preset was edited.
- **CHOP** — tempo-synced slice repeats on top of any state (or Clean): grid 1/4–1/32, AMOUNT (probability), REPEAT (plays per slice), REVERSE (chance a slice plays backwards).
- **SLOW** — SPEED 0–50 % lowers pitch like a slowed-down tape (top end follows), WARP adds wow/drift. Real-time effects can't lengthen the track; lower the project tempo for true slowed timing.
- In Clean, every active module pours its own colour into the glass (SLOW violet, WARP teal, CHOP lime), rendered live.
- **DOSE** 0–100 % — 0 is bit-transparent; 1–5 buttons jump to each stage. Description of the stage is shown below.
- **REFERENCE PITCH** — AUTO (state default, fades in with dose), 432 / 440 / 442 / 444 Hz.
- **MIX**, **OUTPUT**. Built-in loudness matching keeps stages at similar level.
- Host programs: Clean, the named presets, then every state × 5 stages.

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
