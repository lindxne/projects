#pragma once

#include "PluginProcessor.h"

namespace lnd::ui
{
struct Fonts
{
    juce::Typeface::Ptr manrope, manropeBold, shrikhand, lilita, dmSerif, vibes, poppins, limelight, archivo, cinzel, orbitron, raleway;
    static Fonts& get();
    static juce::Typeface::Ptr lookFont (int index); // the 10 fonts offered for user looks
    static const char* lookFontName (int index);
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

// Horizontal fader: click or drag sets the value under the mouse, Shift drags at a sixth of the speed without jumping.
struct Fader : juce::Slider
{
    void mouseDown (const juce::MouseEvent& e) override
    {
        lastX = e.position.x;
        fine = e.mods.isShiftDown();
        setSliderSnapsToMousePosition (! fine);
        juce::Slider::mouseDown (e);
        fineValue = getValue();
    }
    void mouseDrag (const juce::MouseEvent& e) override
    {
        fine = fine || e.mods.isShiftDown();
        if (fine) // once Shift was used, stay relative so pressing or releasing it never jumps
        {
            const double span = (getMaximum() - getMinimum()) / juce::jmax (1.0, (double) getWidth());
            fineValue = juce::jlimit (getMinimum(), getMaximum(),
                                      fineValue + (e.position.x - lastX) * span / (e.mods.isShiftDown() ? 6.0 : 1.0));
            setValue (fineValue, juce::sendNotificationSync); // fineValue keeps sub-step moves so slow drags add up
        }
        else
        {
            juce::Slider::mouseDrag (e);
            fineValue = getValue();
        }
        lastX = e.position.x;
    }
    void mouseUp (const juce::MouseEvent& e) override
    {
        juce::Slider::mouseUp (e);
        setSliderSnapsToMousePosition (true);
        fine = false;
    }
    float lastX = 0.0f;
    double fineValue = 0.0;
    bool fine = false;
};

class LookAndFeel : public juce::LookAndFeel_V4
{
public:
    void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h, float pos, float start, float end, juce::Slider&) override;
    void drawLinearSlider (juce::Graphics&, int x, int y, int w, int h, float pos, float minPos, float maxPos,
                           juce::Slider::SliderStyle, juce::Slider&) override;
    int state = noState, stage = 0;
    float time = 0.0f;
    const Theme* theme = nullptr;
};

// Side panel that edits the look of a user preset and saves it.
class LookEditor : public juce::Component
{
public:
    LookEditor (Look& look, const Theme& theme);
    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseUp (const juce::MouseEvent&) override;
    std::function<void()> onChange, onCancel;
    std::function<void (const juce::String&)> onSave;
    static constexpr int numSwatches = 20;

private:
    juce::Rectangle<float> swatch (int slot, int i) const;
    juce::Rectangle<float> fontButton (int i) const;
    void changed();
    Look& look;
    const Theme& theme;
    juce::TextEditor name;
    juce::Slider liquid, orbs, shimmer, size, speed;
    juce::TextButton save { "SAVE" }, cancel { "CANCEL" };
};

class MainView : public juce::Component, private juce::Timer
{
public:
    explicit MainView (LindonatorProcessor&);
    ~MainView() override;
    void paint (juce::Graphics&) override;
    void paintOverChildren (juce::Graphics&) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
    void mouseMove (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override;

    static constexpr int baseWidth = 1040, baseHeight = 760;
    void setAnimationTime (float t) { time = t; bgStale = true; }
    void openLookEditor();
    static constexpr int customVis = -2; // visual id of a user look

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
    juce::Rectangle<float> barArea (int i) const;
    juce::Rectangle<float> saveButton() const { return { 668, 20, 64, 32 }; }
    juce::Rectangle<float> fxButton() const { return { 740, 20, 104, 32 }; }
    juce::Rectangle<float> chopToggle() const { return { 364, 618, 50, 24 }; }
    juce::Rectangle<float> slowCard() const { return { 782, 630, 228, 102 }; }
    juce::uint64 uiKey() const;
    bool isAnimated() const;
    float fxInterval() const;
    void setFxMode (int m);    void loadProgram (int program);
    void closeLookEditor (bool keep);
    const Theme& theme();
    void paintLookBackground (juce::Graphics&);

    LindonatorProcessor& proc;
    LookAndFeel lnf;
    Backdrop backdrop;
    std::array<juce::Image, numStates + 1> thumbs;
    juce::Image grain;
    juce::Slider dose, mix, output, chopAmount, chopRepeat, chopReverse;
    Fader slowSpeed, slowWarp;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> doseAtt, mixAtt, outAtt, chopAtt, chopRepeatAtt, chopReverseAtt, slowAtt, warpAtt;
    std::unique_ptr<juce::ParameterAttachment> stateAtt, tuningAtt, chopRateAtt, chopOnAtt;
    bool chopEnabled = true;
    int fxMode = 1; // 0 smooth, 1 eco, 2 still
    juce::Image bgCache, bgLow; // composed background, rebuilt only when it visibly changes
    float bgTime = -1.0f, bgScale = 0.0f, lastFullTime = -1.0f, lastLevel = -1.0f;
    int bgVis = -999;
    bool bgStale = true;
    juce::uint64 bgKey = 0, lastKey = 0;
    int stateIndex = noState, tuningIndex = 0, chopRateIndex = 1, hoverRow = -1, hoverStage = -1, hoverTuning = -1, hoverChop = -1, hoverPreset = -1;
    float time = 0.0f, level = 0.0f;
    int vis = noState, dragBar = -1, hoverBar = -1;
    float dragValue = 0.0f, dragLastX = 0.0f;
    Theme lookTheme;
    juce::Image lookImg;
    float lookImgTime = -1.0f;
    std::unique_ptr<LookEditor> lookEditor;
    Look lookBeforeEdit;
    juce::String nameBeforeEdit;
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
