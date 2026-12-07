#pragma once

#include "EngineParams.h"
#include <juce_graphics/juce_graphics.h>

namespace lnd
{
enum class State
{
    Green,
    Lean,
    Alco,
    Trip,
    Molly,
    Pills,
    Origin, // authored signature state, shown as LINDONE
    Slowed,
    SpedUp,
    Count
};

constexpr int numStates = (int) State::Count;
constexpr int numStages = 5;

struct StateInfo
{
    const char* name;      // masked short name shown after "LINDONED"
    const char* subtitle;
    juce::uint32 colour;
    float defaultTuningHz; // used by tuning "Auto"
    const char* stages[numStages];
};

// stateIndex -1 = no preset (clean, transparent).
constexpr int noState = -1;

const StateInfo& stateInfo (int index);
juce::String stateDisplayName (int index);

// 0 = sober, 1..5 = dose stage.
int stageForDose (float dose01);
juce::String stageDescription (int stateIndex, float dose01);

// tuningHz: reference pitch for A4; 0 = Auto (state default, faded in with dose).
EngineParams makeParams (int stateIndex, float dose01, float tuningHz);

// Engine modules shown (and trimmable) on the right panel.
constexpr int numModules = 9;
extern const char* const moduleNames[numModules];   // SLOW WARP HAZE HEAT ECHO SPACE MORPH MOTION CHOP
extern const char* const moduleParamIds[numModules];
// trims: -1..+1 per module. Negative pulls the module towards neutral, positive pushes it towards its maximum.
void applyTrims (EngineParams& e, const float* trims);
// 0..1 level of every module for display.
std::array<float, numModules> moduleLevels (const EngineParams& e);
} // namespace lnd
