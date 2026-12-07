#pragma once

#include <cstddef>
#include <array>

namespace lnd
{
enum P
{
    Pitch,        // semitones
    Wow,          // 0..1
    WowRate,      // Hz
    Flutter,      // 0..1
    Drunk,        // 0..1 random-walk pitch/time drift
    LpHz,
    HpHz,
    LowShelfDb,
    HighShelfDb,
    Drive,        // 0..1
    Comp,         // 0..1
    Pump,         // 0..1 tempo-synced ducking
    Trem,         // 0..1
    TremRate,     // Hz
    Wah,          // 0..1
    PhaserMix,
    PhaserRate,
    ChorusMix,
    ChorusRate,
    ShiftHz,      // frequency shifter
    ShiftMix,
    EchoMix,
    EchoFb,
    EchoBeats,    // delay time in quarter notes (used when EchoSec == 0)
    EchoSec,      // delay time in seconds, overrides EchoBeats when > 0
    EchoToneHz,
    ReverbMix,
    ReverbSize,
    ReverbDecay,  // seconds
    ReverbDamp,   // 0..1
    Stutter,      // probability per 1/8 note
    Width,        // 0..2
    PanDepth,
    PanRate,
    Breathe,
    BreatheRate,
    GainDb,
    StutGrid,     // stutter grid steps per quarter note (2 = 1/8)
    StutRepeats,  // total plays of a slice; 0 = random 1..3
    StutReverse,  // probability a slice plays backwards
    Count
};

struct EngineParams
{
    std::array<float, P::Count> v {};

    float& operator[] (P p) noexcept { return v[(std::size_t) p]; }
    float operator[] (P p) const noexcept { return v[(std::size_t) p]; }

    static EngineParams neutral() noexcept
    {
        EngineParams e;
        e[WowRate] = 0.8f;
        e[LpHz] = 20000.0f;
        e[HpHz] = 20.0f;
        e[TremRate] = 4.0f;
        e[PhaserRate] = 0.1f;
        e[ChorusRate] = 0.5f;
        e[EchoFb] = 0.3f;
        e[EchoBeats] = 1.5f;
        e[EchoToneHz] = 6000.0f;
        e[ReverbSize] = 1.0f;
        e[ReverbDecay] = 2.0f;
        e[ReverbDamp] = 0.3f;
        e[Width] = 1.0f;
        e[PanRate] = 0.1f;
        e[BreatheRate] = 0.1f;
        e[StutGrid] = 2.0f;
        return e;
    }
};
} // namespace lnd
