// Offline stress test: every state x stage, several sample rates / block sizes.
#include "PluginProcessor.h"

static int failures = 0;
#define CHECK(cond, msg) do { if (! (cond)) { ++failures; std::printf ("FAIL: %s\n", juce::String (msg).toRawUTF8()); } } while (0)

static void setParam (LindonatorProcessor& p, const char* id, float plain)
{
    auto* prm = p.apvts.getParameter (id);
    prm->setValueNotifyingHost (prm->convertTo0to1 (plain));
}

static float render (LindonatorProcessor& p, double sr, int block, double seconds, juce::Random& rng, bool silence, float& rmsOut, bool& finite)
{
    juce::AudioBuffer<float> buf (2, block);
    juce::MidiBuffer midi;
    float peak = 0.0f;
    double sum = 0.0;
    long long count = 0;
    double phase = 0.0;
    finite = true;
    const int total = (int) (seconds * sr);
    for (int pos = 0; pos < total; pos += block)
    {
        const int n = juce::jmin (block, total - pos);
        buf.setSize (2, n, false, false, true);
        for (int i = 0; i < n; ++i)
        {
            float x = 0.0f;
            if (! silence)
            {
                phase += 220.0 / sr;
                x = 0.25f * (float) std::sin (juce::MathConstants<double>::twoPi * phase) + 0.1f * (rng.nextFloat() * 2.0f - 1.0f);
                if (((pos + i) % (int) (sr / 2)) < 200)
                    x += 0.6f; // clicks / transients
            }
            buf.setSample (0, i, x);
            buf.setSample (1, i, x * 0.8f);
        }
        p.processBlock (buf, midi);
        for (int c = 0; c < 2; ++c)
            for (int i = 0; i < n; ++i)
            {
                const float y = buf.getSample (c, i);
                if (! std::isfinite (y))
                    finite = false;
                peak = juce::jmax (peak, std::abs (y));
                sum += (double) y * y;
                ++count;
            }
    }
    rmsOut = (float) std::sqrt (sum / juce::jmax (1LL, count));
    return peak;
}

int main()
{
    juce::ScopedJuceInitialiser_GUI gui;
    juce::Random rng (42);

    for (double sr : { 44100.0, 48000.0, 96000.0 })
        for (int block : { 32, 441, 512 })
        {
            LindonatorProcessor p;
            p.setRateAndBufferSizeDetails (sr, block);
            p.prepareToPlay (sr, block);
            for (int s = 0; s < lnd::numStates; ++s)
                for (int stage = 0; stage <= lnd::numStages; ++stage)
                {
                    setParam (p, "state", (float) (s + 1));
                    setParam (p, "dose", stage * 20.0f);
                    setParam (p, "tuning", (float) ((s + stage) % 5));
                    float rms;
                    bool finite;
                    const float peak = render (p, sr, block, 1.5, rng, false, rms, finite);
                    const auto tag = lnd::stateDisplayName (s) + " stage " + juce::String (stage) + " @" + juce::String (sr) + "/" + juce::String (block);
                    CHECK (finite, tag + " non-finite output");
                    CHECK (peak <= 1.0f, tag + " peak " + juce::String (peak));
                    if (block == 512 && sr == 48000.0)
                        std::printf ("%-22s stage %d  peak %.3f  rms %.3f\n", lnd::stateDisplayName (s).toRawUTF8(), stage, peak, rms);
                }
            // tails must decay to silence
            float rms;
            bool finite;
            setParam (p, "state", 4.0f); // L*D: longest tail
            setParam (p, "dose", 100.0f);
            render (p, sr, block, 1.0, rng, false, rms, finite);
            render (p, sr, block, 45.0, rng, true, rms, finite);
            CHECK (finite, "tail non-finite");
            render (p, sr, block, 1.0, rng, true, rms, finite);
            CHECK (finite && rms < 1.0e-4f, "tail did not decay @" + juce::String (sr) + ": rms " + juce::String (rms));
        }

    // sober = transparent
    {
        LindonatorProcessor p;
        p.prepareToPlay (48000.0, 256);
        setParam (p, "state", 1.0f);
        setParam (p, "dose", 0.0f);
        setParam (p, "tuning", 2.0f); // 440 Hz -> no pitch change
        juce::AudioBuffer<float> buf (2, 256);
        juce::MidiBuffer midi;
        float maxErr = 0.0f;
        for (int b = 0; b < 200; ++b)
        {
            for (int c = 0; c < 2; ++c)
                for (int i = 0; i < 256; ++i)
                    buf.setSample (c, i, 0.5f * std::sin ((float) (b * 256 + i) * 0.031f + (float) c));
            juce::AudioBuffer<float> ref (buf);
            p.processBlock (buf, midi);
            if (b > 20)
                for (int c = 0; c < 2; ++c)
                    for (int i = 0; i < 256; ++i)
                        maxErr = juce::jmax (maxErr, std::abs (buf.getSample (c, i) - ref.getSample (c, i)));
        }
        std::printf ("sober max error: %g\n", maxErr);
        CHECK (maxErr < 1.0e-5f, "sober not transparent: " + juce::String (maxErr));
    }

    // state round trip
    {
        LindonatorProcessor a, b;
        setParam (a, "state", 6.0f);
        setParam (a, "dose", 73.0f);
        setParam (a, "tuning", 3.0f);
        setParam (a, "mix", 55.0f);
        juce::MemoryBlock mb;
        a.getStateInformation (mb);
        b.setStateInformation (mb.getData(), (int) mb.getSize());
        CHECK (b.getStateIndex() == 5 && std::abs (b.getDose01() - 0.73f) < 1e-3f && b.getTuningHz() == 442.0f, "state round trip");
    {
        // v0.1 project (no schema): old index 5 = K must load as L**N
        LindonatorProcessor c;
        auto tree = c.apvts.copyState();
        tree.getChildWithProperty ("id", "state").setProperty ("value", 5, nullptr);
        juce::MemoryBlock legacy;
        juce::AudioProcessor::copyXmlToBinary (*tree.createXml(), legacy);
        LindonatorProcessor d;
        d.setStateInformation (legacy.getData(), (int) legacy.getSize());
        CHECK (d.getStateIndex() == (int) lnd::State::Lean, "v0.1 state migration");
    }
    }

    std::printf (failures == 0 ? "ALL TESTS PASSED\n" : "%d FAILURES\n", failures);
    return failures == 0 ? 0 : 1;
}
