#pragma once

#include "Dsp.h"
#include "EngineParams.h"
#include <juce_dsp/juce_dsp.h>

namespace lnd
{
class Engine
{
public:
    void prepare (double sampleRate, int maxBlockSize);
    void reset();

    // Processes stereo audio in place. ppq < 0 means "no host position, free-run".
    void process (float* left, float* right, int numSamples, const EngineParams& target, double bpm, double ppq);

private:
    static constexpr int subBlock = 32;

    struct Fader
    {
        float a = 0.0f;
        bool wasOff = true;
    };

    template <typename Fn>
    void withFader (Fader& f, bool on, float* l, float* r, int n, Fn&& fn);

    void processSub (float* l, float* r, int n);
    void updateFilters();

    double sr = 44100.0;
    float fadeStep = 0.001f;
    EngineParams cur, tgt;
    bool snap = true, active = false;

    double beat = 0.0, bpmNow = 120.0;

    // pitch shifter
    dsp::DelayLine psLine[2];
    float psPhase = 0.0f, psWindow = 2048.0f;
    Fader psFade;

    // wow / flutter / drunk
    dsp::DelayLine modLine[2];
    dsp::RandomWalk walk[2] { dsp::RandomWalk (11), dsp::RandomWalk (29) };
    float wowPhase = 0.0f, flutPhase = 0.0f;
    Fader modFade;

    // tone
    dsp::Biquad lp1, lp2, hp, lowShelf, highShelf;
    float lastLp = -1, lastHp = -1, lastLs = -100, lastHs = -100;
    float breathePhase = 0.0f, breatheValue = 0.0f;

    // drive / comp
    float compEnv = 0.0f;
    Fader driveFade, compFade;

    // freq shifter
    dsp::Hilbert hilbert[2];
    float shiftPhase[2] {};
    Fader shiftFade;

    juce::dsp::Phaser<float> phaser;
    juce::dsp::Chorus<float> chorus;
    Fader phaserFade, chorusFade;

    // trem / wah
    dsp::Svf wahFilter;
    float tremPhase = 0.0f;
    Fader tremFade;

    // stutter
    dsp::DelayLine stutLine[2];
    long long lastGrid = -1;
    int stutFilled = 0, sliceLen = 0, repeatPos = 0, repeatsLeft = 0, sliceStartDelay = 0;
    bool repeating = false, reversed = false;
    float stutEnv = 0.0f;
    juce::Random rng { 7 };

    // echo
    dsp::DelayLine echoLine[2];
    float echoLp[2] {}, echoHp[2] {}, echoTime = 0.0f;
    bool echoActive = false;

    // reverb (8-line FDN)
    static constexpr int fdnN = 8;
    dsp::DelayLine fdn[fdnN], preDelay[2], diff[2][4];
    float fdnLp[fdnN] {}, fdnLen[fdnN] {}, fdnGain[fdnN] {};
    float fdnLfo = 0.0f;
    bool reverbActive = false;

    // space
    float panPhase = 0.0f;

    // level match
    float inEnv = 0.0f, outEnv = 0.0f, matchGain = 1.0f;
};
} // namespace lnd
