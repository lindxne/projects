#include "States.h"
#include <cmath>

namespace lnd
{
namespace
{
const StateInfo infos[numStates] = {
    { "W**D", "smoke", 0xffd6e04a, 432.0f,
      { "First hit. The sound gets warmer and wider, shoulders drop.",
        "It kicks in. The track slows, the bass wraps around you, every detail pops.",
        "Waves. The sound breathes and floats around your head, echoes sink into smoke.",
        "Melting. Time stretches, the reverb is huge, the edges between sounds blur.",
        "Outer space. Slowed to the limit, an endless tail, you are inside the track." } },
    { "L**N", "purple syrup", 0xffa23cf5, 432.0f,
      { "First sip. Everything a little slower and lower, the bass gets heavy.",
        "Dragging. The track slows, the voice drops, everything thick like syrup.",
        "Screwed. The tempo crawls, the sound is sticky, phrases cling to each other.",
        "Chopped. Pieces of the track stumble and repeat, you are glued to the couch.",
        "Bottom of the cup. Stretched to the limit, the sound is viscous and endless." } },
    { "V***A", "proof", 0xffc8102e, 440.0f,
      { "First shot. A bit warmer and softer, the mood is coming.",
        "Warmed up. The sound sways a little, notes drift.",
        "Tipsy. The stereo wanders, the rhythm trips, everything is blurry.",
        "The spins. Pitch drifts every way, the sound hiccups and stumbles.",
        "Wasted. The world rocks, the sound is dull and falls apart." } },
    { "L*D", "patterns", 0xffff4fa3, 432.0f,
      { "It begins. The sound shimmers a little, the edges flicker.",
        "Patterns. Timbres flow into each other, the phaser draws spirals.",
        "Breathing walls. The sound shifts in frequency, everything is alive and floating.",
        "Breakdown. Echoes twist into spirals, the space is endless.",
        "Ego death. You are the sound, flowing in every direction at once." } },
    { "M***Y", "euphoria", 0xffd4566f, 444.0f,
      { "Come-up. Brighter sound, tighter bass, you want to move.",
        "Rush. Everything pumps in time, the stereo opens wide.",
        "Euphoria. Every kick hits like a wave, everything sparkles.",
        "Love for everything. The sound is huge and shining, pulsing through your body.",
        "Peak. Blinding bright, everything breathes with the beat." } },
    { "X***X", "cotton", 0xffd81b8c, 432.0f,
      { "Soft. Sharp corners smoothed out, everything calmer.",
        "Cotton wool. The highs are gone, warm and dense like under a blanket.",
        "Heavy. Slower and duller, the music is somewhere near but not here.",
        "Underwater. The sound is distant and squeezed, time is thick.",
        "Blackout. Only a warm hum and long dragging tails remain." } },
    { "LINDONE", "soft stack", 0xff2f9e3c, 432.0f,
      { "Shift. The sound moved back a little, the edges started to flicker.",
        "Reverse gravity. Pieces of the track turn around and fly backwards.",
        "Spiral. The sound keeps sliding down and never lands.",
        "Loop. Time rewound, the echo answers before you speak.",
        "Lindone. The track is taken apart and rebuilt backwards around you." } },
    { "slowed + reverb", "slow & echo", 0xffa070ff, 432.0f,
      { "A bit slower. Softer sound, more air.",
        "Night. Lower pitch, a reverb tail follows every note.",
        "3 a.m. Everything floats, the voice is deeper, the space is huge.",
        "Memory. The track sounds like it plays in an empty hall far away.",
        "Dream. Slow, deep and endless, the sound dissolves into echo." } },
    { "sped up", "faster & higher", 0xffffe21f, 444.0f,
      { "Speeding up. A bit higher and livelier, fresh sound.",
        "Tempo. Higher voice, everything brighter and tighter.",
        "Nightcore. The track flies, the top end shines, the kick is squeezed.",
        "City lights. Everything flashes, bright as light streaks from a car window.",
        "Light speed. As high and bright as it gets, you fly with the track." } },
};
} // namespace

const StateInfo& stateInfo (int index)
{
    return infos[juce::jlimit (0, numStates - 1, index)];
}

juce::String stateDisplayName (int index)
{
    if (index < 0)
        return "Clean";
    if (index == (int) State::Origin)
        return stateInfo (index).name;
    return "Lindoned " + juce::String (stateInfo (index).name);
}

int stageForDose (float dose01)
{
    if (dose01 <= 0.0005f)
        return 0;
    return juce::jlimit (1, numStages, (int) std::ceil (dose01 * (float) numStages - 0.001f));
}

juce::String stageDescription (int stateIndex, float dose01)
{
    if (stateIndex < 0)
        return juce::String ("No preset: audio passes through untouched. Pick a state on the left.");
    const auto stage = stageForDose (dose01);
    if (stage == 0)
        return juce::String ("Sober. Clean sound, as is. Turn DOSE.");
    return juce::String (stateInfo (stateIndex).stages[stage - 1]);
}

EngineParams makeParams (int stateIndex, float dose01, float tuningHz)
{
    const float d = juce::jlimit (0.0f, 1.0f, dose01);
    auto e = EngineParams::neutral();
    if (stateIndex < 0)
        return e;

    // amount that grows from 0 to target
    auto A = [d] (float target, float curve = 1.0f) { return target * std::pow (d, curve); };
    // linear interpolation from neutral value to target
    auto L = [d] (float from, float to, float curve = 1.0f) { return from + (to - from) * std::pow (d, curve); };
    // logarithmic interpolation (frequencies)
    auto F = [d] (float from, float to, float curve = 1.0f) { return from * std::pow (to / from, std::pow (d, curve)); };

    switch ((State) juce::jlimit (0, numStates - 1, stateIndex))
    {
        case State::Green:
            e[Pitch] = A (-4.0f, 1.4f);
            e[Wow] = A (0.35f, 1.2f);
            e[WowRate] = 0.6f;
            e[LpHz] = F (20000.0f, 4500.0f, 0.9f);
            e[LowShelfDb] = A (6.0f, 0.8f);
            e[HighShelfDb] = A (-4.0f);
            e[Drive] = A (0.2f, 1.5f);
            e[PhaserMix] = A (0.35f, 1.3f);
            e[PhaserRate] = 0.08f;
            e[ChorusMix] = A (0.2f);
            e[ChorusRate] = 0.3f;
            e[EchoMix] = A (0.3f, 1.2f);
            e[EchoFb] = L (0.3f, 0.6f);
            e[EchoBeats] = 1.5f;
            e[EchoToneHz] = F (6000.0f, 2500.0f);
            e[ReverbMix] = A (0.55f, 0.9f);
            e[ReverbSize] = L (1.0f, 1.6f);
            e[ReverbDecay] = L (2.0f, 9.0f, 1.3f);
            e[ReverbDamp] = L (0.3f, 0.6f);
            e[Width] = L (1.0f, 1.7f);
            e[PanDepth] = A (0.35f, 1.5f);
            e[PanRate] = 0.07f;
            e[Breathe] = A (0.6f, 1.2f);
            e[BreatheRate] = 0.12f;
            break;

        case State::Alco:
            e[Pitch] = A (-0.8f, 1.5f);
            e[Wow] = A (0.5f);
            e[WowRate] = 1.1f;
            e[Drunk] = A (1.0f, 1.2f);
            e[LpHz] = F (20000.0f, 6000.0f);
            e[HighShelfDb] = A (-3.0f);
            e[LowShelfDb] = A (2.0f);
            e[Drive] = A (0.15f);
            e[EchoMix] = A (0.2f, 1.5f);
            e[EchoFb] = L (0.3f, 0.45f);
            e[EchoBeats] = 0.75f;
            e[EchoToneHz] = 3500.0f;
            e[ReverbMix] = A (0.3f);
            e[ReverbDecay] = L (2.0f, 3.0f);
            e[Stutter] = A (0.25f, 2.0f);
            e[Width] = L (1.0f, 1.2f);
            e[PanDepth] = A (0.6f, 1.2f);
            e[PanRate] = 0.25f;
            e[Breathe] = A (0.3f);
            e[BreatheRate] = 0.2f;
            break;

        case State::Pills:
            e[Pitch] = A (-3.0f, 1.3f);
            e[Wow] = A (0.2f);
            e[WowRate] = 0.4f;
            e[LpHz] = F (20000.0f, 2200.0f, 0.8f);
            e[LowShelfDb] = A (4.0f);
            e[HighShelfDb] = A (-8.0f, 0.8f);
            e[Comp] = A (0.8f, 0.8f);
            e[Drive] = A (0.1f);
            e[ChorusMix] = A (0.15f);
            e[ChorusRate] = 0.2f;
            e[ReverbMix] = A (0.5f);
            e[ReverbSize] = L (1.0f, 1.3f);
            e[ReverbDecay] = L (2.0f, 6.0f);
            e[ReverbDamp] = L (0.3f, 0.8f);
            e[Width] = L (1.0f, 0.8f);
            e[Breathe] = A (0.4f);
            e[BreatheRate] = 0.06f;
            e[GainDb] = A (-3.0f);
            break;

        case State::Molly:
            e[HpHz] = F (20.0f, 40.0f);
            e[LowShelfDb] = A (5.0f);
            e[HighShelfDb] = A (5.0f);
            e[Drive] = A (0.35f);
            e[Comp] = A (0.5f);
            e[Pump] = A (0.7f, 0.8f);
            e[ChorusMix] = A (0.3f);
            e[ChorusRate] = 0.8f;
            e[PhaserMix] = A (0.15f);
            e[PhaserRate] = 0.25f;
            e[EchoMix] = A (0.25f, 1.3f);
            e[EchoFb] = L (0.3f, 0.5f);
            e[EchoBeats] = 0.5f;
            e[EchoToneHz] = 9000.0f;
            e[ReverbMix] = A (0.35f);
            e[ReverbSize] = L (1.0f, 1.4f);
            e[ReverbDecay] = L (2.0f, 4.0f);
            e[ReverbDamp] = L (0.3f, 0.15f);
            e[Width] = L (1.0f, 1.8f);
            e[PanDepth] = A (0.2f);
            e[PanRate] = 0.5f;
            e[GainDb] = A (1.5f);
            break;

        case State::Trip:
            e[Pitch] = A (-1.0f, 1.5f);
            e[ShiftHz] = L (0.5f, 3.0f);
            e[ShiftMix] = A (0.5f, 1.2f);
            e[PhaserMix] = A (0.6f, 0.8f);
            e[PhaserRate] = 0.15f;
            e[ChorusMix] = A (0.4f);
            e[ChorusRate] = 0.35f;
            e[Wow] = A (0.3f);
            e[WowRate] = 0.5f;
            e[HighShelfDb] = A (2.0f);
            e[EchoMix] = A (0.4f, 1.2f);
            e[EchoFb] = L (0.3f, 0.7f);
            e[EchoBeats] = 1.5f;
            e[EchoToneHz] = 5000.0f;
            e[ReverbMix] = A (0.5f);
            e[ReverbSize] = L (1.0f, 1.8f);
            e[ReverbDecay] = L (2.0f, 12.0f, 1.3f);
            e[Width] = L (1.0f, 1.9f);
            e[PanDepth] = A (0.5f);
            e[PanRate] = 0.11f;
            e[Breathe] = A (0.7f);
            e[BreatheRate] = 0.18f;
            e[Stutter] = A (0.08f, 2.0f);
            break;

        case State::Lean:
            // drugged & slowed: pitched-down slow-mo, syrupy low end, muffled top, huge washed reverb
            e[Pitch] = A (-6.0f, 1.0f);
            e[Wow] = A (0.3f, 1.2f);
            e[WowRate] = 0.3f;
            e[Drunk] = A (0.25f, 1.8f);
            e[LpHz] = F (20000.0f, 3000.0f, 0.8f);
            e[HpHz] = F (20.0f, 30.0f);
            e[LowShelfDb] = A (6.0f, 0.8f);
            e[HighShelfDb] = A (-6.0f);
            e[Drive] = A (0.18f);
            e[Comp] = A (0.4f);
            e[ChorusMix] = A (0.3f);
            e[ChorusRate] = 0.18f;
            e[EchoMix] = A (0.3f, 1.2f);
            e[EchoFb] = L (0.3f, 0.55f);
            e[EchoBeats] = 1.0f;
            e[EchoToneHz] = F (4000.0f, 1800.0f);
            e[ReverbMix] = A (0.6f, 0.8f);
            e[ReverbSize] = L (1.0f, 1.6f);
            e[ReverbDecay] = L (2.0f, 9.0f, 1.2f);
            e[ReverbDamp] = L (0.3f, 0.7f);
            e[Stutter] = A (0.2f, 2.2f);
            e[Width] = L (1.0f, 1.5f);
            e[PanDepth] = A (0.2f);
            e[PanRate] = 0.05f;
            e[Breathe] = A (0.35f);
            e[BreatheRate] = 0.07f;
            e[GainDb] = A (-1.5f);
            break;

        case State::Origin:
            // reverse-chop gravity + barber-pole frequency-shift spiral
            e[Pitch] = A (-2.0f, 1.5f);
            e[Drunk] = A (0.2f, 1.5f);
            e[Flutter] = A (0.15f);
            e[LpHz] = F (20000.0f, 9000.0f);
            e[HpHz] = F (20.0f, 60.0f);
            e[LowShelfDb] = A (3.0f);
            e[HighShelfDb] = A (-2.0f);
            e[Drive] = A (0.15f, 1.3f);
            e[Comp] = A (0.45f);
            e[ShiftHz] = L (-1.5f, -4.0f);
            e[ShiftMix] = A (0.45f, 1.2f);
            e[EchoMix] = A (0.35f);
            e[EchoFb] = L (0.35f, 0.6f);
            e[EchoBeats] = 0.75f;
            e[EchoToneHz] = F (7000.0f, 2800.0f);
            e[ReverbMix] = A (0.5f, 0.9f);
            e[ReverbSize] = L (1.0f, 1.5f);
            e[ReverbDecay] = L (2.0f, 7.0f);
            e[ReverbDamp] = L (0.3f, 0.5f);
            e[Stutter] = A (0.35f, 1.3f);
            e[StutGrid] = 4.0f;
            e[StutRepeats] = 2.0f;
            e[StutReverse] = 0.75f;
            e[Width] = L (1.0f, 1.7f);
            e[PanDepth] = A (0.3f);
            e[PanRate] = 0.11f;
            e[Pump] = A (0.25f, 2.0f);
            e[GainDb] = A (-1.5f);
            break;

        case State::Slowed:
            e[Pitch] = A (-4.0f);
            e[Wow] = A (0.08f);
            e[WowRate] = 0.35f;
            e[LpHz] = F (20000.0f, 7000.0f);
            e[LowShelfDb] = A (3.0f);
            e[HighShelfDb] = A (-2.0f);
            e[EchoMix] = A (0.12f);
            e[EchoFb] = 0.35f;
            e[EchoBeats] = 1.0f;
            e[EchoToneHz] = 3500.0f;
            e[ReverbMix] = A (0.55f, 0.8f);
            e[ReverbSize] = L (1.0f, 1.6f);
            e[ReverbDecay] = L (2.0f, 8.0f);
            e[ReverbDamp] = L (0.3f, 0.55f);
            e[Width] = L (1.0f, 1.4f);
            e[GainDb] = A (-1.0f);
            break;

        case State::SpedUp:
            e[Pitch] = A (4.0f);
            e[HpHz] = F (20.0f, 40.0f);
            e[LowShelfDb] = A (-1.5f);
            e[HighShelfDb] = A (3.0f);
            e[Comp] = A (0.35f);
            e[Drive] = A (0.1f);
            e[ReverbMix] = A (0.12f);
            e[Width] = L (1.0f, 1.25f);
            e[GainDb] = A (-0.5f);
            break;

        case State::Count:
            break;
    }

    float hz = tuningHz;
    float tuningAmount = 1.0f;
    if (hz <= 0.0f)
    {
        hz = stateInfo (stateIndex).defaultTuningHz;
        tuningAmount = juce::jmin (1.0f, d * 4.0f);
    }
    e[Pitch] += tuningAmount * 12.0f * std::log2 (hz / 440.0f);

    return e;
}

const char* const moduleNames[numModules] = { "SLOW", "WARP", "HAZE", "HEAT", "ECHO", "SPACE", "MORPH", "MOTION", "CHOP" };
const char* const moduleParamIds[numModules] = { "tSlow", "tWarp", "tHaze", "tHeat", "tEcho", "tSpace", "tMorph", "tMotion", "tChop" };

void applyTrims (EngineParams& e, const float* trims)
{
    static const auto n = EngineParams::neutral();
    struct Target { P p; float max; bool log; };
    static const std::vector<Target> groups[numModules] = {
        { { Pitch, -7.0f, false } },
        { { Wow, 0.6f, false }, { Drunk, 0.5f, false }, { Flutter, 0.4f, false } },
        { { LpHz, 1500.0f, true }, { HighShelfDb, -8.0f, false }, { Breathe, 0.1f, false } },
        { { Drive, 0.8f, false }, { Comp, 0.8f, false } },
        { { EchoMix, 0.5f, false }, { EchoFb, 0.7f, false } },
        { { ReverbMix, 0.7f, false }, { ReverbDecay, 10.0f, false }, { ReverbSize, 1.8f, false } },
        { { PhaserMix, 0.6f, false }, { ShiftMix, 0.5f, false }, { ChorusMix, 0.5f, false } },
        { { PanDepth, 0.6f, false }, { Pump, 0.6f, false }, { Width, 1.9f, false } },
        { { Stutter, 0.6f, false } },
    };
    for (int m = 0; m < numModules; ++m)
    {
        const float t = juce::jlimit (-1.0f, 1.0f, trims[m]);
        if (std::abs (t) < 0.001f)
            continue;
        for (const auto& g : groups[m])
        {
            float& v = e[g.p];
            const float base = n[g.p];
            if (t > 0.0f && (g.max - base) * (v - g.max) > 0.0f)
                continue; // already stronger than this trim's target
            if (g.log)
                v = t < 0.0f ? base * std::pow (v / base, 1.0f + t) : v * std::pow (g.max / v, t);
            else
                v = t < 0.0f ? base + (v - base) * (1.0f + t) : v + (g.max - v) * t;
        }
        if (m == 6 && t > 0.0f && std::abs (e[ShiftHz]) < 0.1f)
            e[ShiftHz] = 1.5f;
    }
}

std::array<float, numModules> moduleLevels (const EngineParams& e)
{
    auto c = [] (float v) { return juce::jlimit (0.0f, 1.0f, v); };
    return { c (std::abs (e[Pitch]) / 8.0f),
             c (e[Wow] * 0.7f + e[Drunk] * 1.2f + e[Flutter]),
             c (std::log2 (20000.0f / e[LpHz]) / 5.0f),
             c (e[Drive] + e[Comp] * 0.5f),
             c (e[EchoMix] * 2.0f),
             c (e[ReverbMix] * 1.6f),
             c (e[PhaserMix] + e[ShiftMix] + e[ChorusMix] * 0.5f + e[Wah]),
             c (e[PanDepth] + e[Pump] + e[Trem] + (e[Width] - 1.0f) * 0.5f),
             c (e[Stutter] * 1.5f) };
}
} // namespace lnd
