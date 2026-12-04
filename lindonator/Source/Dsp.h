#pragma once

#include <juce_core/juce_core.h>
#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

namespace lnd::dsp
{
constexpr float pi = juce::MathConstants<float>::pi;
constexpr float twoPi = juce::MathConstants<float>::twoPi;

inline float wrap01 (float x) noexcept { return x - std::floor (x); }
inline float dbToGain (float db) noexcept { return std::pow (10.0f, db * 0.05f); }

class DelayLine
{
public:
    void prepare (int maxDelaySamples)
    {
        int n = 1;
        while (n < maxDelaySamples + 8)
            n <<= 1;
        buf.assign ((size_t) n, 0.0f);
        mask = n - 1;
        w = 0;
    }

    void clear() { std::fill (buf.begin(), buf.end(), 0.0f); }
    int size() const noexcept { return mask + 1; }

    void push (float x) noexcept
    {
        buf[(size_t) w] = x;
        w = (w + 1) & mask;
    }

    // d = 0 is the most recently pushed sample
    float read (float d) const noexcept
    {
        d = juce::jlimit (1.0f, (float) (mask - 4), d);
        const float rp = (float) (w - 1 + size()) - d;
        const int i = (int) rp;
        const float f = rp - (float) i;
        const float xm1 = buf[(size_t) ((i - 1) & mask)];
        const float x0 = buf[(size_t) (i & mask)];
        const float x1 = buf[(size_t) ((i + 1) & mask)];
        const float x2 = buf[(size_t) ((i + 2) & mask)];
        const float c1 = 0.5f * (x1 - xm1);
        const float c2 = xm1 - 2.5f * x0 + 2.0f * x1 - 0.5f * x2;
        const float c3 = 0.5f * (x2 - xm1) + 1.5f * (x0 - x1);
        return ((c3 * f + c2) * f + c1) * f + x0;
    }

    float readInt (int d) const noexcept { return buf[(size_t) ((w - 1 - d + size()) & mask)]; }

private:
    std::vector<float> buf;
    int mask = 0, w = 0;
};

// RBJ biquad, transposed direct form II, stereo
class Biquad
{
public:
    void reset() { z1[0] = z1[1] = z2[0] = z2[1] = 0.0f; }

    void lowpass (double sr, double f, double q) { set (sr, f, q, 0.0, 0); }
    void highpass (double sr, double f, double q) { set (sr, f, q, 0.0, 1); }
    void lowShelf (double sr, double f, double db) { set (sr, f, 0.707, db, 2); }
    void highShelf (double sr, double f, double db) { set (sr, f, 0.707, db, 3); }

    float process (int ch, float x) noexcept
    {
        const float y = b0 * x + z1[ch];
        z1[ch] = b1 * x - a1 * y + z2[ch];
        z2[ch] = b2 * x - a2 * y;
        return y;
    }

private:
    void set (double sr, double f, double q, double db, int type)
    {
        f = juce::jlimit (10.0, sr * 0.45, f);
        const double w0 = juce::MathConstants<double>::twoPi * f / sr;
        const double cw = std::cos (w0), sw = std::sin (w0);
        double nb0 = 1, nb1 = 0, nb2 = 0, na0 = 1, na1 = 0, na2 = 0;

        if (type <= 1)
        {
            const double alpha = sw / (2.0 * q);
            na0 = 1 + alpha;
            na1 = -2 * cw;
            na2 = 1 - alpha;
            if (type == 0)
            {
                nb0 = (1 - cw) / 2;
                nb1 = 1 - cw;
                nb2 = (1 - cw) / 2;
            }
            else
            {
                nb0 = (1 + cw) / 2;
                nb1 = -(1 + cw);
                nb2 = (1 + cw) / 2;
            }
        }
        else
        {
            const double A = std::pow (10.0, db / 40.0);
            const double alpha = sw / 2.0 * std::sqrt (2.0);
            const double sA = 2.0 * std::sqrt (A) * alpha;
            if (type == 2)
            {
                nb0 = A * ((A + 1) - (A - 1) * cw + sA);
                nb1 = 2 * A * ((A - 1) - (A + 1) * cw);
                nb2 = A * ((A + 1) - (A - 1) * cw - sA);
                na0 = (A + 1) + (A - 1) * cw + sA;
                na1 = -2 * ((A - 1) + (A + 1) * cw);
                na2 = (A + 1) + (A - 1) * cw - sA;
            }
            else
            {
                nb0 = A * ((A + 1) + (A - 1) * cw + sA);
                nb1 = -2 * A * ((A - 1) + (A + 1) * cw);
                nb2 = A * ((A + 1) + (A - 1) * cw - sA);
                na0 = (A + 1) - (A - 1) * cw + sA;
                na1 = 2 * ((A - 1) - (A + 1) * cw);
                na2 = (A + 1) - (A - 1) * cw - sA;
            }
        }

        b0 = (float) (nb0 / na0);
        b1 = (float) (nb1 / na0);
        b2 = (float) (nb2 / na0);
        a1 = (float) (na1 / na0);
        a2 = (float) (na2 / na0);
    }

    float b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0;
    float z1[2] {}, z2[2] {};
};

// Topology-preserving state variable filter (cheap to modulate per sample)
class Svf
{
public:
    void reset() { s1[0] = s1[1] = s2[0] = s2[1] = 0.0f; }

    void set (float sr, float f, float q) noexcept
    {
        g = std::tan (pi * juce::jlimit (20.0f, sr * 0.45f, f) / sr);
        k = 1.0f / q;
        a1 = 1.0f / (1.0f + g * (g + k));
    }

    float bandpass (int ch, float x) noexcept
    {
        const float v1 = a1 * (s1[ch] + g * (x - s2[ch]));
        const float v2 = s2[ch] + g * v1;
        s1[ch] = 2.0f * v1 - s1[ch];
        s2[ch] = 2.0f * v2 - s2[ch];
        return v1;
    }

private:
    float g = 0.1f, k = 1.0f, a1 = 1.0f;
    float s1[2] {}, s2[2] {};
};

// Smoothed random walk in [-1, 1]
class RandomWalk
{
public:
    explicit RandomWalk (int seed = 1) : rng (seed) {}

    void prepare (float sampleRate) { sr = sampleRate; }

    float next (float rateHz) noexcept
    {
        counter -= rateHz / sr;
        if (counter <= 0.0f)
        {
            counter += 1.0f;
            target = rng.nextFloat() * 2.0f - 1.0f;
        }
        const float a = 1.0f - std::exp (-twoPi * rateHz * 0.7f / sr);
        slow += (target - slow) * a;
        value += (slow - value) * a;
        return value;
    }

private:
    juce::Random rng;
    float sr = 44100.0f, counter = 0.0f, target = 0.0f, slow = 0.0f, value = 0.0f;
};

// Fixed 90-degree phase splitter (Olli Niemitalo's allpass pair)
class Hilbert
{
public:
    void reset()
    {
        for (auto& s : st)
            s = {};
        delayed = 0.0f;
    }

    void process (float x, float& i, float& q) noexcept
    {
        static constexpr float ca[4] = { 0.6923878f, 0.9360654322959f, 0.9882295226860f, 0.9987488452737f };
        static constexpr float cb[4] = { 0.4021921162426f, 0.8561710882420f, 0.9722909545651f, 0.9952884791278f };
        float a = x, b = x;
        for (int n = 0; n < 4; ++n)
        {
            a = section (st[(size_t) n], ca[n] * ca[n], a);
            b = section (st[(size_t) n + 4], cb[n] * cb[n], b);
        }
        i = delayed;
        delayed = a;
        q = b;
    }

private:
    struct S
    {
        float x1 = 0, x2 = 0, y1 = 0, y2 = 0;
    };

    static float section (S& s, float c, float x) noexcept
    {
        const float y = c * (x + s.y2) - s.x2;
        s.x2 = s.x1;
        s.x1 = x;
        s.y2 = s.y1;
        s.y1 = y;
        return y;
    }

    std::array<S, 8> st {};
    float delayed = 0.0f;
};
} // namespace lnd::dsp
