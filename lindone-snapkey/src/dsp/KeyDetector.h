#pragma once

#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_dsp/juce_dsp.h>
#include <array>
#include <atomic>

namespace snapkey
{

struct KeyResult
{
    int root = 0;            // 0 = C, 1 = C#, ..., 11 = B
    bool isMinor = false;
    juce::String keyName;    // e.g. "F# Minor"
    juce::String shortName;  // e.g. "F#m"
    juce::String camelot;    // e.g. "11A"
    juce::String relativeKey; // e.g. "A Major (11B)"
    float confidence = 0.0f; // 0.0 .. 1.0
    bool valid = false;
};

class KeyDetector
{
public:
    KeyDetector();

    // Offline analysis of a decoded audio buffer (skips leading silence automatically).
    static KeyResult analyzeBuffer(const juce::AudioBuffer<float>& buffer,
                                   double sampleRate,
                                   int startSample = 0);

    // Real-time / live stream analysis
    void prepareLive(double sampleRate);
    void resetLive();

    // Called on audio thread (lock-free FIFO push)
    void pushLiveAudio(const juce::AudioBuffer<float>& buffer);

    // Called periodically on UI/background thread to drain FIFO and update key
    bool processLivePending();

    KeyResult getLiveResult() const;
    bool hasLiveSignal() const { return liveFramesAccumulated.load() > 4; }

    static juce::String noteName(int pitchClass, bool preferFlat = false);
    static juce::String camelotCode(int pitchClass, bool isMinor);
    static KeyResult matchChroma(const std::array<double, 12>& chroma);

private:
    static void accumulateFrameChroma(const float* timeDomainWindowed,
                                      int fftSize,
                                      double sampleRate,
                                      juce::dsp::FFT& fft,
                                      std::vector<float>& fftBuf,
                                      std::array<double, 12>& chromaOut);

    double liveSampleRate = 44100.0;
    static constexpr int liveFftOrder = 12; // 4096
    static constexpr int liveFftSize = 1 << liveFftOrder;
    static constexpr int liveHopSize = 2048;

    juce::AbstractFifo liveFifo { 65536 };
    std::vector<float> liveRingBuffer;

    std::vector<float> liveFrameBuffer;
    int liveFrameWritePos = 0;

    juce::dsp::FFT liveFft { liveFftOrder };
    std::vector<float> liveFftWork;
    std::vector<float> liveHannWindow;

    std::array<double, 12> liveChroma {};
    std::atomic<int> liveFramesAccumulated { 0 };
    mutable juce::SpinLock resultLock;
    KeyResult liveResult;
};

} // namespace snapkey
