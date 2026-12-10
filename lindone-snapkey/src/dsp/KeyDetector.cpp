#include "KeyDetector.h"
#include <cmath>
#include <algorithm>
#include <numeric>

namespace snapkey
{

namespace
{
// Sha'ath (KeyFinder) key profiles — well-calibrated for modern pop, hip-hop, and electronic beats.
constexpr std::array<double, 12> kMajorProfile = {
    6.35, 2.23, 3.48, 2.33, 4.38, 4.09,
    2.52, 5.19, 2.39, 3.66, 2.29, 2.88
};

constexpr std::array<double, 12> kMinorProfile = {
    6.33, 2.68, 3.52, 5.38, 2.60, 3.53,
    2.54, 4.75, 3.98, 2.69, 3.34, 3.17
};

// Flat-preferred roots for clean musical naming (e.g. Bb, Eb, Ab)
constexpr bool kMajorPreferFlat[12] = {
    false, true, false, true, false, true,
    false, false, true, false, true, false
};

constexpr bool kMinorPreferFlat[12] = {
    false, false, false, true, false, false,
    false, false, false, false, true, false
};

double pearsonCorrelation(const std::array<double, 12>& a, const std::array<double, 12>& b, int shift)
{
    double meanA = 0.0, meanB = 0.0;
    for (int i = 0; i < 12; ++i)
    {
        meanA += a[static_cast<size_t>(i)];
        meanB += b[static_cast<size_t>(i)];
    }
    meanA /= 12.0;
    meanB /= 12.0;

    double num = 0.0, denA = 0.0, denB = 0.0;
    for (int i = 0; i < 12; ++i)
    {
        const double da = a[static_cast<size_t>((i + shift) % 12)] - meanA;
        const double db = b[static_cast<size_t>(i)] - meanB;
        num += da * db;
        denA += da * da;
        denB += db * db;
    }

    const double denom = std::sqrt(denA * denB);
    return denom > 1e-12 ? (num / denom) : 0.0;
}
} // namespace

KeyDetector::KeyDetector()
    : liveRingBuffer(65536, 0.0f),
      liveFrameBuffer(static_cast<size_t>(liveFftSize), 0.0f),
      liveFftWork(static_cast<size_t>(liveFftSize * 2), 0.0f),
      liveHannWindow(static_cast<size_t>(liveFftSize), 0.0f)
{
    for (int i = 0; i < liveFftSize; ++i)
        liveHannWindow[static_cast<size_t>(i)] =
            0.5f * (1.0f - std::cos(2.0f * juce::MathConstants<float>::pi * static_cast<float>(i) / static_cast<float>(liveFftSize - 1)));
}

juce::String KeyDetector::noteName(int pitchClass, bool preferFlat)
{
    static const char* sharpNames[12] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
    static const char* flatNames[12]  = { "C", "Db", "D", "Eb", "E", "F", "Gb", "G", "Ab", "A", "Bb", "B" };
    const int pc = ((pitchClass % 12) + 12) % 12;
    return preferFlat ? flatNames[pc] : sharpNames[pc];
}

juce::String KeyDetector::camelotCode(int pitchClass, bool isMinor)
{
    // Index by pitch class C=0 .. B=11
    static const char* majorCam[12] = {
        "8B", "3B", "10B", "5B", "12B", "7B", "2B", "9B", "4B", "11B", "6B", "1B"
    };
    static const char* minorCam[12] = {
        "5A", "12A", "7A", "2A", "9A", "4A", "11A", "6A", "1A", "8A", "3A", "10A"
    };
    const int pc = ((pitchClass % 12) + 12) % 12;
    return isMinor ? minorCam[pc] : majorCam[pc];
}

KeyResult KeyDetector::matchChroma(const std::array<double, 12>& chroma)
{
    KeyResult res;
    double totalEnergy = 0.0;
    for (double v : chroma)
        totalEnergy += v;

    if (totalEnergy < 1e-6)
        return res;

    std::array<double, 12> norm {};
    for (size_t i = 0; i < 12; ++i)
        norm[i] = chroma[i] / totalEnergy;

    double bestCorr = -2.0;
    double secondCorr = -2.0;
    int bestRoot = 0;
    bool bestIsMinor = false;

    for (int root = 0; root < 12; ++root)
    {
        const double majCorr = pearsonCorrelation(norm, kMajorProfile, root);
        if (majCorr > bestCorr)
        {
            secondCorr = bestCorr;
            bestCorr = majCorr;
            bestRoot = root;
            bestIsMinor = false;
        }
        else if (majCorr > secondCorr)
        {
            secondCorr = majCorr;
        }

        const double minCorr = pearsonCorrelation(norm, kMinorProfile, root);
        if (minCorr > bestCorr)
        {
            secondCorr = bestCorr;
            bestCorr = minCorr;
            bestRoot = root;
            bestIsMinor = true;
        }
        else if (minCorr > secondCorr)
        {
            secondCorr = minCorr;
        }
    }

    res.valid = bestCorr > 0.15;
    res.root = bestRoot;
    res.isMinor = bestIsMinor;

    const bool useFlat = bestIsMinor ? kMinorPreferFlat[bestRoot] : kMajorPreferFlat[bestRoot];
    const auto rootStr = noteName(bestRoot, useFlat);
    res.keyName = rootStr + (bestIsMinor ? " Minor" : " Major");
    res.shortName = rootStr + (bestIsMinor ? "m" : "");
    res.camelot = camelotCode(bestRoot, bestIsMinor);

    const int relRoot = bestIsMinor ? ((bestRoot + 3) % 12) : ((bestRoot + 9) % 12);
    const bool relMinor = !bestIsMinor;
    const bool relFlat = relMinor ? kMinorPreferFlat[relRoot] : kMajorPreferFlat[relRoot];
    res.relativeKey = noteName(relRoot, relFlat) + (relMinor ? " Minor (" : " Major (")
                    + camelotCode(relRoot, relMinor) + ")";

    // Map correlation & margin to intuitive 0..1 confidence
    const double margin = std::max(0.0, bestCorr - secondCorr);
    const double rawConf = std::clamp((bestCorr * 0.75) + (margin * 1.25), 0.0, 1.0);
    res.confidence = static_cast<float>(rawConf);
    return res;
}

void KeyDetector::accumulateFrameChroma(const float* timeDomainWindowed,
                                        int fftSize,
                                        double sampleRate,
                                        juce::dsp::FFT& fft,
                                        std::vector<float>& fftBuf,
                                        std::array<double, 12>& chromaOut)
{
    std::fill(fftBuf.begin(), fftBuf.end(), 0.0f);
    std::copy(timeDomainWindowed, timeDomainWindowed + fftSize, fftBuf.begin());

    fft.performFrequencyOnlyForwardTransform(fftBuf.data());

    const int numBins = fftSize / 2;
    const double binHz = sampleRate / static_cast<double>(fftSize);

    // Musical pitch range: C2 (~65.4 Hz) to C#7 (~2217 Hz)
    const int minBin = std::max(1, static_cast<int>(std::floor(60.0 / binHz)));
    const int maxBin = std::min(numBins - 1, static_cast<int>(std::ceil(2250.0 / binHz)));

    double maxMag = 0.0;
    for (int bin = minBin; bin <= maxBin; ++bin)
        maxMag = std::max(maxMag, static_cast<double>(fftBuf[static_cast<size_t>(bin)]));

    if (maxMag < 1e-4)
        return;

    std::array<double, 12> frameChroma {};
    double frameSum = 0.0;

    for (int bin = minBin; bin <= maxBin; ++bin)
    {
        const double normMag = static_cast<double>(fftBuf[static_cast<size_t>(bin)]) / maxMag;
        if (normMag < 0.02)
            continue;

        const double freq = static_cast<double>(bin) * binHz;
        // MIDI note number (A4 = 440 Hz = 69)
        const double midi = 69.0 + 12.0 * std::log2(freq / 440.0);
        const double nearest = std::round(midi);
        const double distSemitones = std::abs(midi - nearest);

        // Soft Gaussian weighting around exact semitone center to reject off-pitch percussion noise
        if (distSemitones > 0.45)
            continue;

        const double pitchWeight = std::exp(-0.5 * (distSemitones / 0.18) * (distSemitones / 0.18));
        // Power-weighted normalized magnitude preserves fundamentals over weak overtones
        const double energy = std::pow(normMag, 1.5) * pitchWeight;

        // Mild emphasis on midrange harmonic content (110 Hz - 1100 Hz)
        const double bandWeight = (freq >= 110.0 && freq <= 1100.0) ? 1.25 : 0.85;

        const int pc = ((static_cast<int>(nearest) % 12) + 12) % 12;
        frameChroma[static_cast<size_t>(pc)] += energy * bandWeight;
        frameSum += energy * bandWeight;
    }

    if (frameSum > 0.01)
    {
        for (size_t i = 0; i < 12; ++i)
            chromaOut[i] += frameChroma[i] / frameSum;
    }
}

KeyResult KeyDetector::analyzeBuffer(const juce::AudioBuffer<float>& buffer,
                                     double sampleRate,
                                     int startSample)
{
    const int totalSamples = buffer.getNumSamples();
    const int numChannels = buffer.getNumChannels();
    if (totalSamples <= 0 || numChannels <= 0 || sampleRate <= 0.0)
        return {};

    const int fftOrder = (sampleRate > 50000.0) ? 13 : 12;
    const int fftSize = 1 << fftOrder;
    const int hopSize = fftSize / 2;

    const int begin = std::clamp(startSample, 0, std::max(0, totalSamples - 1));
    const int available = totalSamples - begin;
    if (available < fftSize)
        return {};

    // Sample up to ~75 seconds evenly across the track so full harmonic progression is captured fast
    const int maxFrames = 600;
    const int totalPossibleFrames = (available - fftSize) / hopSize + 1;
    const int frameStride = std::max(1, totalPossibleFrames / maxFrames);

    juce::dsp::FFT fft(fftOrder);
    std::vector<float> hann(static_cast<size_t>(fftSize), 0.0f);
    for (int i = 0; i < fftSize; ++i)
        hann[static_cast<size_t>(i)] =
            0.5f * (1.0f - std::cos(2.0f * juce::MathConstants<float>::pi * static_cast<float>(i) / static_cast<float>(fftSize - 1)));

    std::vector<float> windowed(static_cast<size_t>(fftSize), 0.0f);
    std::vector<float> fftBuf(static_cast<size_t>(fftSize * 2), 0.0f);
    std::array<double, 12> totalChroma {};

    const float invCh = 1.0f / static_cast<float>(numChannels);

    for (int f = 0; f < totalPossibleFrames; f += frameStride)
    {
        const int pos = begin + f * hopSize;
        if (pos + fftSize > totalSamples)
            break;

        float peak = 0.0f;
        for (int i = 0; i < fftSize; ++i)
        {
            float sum = 0.0f;
            for (int ch = 0; ch < numChannels; ++ch)
                sum += buffer.getSample(ch, pos + i);
            const float mono = sum * invCh;
            peak = std::max(peak, std::abs(mono));
            windowed[static_cast<size_t>(i)] = mono * hann[static_cast<size_t>(i)];
        }

        // Ignore silent frames
        if (peak < 0.005f)
            continue;

        accumulateFrameChroma(windowed.data(), fftSize, sampleRate, fft, fftBuf, totalChroma);
    }

    return matchChroma(totalChroma);
}

void KeyDetector::prepareLive(double sampleRate)
{
    liveSampleRate = sampleRate > 0.0 ? sampleRate : 44100.0;
    resetLive();
}

void KeyDetector::resetLive()
{
    liveFifo.reset();
    liveFrameWritePos = 0;
    std::fill(liveFrameBuffer.begin(), liveFrameBuffer.end(), 0.0f);
    liveChroma.fill(0.0);
    liveFramesAccumulated.store(0);

    const juce::SpinLock::ScopedLockType sl(resultLock);
    liveResult = {};
}

void KeyDetector::pushLiveAudio(const juce::AudioBuffer<float>& buffer)
{
    const int numSamples = buffer.getNumSamples();
    const int numChannels = buffer.getNumChannels();
    if (numSamples <= 0 || numChannels <= 0)
        return;

    int start1 = 0, size1 = 0, start2 = 0, size2 = 0;
    liveFifo.prepareToWrite(numSamples, start1, size1, start2, size2);

    const float invCh = 1.0f / static_cast<float>(numChannels);

    auto writeChunk = [&](int dstOffset, int srcOffset, int count)
    {
        for (int i = 0; i < count; ++i)
        {
            float mono = 0.0f;
            for (int ch = 0; ch < numChannels; ++ch)
                mono += buffer.getSample(ch, srcOffset + i);
            liveRingBuffer[static_cast<size_t>(dstOffset + i)] = mono * invCh;
        }
    };

    if (size1 > 0) writeChunk(start1, 0, size1);
    if (size2 > 0) writeChunk(start2, size1, size2);

    liveFifo.finishedWrite(size1 + size2);
}

bool KeyDetector::processLivePending()
{
    const int available = liveFifo.getNumReady();
    if (available <= 0)
        return false;

    int start1 = 0, size1 = 0, start2 = 0, size2 = 0;
    liveFifo.prepareToRead(available, start1, size1, start2, size2);

    bool updated = false;
    std::vector<float> windowed(static_cast<size_t>(liveFftSize), 0.0f);

    auto feedSamples = [&](int srcOffset, int count)
    {
        for (int i = 0; i < count; ++i)
        {
            liveFrameBuffer[static_cast<size_t>(liveFrameWritePos++)] =
                liveRingBuffer[static_cast<size_t>(srcOffset + i)];

            if (liveFrameWritePos >= liveFftSize)
            {
                float peak = 0.0f;
                for (int k = 0; k < liveFftSize; ++k)
                {
                    const float s = liveFrameBuffer[static_cast<size_t>(k)];
                    peak = std::max(peak, std::abs(s));
                    windowed[static_cast<size_t>(k)] = s * liveHannWindow[static_cast<size_t>(k)];
                }

                if (peak >= 0.006f)
                {
                    // Gentle exponential forgetting (~15s window) so live mode adapts to new beats
                    for (double& c : liveChroma)
                        c *= 0.994;

                    accumulateFrameChroma(windowed.data(), liveFftSize, liveSampleRate,
                                          liveFft, liveFftWork, liveChroma);
                    liveFramesAccumulated.fetch_add(1);
                    updated = true;
                }

                // Overlap by 50%
                std::memmove(liveFrameBuffer.data(),
                             liveFrameBuffer.data() + liveHopSize,
                             static_cast<size_t>(liveFftSize - liveHopSize) * sizeof(float));
                liveFrameWritePos = liveFftSize - liveHopSize;
            }
        }
    };

    if (size1 > 0) feedSamples(start1, size1);
    if (size2 > 0) feedSamples(start2, size2);
    liveFifo.finishedRead(size1 + size2);

    if (updated && liveFramesAccumulated.load() >= 4)
    {
        auto res = matchChroma(liveChroma);
        const juce::SpinLock::ScopedLockType sl(resultLock);
        liveResult = res;
        return true;
    }

    return false;
}

KeyResult KeyDetector::getLiveResult() const
{
    const juce::SpinLock::ScopedLockType sl(resultLock);
    return liveResult;
}

} // namespace snapkey
