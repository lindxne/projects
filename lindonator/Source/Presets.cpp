#include "Presets.h"
#include "States.h"

namespace lnd
{
namespace
{
// state choices: 1 W**D, 2 L**N, 3 V***A, 4 L*D, 5 M***Y, 6 X***X, 7 LINDONE, 8 slowed + reverb, 9 sped up
const Preset factory[] = {
    { "Lindoned Signature", 7, 80.0f, 100.0f, 0 },
    { "Rewind Ritual", 7, 100.0f, 100.0f, 0, 45.0f, 3, 3, 80.0f },
    { "Purple Hour", 2, 60.0f, 100.0f, 1 },
    { "Houston Screw", 2, 100.0f, 100.0f, 0, 30.0f, 0, 2, 0.0f, 10.0f, 20.0f },
    { "Chopped Not Slopped", 2, 75.0f, 100.0f, 0, 50.0f, 1, 3, 0.0f },
    { "Smoke Room", 1, 60.0f, 100.0f, 0 },
    { "Cloud Nine", 1, 100.0f, 85.0f, 1 },
    { "Last Call", 3, 80.0f, 100.0f, 0 },
    { "Kaleidoscope", 4, 60.0f, 100.0f, 0 },
    { "Ego Death", 4, 100.0f, 100.0f, 1 },
    { "Peak Time", 5, 80.0f, 100.0f, 4 },
    { "Cotton Wool", 6, 60.0f, 100.0f, 0 },
    { "Glitch Prayer", 0, -1.0f, 100.0f, -1, 60.0f, 2, 4, 40.0f },
    { "Tape Slowed", 0, -1.0f, 100.0f, -1, 0.0f, 1, 2, 0.0f, 15.0f, 30.0f },
    { "Late Night Slowed", 8, 80.0f, 100.0f, 0 },
    { "Nightcore Rush", 9, 80.0f, 100.0f, 0 },
};
constexpr int numFactory = (int) (sizeof (factory) / sizeof (factory[0]));
} // namespace

int numFactoryPresets() { return numFactory; }
const Preset& factoryPreset (int index) { return factory[juce::jlimit (0, numFactory - 1, index)]; }

int numPrograms() { return 1 + numFactory + numStates * numStages; }
// named presets go last so the Clean + state x stage indices hosts already saved keep their meaning
constexpr int firstFactory = 1 + numStates * numStages;
bool isFactoryProgram (int program) { return program >= firstFactory && program < firstFactory + numFactory; }
int programForFactoryPreset (int index) { return firstFactory + juce::jlimit (0, numFactory - 1, index); }

Preset programPreset (int program)
{
    program = juce::jlimit (0, numPrograms() - 1, program);
    if (isFactoryProgram (program))
        return factory[program - firstFactory];
    Preset p;
    if (program == 0)
    {
        p.name = stateDisplayName (noState);
        return p;
    }
    const int k = program - 1;
    const int state = k / numStages, stage = k % numStages + 1;
    p.name = stateDisplayName (state) + " " + juce::String (stage);
    p.stateChoice = state + 1;
    p.dose = (float) stage * 100.0f / (float) numStages;
    return p;
}

const juce::StringArray& chopRateChoices()
{
    static const juce::StringArray c { "1/4", "1/8", "1/16", "1/32" };
    return c;
}

float chopGridForIndex (int index)
{
    static const float g[] = { 1.0f, 2.0f, 4.0f, 8.0f };
    return g[juce::jlimit (0, 3, index)];
}
} // namespace lnd
