#include "BpmDetector.h"
#include <vector>
#include <cmath>
#include <algorithm>

namespace snapkey
{

float BpmDetector::estimateBpm(const juce::AudioBuffer<float>& buffer,
                               double sampleRate,
                               int startSample)
{
    const int totalSamples = buffer.getNumSamples();
    const int numChannels = buffer.getNumChannels();
    if (totalSamples <= 0 || numChannels <= 0 || sampleRate <= 0.0)
        return 0.0f;

    const int begin = std::clamp(startSample, 0, std::max(0, totalSamples - 1));
    // Analyze up to 35 seconds of audio for fast tempo estimation
    const int maxSamples = std::min(totalSamples - begin, static_cast<int>(sampleRate * 35.0));
    if (maxSamples < static_cast<int>(sampleRate * 3.0))
        return 0.0f;

    // 10 ms hop -> 100 Hz envelope rate
    const int hop = std::max(1, static_cast<int>(std::round(sampleRate * 0.01)));
    const double envRate = sampleRate / static_cast<double>(hop);
    const int numFrames = maxSamples / hop;
    if (numFrames < 200)
        return 0.0f;

    std::vector<float> energy(static_cast<size_t>(numFrames), 0.0f);
    const float invCh = 1.0f / static_cast<float>(numChannels);

    for (int f = 0; f < numFrames; ++f)
    {
        const int pos = begin + f * hop;
        float sumSq = 0.0f;
        for (int i = 0; i < hop; ++i)
        {
            float mono = 0.0f;
            for (int ch = 0; ch < numChannels; ++ch)
                mono += buffer.getSample(ch, pos + i);
            mono *= invCh;
            sumSq += mono * mono;
        }
        energy[static_cast<size_t>(f)] = std::sqrt(sumSq / static_cast<float>(hop));
    }

    // Half-wave rectified first-order difference = onset strength envelope
    std::vector<float> onset(static_cast<size_t>(numFrames), 0.0f);
    float onsetSum = 0.0f;
    for (int f = 1; f < numFrames; ++f)
    {
        const float diff = energy[static_cast<size_t>(f)] - energy[static_cast<size_t>(f - 1)];
        onset[static_cast<size_t>(f)] = diff > 0.0f ? diff : 0.0f;
        onsetSum += onset[static_cast<size_t>(f)];
    }

    if (onsetSum < 1e-4f)
        return 0.0f;

    // Subtract mean
    const float mean = onsetSum / static_cast<float>(numFrames);
    for (float& v : onset)
        v = std::max(0.0f, v - mean * 0.5f);

    // Search lag range corresponding to 68 .. 175 BPM
    const int minLag = std::max(1, static_cast<int>(std::floor(envRate * 60.0 / 175.0)));
    const int maxLag = std::min(numFrames / 2, static_cast<int>(std::ceil(envRate * 60.0 / 68.0)));
    if (minLag >= maxLag)
        return 0.0f;

    double bestScore = 0.0;
    int bestLag = minLag;

    for (int lag = minLag; lag <= maxLag; ++lag)
    {
        double ac = 0.0;
        const int count = numFrames - lag;
        for (int i = 0; i < count; ++i)
            ac += static_cast<double>(onset[static_cast<size_t>(i)] * onset[static_cast<size_t>(i + lag)]);
        ac /= static_cast<double>(count);

        // Mild perceptual tempo prior favoring 85..155 BPM (typical hip-hop / trap / pop beats)
        const double bpm = 60.0 * envRate / static_cast<double>(lag);
        const double prior = std::exp(-0.5 * std::pow((std::log2(bpm / 120.0)) / 0.65, 2.0));
        const double score = ac * (0.7 + 0.3 * prior);

        if (score > bestScore)
        {
            bestScore = score;
            bestLag = lag;
        }
    }

    if (bestScore <= 1e-8)
        return 0.0f;

    return static_cast<float>(std::round(60.0 * envRate / static_cast<double>(bestLag)));
}

} // namespace snapkey
