#pragma once

#include "PluginProcessor.h"

namespace lnd::ui
{
struct Fonts
{
    juce::Typeface::Ptr display, text, bold;
    static Fonts& get();
    juce::Font displayFont (float h) const { return juce::Font (juce::FontOptions (display).withHeight (h)); }
    juce::Font textFont (float h) const { return juce::Font (juce::FontOptions (text).withHeight (h)); }
    juce::Font boldFont (float h) const { return juce::Font (juce::FontOptions (bold).withHeight (h)); }
};

juce::Colour stateColour (int state, float time);

class LookAndFeel : public juce::LookAndFeel_V4
{
public:
    LookAndFeel();
    void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h, float pos, float start, float end, juce::Slider&) override;
    juce::Colour accent = juce::Colours::white;
    float level = 0.0f, time = 0.0f;
};

class MainView : public juce::Component, private juce::Timer
{
public:
    explicit MainView (LindonatorProcessor&);
    ~MainView() override;
    void paint (juce::Graphics&) override;
    void paintOverChildren (juce::Graphics&) override;
    void resized() override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseMove (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override;

    static constexpr int baseWidth = 1040, baseHeight = 660;
    void setAnimationTime (float t) { time = t; }

private:
    void timerCallback() override;
    void paintBackground (juce::Graphics&);
    void paintHeader (juce::Graphics&);
    void paintStates (juce::Graphics&);
    void paintCentre (juce::Graphics&);
    void paintEngine (juce::Graphics&);

    juce::Rectangle<float> stateTile (int i) const;
    juce::Rectangle<float> stageButton (int i) const;
    juce::Rectangle<float> tuningSegment (int i) const;

    LindonatorProcessor& proc;
    LookAndFeel lnf;
    juce::Slider dose, mix, output;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> doseAtt, mixAtt, outAtt;
    std::unique_ptr<juce::ParameterAttachment> stateAtt, tuningAtt;
    int stateIndex = 0, tuningIndex = 0, hoverState = -1, hoverStage = -1, hoverTuning = -1;
    float time = 0.0f, level = 0.0f;
};
} // namespace lnd::ui

class LindonatorEditor : public juce::AudioProcessorEditor
{
public:
    explicit LindonatorEditor (LindonatorProcessor&);
    void resized() override;
    lnd::ui::MainView& getView() { return view; }

private:
    lnd::ui::MainView view;
};
