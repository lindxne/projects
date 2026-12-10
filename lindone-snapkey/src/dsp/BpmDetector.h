#pragma once

#include <juce_audio_basics/juce_audio_basics.h>

namespace snapkey
{

class BpmDetector
{
public:
    // Estimates tempo in BPM (typically 68..175 BPM). Returns 0.0f if uncertain.
    static float estimateBpm(const juce::AudioBuffer<float>& buffer,
                             double sampleRate,
                             int startSample = 0);
};

} // namespace snapkey
