#pragma once

#include <juce_core/juce_core.h>

namespace lnd
{
// Values a host program applies. Negative dose/tuning/mix = leave as is.
struct Preset
{
    juce::String name;
    int stateChoice = 0; // 0 = Clean, 1.. = states
    float dose = -1.0f, mix = -1.0f;
    int tuning = -1;
    float chop = 0.0f;
    int chopRate = 1; // 0 = 1/4, 1 = 1/8, 2 = 1/16, 3 = 1/32
    int chopRepeat = 2;
    float chopReverse = 0.0f;
    float slow = 0.0f, warp = 0.0f; // %
};

int numFactoryPresets();
const Preset& factoryPreset (int index);

// Host program list: 0 = Clean, every state x stage, then the named factory presets.
int numPrograms();
Preset programPreset (int program);
bool isFactoryProgram (int program);
int programForFactoryPreset (int index);

const juce::StringArray& chopRateChoices();
float chopGridForIndex (int index); // grid steps per quarter note
} // namespace lnd
