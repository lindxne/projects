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

    // CHOP: works on Clean, reversed slices, stays finite and in range
    {
        LindonatorProcessor p;
        p.prepareToPlay (48000.0, 512);
        setParam (p, "state", 0.0f);
        setParam (p, "chop", 60.0f);
        setParam (p, "chopRate", 2.0f);
        setParam (p, "chopRepeat", 4.0f);
        setParam (p, "chopReverse", 100.0f);
        CHECK (p.makeTarget()[lnd::StutGrid] == 4.0f && p.makeTarget()[lnd::StutRepeats] == 4.0f, "chop overlay");
        juce::AudioBuffer<float> buf (2, 512);
        juce::MidiBuffer midi;
        float diff = 0.0f, peak = 0.0f;
        bool finite = true;
        for (int b = 0; b < 400; ++b)
        {
            for (int c = 0; c < 2; ++c)
                for (int i = 0; i < 512; ++i)
                    buf.setSample (c, i, 0.4f * std::sin ((float) (b * 512 + i) * 0.0021f * (1.0f + (float) ((b / 12) % 5))));
            juce::AudioBuffer<float> ref (buf);
            p.processBlock (buf, midi);
            for (int c = 0; c < 2; ++c)
                for (int i = 0; i < 512; ++i)
                {
                    const float y = buf.getSample (c, i);
                    finite = finite && std::isfinite (y);
                    peak = juce::jmax (peak, std::abs (y));
                    diff = juce::jmax (diff, std::abs (y - ref.getSample (c, i)));
                }
        }
        std::printf ("clean+chop max diff %.3f peak %.3f\n", diff, peak);
        CHECK (finite && peak <= 1.0f, "chop output range");
        CHECK (diff > 0.05f, "chop had no effect");

        // chop 0 keeps the state's own stutter settings
        setParam (p, "state", 2.0f);
        setParam (p, "dose", 100.0f);
        setParam (p, "chop", 0.0f);
        const auto e = p.makeTarget(), ref = lnd::makeParams (1, 1.0f, 0.0f);
        CHECK (e.v == ref.v, "chop 0 must not change state params");

        setParam (p, "slow", 20.0f);
        setParam (p, "warp", 50.0f);
        const auto sl = p.makeTarget();
        CHECK (std::abs (sl[lnd::Pitch] - (ref[lnd::Pitch] + 12.0f * std::log2 (0.8f))) < 1e-3f, "slow pitch");
        CHECK (sl[lnd::Wow] >= 0.3f - 1e-4f && sl[lnd::LpHz] <= 16000.0f, "slow tape tone / warp");
    }

    // CHOP off bypasses every slice, the state's own too, and keeps the CHOP settings
    {
        LindonatorProcessor p;
        p.prepareToPlay (48000.0, 512);
        setParam (p, "state", (float) lnd::State::Lean + 1.0f);
        setParam (p, "dose", 100.0f);
        setParam (p, "chop", 60.0f);
        setParam (p, "chopRepeat", 4.0f);
        CHECK (p.makeTarget()[lnd::Stutter] > 0.5f, "chop on slices");
        setParam (p, "chopOn", 0.0f);
        CHECK (! p.isChopEnabled() && p.makeTarget()[lnd::Stutter] == 0.0f, "chop off removes all slicing");
        setParam (p, "chop", 0.0f);
        CHECK (p.makeTarget()[lnd::Stutter] == 0.0f, "chop off removes state slicing");
        setParam (p, "chop", 60.0f);
        setParam (p, "chopOn", 1.0f);
        CHECK (std::abs (p.makeTarget()[lnd::Stutter] - 0.6f) < 1e-4f && p.makeTarget()[lnd::StutRepeats] == 4.0f, "chop on restores settings");

        setParam (p, "state", 0.0f);
        setParam (p, "chopOn", 0.0f);
        juce::AudioBuffer<float> buf (2, 512);
        juce::MidiBuffer midi;
        float diff = 0.0f;
        for (int b = 0; b < 200; ++b)
        {
            for (int c = 0; c < 2; ++c)
                for (int i = 0; i < 512; ++i)
                    buf.setSample (c, i, 0.4f * std::sin ((float) (b * 512 + i) * 0.0021f));
            juce::AudioBuffer<float> ref (buf);
            p.processBlock (buf, midi);
            for (int c = 0; c < 2; ++c)
                for (int i = 0; i < 512; ++i)
                    diff = juce::jmax (diff, std::abs (buf.getSample (c, i) - ref.getSample (c, i)));
        }
        std::printf ("clean+chop off max diff %.5f\n", diff);
        CHECK (diff < 1e-3f, "chop off on Clean passes audio through");

        p.setCurrentProgram (1);
        CHECK (p.isChopEnabled(), "program load turns chop back on");
    }

    // programs: Clean, factory presets, then states x stages
    {
        LindonatorProcessor p;
        CHECK (p.getNumPrograms() == 1 + lnd::numFactoryPresets() + lnd::numStates * lnd::numStages, "program count");
        for (int k = 0; k < p.getNumPrograms(); ++k)
        {
            const auto pr = lnd::programPreset (k);
            p.setCurrentProgram (k);
            CHECK (p.getPresetLabel() == pr.name, "program label " + juce::String (k) + " " + p.getPresetLabel());
            CHECK ((int) p.apvts.getRawParameterValue ("state")->load() == pr.stateChoice, "program state " + pr.name);
            CHECK (std::abs (p.apvts.getRawParameterValue ("chop")->load() - pr.chop) < 0.5f, "program chop " + pr.name);
            if (pr.dose >= 0.0f)
                CHECK (std::abs (p.getDose01() * 100.0f - pr.dose) < 0.5f, "program dose " + pr.name);
        }
        p.setCurrentProgram (lnd::programForFactoryPreset (0));
        setParam (p, "dose", 33.0f);
        CHECK (p.getPresetLabel().endsWith (" *"), "modified preset label");
        juce::MemoryBlock mb;
        p.getStateInformation (mb);
        LindonatorProcessor q;
        q.setStateInformation (mb.getData(), (int) mb.getSize());
        CHECK (q.getCurrentProgram() == lnd::programForFactoryPreset (0), "program saved with state");
    }

    // engine trims: every module can be pushed up from Clean and pulled down in a state
    {
        LindonatorProcessor p;
        p.prepareToPlay (48000.0, 512);
        const auto neutral = p.makeTarget();
        for (int m = 0; m < lnd::numModules; ++m)
        {
            setParam (p, lnd::moduleParamIds[m], 100.0f);
            const auto up = lnd::moduleLevels (p.makeTarget());
            CHECK (up[(size_t) m] > lnd::moduleLevels (neutral)[(size_t) m] + 0.2f, juce::String ("trim up ") + lnd::moduleNames[m]);
            juce::Random rng (7 + m);
            float rms = 0.0f;
            bool finite = true;
            render (p, 48000.0, 512, 1.0, rng, false, rms, finite);
            CHECK (finite, juce::String ("trim finite ") + lnd::moduleNames[m]);
            setParam (p, lnd::moduleParamIds[m], 0.0f);
        }
        CHECK (p.makeTarget().v == neutral.v, "trims at 0 = no change");
        setParam (p, "state", 8.0f); // slowed + reverb
        setParam (p, "dose", 100.0f);
        const auto st = lnd::moduleLevels (p.makeTarget());
        setParam (p, "tSpace", -100.0f);
        setParam (p, "tSlow", -100.0f);
        const auto e = p.makeTarget();
        CHECK (st[5] > 0.5f && e[lnd::ReverbMix] < 1e-4f && std::abs (e[lnd::Pitch]) < 1e-4f, "trim down removes module");
        CHECK (p.getPresetLabel().endsWith ("*") || p.getPresetLabel() != lnd::programPreset (p.getCurrentProgram()).name, "trims mark preset edited");
    }

    // new states: slowed + reverb is lower and wetter, sped up is higher
    {
        const auto sr = lnd::makeParams ((int) lnd::State::Slowed, 1.0f, 440.0f);
        const auto su = lnd::makeParams ((int) lnd::State::SpedUp, 1.0f, 440.0f);
        CHECK (sr[lnd::Pitch] < -3.0f && sr[lnd::ReverbMix] > 0.4f, "slowed + reverb params");
        CHECK (su[lnd::Pitch] > 3.0f && su[lnd::ReverbMix] < 0.2f, "sped up params");
    }

    // user preset with look: save to file, load back, persists in project state
    {
        LindonatorProcessor p;
        setParam (p, "state", 9.0f);
        setParam (p, "dose", 70.0f);
        setParam (p, "tEcho", 40.0f);
        p.look.a = juce::Colour (0xff112233);
        p.look.orbs = 0.9f;
        p.look.size = 1.6f;
        p.look.font = 9;
        const auto file = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("lnd-test").getChildFile ("Night Drive.lindonator");
        CHECK (p.saveUserPreset (file), "save user preset");
        LindonatorProcessor q;
        CHECK (q.loadUserPreset (file), "load user preset");
        CHECK (q.getStateIndex() == 8 && std::abs (q.getDose01() - 0.7f) < 0.01f, "user preset sound");
        CHECK (std::abs (q.apvts.getRawParameterValue ("tEcho")->load() - 40.0f) < 0.1f, "user preset trims");
        CHECK (q.look.active && q.look.a == juce::Colour (0xff112233) && q.look.font == 9 && std::abs (q.look.size - 1.6f) < 1e-3f, "user preset look");
        CHECK (q.getPresetLabel() == "Night Drive", "user preset label");
        juce::MemoryBlock mb;
        q.getStateInformation (mb);
        LindonatorProcessor r;
        r.setStateInformation (mb.getData(), (int) mb.getSize());
        CHECK (r.look.active && r.look.orbs > 0.89f && r.getPresetLabel() == "Night Drive", "look saved in project");
        CHECK (! r.apvts.state.getChildWithName ("LOOK").isValid(), "look not inside apvts tree");
        r.setCurrentProgram (0);
        CHECK (! r.look.active && r.getPresetLabel() == "Clean", "factory program clears look");
        auto bad = lnd::Look::fromTree (juce::ValueTree ("LOOK").setProperty ("font", 99, nullptr).setProperty ("size", 50.0f, nullptr));
        CHECK (bad.font == lnd::numLookFonts - 1 && bad.size <= 2.0f, "look bounds");
        file.getParentDirectory().deleteRecursively();
    }

    std::printf (failures == 0 ? "ALL TESTS PASSED\n" : "%d FAILURES\n", failures);
    return failures == 0 ? 0 : 1;
}
