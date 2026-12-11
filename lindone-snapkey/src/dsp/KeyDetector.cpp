#include "KeyDetector.h"
#include <cmath>
#include <algorithm>
#include <numeric>

namespace snapkey
{

namespace
{
// Essentia EDMA key profiles (Faraldo et al. — calibrated for modern electronic, hip-hop, phonk, pop)
constexpr std::array<double, 12> kMajorProfile = {
    1.00, 0.29, 0.50, 0.40, 0.60, 0.56,
    0.32, 0.80, 0.31, 0.45, 0.42, 0.39
};

constexpr std::array<double, 12> kMinorProfile = {
    1.00, 0.31, 0.44, 0.72, 0.35, 0.48,
    0.31, 0.78, 0.50, 0.34, 0.56, 0.36
};

// Flat-preferred roots for clean musical naming (e.g. Bb, Eb, Ab)
constexpr bool kMajorPreferFlat[12] = {
    false, true, false, true, false, true,
    false, false, true, false, true, false
};

constexpr bool kMinorPreferFlat[12] = {
    false, false, false, true, false, false,
    false, false, true, false, true, false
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

float medianOfSmall(float* vals, int n)
{
    std::nth_element(vals, vals + n / 2, vals + n);
    return vals[n / 2];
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

    const double margin = std::max(0.0, bestCorr - secondCorr);
    const double rawConf = std::clamp((bestCorr * 0.78) + (margin * 1.40), 0.0, 1.0);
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

    const int minBin = std::max(1, static_cast<int>(std::floor(65.0 / binHz)));
    const int maxBin = std::min(numBins - 1, static_cast<int>(std::ceil(2100.0 / binHz)));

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
        const double midi = 69.0 + 12.0 * std::log2(freq / 440.0);
        const double nearest = std::round(midi);
        const double distSemitones = std::abs(midi - nearest);

        if (distSemitones > 0.40)
            continue;

        const double pitchWeight = std::exp(-0.5 * (distSemitones / 0.18) * (distSemitones / 0.18));
        const double energy = std::pow(normMag, 1.4) * pitchWeight;
        const double bandWeight = (freq >= 70.0 && freq <= 900.0) ? 1.30 : 0.85;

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

    const int begin = std::clamp(startSample, 0, std::max(0, totalSamples - 1));
    const int avail = totalSamples - begin;

    // Downsample 2x when sr >= 40 kHz (~22.05 kHz -> 4096-pt FFT gives 5.38 Hz/bin resolution)
    const int decimate = (sampleRate >= 40000.0) ? 2 : 1;
    const double workSr = sampleRate / static_cast<double>(decimate);

    constexpr int fftOrder = 12; // 4096-pt FFT
    constexpr int fftSize = 1 << fftOrder;
    constexpr int hopSize = fftSize / 2; // 2048 (~93 ms)

    // Analyze up to 90 seconds of audio
    const int maxSrcSamples = std::min(avail, static_cast<int>(sampleRate * 90.0));
    const int workLen = maxSrcSamples / decimate;
    if (workLen < fftSize)
        return {};

    std::vector<float> mono(static_cast<size_t>(workLen), 0.0f);
    const float invCh = 1.0f / static_cast<float>(numChannels);
    auto readMono = [&](int idx) -> float
    {
        const int clamped = std::clamp(idx, 0, totalSamples - 1);
        float s = 0.0f;
        for (int ch = 0; ch < numChannels; ++ch)
            s += buffer.getSample(ch, clamped);
        return s * invCh;
    };

    if (decimate == 2)
    {
        // 7-tap low-pass FIR before 2x decimation to prevent high-frequency hi-hats/distortion from aliasing into chroma
        constexpr float kFir[7] = { -0.043f, 0.0f, 0.293f, 0.500f, 0.293f, 0.0f, -0.043f };
        for (int i = 0; i < workLen; ++i)
        {
            const int center = begin + i * 2;
            float acc = 0.0f;
            for (int k = -3; k <= 3; ++k)
                acc += kFir[k + 3] * readMono(center + k);
            mono[static_cast<size_t>(i)] = acc;
        }
    }
    else
    {
        for (int i = 0; i < workLen; ++i)
            mono[static_cast<size_t>(i)] = readMono(begin + i);
    }

    const int numFrames = (workLen - fftSize) / hopSize + 1;
    if (numFrames <= 0)
        return {};

    // Blackman-Harris window (high sidelobe rejection for crisp harmonic peaks)
    juce::dsp::FFT fft(fftOrder);
    std::vector<float> window(static_cast<size_t>(fftSize), 0.0f);
    double winSum = 0.0;
    for (int i = 0; i < fftSize; ++i)
    {
        const double phase = 2.0 * juce::MathConstants<double>::pi * static_cast<double>(i) / static_cast<double>(fftSize - 1);
        const double w = 0.35875
                       - 0.48829 * std::cos(phase)
                       + 0.14128 * std::cos(2.0 * phase)
                       - 0.01168 * std::cos(3.0 * phase);
        window[static_cast<size_t>(i)] = static_cast<float>(w);
        winSum += w;
    }
    const float invWinSum = static_cast<float>(1.0 / std::max(1.0, winSum));

    const double binHz = workSr / static_cast<double>(fftSize);
    const int minBin = std::max(1, static_cast<int>(std::floor(40.0 / binHz)));
    const int maxBin = std::min((fftSize / 2) - 1, static_cast<int>(std::ceil(5000.0 / binHz)));
    const int numKeepBins = maxBin - minBin + 1;

    // 1. Magnitude spectrogram (40 Hz .. 5000 Hz)
    std::vector<float> spec(static_cast<size_t>(numFrames) * static_cast<size_t>(numKeepBins), 0.0f);
    std::vector<float> fftBuf(static_cast<size_t>(fftSize * 2), 0.0f);

    for (int f = 0; f < numFrames; ++f)
    {
        std::fill(fftBuf.begin(), fftBuf.end(), 0.0f);
        const int pos = f * hopSize;
        for (int i = 0; i < fftSize; ++i)
            fftBuf[static_cast<size_t>(i)] = mono[static_cast<size_t>(pos + i)] * window[static_cast<size_t>(i)];

        fft.performFrequencyOnlyForwardTransform(fftBuf.data());
        float* row = spec.data() + static_cast<size_t>(f) * static_cast<size_t>(numKeepBins);
        for (int b = 0; b < numKeepBins; ++b)
            row[b] = fftBuf[static_cast<size_t>(minBin + b)] * invWinSum;
    }

    // 2. HPSS (Harmonic-Percussive Source Separation) + Spectral Whitening + Peak Picking
    std::vector<double> meanPeaks(static_cast<size_t>(numKeepBins), 0.0);
    std::vector<float> harmRow(static_cast<size_t>(numKeepBins), 0.0f);

    constexpr int kTimeHalf = 4; // 9-frame median across time (sustained pitched harmonics)
    constexpr int kFreqHalf = 4; // 9-bin median across frequency (percussive transients)
    constexpr int kWhiteHalf = 12; // 25-bin (~135 Hz) local spectral envelope for whitening
    float tBuf[2 * kTimeHalf + 1];
    float fBuf[2 * kFreqHalf + 1];
    float wBuf[2 * kWhiteHalf + 1];

    const bool useHpss = (numFrames >= 7);

    for (int f = 0; f < numFrames; ++f)
    {
        const float* row = spec.data() + static_cast<size_t>(f) * static_cast<size_t>(numKeepBins);

        // Harmonic masking
        for (int b = 0; b < numKeepBins; ++b)
        {
            float s = row[b];
            if (useHpss)
            {
                int tn = 0;
                const int tLo = std::max(0, f - kTimeHalf);
                const int tHi = std::min(numFrames - 1, f + kTimeHalf);
                for (int tf = tLo; tf <= tHi; ++tf)
                    tBuf[tn++] = spec[static_cast<size_t>(tf) * static_cast<size_t>(numKeepBins) + static_cast<size_t>(b)];
                const float h = medianOfSmall(tBuf, tn);

                int fn = 0;
                const int fLo = std::max(0, b - kFreqHalf);
                const int fHi = std::min(numKeepBins - 1, b + kFreqHalf);
                for (int fb = fLo; fb <= fHi; ++fb)
                    fBuf[fn++] = row[fb];
                const float p = medianOfSmall(fBuf, fn);

                const float h2 = h * h;
                const float p2 = p * p;
                s *= h2 / (h2 + p2 + 1e-12f);
            }
            harmRow[static_cast<size_t>(b)] = s;
        }

        // Spectral peak picking + local median whitening
        for (int b = 1; b < numKeepBins - 1; ++b)
        {
            const float s = harmRow[static_cast<size_t>(b)];
            if (s <= harmRow[static_cast<size_t>(b - 1)] || s <= harmRow[static_cast<size_t>(b + 1)])
                continue;

            int wn = 0;
            const int wLo = std::max(0, b - kWhiteHalf);
            const int wHi = std::min(numKeepBins - 1, b + kWhiteHalf);
            for (int wb = wLo; wb <= wHi; ++wb)
                wBuf[wn++] = harmRow[static_cast<size_t>(wb)];
            const float env = medianOfSmall(wBuf, wn) + 1e-5f;

            const double whitened = std::clamp(static_cast<double>(s / env) - 1.0, 0.0, 200.0);
            if (whitened > 0.0)
                meanPeaks[static_cast<size_t>(b)] += whitened * std::log1p(20.0 * static_cast<double>(s));
        }
    }

    const double invFrames = 1.0 / static_cast<double>(numFrames);
    for (double& v : meanPeaks)
        v *= invFrames;

    // Precompute MIDI note per bin
    std::vector<double> binMidi(static_cast<size_t>(numKeepBins), 0.0);
    for (int b = 0; b < numKeepBins; ++b)
    {
        const double freq = static_cast<double>(minBin + b) * binHz;
        binMidi[static_cast<size_t>(b)] = 69.0 + 12.0 * std::log2(freq / 440.0);
    }

    // 3. Fine tuning estimation in [-0.45, +0.45] semitones using melodic midrange peaks only (180..2500 Hz)
    // so pitch-sweeping kick drums / sub-bass below 180 Hz cannot hijack tuning.
    double bestTune = 0.0;
    double bestTuneScore = -1.0;
    for (int step = -9; step <= 9; ++step)
    {
        const double shift = static_cast<double>(step) * 0.05;
        double score = 0.0;
        for (int b = 0; b < numKeepBins; ++b)
        {
            const double freq = static_cast<double>(minBin + b) * binHz;
            if (freq < 180.0 || freq > 2500.0)
                continue;
            const double pk = meanPeaks[static_cast<size_t>(b)];
            if (pk <= 0.0)
                continue;
            const double shifted = binMidi[static_cast<size_t>(b)] - shift;
            const double dist = std::abs(shifted - std::round(shifted));
            score += pk * std::exp(-0.5 * (dist / 0.12) * (dist / 0.12));
        }
        if (score > bestTuneScore)
        {
            bestTuneScore = score;
            bestTune = shift;
        }
    }

    // 4. Essentia-style HPCP with 4-harmonic sub-harmonic summation (s = 0.6^(h-1))
    constexpr double kHarmShifts[4]  = { 0.0, 12.0, 19.01955, 24.0 };
    constexpr double kHarmWeights[4] = { 1.0, 0.60, 0.36,     0.216 };

    std::array<double, 12> hpcp {};
    for (int b = 0; b < numKeepBins; ++b)
    {
        const double freq = static_cast<double>(minBin + b) * binHz;
        if (freq < 65.0)
            continue;
        const double pk = meanPeaks[static_cast<size_t>(b)];
        if (pk <= 0.0)
            continue;

        const double mBase = binMidi[static_cast<size_t>(b)] - bestTune;
        for (int h = 0; h < 4; ++h)
        {
            const double mFund = mBase - kHarmShifts[h];
            if (mFund < 36.0 || mFund > 96.0)
                continue;

            const double nearest = std::round(mFund);
            const double dist = std::abs(mFund - nearest);
            if (dist >= 0.5)
                continue;

            const double c = std::cos(juce::MathConstants<double>::pi * dist);
            const double win = c * c;
            const int pc = ((static_cast<int>(nearest) % 12) + 12) % 12;
            hpcp[static_cast<size_t>(pc)] += pk * kHarmWeights[h] * win;
        }
    }

    return matchChroma(hpcp);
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
                    for (double& c : liveChroma)
                        c *= 0.994;

                    accumulateFrameChroma(windowed.data(), liveFftSize, liveSampleRate,
                                          liveFft, liveFftWork, liveChroma);
                    liveFramesAccumulated.fetch_add(1);
                    updated = true;
                }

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
