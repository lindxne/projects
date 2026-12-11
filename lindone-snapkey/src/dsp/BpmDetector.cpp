#include "BpmDetector.h"
#include <juce_dsp/juce_dsp.h>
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
    const int availSamples = totalSamples - begin;
    if (availSamples < static_cast<int>(sampleRate * 3.0))
        return 0.0f;

    // Analyze up to 60 seconds of audio; decimate 2x when sr >= 40 kHz (~22.05 kHz analysis rate)
    const int decimate = (sampleRate >= 40000.0) ? 2 : 1;
    const double workSr = sampleRate / static_cast<double>(decimate);
    const int maxSrcSamples = std::min(availSamples, static_cast<int>(sampleRate * 60.0));
    const int workLen = maxSrcSamples / decimate;

    std::vector<float> mono(static_cast<size_t>(workLen), 0.0f);
    const float invNorm = 1.0f / static_cast<float>(numChannels * decimate);

    for (int i = 0; i < workLen; ++i)
    {
        float sum = 0.0f;
        const int base = begin + i * decimate;
        for (int d = 0; d < decimate; ++d)
        {
            for (int ch = 0; ch < numChannels; ++ch)
                sum += buffer.getSample(ch, base + d);
        }
        mono[static_cast<size_t>(i)] = sum * invNorm;
    }

    constexpr int fftOrder = 10; // 1024-pt FFT
    constexpr int fftSize = 1 << fftOrder;
    constexpr int hopSize = 128; // ~5.8 ms at 22.05 kHz -> ~172.3 Hz onset envelope
    if (workLen < fftSize * 4)
        return 0.0f;

    const int numFrames = (workLen - fftSize) / hopSize + 1;
    const double envSr = workSr / static_cast<double>(hopSize);

    juce::dsp::FFT fft(fftOrder);
    std::vector<float> hann(static_cast<size_t>(fftSize), 0.0f);
    for (int i = 0; i < fftSize; ++i)
        hann[static_cast<size_t>(i)] =
            0.5f * (1.0f - std::cos(2.0f * juce::MathConstants<float>::pi * static_cast<float>(i) / static_cast<float>(fftSize - 1)));

    const int numBins = fftSize / 2;
    const double binHz = workSr / static_cast<double>(fftSize);

    struct BandDef
    {
        int loBin;
        int hiBin;
        float weight;
    };

    auto hzToBin = [&](double hz)
    {
        return std::clamp(static_cast<int>(std::round(hz / binHz)), 1, numBins - 1);
    };

    const BandDef bands[3] = {
        { hzToBin(30.0),   hzToBin(160.0),  1.8f }, // Sub / Kick
        { hzToBin(160.0),  hzToBin(2000.0), 1.0f }, // Snare / Mid transients
        { hzToBin(2000.0), hzToBin(8000.0), 0.6f }  // Hi-hats / Top percussion
    };

    std::vector<float> bandFlux[3];
    for (int b = 0; b < 3; ++b)
        bandFlux[b].assign(static_cast<size_t>(numFrames), 0.0f);

    std::vector<float> prevLogMag(static_cast<size_t>(numBins), 0.0f);
    std::vector<float> fftBuf(static_cast<size_t>(fftSize * 2), 0.0f);

    for (int f = 0; f < numFrames; ++f)
    {
        std::fill(fftBuf.begin(), fftBuf.end(), 0.0f);
        const int pos = f * hopSize;
        for (int i = 0; i < fftSize; ++i)
            fftBuf[static_cast<size_t>(i)] = mono[static_cast<size_t>(pos + i)] * hann[static_cast<size_t>(i)];

        fft.performFrequencyOnlyForwardTransform(fftBuf.data());

        for (int b = 0; b < 3; ++b)
        {
            float sumDiff = 0.0f;
            const int count = std::max(1, bands[b].hiBin - bands[b].loBin + 1);
            for (int bin = bands[b].loBin; bin <= bands[b].hiBin; ++bin)
            {
                const float lm = std::log1p(100.0f * fftBuf[static_cast<size_t>(bin)]);
                if (f > 0)
                {
                    const float diff = lm - prevLogMag[static_cast<size_t>(bin)];
                    if (diff > 0.0f)
                        sumDiff += diff;
                }
                prevLogMag[static_cast<size_t>(bin)] = lm;
            }
            bandFlux[b][static_cast<size_t>(f)] = sumDiff / static_cast<float>(count);
        }
    }

    // Subtract local moving average (25 frames ~ 145 ms), normalize each band, and combine
    std::vector<float> flux(static_cast<size_t>(numFrames), 0.0f);
    constexpr int maHalf = 12;

    for (int b = 0; b < 3; ++b)
    {
        std::vector<float> cleaned(static_cast<size_t>(numFrames), 0.0f);
        double sum = 0.0;
        double sumSq = 0.0;

        for (int f = 0; f < numFrames; ++f)
        {
            const int lo = std::max(0, f - maHalf);
            const int hi = std::min(numFrames - 1, f + maHalf);
            float avg = 0.0f;
            for (int k = lo; k <= hi; ++k)
                avg += bandFlux[b][static_cast<size_t>(k)];
            avg /= static_cast<float>(hi - lo + 1);

            const float v = std::max(0.0f, bandFlux[b][static_cast<size_t>(f)] - avg);
            cleaned[static_cast<size_t>(f)] = v;
            sum += v;
            sumSq += static_cast<double>(v) * static_cast<double>(v);
        }

        const double mean = sum / static_cast<double>(numFrames);
        const double var = std::max(0.0, (sumSq / static_cast<double>(numFrames)) - mean * mean);
        const float stdDev = static_cast<float>(std::sqrt(var));
        if (stdDev > 1e-6f)
        {
            const float scale = bands[b].weight / stdDev;
            for (int f = 0; f < numFrames; ++f)
                flux[static_cast<size_t>(f)] += cleaned[static_cast<size_t>(f)] * scale;
        }
    }

    // Harmonic Fourier Tempogram over integer BPMs 70..190
    // Captures fundamental beat grid + half-time (0.5x) + 8th (2x) + 16th (4x) subdivisions
    constexpr double kHarmMults[4]   = { 0.5, 1.0, 2.0, 4.0 };
    constexpr double kHarmWeights[4] = { 0.45, 1.0, 0.65, 0.25 };
    constexpr double kTwoPi = 6.283185307179586476925;

    double bestScore = 0.0;
    int bestBpm = 0;

    for (int bpm = 70; bpm <= 190; ++bpm)
    {
        const double beatHz = static_cast<double>(bpm) / 60.0;
        double score = 0.0;

        for (int h = 0; h < 4; ++h)
        {
            const double omega = kTwoPi * (beatHz * kHarmMults[h]) / envSr;
            const double cosStep = std::cos(omega);
            const double sinStep = std::sin(omega);

            double c = 1.0;
            double s = 0.0;
            double re = 0.0;
            double im = 0.0;

            for (int f = 0; f < numFrames; ++f)
            {
                const double v = static_cast<double>(flux[static_cast<size_t>(f)]);
                re += v * c;
                im += v * s;
                const double nextC = c * cosStep - s * sinStep;
                const double nextS = s * cosStep + c * sinStep;
                c = nextC;
                s = nextS;
            }

            const double mag = std::sqrt(re * re + im * im) / static_cast<double>(numFrames);
            score += kHarmWeights[h] * mag;
        }

        // Mild perceptual prior around 128 BPM to break exact 2:1 octave ties cleanly
        const double prior = std::exp(-0.5 * std::pow(std::log2(static_cast<double>(bpm) / 128.0) / 0.60, 2.0));
        const double weighted = score * (0.85 + 0.15 * prior);

        if (weighted > bestScore)
        {
            bestScore = weighted;
            bestBpm = bpm;
        }
    }

    if (bestScore < 0.015)
        return 0.0f;

    return static_cast<float>(bestBpm);
}

} // namespace snapkey
