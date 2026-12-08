#include "Engine.h"

namespace lnd
{
using namespace dsp;

namespace
{
constexpr float fdnBaseMs[8] = { 29.7f, 37.1f, 41.1f, 43.7f, 53.3f, 59.9f, 67.1f, 73.3f };
constexpr float diffMs[2][4] = { { 4.7f, 3.6f, 12.7f, 9.3f }, { 5.3f, 3.1f, 11.9f, 8.6f } };

inline float softClip (float x) noexcept
{
    const float ax = std::abs (x);
    if (ax <= 0.7f)
        return x;
    return std::copysign (0.7f + 0.3f * std::tanh ((ax - 0.7f) / 0.3f), x);
}
} // namespace

void Engine::prepare (double sampleRate, int maxBlockSize)
{
    sr = sampleRate;
    fadeStep = (float) (1.0 / (0.02 * sr));

    psWindow = (float) (0.05 * sr);
    for (auto& l : psLine)
        l.prepare ((int) (psWindow * 1.2f) + 16);
    for (auto& l : modLine)
        l.prepare ((int) (0.04 * sr));
    for (auto& w : walk)
        w.prepare ((float) sr);
    for (auto& l : stutLine)
        l.prepare ((int) (6.0 * sr));
    for (auto& l : echoLine)
        l.prepare ((int) (4.1 * sr));
    for (int i = 0; i < fdnN; ++i)
        fdn[i].prepare ((int) (fdnBaseMs[i] * 0.001 * 2.2 * sr) + 64);
    for (int c = 0; c < 2; ++c)
    {
        preDelay[c].prepare ((int) (0.2 * sr));
        for (int k = 0; k < 4; ++k)
            diff[c][k].prepare ((int) (diffMs[c][k] * 0.001 * sr) + 8);
    }

    juce::dsp::ProcessSpec spec { sr, (juce::uint32) juce::jmax (subBlock, maxBlockSize), 2 };
    phaser.prepare (spec);
    chorus.prepare (spec);
    reset();
}

void Engine::reset()
{
    for (auto* l : { &psLine[0], &psLine[1], &modLine[0], &modLine[1], &stutLine[0], &stutLine[1], &echoLine[0], &echoLine[1], &preDelay[0], &preDelay[1] })
        l->clear();
    for (auto& l : fdn)
        l.clear();
    for (auto& c : diff)
        for (auto& l : c)
            l.clear();
    for (auto* b : { &lp1, &lp2, &hp, &lowShelf, &highShelf })
        b->reset();
    for (auto& h : hilbert)
        h.reset();
    wahFilter.reset();
    phaser.reset();
    chorus.reset();
    for (auto* f : { &psFade, &modFade, &driveFade, &compFade, &shiftFade, &phaserFade, &chorusFade, &tremFade })
        *f = {};
    std::fill (std::begin (fdnLp), std::end (fdnLp), 0.0f);
    echoLp[0] = echoLp[1] = echoHp[0] = echoHp[1] = 0.0f;
    echoActive = reverbActive = repeating = reversed = false;
    stutEnv = compEnv = inEnv = outEnv = 0.0f;
    matchGain = 1.0f;
    lastGrid = -1;
    stutFilled = 0;
    lastLp = lastHp = -1.0f;
    lastLs = lastHs = -100.0f;
    snap = true;
}

template <typename Fn>
void Engine::withFader (Fader& f, bool on, float* l, float* r, int n, Fn&& fn)
{
    const float a0 = f.a;
    const float a1 = on ? juce::jmin (1.0f, a0 + fadeStep * (float) n) : juce::jmax (0.0f, a0 - fadeStep * (float) n);
    f.a = a1;

    if (a0 <= 0.0f && a1 <= 0.0f)
    {
        f.wasOff = true;
        return;
    }
    active = true;

    const bool resetState = f.wasOff;
    f.wasOff = false;

    if (a0 >= 1.0f && a1 >= 1.0f)
    {
        fn (l, r, n, resetState);
        return;
    }

    float dl[subBlock], dr[subBlock];
    std::copy (l, l + n, dl);
    std::copy (r, r + n, dr);
    fn (l, r, n, resetState);
    for (int i = 0; i < n; ++i)
    {
        const float a = a0 + (a1 - a0) * (float) (i + 1) / (float) n;
        l[i] = dl[i] + (l[i] - dl[i]) * a;
        r[i] = dr[i] + (r[i] - dr[i]) * a;
    }
}

void Engine::process (float* left, float* right, int numSamples, const EngineParams& target, double bpm, double ppq)
{
    tgt = target;
    bpmNow = juce::jlimit (30.0, 300.0, bpm);
    if (ppq >= 0.0)
        beat = ppq;

    for (int start = 0; start < numSamples; start += subBlock)
    {
        const int n = juce::jmin (subBlock, numSamples - start);
        if (snap)
        {
            cur = tgt;
            snap = false;
        }
        else
        {
            const float coef = (float) (1.0 - std::exp (-(double) n / (0.12 * sr)));
            for (size_t i = 0; i < cur.v.size(); ++i)
                cur.v[i] += (tgt.v[i] - cur.v[i]) * coef;
        }
        processSub (left + start, right + start, n);
    }
}

void Engine::updateFilters()
{
    const float lpHz = cur[LpHz] * std::pow (2.0f, -1.5f * cur[Breathe] * (0.5f + 0.5f * breatheValue));
    if (std::abs (lpHz - lastLp) > 0.5f)
    {
        lp1.lowpass (sr, lpHz, 0.54);
        lp2.lowpass (sr, lpHz, 1.31);
        lastLp = lpHz;
    }
    if (std::abs (cur[HpHz] - lastHp) > 0.05f)
    {
        hp.highpass (sr, cur[HpHz], 0.707);
        lastHp = cur[HpHz];
    }
    if (std::abs (cur[LowShelfDb] - lastLs) > 0.01f)
    {
        lowShelf.lowShelf (sr, 90.0, cur[LowShelfDb]);
        lastLs = cur[LowShelfDb];
    }
    if (std::abs (cur[HighShelfDb] - lastHs) > 0.01f)
    {
        highShelf.highShelf (sr, 6000.0, cur[HighShelfDb]);
        lastHs = cur[HighShelfDb];
    }
}

void Engine::processSub (float* l, float* r, int n)
{
    const float fs = (float) sr;
    const double beatInc = bpmNow / 60.0 / sr;
    const double beatStart = beat;
    beat += beatInc * n;

    active = false;
    float inPow = 0.0f;
    for (int i = 0; i < n; ++i)
        inPow += l[i] * l[i] + r[i] * r[i];

    breathePhase = wrap01 (breathePhase + cur[BreatheRate] * (float) n / fs);
    breatheValue = std::sin (twoPi * breathePhase);

    // 1. pitch shift
    withFader (psFade, std::abs (cur[Pitch]) > 0.001f, l, r, n, [&] (float* L, float* R, int N, bool resetState) {
        if (resetState)
        {
            psLine[0].clear();
            psLine[1].clear();
        }
        const float ratio = std::exp2 (cur[Pitch] / 12.0f);
        const float inc = (1.0f - ratio) / psWindow;
        for (int i = 0; i < N; ++i)
        {
            psLine[0].push (L[i]);
            psLine[1].push (R[i]);
            const float p2 = wrap01 (psPhase + 0.5f);
            const float d1 = psPhase * psWindow + 2.0f, d2 = p2 * psWindow + 2.0f;
            const float g1 = 0.5f - 0.5f * std::cos (twoPi * psPhase);
            const float g2 = 1.0f - g1;
            L[i] = g1 * psLine[0].read (d1) + g2 * psLine[0].read (d2);
            R[i] = g1 * psLine[1].read (d1) + g2 * psLine[1].read (d2);
            psPhase = wrap01 (psPhase + inc);
        }
    });

    // 2. wow / flutter / drunk drift
    const bool modOn = cur[Wow] + cur[Flutter] + cur[Drunk] > 0.0005f;
    withFader (modFade, modOn, l, r, n, [&] (float* L, float* R, int N, bool) {
        const float ms = fs * 0.001f;
        const float base = 16.0f * ms;
        for (int i = 0; i < N; ++i)
        {
            wowPhase = wrap01 (wowPhase + cur[WowRate] / fs);
            flutPhase = wrap01 (flutPhase + 7.3f / fs);
            float* io[2] = { L, R };
            for (int c = 0; c < 2; ++c)
            {
                const float off = c == 0 ? 0.0f : 0.31f;
                const float d = base
                              + cur[Wow] * 3.0f * ms * std::sin (twoPi * (wowPhase + off))
                              + cur[Flutter] * 0.4f * ms * std::sin (twoPi * (flutPhase + off))
                              + cur[Drunk] * 8.0f * ms * walk[c].next (0.9f);
                modLine[c].push (io[c][i]);
                io[c][i] = modLine[c].read (d);
            }
        }
    });

    // 3. tone
    updateFilters();
    {
        const float lpAmt = juce::jlimit (0.0f, 1.0f, (20000.0f - cur[LpHz]) / 2000.0f + cur[Breathe] * 4.0f);
        const float hpAmt = juce::jlimit (0.0f, 1.0f, (cur[HpHz] - 20.0f) / 20.0f);
        const bool ls = std::abs (cur[LowShelfDb]) > 0.01f, hs = std::abs (cur[HighShelfDb]) > 0.01f;
        if (lpAmt > 0.0f || hpAmt > 0.0f || ls || hs)
        {
            active = true;
            float* io[2] = { l, r };
            for (int c = 0; c < 2; ++c)
                for (int i = 0; i < n; ++i)
                {
                    float x = io[c][i];
                    if (ls)
                        x = lowShelf.process (c, x);
                    if (hs)
                        x = highShelf.process (c, x);
                    if (lpAmt > 0.0f)
                        x += (lp2.process (c, lp1.process (c, x)) - x) * lpAmt;
                    if (hpAmt > 0.0f)
                        x += (hp.process (c, x) - x) * hpAmt;
                    io[c][i] = x;
                }
        }
    }

    // 4. drive
    withFader (driveFade, cur[Drive] > 0.001f, l, r, n, [&] (float* L, float* R, int N, bool) {
        const float k = 1.0f + 12.0f * cur[Drive];
        const float bias = 0.15f * cur[Drive];
        const float norm = 1.0f / std::sqrt (k);
        const float tb = std::tanh (bias);
        for (int i = 0; i < N; ++i)
        {
            L[i] = (std::tanh (k * L[i] + bias) - tb) * norm;
            R[i] = (std::tanh (k * R[i] + bias) - tb) * norm;
        }
    });

    // 5. compression
    withFader (compFade, cur[Comp] > 0.001f, l, r, n, [&] (float* L, float* R, int N, bool) {
        const float thr = -12.0f - 24.0f * cur[Comp];
        const float ratio = 1.0f + 6.0f * cur[Comp];
        const float att = 1.0f - std::exp (-1.0f / (0.004f * fs));
        const float rel = 1.0f - std::exp (-1.0f / (0.12f * fs));
        const float makeup = dbToGain (0.5f * (-12.0f - thr) * (1.0f - 1.0f / ratio));
        for (int i = 0; i < N; ++i)
        {
            const float x = juce::jmax (std::abs (L[i]), std::abs (R[i]));
            compEnv += (x - compEnv) * (x > compEnv ? att : rel);
            const float db = juce::Decibels::gainToDecibels (compEnv, -120.0f);
            const float over = db - thr;
            const float g = makeup * (over > 0.0f ? dbToGain (-over * (1.0f - 1.0f / ratio)) : 1.0f);
            L[i] *= g;
            R[i] *= g;
        }
    });

    // 6. frequency shifter
    withFader (shiftFade, cur[ShiftMix] > 0.001f, l, r, n, [&] (float* L, float* R, int N, bool) {
        float* io[2] = { L, R };
        for (int c = 0; c < 2; ++c)
        {
            const float inc = cur[ShiftHz] * (c == 0 ? 1.0f : -1.07f) / fs;
            for (int i = 0; i < N; ++i)
            {
                float re, im;
                hilbert[c].process (io[c][i], re, im);
                shiftPhase[c] = wrap01 (shiftPhase[c] + inc);
                const float s = re * std::cos (twoPi * shiftPhase[c]) - im * std::sin (twoPi * shiftPhase[c]);
                io[c][i] += (s - io[c][i]) * cur[ShiftMix];
            }
        }
    });

    // 7. phaser / chorus
    withFader (phaserFade, cur[PhaserMix] > 0.001f, l, r, n, [&] (float* L, float* R, int N, bool) {
        phaser.setRate (cur[PhaserRate]);
        phaser.setDepth (0.8f);
        phaser.setCentreFrequency (900.0f);
        phaser.setFeedback (0.55f);
        phaser.setMix (juce::jlimit (0.0f, 1.0f, cur[PhaserMix]));
        float* ch[2] = { L, R };
        juce::dsp::AudioBlock<float> block (ch, 2, (size_t) N);
        phaser.process (juce::dsp::ProcessContextReplacing<float> (block));
    });
    withFader (chorusFade, cur[ChorusMix] > 0.001f, l, r, n, [&] (float* L, float* R, int N, bool) {
        chorus.setRate (cur[ChorusRate]);
        chorus.setDepth (0.35f);
        chorus.setCentreDelay (9.0f);
        chorus.setFeedback (0.1f);
        chorus.setMix (juce::jlimit (0.0f, 1.0f, cur[ChorusMix]));
        float* ch[2] = { L, R };
        juce::dsp::AudioBlock<float> block (ch, 2, (size_t) N);
        chorus.process (juce::dsp::ProcessContextReplacing<float> (block));
    });

    // 8. tremolo + wah (nitrous "wah-wah")
    withFader (tremFade, cur[Trem] + cur[Wah] > 0.001f, l, r, n, [&] (float* L, float* R, int N, bool) {
        for (int i = 0; i < N; ++i)
        {
            tremPhase = wrap01 (tremPhase + cur[TremRate] / fs);
            const float s = std::sin (twoPi * tremPhase);
            if ((i & 7) == 0)
                wahFilter.set (fs, 650.0f * std::exp2 (1.3f * s), 3.5f);
            const float g = 1.0f - cur[Trem] * (0.5f + 0.5f * s);
            const float bl = wahFilter.bandpass (0, L[i]), br = wahFilter.bandpass (1, R[i]);
            L[i] = (L[i] + (bl * 2.5f - L[i]) * cur[Wah]) * g;
            R[i] = (R[i] + (br * 2.5f - R[i]) * cur[Wah]) * g;
        }
    });

    // 9. stutter / chop (slice repeats on a tempo grid, optionally reversed)
    {
        const float prob = tgt[Stutter] > 0.0f ? cur[Stutter] : 0.0f; // off (or bypassed) stops slicing at once, not after smoothing
        const double grid = juce::jlimit (1.0, 8.0, (double) tgt[StutGrid]);
        const int lineSize = stutLine[0].size();
        if (! repeating && stutEnv <= 0.0f) // a running slice keeps the length it was captured with
            sliceLen = juce::jlimit (64, lineSize / 2, (int) (60.0 / bpmNow / grid * sr));
        const float envStep = 1.0f / (0.004f * fs);
        if (prob <= 0.001f)
            repeating = false; // switched off: fade back to live audio now
        for (int i = 0; i < n; ++i)
        {
            stutLine[0].push (l[i]);
            stutLine[1].push (r[i]);
            stutFilled = juce::jmin (stutFilled + 1, lineSize);

            const long long step = (long long) std::floor ((beatStart + beatInc * i) * grid);
            if (step != lastGrid)
            {
                lastGrid = step;
                if (repeating && repeatsLeft > 0)
                {
                    --repeatsLeft;
                    repeatPos = 0;
                }
                else if (repeating)
                    repeating = false;
                else if (prob > 0.001f && stutFilled >= sliceLen && rng.nextFloat() < prob)
                {
                    repeating = true;
                    const int plays = (int) tgt[StutRepeats];
                    repeatsLeft = juce::jmin (plays >= 1 ? plays - 1 : rng.nextInt (3), lineSize / sliceLen - 2);
                    reversed = rng.nextFloat() < tgt[StutReverse];
                    repeatPos = 0;
                    sliceStartDelay = sliceLen;
                }
            }

            stutEnv = repeating ? juce::jmin (1.0f, stutEnv + envStep) : juce::jmax (0.0f, stutEnv - envStep);
            if (stutEnv > 0.0f)
            {
                active = true;
                // the slice started sliceStartDelay samples before the trigger; it keeps receding as we write
                const int k = reversed ? juce::jmax (0, sliceLen - 1 - repeatPos) : repeatPos;
                const int d = juce::jlimit (1, lineSize - 8, sliceStartDelay - k);
                const float edge = juce::jmin (1.0f, (float) juce::jmin (repeatPos, sliceLen - repeatPos) / 64.0f);
                const float sl = stutLine[0].readInt (d) * edge, sr2 = stutLine[1].readInt (d) * edge;
                l[i] += (sl - l[i]) * stutEnv;
                r[i] += (sr2 - r[i]) * stutEnv;
            }
            if (repeating || stutEnv > 0.0f)
            {
                ++sliceStartDelay;
                repeatPos = juce::jmin (repeatPos + 1, sliceLen);
            }
        }
    }

    // 10. echo (ping-pong send, darkening feedback)
    if (cur[EchoMix] > 0.0005f)
    {
        if (! echoActive)
        {
            echoLine[0].clear();
            echoLine[1].clear();
            echoLp[0] = echoLp[1] = echoHp[0] = echoHp[1] = 0.0f;
            echoTime = 0.0f;
        }
        echoActive = true;
        active = true;
        const float seconds = tgt[EchoSec] > 0.0f ? tgt[EchoSec] : cur[EchoBeats] * (float) (60.0 / bpmNow);
        const float targetTime = juce::jlimit (64.0f, 4.0f * fs, seconds * fs);
        if (echoTime <= 0.0f)
            echoTime = targetTime;
        const float lpc = 1.0f - std::exp (-twoPi * cur[EchoToneHz] / fs);
        const float hpc = 1.0f - std::exp (-twoPi * 120.0f / fs);
        const float fb = juce::jlimit (0.0f, 0.85f, cur[EchoFb]);
        for (int i = 0; i < n; ++i)
        {
            echoTime += (targetTime - echoTime) * 0.0005f;
            float y[2] = { echoLine[0].read (echoTime), echoLine[1].read (echoTime) };
            float f[2];
            for (int c = 0; c < 2; ++c)
            {
                echoLp[c] += (y[c] - echoLp[c]) * lpc;
                echoHp[c] += (echoLp[c] - echoHp[c]) * hpc;
                f[c] = std::tanh ((echoLp[c] - echoHp[c]) * 1.2f) / 1.2f;
            }
            echoLine[0].push (0.5f * (l[i] + r[i]) + f[1] * fb);
            echoLine[1].push (f[0] * fb);
            l[i] += y[0] * cur[EchoMix];
            r[i] += y[1] * cur[EchoMix];
        }
    }
    else
        echoActive = false;

    // 11. reverb (FDN)
    const float revMix = juce::jlimit (0.0f, 1.0f, cur[ReverbMix] * (1.0f + 0.3f * cur[Breathe] * breatheValue));
    if (revMix > 0.0005f)
    {
        if (! reverbActive)
        {
            for (auto& line : fdn)
                line.clear();
            for (int c = 0; c < 2; ++c)
            {
                preDelay[c].clear();
                for (auto& line : diff[c])
                    line.clear();
            }
            std::fill (std::begin (fdnLp), std::end (fdnLp), 0.0f);
        }
        reverbActive = true;
        active = true;

        float gSum = 0.0f;
        for (int k = 0; k < fdnN; ++k)
        {
            fdnLen[k] = fdnBaseMs[k] * 0.001f * fs * juce::jlimit (0.3f, 2.0f, cur[ReverbSize]);
            fdnGain[k] = std::pow (10.0f, -3.0f * fdnLen[k] / (juce::jmax (0.2f, cur[ReverbDecay]) * fs));
            gSum += fdnGain[k];
        }
        const float gAvg = gSum / (float) fdnN;
        const float inGain = juce::jlimit (0.08f, 1.0f, std::sqrt (1.0f - gAvg * gAvg) * 1.6f);
        const float damp = juce::jlimit (0.0f, 0.95f, cur[ReverbDamp]);
        const float preD = 0.02f * fs * cur[ReverbSize];
        const float dry = 1.0f - 0.65f * revMix;
        const float wet = revMix * 0.9f;

        for (int i = 0; i < n; ++i)
        {
            fdnLfo = wrap01 (fdnLfo + 0.37f / fs);
            const float mod = std::sin (twoPi * fdnLfo) * 0.0008f * fs;

            float in[2] = { l[i], r[i] };
            for (int c = 0; c < 2; ++c)
            {
                preDelay[c].push (in[c] * inGain);
                float x = preDelay[c].read (preD);
                for (int k = 0; k < 4; ++k)
                {
                    const float z = diff[c][k].readInt ((int) (diffMs[c][k] * 0.001f * fs));
                    const float wv = x - 0.6f * z;
                    diff[c][k].push (wv);
                    x = z + 0.6f * wv;
                }
                in[c] = x;
            }

            float y[fdnN];
            float sum = 0.0f;
            for (int k = 0; k < fdnN; ++k)
            {
                const float m = (k == 0 || k == 3 || k == 5) ? mod * (k == 3 ? -1.0f : 1.0f) : 0.0f;
                const float v = fdn[k].read (fdnLen[k] + m);
                fdnLp[k] = v * (1.0f - damp) + fdnLp[k] * damp;
                y[k] = fdnLp[k] * fdnGain[k];
                sum += y[k];
            }
            sum *= 2.0f / (float) fdnN;
            for (int k = 0; k < fdnN; ++k)
                fdn[k].push (y[k] - sum + in[k & 1]);

            const float wl = y[0] - y[2] + y[4] - y[6];
            const float wr = y[1] - y[3] + y[5] - y[7];
            l[i] = l[i] * dry + wl * wet;
            r[i] = r[i] * dry + wr * wet;
        }
    }
    else
        reverbActive = false;

    // 12. pump (tempo-synced ducking after the kick transient)
    if (cur[Pump] > 0.001f)
    {
        active = true;
        for (int i = 0; i < n; ++i)
        {
            const float f = (float) wrap01 ((float) (beatStart + beatInc * i));
            const float env = f < 0.06f ? f / 0.06f : juce::square (juce::jmax (0.0f, 1.0f - (f - 0.06f) / 0.6f));
            const float g = 1.0f - cur[Pump] * 0.8f * env;
            l[i] *= g;
            r[i] *= g;
        }
    }

    // 13. width + auto-pan
    if (std::abs (cur[Width] - 1.0f) > 0.001f || cur[PanDepth] > 0.001f)
    {
        active = true;
        for (int i = 0; i < n; ++i)
        {
            panPhase = wrap01 (panPhase + cur[PanRate] / fs);
            const float m = 0.5f * (l[i] + r[i]);
            const float s = 0.5f * (l[i] - r[i]) * cur[Width];
            const float p = cur[PanDepth] * std::sin (twoPi * panPhase);
            const float ang = (p + 1.0f) * pi * 0.25f;
            l[i] = (m + s) * std::cos (ang) * juce::MathConstants<float>::sqrt2;
            r[i] = (m - s) * std::sin (ang) * juce::MathConstants<float>::sqrt2;
        }
    }

    // 14. level match + gain + safety clip
    float outPow = 0.0f;
    for (int i = 0; i < n; ++i)
        outPow += l[i] * l[i] + r[i] * r[i];
    const float envCoef = 1.0f - std::exp (-(float) n / (1.5f * fs));
    inEnv += (inPow / (float) n - inEnv) * envCoef;
    outEnv += (outPow / (float) n - outEnv) * envCoef;
    if (inEnv > 1.0e-7f && outEnv > 1.0e-9f)
    {
        const float ratio = juce::jlimit (0.3f, 4.0f, std::sqrt (inEnv / outEnv));
        const float targetGain = std::pow (ratio, 0.85f);
        matchGain += (targetGain - matchGain) * (1.0f - std::exp (-(float) n / (0.3f * fs)));
    }

    const float g = matchGain * dbToGain (cur[GainDb]);
    if (g != 1.0f)
        active = true;
    if (! active)
        return;
    if (g != 1.0f)
        for (int i = 0; i < n; ++i)
        {
            l[i] *= g;
            r[i] *= g;
        }
    for (int i = 0; i < n; ++i)
    {
        l[i] = softClip (l[i]);
        r[i] = softClip (r[i]);
    }
}
} // namespace lnd
