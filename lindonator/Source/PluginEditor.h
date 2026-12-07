#pragma once

#include "PluginProcessor.h"

namespace lnd::ui
{
struct Fonts
{
    juce::Typeface::Ptr manrope, manropeBold, shrikhand, lilita, dmSerif, vibes, poppins, limelight, archivo;
    static Fonts& get();
    static juce::Font make (juce::Typeface::Ptr t, float h) { return juce::Font (juce::FontOptions (t).withHeight (h)); }
};

struct Surface
{
    juce::Colour fill, line, text, dim, accent, onAccent;
    float lineWidth = 1.0f;
    bool visible = true;
};

// Visual identity of one state (or the clean glass look for noState).
struct Theme
{
    Surface side, centre;
    float radius = 12.0f;
    juce::Typeface::Ptr title, label;
    juce::Colour titleFill, titleStroke, titleShadow, ink, knobInk;
    bool labelBelow = false;
    float titleHeight = 100.0f, titleStroke_ = 0.0f, titleSkew = 0.0f, titleScaleX = 1.0f;
};

const Theme& themeFor (int state);

class Backdrop
{
public:
    void update (int state, float time);
    const juce::Image& image() const { return img; }
    const juce::Image& titleTexture() const { return titleTex; }
    static juce::Image render (int state, int w, int h, float time, int seed = 0);

private:
    juce::Image img, titleTex;
    int forState = -100;
    float lastTime = -1.0f;
};

class LookAndFeel : public juce::LookAndFeel_V4
{
public:
    void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h, float pos, float start, float end, juce::Slider&) override;
    int state = noState, stage = 0;
    float time = 0.0f;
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

    static constexpr int baseWidth = 1040, baseHeight = 760;
    void setAnimationTime (float t) { time = t; }

private:
    void timerCallback() override;
    void paintBackground (juce::Graphics&);
    void paintPanels (juce::Graphics&);
    void paintHeader (juce::Graphics&);
    void paintStates (juce::Graphics&);
    void paintCentre (juce::Graphics&);
    void paintControls (juce::Graphics&);

    juce::Rectangle<float> stateRow (int i) const; // 0 = clean, 1..numStates
    juce::Rectangle<float> stageButton (int i) const;
    juce::Rectangle<float> tuningSegment (int i) const;
    juce::Rectangle<float> chopSegment (int i) const;
    juce::Rectangle<float> presetButton (int i) const; // 0 = prev, 1 = name, 2 = next
    void loadProgram (int program);

    LindonatorProcessor& proc;
    LookAndFeel lnf;
    Backdrop backdrop;
    std::array<juce::Image, numStates + 1> thumbs;
    juce::Image grain;
    juce::Slider dose, mix, output, chopAmount, chopRepeat, chopReverse, slowSpeed, slowWarp;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> doseAtt, mixAtt, outAtt, chopAtt, chopRepeatAtt, chopReverseAtt, slowAtt, warpAtt;
    std::unique_ptr<juce::ParameterAttachment> stateAtt, tuningAtt, chopRateAtt;
    int stateIndex = noState, tuningIndex = 0, chopRateIndex = 1, hoverRow = -1, hoverStage = -1, hoverTuning = -1, hoverChop = -1, hoverPreset = -1;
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
