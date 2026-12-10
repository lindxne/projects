#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include "BinaryData.h"

namespace snapkey
{

struct SnapkeyFonts
{
    juce::Typeface::Ptr medium;
    juce::Typeface::Ptr extraBold;

    SnapkeyFonts()
    {
        medium = juce::Typeface::createSystemTypefaceFor(
            snapkey_assets::ManropeMedium_ttf,
            static_cast<size_t>(snapkey_assets::ManropeMedium_ttfSize));
        extraBold = juce::Typeface::createSystemTypefaceFor(
            snapkey_assets::ManropeExtraBold_ttf,
            static_cast<size_t>(snapkey_assets::ManropeExtraBold_ttfSize));
    }

    juce::Font makeMedium(float size, float kerning = 0.0f) const
    {
        return juce::Font(juce::FontOptions(medium).withHeight(size)).withExtraKerningFactor(kerning);
    }

    juce::Font makeBold(float size, float kerning = 0.0f) const
    {
        return juce::Font(juce::FontOptions(extraBold).withHeight(size)).withExtraKerningFactor(kerning);
    }
};

class GlassLookAndFeel : public juce::LookAndFeel_V4
{
public:
    explicit GlassLookAndFeel(const SnapkeyFonts& f) : fonts(f) {}

    // Bright frosted white glass card with subtle top specular rim
    static void drawGlassPanel(juce::Graphics& g,
                               juce::Rectangle<float> bounds,
                               float radius = 16.0f,
                               float topAlpha = 0.28f,
                               float bottomAlpha = 0.14f,
                               float borderAlpha = 0.42f)
    {
        // Soft ambient drop shadow
        g.setColour(juce::Colours::black.withAlpha(0.22f));
        g.fillRoundedRectangle(bounds.translated(0.0f, 3.0f), radius);

        // Bright white frosted fill
        juce::ColourGradient grad(
            juce::Colours::white.withAlpha(topAlpha), bounds.getX(), bounds.getY(),
            juce::Colours::white.withAlpha(bottomAlpha), bounds.getX(), bounds.getBottom(),
            false);
        g.setGradientFill(grad);
        g.fillRoundedRectangle(bounds, radius);

        // Crisp specular top highlight sheen
        {
            juce::Graphics::ScopedSaveState ss(g);
            juce::Path clip;
            clip.addRoundedRectangle(bounds.reduced(0.5f), radius);
            g.reduceClipRegion(clip);

            juce::ColourGradient topSheen(
                juce::Colours::white.withAlpha(0.46f), bounds.getX(), bounds.getY(),
                juce::Colours::white.withAlpha(0.0f), bounds.getX(), bounds.getY() + 28.0f,
                false);
            g.setGradientFill(topSheen);
            g.fillRect(bounds.withHeight(28.0f));
        }

        // Crisp white glass rim border
        g.setColour(juce::Colours::white.withAlpha(borderAlpha));
        g.drawRoundedRectangle(bounds.reduced(0.5f), radius, 1.1f);
    }

    void drawButtonBackground(juce::Graphics& g,
                              juce::Button& button,
                              const juce::Colour& backgroundColour,
                              bool isHighlighted,
                              bool isDown) override
    {
        const auto bounds = button.getLocalBounds().toFloat().reduced(0.5f);
        const float radius = button.getProperties().getWithDefault("pill", true)
                                 ? bounds.getHeight() * 0.5f
                                 : 10.0f;

        const bool isActive = button.getToggleState()
                           || static_cast<bool>(button.getProperties().getWithDefault("active", false));
        const bool isEnabled = button.isEnabled();

        if (isActive && isEnabled)
        {
            auto fill = juce::Colour(0xFFF4F6FA);
            if (isDown) fill = fill.darker(0.08f);
            else if (isHighlighted) fill = juce::Colours::white;

            g.setColour(juce::Colours::white.withAlpha(0.20f));
            g.fillRoundedRectangle(bounds.expanded(1.0f), radius + 1.0f);

            g.setColour(fill);
            g.fillRoundedRectangle(bounds, radius);
            return;
        }

        juce::ignoreUnused(backgroundColour);
        float alpha = isEnabled ? 0.14f : 0.06f;
        if (isEnabled && isDown) alpha = 0.24f;
        else if (isEnabled && isHighlighted) alpha = 0.21f;

        juce::ColourGradient grad(
            juce::Colours::white.withAlpha(alpha + 0.04f), bounds.getX(), bounds.getY(),
            juce::Colours::white.withAlpha(alpha * 0.65f), bounds.getX(), bounds.getBottom(),
            false);
        g.setGradientFill(grad);
        g.fillRoundedRectangle(bounds, radius);

        g.setColour(juce::Colours::white.withAlpha(isEnabled ? (isHighlighted ? 0.45f : 0.28f) : 0.12f));
        g.drawRoundedRectangle(bounds, radius, 1.0f);
    }

    void drawButtonText(juce::Graphics& g,
                        juce::TextButton& button,
                        bool /*isHighlighted*/,
                        bool /*isDown*/) override
    {
        const bool isActive = button.getToggleState()
                           || static_cast<bool>(button.getProperties().getWithDefault("active", false));
        const bool isEnabled = button.isEnabled();

        const float fontSize = static_cast<float>(button.getProperties().getWithDefault("fontSize", 11.5f));
        const float kerning  = static_cast<float>(button.getProperties().getWithDefault("kerning", 0.10f));

        g.setFont(isActive ? fonts.makeBold(fontSize, kerning) : fonts.makeMedium(fontSize, kerning));

        if (!isEnabled)
            g.setColour(juce::Colours::white.withAlpha(0.32f));
        else if (isActive)
            g.setColour(juce::Colour(0xFF14161B));
        else
            g.setColour(juce::Colour(0xFFF2F4F8));

        g.drawFittedText(button.getButtonText(),
                         button.getLocalBounds().reduced(6, 0),
                         juce::Justification::centred, 1);
    }

    void drawLinearSlider(juce::Graphics& g,
                          int x, int y, int width, int height,
                          float sliderPos,
                          float /*minSliderPos*/,
                          float /*maxSliderPos*/,
                          juce::Slider::SliderStyle /*style*/,
                          juce::Slider& /*slider*/) override
    {
        const float trackH = 5.0f;
        const float trackY = static_cast<float>(y) + static_cast<float>(height) * 0.5f - trackH * 0.5f;
        const juce::Rectangle<float> track(static_cast<float>(x), trackY, static_cast<float>(width), trackH);

        // Frosted track
        g.setColour(juce::Colours::white.withAlpha(0.18f));
        g.fillRoundedRectangle(track, trackH * 0.5f);

        // Bright white fill
        const float fillW = juce::jlimit(0.0f, static_cast<float>(width), sliderPos - static_cast<float>(x));
        if (fillW > 0.0f)
        {
            g.setColour(juce::Colours::white.withAlpha(0.86f));
            g.fillRoundedRectangle(track.withWidth(fillW), trackH * 0.5f);
        }

        // Crisp pure-white circular thumb with soft halo
        const float thumbR = 7.0f;
        const float cx = juce::jlimit(static_cast<float>(x) + thumbR,
                                      static_cast<float>(x + width) - thumbR,
                                      sliderPos);
        const float cy = static_cast<float>(y) + static_cast<float>(height) * 0.5f;

        g.setColour(juce::Colours::white.withAlpha(0.24f));
        g.fillEllipse(cx - thumbR - 2.5f, cy - thumbR - 2.5f, (thumbR + 2.5f) * 2.0f, (thumbR + 2.5f) * 2.0f);

        g.setColour(juce::Colour(0xFFFAFAFC));
        g.fillEllipse(cx - thumbR, cy - thumbR, thumbR * 2.0f, thumbR * 2.0f);
    }

    juce::Label* createSliderTextBox(juce::Slider& slider) override
    {
        auto* l = juce::LookAndFeel_V4::createSliderTextBox(slider);
        l->setFont(fonts.makeMedium(12.0f, 0.04f));
        l->setColour(juce::Label::textColourId, juce::Colour(0xFFF2F4F8));
        l->setColour(juce::Label::backgroundColourId, juce::Colours::transparentBlack);
        l->setColour(juce::Label::outlineColourId, juce::Colours::transparentBlack);
        l->setJustificationType(juce::Justification::centredRight);
        return l;
    }

private:
    const SnapkeyFonts& fonts;
};

} // namespace snapkey
