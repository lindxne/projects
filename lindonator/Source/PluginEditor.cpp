#include "PluginEditor.h"
#include "BinaryData.h"

namespace lnd::ui
{
namespace
{
const juce::Colour bg0 (0xff07060b), bg1 (0xff100e18), panel (0xff16131f), line (0x22ffffff), textDim (0xff8a8598), textMain (0xffefeaf7);

juce::Typeface::Ptr load (const char* data, int size)
{
    return juce::Typeface::createSystemTypefaceFor (data, (size_t) size);
}

void glow (juce::Graphics& g, juce::Point<float> c, float r, juce::Colour col, float alpha)
{
    juce::ColourGradient grad (col.withAlpha (alpha), c.x, c.y, col.withAlpha (0.0f), c.x + r, c.y, true);
    g.setGradientFill (grad);
    g.fillEllipse (c.x - r, c.y - r, r * 2.0f, r * 2.0f);
}
} // namespace

Fonts& Fonts::get()
{
    static Fonts f { load (BinaryData::UnboundedBold_ttf, BinaryData::UnboundedBold_ttfSize),
                     load (BinaryData::ManropeMedium_ttf, BinaryData::ManropeMedium_ttfSize),
                     load (BinaryData::ManropeExtraBold_ttf, BinaryData::ManropeExtraBold_ttfSize) };
    return f;
}

juce::Colour stateColour (int state, float time)
{
    const auto base = juce::Colour (stateInfo (state).colour);
    if (state == (int) State::Trip)
        return base.withRotatedHue (0.08f * std::sin (time * 0.7f));
    return base;
}

LookAndFeel::LookAndFeel()
{
    setColour (juce::Slider::textBoxTextColourId, textMain);
    setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
}

void LookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float start, float end, juce::Slider& s)
{
    const auto bounds = juce::Rectangle<int> (x, y, w, h).toFloat().reduced (4.0f);
    const float r = juce::jmin (bounds.getWidth(), bounds.getHeight()) * 0.5f;
    const auto c = bounds.getCentre();
    const bool big = r > 80.0f;
    const float thick = big ? 14.0f : 5.0f;
    const float angle = start + pos * (end - start);

    if (big)
    {
        // stage ticks
        for (int i = 0; i <= numStages; ++i)
        {
            const float a = start + (float) i / (float) numStages * (end - start);
            const auto p1 = c.getPointOnCircumference (r + 6.0f, a);
            const auto p2 = c.getPointOnCircumference (r + 14.0f, a);
            g.setColour (pos * numStages >= (float) i - 0.001f ? accent : juce::Colour (line).withAlpha (0.3f));
            g.drawLine ({ p1, p2 }, 2.0f);
        }
    }

    juce::Path track;
    track.addCentredArc (c.x, c.y, r - thick, r - thick, 0.0f, start, end, true);
    g.setColour (juce::Colours::white.withAlpha (0.07f));
    g.strokePath (track, juce::PathStrokeType (thick, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    if (pos > 0.0f)
    {
        juce::Path val;
        val.addCentredArc (c.x, c.y, r - thick, r - thick, 0.0f, start, angle, true);
        juce::ColourGradient grad (accent.withMultipliedBrightness (0.55f), c.x - r, c.y + r, accent.brighter (0.4f), c.x + r, c.y - r, false);
        g.setGradientFill (grad);
        g.strokePath (val, juce::PathStrokeType (thick, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }

    // body
    const float br = r - thick * 2.2f;
    juce::ColourGradient body (juce::Colour (0xff2a2536), c.x, c.y - br, juce::Colour (0xff0d0b12), c.x, c.y + br, false);
    g.setGradientFill (body);
    g.fillEllipse (c.x - br, c.y - br, br * 2.0f, br * 2.0f);
    g.setColour (juce::Colours::white.withAlpha (0.08f));
    g.drawEllipse (c.x - br, c.y - br, br * 2.0f, br * 2.0f, 1.0f);

    if (big)
    {
        // swirling inner rings that grow with dose
        const int rings = 6;
        for (int i = 0; i < rings; ++i)
        {
            const float rr = br * (0.35f + 0.1f * (float) i);
            juce::Path p;
            const float wob = pos * (2.0f + (float) i);
            for (int k = 0; k <= 96; ++k)
            {
                const float t = (float) k / 96.0f * juce::MathConstants<float>::twoPi;
                const float d = rr + wob * std::sin (t * (3.0f + (float) i) + time * (0.6f + 0.15f * (float) i));
                const auto pt = c.getPointOnCircumference (d, t);
                k == 0 ? p.startNewSubPath (pt) : p.lineTo (pt);
            }
            p.closeSubPath();
            g.setColour (accent.withAlpha (0.05f + 0.12f * pos));
            g.strokePath (p, juce::PathStrokeType (1.2f));
        }
    }

    const auto tip = c.getPointOnCircumference (br - (big ? 14.0f : 5.0f), angle);
    const auto tip2 = c.getPointOnCircumference (br * (big ? 0.74f : 0.45f), angle);
    g.setColour (textMain);
    g.drawLine ({ tip2, tip }, big ? 4.0f : 2.5f);
    juce::ignoreUnused (s);
}

MainView::MainView (LindonatorProcessor& p) : proc (p)
{
    setLookAndFeel (&lnf);
    for (auto* s : { &dose, &mix, &output })
    {
        s->setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        s->setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
        s->setRotaryParameters (juce::degreesToRadians (225.0f), juce::degreesToRadians (495.0f), true);
        s->setVelocityBasedMode (false);
        addAndMakeVisible (*s);
    }
    dose.setMouseDragSensitivity (400);
    doseAtt = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, "dose", dose);
    mixAtt = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, "mix", mix);
    outAtt = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, "output", output);

    stateAtt = std::make_unique<juce::ParameterAttachment> (*proc.apvts.getParameter ("state"), [this] (float v) { stateIndex = (int) v; repaint(); });
    tuningAtt = std::make_unique<juce::ParameterAttachment> (*proc.apvts.getParameter ("tuning"), [this] (float v) { tuningIndex = (int) v; repaint(); });
    stateAtt->sendInitialUpdate();
    tuningAtt->sendInitialUpdate();
    dose.onValueChange = [this] { repaint(); };

    setSize (baseWidth, baseHeight);
    startTimerHz (30);
}

MainView::~MainView() { setLookAndFeel (nullptr); }

void MainView::timerCallback()
{
    time += 1.0f / 30.0f;
    level = proc.getOutputLevel();
    repaint();
}

juce::Rectangle<float> MainView::stateTile (int i) const
{
    const float w = 152.0f, h = 104.0f, gap = 12.0f;
    return { 28.0f + (float) (i % 2) * (w + gap), 104.0f + (float) (i / 2) * (h + gap), w, h };
}

juce::Rectangle<float> MainView::stageButton (int i) const
{
    const float w = 48.0f, gap = 8.0f;
    const float x0 = 520.0f - (5.0f * w + 4.0f * gap) * 0.5f;
    return { x0 + (float) i * (w + gap), 456.0f, w, 34.0f };
}

juce::Rectangle<float> MainView::tuningSegment (int i) const
{
    const float w = 52.0f;
    return { 744.0f + (float) i * w, 130.0f, w - 4.0f, 36.0f };
}

void MainView::resized()
{
    dose.setBounds (385, 118, 270, 270);
    mix.setBounds (752, 214, 96, 96);
    output.setBounds (896, 214, 96, 96);
}

void MainView::paintBackground (juce::Graphics& g)
{
    const auto col = stateColour (stateIndex, time);
    const float d = proc.getDose01();
    g.fillAll (bg0);
    juce::ColourGradient grad (bg1, 0, 0, bg0, 0, (float) baseHeight, false);
    g.setGradientFill (grad);
    g.fillRect (getLocalBounds());

    glow (g, { 520.0f + 40.0f * std::sin (time * 0.21f), 260.0f + 20.0f * std::cos (time * 0.17f) }, 520.0f, col, 0.10f + 0.18f * d);
    glow (g, { 140.0f + 30.0f * std::cos (time * 0.13f), 620.0f }, 360.0f, col.withRotatedHue (0.12f), 0.05f + 0.10f * d);
    glow (g, { 960.0f, 40.0f + 30.0f * std::sin (time * 0.11f) }, 300.0f, col.withRotatedHue (-0.1f), 0.04f + 0.08f * d);

    // dotted grid
    g.setColour (juce::Colours::white.withAlpha (0.035f));
    for (int y = 84; y < baseHeight; y += 24)
        for (int x = 12; x < baseWidth; x += 24)
            g.fillRect ((float) x, (float) y, 1.5f, 1.5f);

    // panels
    for (auto r : { juce::Rectangle<float> (16, 84, 344, 476), juce::Rectangle<float> (372, 84, 296, 476), juce::Rectangle<float> (680, 84, 344, 476),
                    juce::Rectangle<float> (16, 572, 1008, 72) })
    {
        g.setColour (panel.withAlpha (0.72f));
        g.fillRoundedRectangle (r, 18.0f);
        g.setColour (juce::Colour (line));
        g.drawRoundedRectangle (r.reduced (0.5f), 18.0f, 1.0f);
    }
}

void MainView::paintHeader (juce::Graphics& g)
{
    const auto& f = Fonts::get();
    const auto col = stateColour (stateIndex, time);

    // logo mark
    const juce::Point<float> c (44.0f, 42.0f);
    for (int i = 0; i < 3; ++i)
    {
        const float r = 9.0f + 6.0f * (float) i;
        g.setColour (col.withAlpha (0.9f - 0.25f * (float) i));
        g.drawEllipse (c.x - r + 2.0f * std::sin (time + (float) i), c.y - r, r * 2.0f, r * 2.0f, 2.0f);
    }
    g.setColour (col);
    g.fillEllipse (c.x - 5, c.y - 5, 10, 10);

    g.setColour (textMain);
    g.setFont (f.displayFont (30.0f));
    g.drawText ("LINDONATOR", 76, 20, 360, 44, juce::Justification::centredLeft);
    g.setFont (f.textFont (13.0f));
    g.setColour (textDim);
    g.drawText (juce::String::fromUTF8 (u8"altered listening engine  ·  trial"), 330, 30, 300, 24, juce::Justification::centredLeft);

    // output meter
    const juce::Rectangle<float> m (820, 34, 140, 8);
    g.setColour (juce::Colours::white.withAlpha (0.08f));
    g.fillRoundedRectangle (m, 4.0f);
    const float lv = juce::jlimit (0.0f, 1.0f, juce::Decibels::gainToDecibels (level, -60.0f) / 60.0f + 1.0f);
    g.setColour (col);
    g.fillRoundedRectangle (m.withWidth (m.getWidth() * lv), 4.0f);
    g.setColour (textDim);
    g.setFont (f.boldFont (11.0f));
    g.drawText ("OUT", 970, 26, 50, 24, juce::Justification::centredLeft);
    g.drawText ("v0.1", 760, 26, 50, 24, juce::Justification::centredLeft);
}

void MainView::paintStates (juce::Graphics& g)
{
    const auto& f = Fonts::get();
    g.setColour (textDim);
    g.setFont (f.boldFont (11.0f));
    g.drawText ("STATE", 30, 88, 200, 16, juce::Justification::centredLeft);

    for (int i = 0; i < numStates; ++i)
    {
        const auto r = stateTile (i);
        const auto& info = stateInfo (i);
        const auto col = stateColour (i, time);
        const bool sel = i == stateIndex, hov = i == hoverState;

        g.setColour (sel ? col.withAlpha (0.16f) : juce::Colours::white.withAlpha (hov ? 0.06f : 0.03f));
        g.fillRoundedRectangle (r, 14.0f);
        g.setColour (sel ? col : juce::Colours::white.withAlpha (0.08f));
        g.drawRoundedRectangle (r.reduced (0.5f), 14.0f, sel ? 1.6f : 1.0f);

        // icon: concentric pulse
        const juce::Point<float> ic (r.getRight() - 26.0f, r.getY() + 26.0f);
        const float pulse = sel ? 0.5f + 0.5f * std::sin (time * 3.0f) : 0.0f;
        g.setColour (col.withAlpha (sel ? 0.35f : 0.15f));
        g.fillEllipse (ic.x - 10 - 3 * pulse, ic.y - 10 - 3 * pulse, 20 + 6 * pulse, 20 + 6 * pulse);
        g.setColour (col);
        g.fillEllipse (ic.x - 4, ic.y - 4, 8, 8);

        g.setColour (sel ? col : textDim);
        g.setFont (f.boldFont (10.0f));
        g.drawText ("LINDONED", r.getX() + 14, r.getY() + 12, 100, 14, juce::Justification::centredLeft);
        g.setColour (textMain);
        g.setFont (f.displayFont (19.0f));
        g.drawText (info.name, r.getX() + 14, r.getY() + 30, r.getWidth() - 20, 30, juce::Justification::centredLeft);
        g.setColour (textDim);
        g.setFont (f.textFont (12.5f));
        g.drawText (juce::String::fromUTF8 (info.subtitle), r.getX() + 14, r.getY() + 64, r.getWidth() - 20, 18, juce::Justification::centredLeft);
        g.setFont (f.boldFont (10.0f));
        g.drawText (juce::String (juce::roundToInt (info.defaultTuningHz)) + " Hz", r.getX() + 14, r.getBottom() - 22, 80, 14, juce::Justification::centredLeft);
    }
}

void MainView::paintCentre (juce::Graphics& g)
{
    const auto& f = Fonts::get();
    const auto col = stateColour (stateIndex, time);
    const float d = proc.getDose01();
    const int stage = stageForDose (d);
    lnf.accent = col;
    lnf.level = level;
    lnf.time = time;

    glow (g, dose.getBounds().toFloat().getCentre(), 190.0f, col, 0.10f + 0.25f * d + 0.2f * level);

    g.setColour (textDim);
    g.setFont (f.boldFont (11.0f));
    g.drawText ("DOSE", 388, 96, 100, 16, juce::Justification::centredLeft);


    g.setColour (col);
    g.setFont (f.displayFont (20.0f));
    g.drawText (stateDisplayName (stateIndex).toUpperCase(), 380, 414, 280, 30, juce::Justification::centred);

    for (int i = 0; i < numStages; ++i)
    {
        const auto r = stageButton (i);
        const bool on = stage == i + 1, passed = stage > i;
        g.setColour (on ? col : (passed ? col.withAlpha (0.22f) : juce::Colours::white.withAlpha (i == hoverStage ? 0.09f : 0.05f)));
        g.fillRoundedRectangle (r, 10.0f);
        g.setColour (on ? bg0 : (passed ? textMain : textDim));
        g.setFont (f.displayFont (14.0f));
        g.drawText (juce::String (i + 1), r, juce::Justification::centred);
    }

    g.setColour (textMain.withAlpha (0.88f));
    g.setFont (f.textFont (14.0f));
    g.drawFittedText (stageDescription (stateIndex, d), 392, 498, 256, 56, juce::Justification::centredTop, 3, 1.0f);
}

void MainView::paintEngine (juce::Graphics& g)
{
    const auto& f = Fonts::get();
    const auto col = stateColour (stateIndex, time);
    const auto e = makeParams (stateIndex, proc.getDose01(), proc.getTuningHz());

    g.setColour (textDim);
    g.setFont (f.boldFont (11.0f));
    g.drawText ("REFERENCE PITCH  A4", 744, 104, 260, 16, juce::Justification::centredLeft);
    for (int i = 0; i < 5; ++i)
    {
        const auto r = tuningSegment (i);
        const bool on = i == tuningIndex;
        g.setColour (on ? col.withAlpha (0.9f) : juce::Colours::white.withAlpha (i == hoverTuning ? 0.09f : 0.05f));
        g.fillRoundedRectangle (r, 9.0f);
        g.setColour (on ? bg0 : textMain);
        g.setFont (f.boldFont (12.5f));
        g.drawText (i == 0 ? juce::String ("AUTO") : juce::String (juce::roundToInt (LindonatorProcessor::tuningHzForIndex (i))), r, juce::Justification::centred);
    }

    g.setColour (textDim);
    g.setFont (f.boldFont (11.0f));
    g.drawText ("MIX", 752, 190, 96, 16, juce::Justification::centred);
    g.drawText ("OUTPUT", 896, 190, 96, 16, juce::Justification::centred);
    g.setColour (textMain);
    g.setFont (f.boldFont (13.0f));
    g.drawText (juce::String (juce::roundToInt (mix.getValue())) + "%", 752, 312, 96, 18, juce::Justification::centred);
    g.drawText (juce::String (output.getValue(), 1) + " dB", 896, 312, 96, 18, juce::Justification::centred);

    struct Bar { const char* name; float v; };
    const Bar bars[] = {
        { "SLOW", juce::jlimit (0.0f, 1.0f, -e[Pitch] / 8.0f) },
        { "WARP", juce::jlimit (0.0f, 1.0f, e[Wow] * 0.7f + e[Drunk] * 1.2f + e[Flutter]) },
        { "HAZE", juce::jlimit (0.0f, 1.0f, std::log2 (20000.0f / e[LpHz]) / 5.0f) },
        { "HEAT", juce::jlimit (0.0f, 1.0f, e[Drive] + e[Comp] * 0.5f) },
        { "ECHO", juce::jlimit (0.0f, 1.0f, e[EchoMix] * 2.0f) },
        { "SPACE", juce::jlimit (0.0f, 1.0f, e[ReverbMix] * 1.6f) },
        { "MORPH", juce::jlimit (0.0f, 1.0f, e[PhaserMix] + e[ShiftMix] + e[ChorusMix] * 0.5f + e[Wah]) },
        { "MOTION", juce::jlimit (0.0f, 1.0f, e[PanDepth] + e[Pump] + e[Trem] + e[Stutter]) },
    };

    g.setColour (textDim);
    g.setFont (f.boldFont (11.0f));
    g.drawText ("LINDONED ENGINE", 744, 348, 200, 16, juce::Justification::centredLeft);
    const float pitchCents = e[Pitch] * 100.0f;
    g.drawText ((pitchCents >= 0 ? "+" : "") + juce::String (juce::roundToInt (pitchCents)) + " ct", 900, 348, 104, 16, juce::Justification::centredRight);

    for (int i = 0; i < 8; ++i)
    {
        const float y = 374.0f + (float) i * 22.0f;
        g.setColour (textDim);
        g.setFont (f.boldFont (10.5f));
        g.drawText (bars[i].name, 744, (int) y, 64, 14, juce::Justification::centredLeft);
        const juce::Rectangle<float> track (812.0f, y + 4.0f, 192.0f, 6.0f);
        g.setColour (juce::Colours::white.withAlpha (0.07f));
        g.fillRoundedRectangle (track, 3.0f);
        const float shimmer = 1.0f + 0.04f * std::sin (time * 2.0f + (float) i);
        g.setColour (col.withAlpha (0.4f + 0.6f * bars[i].v));
        g.fillRoundedRectangle (track.withWidth (juce::jmax (4.0f, track.getWidth() * juce::jmin (1.0f, bars[i].v * shimmer))), 3.0f);
    }

    // bottom strip: stage scope
    const juce::Rectangle<float> strip (36, 584, 968, 48);
    juce::Path wave;
    const float d = proc.getDose01();
    for (int k = 0; k <= 240; ++k)
    {
        const float t = (float) k / 240.0f;
        const float x = strip.getX() + t * strip.getWidth();
        const float wob = std::sin (t * 40.0f * (1.0f - 0.5f * d) + time * 2.0f) * (0.4f + 0.6f * d)
                        + d * 0.5f * std::sin (t * 7.0f - time * 0.9f) + d * 0.3f * std::sin (t * 113.0f + time * 3.1f);
        const float y = strip.getCentreY() + wob * strip.getHeight() * 0.3f;
        k == 0 ? wave.startNewSubPath (x, y) : wave.lineTo (x, y);
    }
    g.setColour (col.withAlpha (0.18f));
    g.strokePath (wave, juce::PathStrokeType (6.0f));
    g.setColour (col.withAlpha (0.85f));
    g.strokePath (wave, juce::PathStrokeType (1.6f));
}

void MainView::paint (juce::Graphics& g)
{
    paintBackground (g);
    paintHeader (g);
    paintStates (g);
    paintCentre (g);
    paintEngine (g);
}

void MainView::paintOverChildren (juce::Graphics& g)
{
    const auto& f = Fonts::get();
    const float d = proc.getDose01();
    const int stage = stageForDose (d);
    const auto c = dose.getBounds().getCentre();
    g.setColour (textMain);
    g.setFont (f.displayFont (44.0f));
    g.drawText (juce::String (juce::roundToInt (d * 100.0f)), c.x - 100, c.y - 34, 200, 52, juce::Justification::centred);
    g.setColour (textDim);
    g.setFont (f.boldFont (11.0f));
    g.drawText (stage == 0 ? "SOBER" : "STAGE " + juce::String (stage) + " / 5", c.x - 100, c.y + 18, 200, 16, juce::Justification::centred);
}

void MainView::mouseUp (const juce::MouseEvent& ev)
{
    const auto p = ev.position;
    for (int i = 0; i < numStates; ++i)
        if (stateTile (i).contains (p))
        {
            stateAtt->setValueAsCompleteGesture ((float) i);
            return;
        }
    for (int i = 0; i < numStages; ++i)
        if (stageButton (i).contains (p))
        {
            auto* prm = proc.apvts.getParameter ("dose");
            prm->beginChangeGesture();
            prm->setValueNotifyingHost (prm->convertTo0to1 ((float) (i + 1) * 100.0f / (float) numStages));
            prm->endChangeGesture();
            return;
        }
    for (int i = 0; i < 5; ++i)
        if (tuningSegment (i).contains (p))
        {
            tuningAtt->setValueAsCompleteGesture ((float) i);
            return;
        }
}

void MainView::mouseMove (const juce::MouseEvent& ev)
{
    const auto p = ev.position;
    hoverState = hoverStage = hoverTuning = -1;
    for (int i = 0; i < numStates; ++i)
        if (stateTile (i).contains (p))
            hoverState = i;
    for (int i = 0; i < numStages; ++i)
        if (stageButton (i).contains (p))
            hoverStage = i;
    for (int i = 0; i < 5; ++i)
        if (tuningSegment (i).contains (p))
            hoverTuning = i;
    setMouseCursor (hoverState + hoverStage + hoverTuning > -3 ? juce::MouseCursor::PointingHandCursor : juce::MouseCursor::NormalCursor);
}

void MainView::mouseExit (const juce::MouseEvent&)
{
    hoverState = hoverStage = hoverTuning = -1;
}
} // namespace lnd::ui

LindonatorEditor::LindonatorEditor (LindonatorProcessor& p) : AudioProcessorEditor (p), view (p)
{
    addAndMakeVisible (view);
    setResizable (true, true);
    const int w = lnd::ui::MainView::baseWidth, h = lnd::ui::MainView::baseHeight;
    setResizeLimits (w * 6 / 10, h * 6 / 10, w * 2, h * 2);
    getConstrainer()->setFixedAspectRatio ((double) w / (double) h);
    setSize (w, h);
}

void LindonatorEditor::resized()
{
    const float s = (float) getWidth() / (float) lnd::ui::MainView::baseWidth;
    view.setTransform (juce::AffineTransform::scale (s));
    view.setBounds (0, 0, lnd::ui::MainView::baseWidth, lnd::ui::MainView::baseHeight);
}
