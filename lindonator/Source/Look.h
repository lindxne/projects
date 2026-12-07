#pragma once

#include <juce_graphics/juce_graphics.h>
#include <juce_data_structures/juce_data_structures.h>

namespace lnd
{
constexpr int numLookFonts = 10;

// Custom visual look saved with a user preset.
struct Look
{
    bool active = false;
    juce::String name { "My Preset" };
    juce::Colour a { 0xff1b2a6b }, b { 0xff7a2cff }, accent { 0xffffe21f };
    float liquid = 0.7f, orbs = 0.4f, shimmer = 0.3f, size = 1.0f, speed = 0.5f; // 0..1, size 0.3..2
    int font = 0;

    juce::ValueTree toTree() const
    {
        juce::ValueTree t ("LOOK");
        t.setProperty ("active", active, nullptr);
        t.setProperty ("name", name, nullptr);
        t.setProperty ("a", a.toString(), nullptr);
        t.setProperty ("b", b.toString(), nullptr);
        t.setProperty ("accent", accent.toString(), nullptr);
        t.setProperty ("liquid", liquid, nullptr);
        t.setProperty ("orbs", orbs, nullptr);
        t.setProperty ("shimmer", shimmer, nullptr);
        t.setProperty ("size", size, nullptr);
        t.setProperty ("speed", speed, nullptr);
        t.setProperty ("font", font, nullptr);
        return t;
    }

    static Look fromTree (const juce::ValueTree& t)
    {
        Look l;
        if (! t.isValid())
            return l;
        l.active = t.getProperty ("active", false);
        l.name = t.getProperty ("name", l.name).toString();
        l.a = juce::Colour::fromString (t.getProperty ("a", l.a.toString()).toString());
        l.b = juce::Colour::fromString (t.getProperty ("b", l.b.toString()).toString());
        l.accent = juce::Colour::fromString (t.getProperty ("accent", l.accent.toString()).toString());
        l.liquid = juce::jlimit (0.0f, 1.0f, (float) t.getProperty ("liquid", l.liquid));
        l.orbs = juce::jlimit (0.0f, 1.0f, (float) t.getProperty ("orbs", l.orbs));
        l.shimmer = juce::jlimit (0.0f, 1.0f, (float) t.getProperty ("shimmer", l.shimmer));
        l.size = juce::jlimit (0.3f, 2.0f, (float) t.getProperty ("size", l.size));
        l.speed = juce::jlimit (0.0f, 1.0f, (float) t.getProperty ("speed", l.speed));
        l.font = juce::jlimit (0, numLookFonts - 1, (int) t.getProperty ("font", 0));
        return l;
    }
};
} // namespace lnd
