#include "PluginEditor.h"
#include "BinaryData.h"

namespace lnd::ui
{
namespace
{
using juce::Colour;
using juce::Rectangle;

juce::Typeface::Ptr load (const char* data, int size) { return juce::Typeface::createSystemTypefaceFor (data, (size_t) size); }

// ---------- procedural texture helpers ----------
inline float hash (int x, int y, int s)
{
    auto h = (juce::uint32) x * 374761393u + (juce::uint32) y * 668265263u + (juce::uint32) s * 2246822519u;
    h = (h ^ (h >> 13)) * 1274126177u;
    h ^= h >> 16;
    return (float) (h & 0xffffffu) / 16777216.0f;
}

inline float vnoise (float x, float y, int s)
{
    const float fx0 = std::floor (x), fy0 = std::floor (y);
    const int xi = (int) fx0, yi = (int) fy0;
    float fx = x - fx0, fy = y - fy0;
    fx = fx * fx * (3.0f - 2.0f * fx);
    fy = fy * fy * (3.0f - 2.0f * fy);
    const float a = hash (xi, yi, s), b = hash (xi + 1, yi, s), c = hash (xi, yi + 1, s), d = hash (xi + 1, yi + 1, s);
    return a + (b - a) * fx + (c - a) * fy + (a - b - c + d) * fx * fy;
}

inline float fbm (float x, float y, int s)
{
    float sum = 0.0f, amp = 0.5f;
    for (int i = 0; i < 4; ++i)
    {
        sum += amp * vnoise (x, y, s + i * 17);
        x = x * 2.02f + 1.7f;
        y = y * 2.02f - 3.1f;
        amp *= 0.5f;
    }
    return sum / 0.9375f;
}

inline float smooth (float e0, float e1, float x)
{
    const float t = juce::jlimit (0.0f, 1.0f, (x - e0) / (e1 - e0));
    return t * t * (3.0f - 2.0f * t);
}

Colour cyclic (std::initializer_list<juce::uint32> cols, float t)
{
    const int n = (int) cols.size();
    t = (t - std::floor (t)) * (float) n;
    const int i = (int) t % n;
    const auto* c = cols.begin();
    return Colour (c[i]).interpolatedWith (Colour (c[(i + 1) % n]), t - std::floor (t));
}

// ---------- drawing helpers ----------
struct Word
{
    juce::Typeface::Ptr face;
    float height = 40.0f, scaleX = 1.0f, skew = 0.0f, strokeW = 0.0f, kerning = 0.0f;
    Colour fill = juce::Colours::white, stroke, shadow;
    const juce::Image* texture = nullptr;
    juce::Justification just = juce::Justification::centred;
};

void drawWord (juce::Graphics& g, const juce::String& text, Rectangle<float> area, const Word& w)
{
    juce::GlyphArrangement ga;
    ga.addLineOfText (Fonts::make (w.face, 100.0f).withExtraKerningFactor (w.kerning), text, 0.0f, 0.0f);
    juce::Path p;
    ga.createPath (p);
    if (p.isEmpty())
        return;
    const float k = w.height / 100.0f;
    p.applyTransform (juce::AffineTransform::scale (k * w.scaleX, k).followedBy (juce::AffineTransform::shear (w.skew, 0.0f)));
    auto b = p.getBounds();
    const float maxW = area.getWidth() - w.strokeW * 2.0f;
    if (b.getWidth() > maxW)
    {
        p.applyTransform (juce::AffineTransform::scale (maxW / b.getWidth()));
        b = p.getBounds();
    }
    float x = area.getCentreX() - b.getCentreX();
    if (w.just.testFlags (juce::Justification::left))
        x = area.getX() + w.strokeW - b.getX();
    p.applyTransform (juce::AffineTransform::translation (x, area.getCentreY() - b.getCentreY()));
    b = p.getBounds();

    if (! w.shadow.isTransparent())
    {
        g.setColour (w.shadow);
        g.fillPath (p, juce::AffineTransform::translation (3.0f, 4.0f));
    }
    if (w.strokeW > 0.0f)
    {
        g.setColour (w.stroke);
        g.strokePath (p, juce::PathStrokeType (w.strokeW * 2.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }
    if (w.texture != nullptr && w.texture->isValid())
        g.setFillType (juce::FillType (*w.texture, juce::AffineTransform::scale (b.getWidth() / (float) w.texture->getWidth(), b.getHeight() / (float) w.texture->getHeight())
                                                        .translated (b.getX(), b.getY())));
    else
        g.setColour (w.fill);
    g.fillPath (p);
}

void drawText (juce::Graphics& g, const juce::String& t, Rectangle<float> r, juce::Typeface::Ptr face, float h, Colour c,
               juce::Justification j = juce::Justification::centredLeft, float kerning = 0.0f)
{
    g.setColour (c);
    g.setFont (Fonts::make (face, h).withExtraKerningFactor (kerning));
    g.drawText (t, r, j, false);
}

bool animated (int s) { return s == (int) State::Green || s == (int) State::Lean || s == (int) State::Trip || s == (int) State::Origin; }

constexpr juce::uint32 lsdPalette[] = { 0xffff4fa3, 0xffe0369a, 0xff2fbf4a, 0xff9be22d, 0xffffd43b, 0xffff8a2b };
constexpr juce::uint32 mollyPills[] = { 0xff9fd6c9, 0xfff4a9c0, 0xfff5e08a, 0xffa9c8f0, 0xfff7b38a };

Colour holo (float t) { return cyclic ({ 0xff3cffd8, 0xff7a5cff, 0xffff5ccf, 0xffc8ff3c, 0xff3cc8ff }, t); }
} // namespace

Fonts& Fonts::get()
{
    using namespace BinaryData;
    static Fonts f { load (ManropeMedium_ttf, ManropeMedium_ttfSize),        load (ManropeExtraBold_ttf, ManropeExtraBold_ttfSize),
                     load (ShrikhandRegular_ttf, ShrikhandRegular_ttfSize),  load (LilitaOneRegular_ttf, LilitaOneRegular_ttfSize),
                     load (DMSerifDisplayRegular_ttf, DMSerifDisplayRegular_ttfSize), load (GreatVibesRegular_ttf, GreatVibesRegular_ttfSize),
                     load (PoppinsExtraBold_ttf, PoppinsExtraBold_ttfSize),  load (LimelightRegular_ttf, LimelightRegular_ttfSize),
                     load (ArchivoBlackRegular_ttf, ArchivoBlackRegular_ttfSize) };
    return f;
}

const Theme& themeFor (int state)
{
    static const auto themes = []
    {
        const auto& f = Fonts::get();
        auto c = [] (juce::uint32 v) { return Colour (v); };
        std::array<Theme, numStates + 1> t;

        auto& base = t[0]; // clean: grey frosted glass
        base.side = { c (0x14ffffff), c (0x2effffff), c (0xffeceef0), c (0xff9ea1a8), c (0xffe4e5e8), c (0xff1b1c1f), 1.0f, true };
        base.centre = base.side;
        base.radius = 20.0f;
        base.title = base.label = f.manropeBold;
        base.titleFill = c (0xeef2f3f5);
        base.titleHeight = 54.0f;
        base.ink = c (0xffe6e7ea);
        base.knobInk = c (0xfff2f3f5);

        auto& green = t[1 + (int) State::Green];
        green.side = { c (0x8c000000), c (0x33b5c94a), c (0xffdfe86a), c (0xff8f9c4c), c (0xffd6e04a), c (0xff0a0d04), 1.0f, true };
        green.centre = green.side;
        green.centre.visible = false;
        green.radius = 4.0f;
        green.title = f.shrikhand;
        green.label = f.dmSerif;
        green.titleFill = c (0xffd9e45b);
        green.titleShadow = c (0xaa000000);
        green.titleHeight = 118.0f;
        green.titleSkew = -0.06f;
        green.labelBelow = true;
        green.ink = c (0xffd6e04a);
        green.knobInk = c (0xffd9e45b);

        auto& lean = t[1 + (int) State::Lean];
        lean.side = { c (0x99200748), c (0x55e3c6ff), c (0xffffffff), c (0xffdcc4ff), c (0xff2fb36b), c (0xffffffff), 1.5f, true };
        lean.centre = lean.side;
        lean.centre.visible = false;
        lean.radius = 22.0f;
        lean.title = f.lilita;
        lean.label = f.manropeBold;
        lean.titleFill = c (0xffffffff);
        lean.titleStroke = c (0xff1a3c95);
        lean.titleStroke_ = 6.0f;
        lean.titleShadow = c (0x66140433);
        lean.titleHeight = 116.0f;
        lean.titleSkew = -0.2f;
        lean.ink = c (0xffffffff);
        lean.knobInk = c (0xffffffff);

        auto& alco = t[1 + (int) State::Alco];
        alco.side = { c (0x66ffffff), c (0xfff4f4f4), c (0xff2a1a1c), c (0xff6b5a5c), c (0xffc8102e), c (0xffffffff), 2.0f, true };
        alco.centre = { c (0xffc8102e), c (0xfff2f2f2), c (0xffffffff), c (0xfff6c7cd), c (0xffffffff), c (0xffc8102e), 3.0f, true };
        alco.radius = 6.0f;
        alco.title = f.dmSerif;
        alco.label = f.vibes;
        alco.titleFill = c (0xffffffff);
        alco.titleShadow = c (0x55000000);
        alco.titleHeight = 96.0f;
        alco.labelBelow = true;
        alco.ink = c (0xff3a2a2c);
        alco.knobInk = c (0xffc8102e);

        auto& trip = t[1 + (int) State::Trip];
        trip.side = { c (0xa6ffffff), c (0xff000000), c (0xff111111), c (0xff3a3a3a), c (0xff000000), c (0xffffffff), 3.0f, true };
        trip.centre = trip.side;
        trip.centre.fill = c (0x66ffffff);
        trip.radius = 16.0f;
        trip.title = f.poppins;
        trip.label = f.poppins;
        trip.titleStroke = c (0xff000000);
        trip.titleStroke_ = 7.0f;
        trip.titleHeight = 128.0f;
        trip.ink = c (0xff000000);
        trip.knobInk = c (0xff000000);

        auto& molly = t[1 + (int) State::Molly];
        molly.side = { c (0x73ffffff), c (0x00000000), c (0xff1d2b3b), c (0xff4e6579), c (0xffd4566f), c (0xffffffff), 0.0f, true };
        molly.centre = molly.side;
        molly.centre.visible = false;
        molly.radius = 8.0f;
        molly.title = f.limelight;
        molly.label = f.limelight;
        molly.titleFill = c (0xffd4566f);
        molly.titleStroke = c (0xff141414);
        molly.titleStroke_ = 3.0f;
        molly.titleShadow = c (0x55406080);
        molly.titleHeight = 104.0f;
        molly.ink = c (0xff1d2b3b);
        molly.knobInk = c (0xff1d2b3b);

        auto& pills = t[1 + (int) State::Pills];
        pills.side = { c (0xfff4f3ef), c (0x00000000), c (0xff1c1c1e), c (0xff6c6c70), c (0xffd81b8c), c (0xffffffff), 0.0f, true };
        pills.centre = pills.side;
        pills.radius = 3.0f;
        pills.title = f.archivo;
        pills.label = f.manrope;
        pills.titleFill = c (0xff141414);
        pills.titleHeight = 84.0f;
        pills.titleScaleX = 1.18f;
        pills.labelBelow = true;
        pills.ink = c (0xfff1e6da);
        pills.knobInk = c (0xffd81b8c);

        auto& origin = t[1 + (int) State::Origin];
        origin.side = { c (0xb30c0d10), c (0x33ffffff), c (0xffeef1f4), c (0xff8b9099), c (0xffc8ff3c), c (0xff0a0b0d), 1.0f, true };
        origin.centre = origin.side;
        origin.centre.visible = false;
        origin.radius = 14.0f;
        origin.title = f.archivo;
        origin.label = f.manropeBold;
        origin.titleFill = c (0xffe9edf2);
        origin.titleShadow = c (0x99000000);
        origin.titleHeight = 100.0f;
        origin.titleScaleX = 1.08f;
        origin.ink = c (0xffeef1f4);
        origin.knobInk = c (0xffeef1f4);
        return t;
    }();
    return themes[(size_t) juce::jlimit (0, numStates, state + 1)];
}

// ---------- backdrop ----------
juce::Image Backdrop::render (int state, int w, int h, float t, int seed)
{
    const bool wood = state == (int) State::Pills;
    if (! animated (state) && ! wood)
        return {};
    juce::Image img (juce::Image::ARGB, w, h, false, juce::SoftwareImageType());
    juce::Image::BitmapData bd (img, juce::Image::BitmapData::writeOnly);
    const int s = 11 + seed * 101;
    for (int y = 0; y < h; ++y)
        for (int x = 0; x < w; ++x)
        {
            const float u = (float) x / (float) w, v = (float) y / (float) h;
            Colour col;
            if (wood)
            {
                const float n = fbm (u * 2.0f, v * 16.0f + fbm (u * 3.0f, v * 3.0f, s) * 3.0f, s);
                const float grain = 0.5f + 0.5f * std::sin (v * 70.0f + n * 16.0f);
                col = Colour (0xff3a2b21).interpolatedWith (Colour (0xff6e5642), juce::jlimit (0.0f, 1.0f, 0.65f * n + 0.35f * grain));
            }
            else if (state == (int) State::Green)
            {
                const float px = u * 3.2f, py = v * 2.0f;
                const float qx = fbm (px + t * 0.04f, py - t * 0.06f, s), qy = fbm (px + 3.1f, py + 1.7f - t * 0.05f, s + 5);
                const float n = fbm (px + 2.6f * qx, py + 2.6f * qy - t * 0.03f, s + 9);
                const float d = std::hypot ((u - 0.56f) / 0.5f, (v - 0.45f) / 0.62f);
                const float m = juce::jlimit (0.0f, 1.0f, 1.0f - d);
                const float sm = smooth (0.4f, 0.8f, n) * (0.2f + 0.8f * m);
                col = Colour (0xff020302).interpolatedWith (Colour (0xff2a4010), juce::jmin (1.0f, sm * 1.6f))
                          .interpolatedWith (Colour (0xffb3c83f), std::pow (sm, 2.6f));
            }
            else if (state == (int) State::Origin)
            {
                const float q = fbm (u * 3.0f + t * 0.05f, v * 2.0f - t * 0.03f, s);
                const float band = 0.5f + 0.5f * std::sin ((u * 1.4f - v * 0.9f + q * 1.6f + t * 0.04f) * 9.0f);
                const float sheen = std::pow (smooth (0.55f, 1.0f, band), 3.0f) * (0.35f + 0.65f * smooth (0.3f, 0.8f, q));
                if (seed == 1)
                    col = Colour (0xff8d939c).interpolatedWith (Colour (0xfff4f6f9), smooth (0.2f, 0.9f, band))
                              .interpolatedWith (holo (q * 1.5f + u + t * 0.02f), 0.25f * sheen);
                else
                    col = Colour (0xff050507).interpolatedWith (Colour (0xff1a1c22), q * 0.6f).interpolatedWith (holo (q * 1.5f + u * 0.6f + t * 0.01f), sheen * 0.8f);
            }
            else
            {
                const bool trip = state == (int) State::Trip;
                const float sc = trip ? 2.8f : 2.2f;
                const float px = u * sc * 1.6f, py = v * sc;
                const float qx = fbm (px + t * 0.03f, py, s), qy = fbm (px + 5.2f, py + 1.3f - t * 0.02f, s + 7);
                const float rx = fbm (px + 4.0f * qx + 1.7f + t * 0.05f, py + 4.0f * qy + 9.2f, s + 13);
                const float ry = fbm (px + 4.0f * qx + 8.3f, py + 4.0f * qy + 2.8f, s + 21);
                const float n = fbm (px + 4.0f * rx, py + 4.0f * ry, s + 31);
                if (trip && seed == 1)
                    col = cyclic ({ 0xff3fe0c5, 0xff2f5bff, 0xff9b3cff, 0xffff4fd2, 0xff3fd0ff }, n * 2.4f + qx);
                else if (trip)
                    col = cyclic ({ lsdPalette[0], lsdPalette[1], lsdPalette[2], lsdPalette[3], lsdPalette[4], lsdPalette[5] }, n * 2.6f + qx * 0.8f + t * 0.01f);
                else
                    col = cyclic ({ 0xff2a0670, 0xff5c12d6, 0xff9b2cf2, 0xffd06bff, 0xfff0b8ff, 0xff7a24e8, 0xff3a14b8 }, n * 1.7f + rx * 0.5f + t * 0.008f);
            }
            bd.setPixelColour (x, y, col);
        }
    return img;
}

void Backdrop::update (int state, float time)
{
    if (state == forState && (! animated (state) || std::abs (time - lastTime) < 0.066f))
        return;
    if (state != forState || animated (state))
        img = render (state, 260, 165, time);
    titleTex = state == (int) State::Trip || state == (int) State::Origin ? render (state, 240, 90, time * 0.5f, 1) : juce::Image();
    forState = state;
    lastTime = time;
}

// ---------- knobs ----------
void LookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float start, float end, juce::Slider&)
{
    const auto& th = themeFor (state);
    const auto bounds = Rectangle<int> (x, y, w, h).toFloat().reduced (4.0f);
    const float r = juce::jmin (bounds.getWidth(), bounds.getHeight()) * 0.5f;
    const auto c = bounds.getCentre();
    const bool big = r > 80.0f;
    const auto& sf = big ? th.centre : th.side;
    const float thick = big ? 12.0f : 5.0f;
    const float angle = start + pos * (end - start);
    const bool trip = state == (int) State::Trip;

    juce::Path track;
    track.addCentredArc (c.x, c.y, r - thick, r - thick, 0.0f, start, end, true);
    g.setColour (trip ? Colour (0x40000000) : sf.text.withAlpha (0.14f));
    g.strokePath (track, juce::PathStrokeType (thick, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    if (pos > 0.0f)
    {
        juce::Path val;
        val.addCentredArc (c.x, c.y, r - thick, r - thick, 0.0f, start, angle, true);
        g.setColour (sf.accent);
        g.strokePath (val, juce::PathStrokeType (thick, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }
    if (big)
        for (int i = 0; i <= numStages; ++i)
        {
            const float a = start + (float) i / (float) numStages * (end - start);
            g.setColour (pos * numStages >= (float) i - 0.001f ? sf.accent : sf.text.withAlpha (0.25f));
            g.drawLine ({ c.getPointOnCircumference (r + 2.0f, a), c.getPointOnCircumference (r + 9.0f, a) }, 2.0f);
        }

    const float br = r - thick * (big ? 2.4f : 2.0f);
    const auto body = Rectangle<float> (br * 2.0f, br * 2.0f).withCentre (c);
    Colour ink = big ? th.knobInk : sf.text;

    if (! big)
    {
        g.setColour (sf.text.withAlpha (0.08f));
        g.fillEllipse (body);
        g.setColour (sf.text.withAlpha (0.25f));
        g.drawEllipse (body, 1.0f);
    }
    else
        switch (state)
        {
            case (int) State::Green:
            {
                g.setColour (Colour (0xff070904));
                g.fillEllipse (body);
                for (int i = 0; i < 6; ++i)
                {
                    const float rr = br * (0.4f + 0.1f * (float) i);
                    juce::Path p;
                    for (int k = 0; k <= 96; ++k)
                    {
                        const float t = (float) k / 96.0f * juce::MathConstants<float>::twoPi;
                        const float d = rr + pos * (2.0f + (float) i) * std::sin (t * (3.0f + (float) i) + time * (0.5f + 0.13f * (float) i));
                        const auto pt = c.getPointOnCircumference (d, t);
                        k == 0 ? p.startNewSubPath (pt) : p.lineTo (pt);
                    }
                    p.closeSubPath();
                    g.setColour (sf.accent.withAlpha (0.06f + 0.14f * pos));
                    g.strokePath (p, juce::PathStrokeType (1.2f));
                }
                g.setColour (sf.accent.withAlpha (0.35f));
                g.drawEllipse (body, 1.0f);
                break;
            }
            case (int) State::Lean:
            {
                g.setGradientFill (juce::ColourGradient (Colour (0xff8a3cf0), c.x - br * 0.4f, c.y - br * 0.5f, Colour (0xff22074f), c.x + br * 0.5f, c.y + br, true));
                g.fillEllipse (body);
                g.setGradientFill (juce::ColourGradient (Colour (0x55ffffff), c.x, body.getY(), Colour (0x00ffffff), c.x, c.y, false));
                g.fillEllipse (body.reduced (br * 0.12f).withHeight (br));
                g.setColour (Colour (0xffd9dde6));
                g.drawEllipse (body, 3.0f);
                break;
            }
            case (int) State::Alco:
            {
                g.setGradientFill (juce::ColourGradient (Colour (0xfffafafa), c.x - br * 0.3f, c.y - br * 0.4f, Colour (0xff8e959a), c.x + br, c.y + br, true));
                g.fillEllipse (body);
                g.setColour (Colour (0x30000000));
                for (int k = 0; k < 64; ++k)
                {
                    const float a = (float) k / 64.0f * juce::MathConstants<float>::twoPi;
                    g.drawLine ({ c.getPointOnCircumference (br - 9.0f, a), c.getPointOnCircumference (br - 1.0f, a) }, 1.2f);
                }
                g.setColour (Colour (0xffc8102e));
                g.drawEllipse (body.reduced (12.0f), 2.0f);
                break;
            }
            case (int) State::Trip:
            {
                g.setColour (juce::Colours::white);
                g.fillEllipse (body);
                juce::Path sp;
                for (int k = 0; k <= 400; ++k)
                {
                    const float t = (float) k / 400.0f;
                    const auto pt = c.getPointOnCircumference (br * 0.92f * t, t * 6.0f * juce::MathConstants<float>::twoPi + time * (0.3f + pos));
                    k == 0 ? sp.startNewSubPath (pt) : sp.lineTo (pt);
                }
                g.setColour (Colour (0x26000000));
                g.strokePath (sp, juce::PathStrokeType (5.0f));
                g.setColour (juce::Colours::black);
                g.drawEllipse (body, 4.0f);
                break;
            }
            case (int) State::Molly:
            {
                const auto pill = Colour (mollyPills[(size_t) juce::jlimit (0, 4, stage - 1)]);
                g.setColour (Colour (0x33000000));
                g.fillEllipse (body.translated (4.0f, 7.0f));
                g.setGradientFill (juce::ColourGradient (pill.brighter (0.25f), c.x - br * 0.5f, c.y - br * 0.6f, pill.darker (0.15f), c.x + br, c.y + br, true));
                g.fillEllipse (body);
                g.setColour (pill.darker (0.25f).withAlpha (0.6f));
                g.drawEllipse (body.reduced (6.0f), 2.0f);
                break;
            }
            case (int) State::Origin:
            {
                g.setGradientFill (juce::ColourGradient (Colour (0xff2c2f36), c.x - br * 0.4f, c.y - br * 0.5f, Colour (0xff040405), c.x + br, c.y + br, true));
                g.fillEllipse (body);
                for (int k = 0; k < 48; ++k)
                {
                    const float a = (float) k / 48.0f * juce::MathConstants<float>::twoPi;
                    g.setColour (holo ((float) k / 48.0f + time * 0.05f).withAlpha (0.25f + 0.6f * pos));
                    g.drawLine ({ c.getPointOnCircumference (br - 12.0f, a), c.getPointOnCircumference (br - 4.0f, a) }, 2.0f);
                }
                g.setColour (Colour (0xffd9dde6));
                g.drawEllipse (body, 2.0f);
                break;
            }
            case (int) State::Pills:
            {
                g.setColour (Colour (0x22000000));
                g.fillEllipse (body.translated (3.0f, 5.0f));
                g.setGradientFill (juce::ColourGradient (Colour (0xffffffff), c.x, body.getY(), Colour (0xffe2e2e2), c.x, body.getBottom(), false));
                g.fillEllipse (body);
                g.setColour (Colour (0xffcfcfd2));
                g.drawEllipse (body, 1.5f);
                g.drawLine (c.x - br * 0.8f, c.y + br * 0.42f, c.x + br * 0.8f, c.y + br * 0.42f, 2.0f);
                break;
            }
            default:
            {
                g.setColour (juce::Colours::white.withAlpha (0.07f));
                g.fillEllipse (body);
                g.setGradientFill (juce::ColourGradient (Colour (0x30ffffff), c.x, body.getY(), Colour (0x00ffffff), c.x, c.y, false));
                g.fillEllipse (body.reduced (2.0f));
                g.setColour (juce::Colours::white.withAlpha (0.3f));
                g.drawEllipse (body, 1.0f);
                break;
            }
        }

    g.setColour (ink);
    g.drawLine ({ c.getPointOnCircumference (br * (big ? 0.78f : 0.45f), angle), c.getPointOnCircumference (br - (big ? 8.0f : 4.0f), angle) }, big ? 4.0f : 2.5f);
}

// ---------- view ----------
MainView::MainView (LindonatorProcessor& p) : proc (p)
{
    setLookAndFeel (&lnf);
    for (auto* s : { &dose, &mix, &output, &chopAmount, &chopRepeat, &chopReverse, &slowSpeed, &slowWarp })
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
    chopAtt = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, "chop", chopAmount);
    chopRepeatAtt = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, "chopRepeat", chopRepeat);
    chopReverseAtt = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, "chopReverse", chopReverse);
    slowAtt = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, "slow", slowSpeed);
    warpAtt = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, "warp", slowWarp);

    stateAtt = std::make_unique<juce::ParameterAttachment> (*proc.apvts.getParameter ("state"), [this] (float v) { stateIndex = (int) v - 1; repaint(); });
    tuningAtt = std::make_unique<juce::ParameterAttachment> (*proc.apvts.getParameter ("tuning"), [this] (float v) { tuningIndex = (int) v; repaint(); });
    stateAtt->sendInitialUpdate();
    chopRateAtt = std::make_unique<juce::ParameterAttachment> (*proc.apvts.getParameter ("chopRate"), [this] (float v) { chopRateIndex = (int) v; repaint(); });
    tuningAtt->sendInitialUpdate();
    chopRateAtt->sendInitialUpdate();
    dose.onValueChange = [this] { repaint(); };

    // state thumbnails
    for (int i = 0; i <= numStates; ++i)
    {
        const int s = i - 1;
        juce::Image img (juce::Image::ARGB, 112, 112, true, juce::SoftwareImageType());
        juce::Graphics g (img);
        juce::Path clip;
        clip.addRoundedRectangle (0.0f, 0.0f, 112.0f, 112.0f, 18.0f);
        g.reduceClipRegion (clip);
        auto tex = Backdrop::render (s, 40, 40, 3.0f);
        if (tex.isValid())
        {
            g.setImageResamplingQuality (juce::Graphics::highResamplingQuality);
            g.drawImage (tex, img.getBounds().toFloat());
        }
        switch (s)
        {
            case (int) State::Alco:
                g.setGradientFill (juce::ColourGradient (Colour (0xffe6e9eb), 0, 0, Colour (0xff9aa2a8), 112, 112, false));
                g.fillAll();
                g.setColour (Colour (0xffc8102e));
                g.fillRect (20.0f, 30.0f, 72.0f, 52.0f);
                g.setColour (Colour (0xfff2f2f2));
                g.drawRect (24.0f, 34.0f, 64.0f, 44.0f, 2.0f);
                break;
            case (int) State::Molly:
                g.fillAll (Colour (0xffa6cff0));
                for (int k = 0; k < 3; ++k)
                {
                    g.setColour (Colour (mollyPills[(size_t) k + 1]));
                    g.fillEllipse (14.0f + (float) k * 28.0f, 40.0f + (float) (k % 2) * 16.0f, 34.0f, 34.0f);
                }
                break;
            case (int) State::Pills:
                g.setColour (Colour (0xfff4f3ef));
                g.fillRect (16.0f, 28.0f, 96.0f, 56.0f);
                g.setColour (Colour (0xff1f2a6b));
                g.fillRect (16.0f, 28.0f, 14.0f, 56.0f);
                g.setColour (Colour (0xffd81b8c));
                g.fillRect (86.0f, 28.0f, 16.0f, 22.0f);
                break;
            case noState:
                g.setGradientFill (juce::ColourGradient (Colour (0xff55585e), 0, 0, Colour (0xff232428), 112, 112, false));
                g.fillAll();
                g.setColour (Colour (0x26ffffff));
                g.fillRoundedRectangle (26.0f, 26.0f, 60.0f, 60.0f, 14.0f);
                g.setColour (Colour (0x55ffffff));
                g.drawRoundedRectangle (26.5f, 26.5f, 59.0f, 59.0f, 14.0f, 1.5f);
                break;
            default:
                break;
        }
        thumbs[(size_t) i] = img;
    }

    grain = juce::Image (juce::Image::ARGB, 520, 330, true, juce::SoftwareImageType());
    {
        juce::Random rng (7);
        juce::Image::BitmapData bd (grain, juce::Image::BitmapData::writeOnly);
        for (int y = 0; y < 330; ++y)
            for (int x = 0; x < 520; ++x)
                bd.setPixelColour (x, y, (rng.nextBool() ? juce::Colours::white : juce::Colours::black).withAlpha ((juce::uint8) rng.nextInt (46)));
    }

    setSize (baseWidth, baseHeight);
    startTimerHz (30);
}

MainView::~MainView() { setLookAndFeel (nullptr); }

void MainView::timerCallback()
{
   #if JUCE_WINDOWS
    // Direct2D drops the whole editor in some hosts (FL Studio) after a state switch; draw in software.
    if (auto* peer = getPeer())
    {
        const int sw = peer->getAvailableRenderingEngines().indexOf ("Software Renderer");
        if (sw >= 0 && peer->getCurrentRenderingEngine() != sw)
            peer->setCurrentRenderingEngine (sw);
    }
   #endif
    time += 1.0f / 30.0f;
    level = proc.getOutputLevel();
    repaint();
}

Rectangle<float> MainView::stateRow (int i) const { return { 30.0f, 90.0f + (float) i * 77.0f, 228.0f, 68.0f }; }

Rectangle<float> MainView::stageButton (int i) const
{
    const float w = 56.0f, gap = 10.0f;
    const float x0 = 520.0f - (5.0f * w + 4.0f * gap) * 0.5f;
    return { x0 + (float) i * (w + gap), 482.0f, w, 36.0f };
}

Rectangle<float> MainView::tuningSegment (int i) const { return { 786.0f + (float) i * 45.0f, 112.0f, 41.0f, 34.0f }; }

Rectangle<float> MainView::chopSegment (int i) const { return { 316.0f + (float) i * 56.0f, 650.0f, 50.0f, 30.0f }; }

Rectangle<float> MainView::presetButton (int i) const
{
    const Rectangle<float> pill (380, 20, 280, 32);
    return i == 0 ? pill.withWidth (32.0f) : (i == 2 ? pill.withTrimmedLeft (248.0f) : pill.reduced (32.0f, 0.0f));
}

void MainView::resized()
{
    dose.setBounds (408, 248, 224, 224);
    mix.setBounds (796, 190, 92, 92);
    output.setBounds (904, 190, 92, 92);
    chopAmount.setBounds (548, 638, 60, 60);
    chopRepeat.setBounds (614, 638, 60, 60);
    chopReverse.setBounds (680, 638, 60, 60);
    slowSpeed.setBounds (874, 652, 56, 56);
    slowWarp.setBounds (944, 652, 56, 56);
}

void MainView::paintBackground (juce::Graphics& g)
{
    const auto bounds = getLocalBounds().toFloat();
    backdrop.update (stateIndex, time);
    switch (stateIndex)
    {
        case (int) State::Alco:
        {
            g.setGradientFill (juce::ColourGradient (Colour (0xffdfe3e6), 0, 0, Colour (0xffa3abb0), 0, bounds.getBottom(), false));
            g.fillAll();
            for (auto [x, w, a] : { std::tuple { 70.0f, 60.0f, 0.5f }, { 300.0f, 30.0f, 0.35f }, { 690.0f, 90.0f, 0.4f }, { 960.0f, 40.0f, 0.5f } })
            {
                juce::ColourGradient gr (Colour (0x00ffffff), x, 0, Colour (0x00ffffff), x + w, 0, false);
                gr.addColour (0.5, juce::Colours::white.withAlpha (a));
                g.setGradientFill (gr);
                g.fillRect (x, 0.0f, w, bounds.getHeight());
            }
            break;
        }
        case (int) State::Molly:
            g.setGradientFill (juce::ColourGradient (Colour (0xff9fcbef), 0, 0, Colour (0xffc2dff6), bounds.getRight(), bounds.getBottom(), false));
            g.fillAll();
            break;
        case noState:
        {
            g.setGradientFill (juce::ColourGradient (Colour (0xff45474c), 0, 0, Colour (0xff18191c), bounds.getRight() * 0.6f, bounds.getBottom(), false));
            g.fillAll();
            for (auto [cx, cy, rr, ph] : { std::tuple { 260.0f, 140.0f, 340.0f, 0.0f }, { 820.0f, 520.0f, 380.0f, 2.0f }, { 640.0f, 120.0f, 220.0f, 4.0f } })
            {
                const float x = cx + 40.0f * std::sin (time * 0.15f + ph), y = cy + 30.0f * std::cos (time * 0.12f + ph);
                g.setGradientFill (juce::ColourGradient (Colour (0x1affffff), x, y, Colour (0x00ffffff), x + rr, y, true));
                g.fillEllipse (x - rr, y - rr, rr * 2.0f, rr * 2.0f);
            }
            // each active module pours its own colour into the glass, live
            const std::pair<float, juce::uint32> inks[] = {
                { proc.apvts.getRawParameterValue ("slow")->load() / 50.0f, 0xffa070ff },
                { proc.apvts.getRawParameterValue ("warp")->load() / 100.0f, 0xff3cffd8 },
                { proc.apvts.getRawParameterValue ("chop")->load() / 100.0f, 0xffc8ff3c },
            };
            for (int m = 0; m < 3; ++m)
            {
                const float a = juce::jlimit (0.0f, 1.0f, inks[m].first);
                if (a <= 0.001f)
                    continue;
                for (int k = 0; k < 3; ++k)
                {
                    const float ph = (float) m * 2.1f + (float) k * 3.7f, sp = (0.1f + 0.25f * a) * (1.0f + 0.3f * (float) k);
                    const float x = 520.0f + 400.0f * std::sin (time * sp + ph), y = 380.0f + 280.0f * std::cos (time * sp * 0.8f + ph * 1.3f);
                    const float rr = 180.0f + 170.0f * a + 50.0f * std::sin (time * 0.5f + ph);
                    g.setGradientFill (juce::ColourGradient (Colour (inks[m].second).withAlpha (0.16f + 0.4f * a), x, y,
                                                             Colour (inks[m].second).withAlpha (0.0f), x + rr, y, true));
                    g.fillEllipse (x - rr, y - rr * 0.8f, rr * 2.0f, rr * 1.6f);
                }
            }
            break;
        }
        default:
            g.setImageResamplingQuality (juce::Graphics::highResamplingQuality);
            g.drawImage (backdrop.image(), bounds);
            if (stateIndex == (int) State::Origin)
            {
                g.setGradientFill (juce::ColourGradient (Colour (0x00000000), 520, 300, Colour (0xb0000000), 1040, (float) baseHeight, true));
                g.fillAll();
            }
            if (stateIndex == (int) State::Green)
            {
                g.setGradientFill (juce::ColourGradient (Colour (0x00000000), 560, 300, Colour (0xcc000000), 1040, (float) baseHeight, true));
                g.fillAll();
            }
            break;
    }
    if (stateIndex == (int) State::Trip || stateIndex == (int) State::Green)
    {
        g.setOpacity (stateIndex == (int) State::Trip ? 0.6f : 0.4f);
        g.drawImage (grain, bounds);
        g.setOpacity (1.0f);
    }
}

void MainView::paintPanels (juce::Graphics& g)
{
    const auto& th = themeFor (stateIndex);
    const Rectangle<float> left (18, 76, 252, 666), centre (286, 76, 468, 666), right (770, 76, 252, 666);
    for (auto [r, sf] : { std::pair { left, &th.side }, { centre, &th.centre }, { right, &th.side } })
    {
        if (! sf->visible)
            continue;
        if (stateIndex == (int) State::Molly)
            juce::DropShadow (Colour (0x30304a66), 18, { 0, 6 }).drawForRectangle (g, r.toNearestInt());
        juce::Path shape;
        shape.addRoundedRectangle (r, th.radius);
        g.setColour (sf->fill);
        g.fillPath (shape);
        if (stateIndex == noState)
        {
            g.setGradientFill (juce::ColourGradient (Colour (0x1cffffff), 0, r.getY(), Colour (0x00ffffff), 0, r.getY() + 140.0f, false));
            g.fillPath (shape);
        }
        if (stateIndex == (int) State::Pills)
        {
            juce::Graphics::ScopedSaveState ss (g);
            g.reduceClipRegion (shape);
            g.setColour (Colour (0xff1f2a6b));
            g.fillRect (r.withWidth (14.0f));
            if (r == centre)
            {
                g.setColour (Colour (0xffd81b8c));
                g.fillRect (Rectangle<float> (r.getRight() - 58.0f, r.getY(), 40.0f, 64.0f));
                g.setColour (Colour (0x30000000));
                for (int k = 0; k < 9; ++k)
                    for (int j = 0; j < 3; ++j)
                        if (hash (k, j, 3) > 0.45f)
                            g.fillEllipse (r.getX() + 300.0f + (float) k * 9.0f + (float) (j % 2) * 3.0f, r.getY() + 160.0f + (float) j * 6.0f, 3.0f, 3.0f);
            }
        }
        if (sf->lineWidth > 0.0f)
        {
            g.setColour (sf->line);
            g.drawRoundedRectangle (r.reduced (sf->lineWidth * 0.5f), th.radius, sf->lineWidth);
            if (stateIndex == (int) State::Alco && r == centre)
                g.drawRoundedRectangle (r.reduced (9.0f), th.radius, 1.0f);
        }
    }

    if (stateIndex == (int) State::Lean)
    {
        // jagged badge behind the title
        juce::Path star;
        const juce::Point<float> c (520.0f, 162.0f);
        for (int k = 0; k < 20; ++k)
        {
            const float a = (float) k / 20.0f * juce::MathConstants<float>::twoPi;
            const float rx = (k % 2 == 0 ? 225.0f : 180.0f) + 14.0f * hash (k, 1, 9);
            const float ry = (k % 2 == 0 ? 92.0f : 70.0f) + 8.0f * hash (k, 2, 9);
            const juce::Point<float> p (c.x + rx * std::sin (a), c.y - ry * std::cos (a));
            k == 0 ? star.startNewSubPath (p) : star.lineTo (p);
        }
        star.closeSubPath();
        g.setColour (Colour (0x55100030));
        g.fillPath (star, juce::AffineTransform::translation (6.0f, 8.0f));
        juce::ColourGradient gr (Colour (0xff1f4fa8), 330, 90, Colour (0xff1f9d55), 700, 240, false);
        gr.addColour (0.48, Colour (0xff1f4fa8));
        gr.addColour (0.52, Colour (0xff1f9d55));
        g.setGradientFill (gr);
        g.fillPath (star);
        g.setColour (Colour (0xffd4d8de));
        g.strokePath (star, juce::PathStrokeType (6.0f, juce::PathStrokeType::curved));
    }

    if (stateIndex == (int) State::Molly)
    {
        // "photo" of tablets behind the dose knob
        const Rectangle<float> photo (392, 236, 256, 236);
        g.setColour (Colour (0xff0b0b0d));
        g.fillRect (photo);
        juce::Graphics::ScopedSaveState ss (g);
        g.reduceClipRegion (photo.toNearestInt());
        for (int k = 0; k < 22; ++k)
        {
            const float px = photo.getX() + (float) (k % 6) * 46.0f - 10.0f + 18.0f * hash (k, 0, 5);
            const float py = photo.getY() + (float) (k / 6) * 62.0f - 14.0f + 16.0f * hash (k, 1, 5);
            const auto col = Colour (mollyPills[(size_t) (k * 7 % 5)]);
            const Rectangle<float> pr (px, py, 54.0f, 54.0f);
            g.setColour (col.darker (0.3f));
            g.fillEllipse (pr.translated (0, 3));
            g.setColour (col);
            g.fillEllipse (pr);
            g.setColour (col.darker (0.2f));
            g.drawLine (pr.getX() + 14, pr.getCentreY(), pr.getRight() - 14, pr.getCentreY() - 6, 2.0f);
        }
        g.setColour (Colour (0x66000000));
        g.fillRect (photo);
    }
}

void MainView::paintHeader (juce::Graphics& g)
{
    const auto& th = themeFor (stateIndex);
    const auto& f = Fonts::get();
    drawText (g, "LINDONATOR", { 28, 22, 300, 36 }, f.manropeBold, 20.0f, th.ink, juce::Justification::centredLeft, 0.22f);
    drawText (g, "v0.3 trial", { 230, 22, 120, 36 }, f.manrope, 12.0f, th.ink.withAlpha (0.6f));

    const auto& sf = th.side;
    const auto pill = presetButton (0).getUnion (presetButton (2));
    g.setColour (sf.fill.isTransparent() ? juce::Colours::black.withAlpha (0.3f) : sf.fill);
    g.fillRoundedRectangle (pill, juce::jmin (th.radius, 16.0f));
    g.setColour (sf.lineWidth > 0.0f ? sf.line : sf.text.withAlpha (0.15f));
    g.drawRoundedRectangle (pill.reduced (0.5f), juce::jmin (th.radius, 16.0f), 1.0f);
    for (int i = 0; i < 3; ++i)
        if (i == hoverPreset)
        {
            g.setColour (sf.text.withAlpha (0.1f));
            g.fillRoundedRectangle (presetButton (i).reduced (3.0f), juce::jmin (th.radius, 13.0f));
        }
    for (int i : { 0, 2 })
    {
        const auto c = presetButton (i).getCentre();
        const float dx = i == 0 ? 2.5f : -2.5f;
        juce::Path chevron;
        chevron.startNewSubPath (c.x + dx, c.y - 5.0f);
        chevron.lineTo (c.x - dx, c.y);
        chevron.lineTo (c.x + dx, c.y + 5.0f);
        g.setColour (sf.text);
        g.strokePath (chevron, juce::PathStrokeType (2.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }
    drawText (g, proc.getPresetLabel(), presetButton (1).reduced (6.0f, 0.0f), f.manropeBold, 13.0f, sf.text, juce::Justification::centred);

    const Rectangle<float> m (856, 36, 120, 6);
    g.setColour (th.ink.withAlpha (0.18f));
    g.fillRoundedRectangle (m, 3.0f);
    const float lv = juce::jlimit (0.0f, 1.0f, juce::Decibels::gainToDecibels (level, -60.0f) / 60.0f + 1.0f);
    g.setColour (th.ink);
    g.fillRoundedRectangle (m.withWidth (m.getWidth() * lv), 3.0f);
    drawText (g, "OUT", { 984, 26, 40, 26 }, f.manropeBold, 11.0f, th.ink.withAlpha (0.8f));
}

void MainView::paintStates (juce::Graphics& g)
{
    const auto& th = themeFor (stateIndex);
    const auto& sf = th.side;
    const auto& f = Fonts::get();
    for (int i = 0; i <= numStates; ++i)
    {
        const int s = i - 1;
        const auto r = stateRow (i);
        const bool sel = s == stateIndex, hov = i == hoverRow;
        if (sel || hov)
        {
            g.setColour (sel ? sf.accent : sf.text.withAlpha (0.07f));
            g.fillRoundedRectangle (r, juce::jmin (th.radius, 12.0f));
        }
        const auto ink = sel ? sf.onAccent : sf.text;
        const auto thumb = Rectangle<float> (r.getX() + 8.0f, r.getY() + 8.0f, 52.0f, 52.0f);
        g.drawImage (thumbs[(size_t) i], thumb);
        if (sel && stateIndex == (int) State::Trip)
        {
            g.setColour (juce::Colours::white);
            g.drawRoundedRectangle (thumb, 9.0f, 2.0f);
        }

        drawText (g, s < 0 ? juce::String::fromUTF8 (u8"без пресета") : juce::String::fromUTF8 (stateInfo (s).subtitle),
                  { r.getX() + 72.0f, r.getY() + 10.0f, 150.0f, 14.0f }, f.manropeBold, 10.5f, sel ? ink.withAlpha (0.75f) : sf.dim);
        const auto& ts = themeFor (s);
        Word w;
        w.face = s < 0 ? f.manropeBold : ts.title;
        w.height = s < 0 ? 22.0f : 30.0f;
        w.scaleX = ts.titleScaleX;
        w.skew = ts.titleSkew;
        w.fill = ink;
        w.just = juce::Justification::centredLeft;
        drawWord (g, s < 0 ? juce::String ("CLEAN") : juce::String (stateInfo (s).name), { r.getX() + 72.0f, r.getY() + 26.0f, 140.0f, 34.0f }, w);
    }
}

void MainView::paintCentre (juce::Graphics& g)
{
    const auto& th = themeFor (stateIndex);
    const auto& sf = th.centre;
    const auto& f = Fonts::get();
    const float d = proc.getDose01();
    const int stage = stageForDose (d);
    lnf.state = stateIndex;
    lnf.stage = stage;
    lnf.time = time;

    const Rectangle<float> titleArea (300, 104, 440, 108);
    const juce::String name = stateIndex < 0 ? juce::String ("LINDONATOR") : juce::String (stateInfo (stateIndex).name);
    Word w;
    w.face = th.title;
    w.height = th.titleHeight;
    w.scaleX = th.titleScaleX;
    w.skew = th.titleSkew;
    w.fill = th.titleFill;
    w.stroke = th.titleStroke;
    w.strokeW = th.titleStroke_;
    w.shadow = th.titleShadow;
    w.texture = stateIndex == (int) State::Trip || stateIndex == (int) State::Origin ? &backdrop.titleTexture() : nullptr;
    w.kerning = stateIndex < 0 ? 0.08f : 0.0f;
    drawWord (g, name, titleArea, w);

    const auto labelCol = stateIndex == (int) State::Molly ? Colour (0xffc6a43f) : (stateIndex == (int) State::Green ? th.titleFill : sf.dim);
    const Rectangle<float> above (300, 84, 440, 22), below (300, 212, 440, 30);
    if (stateIndex == (int) State::Alco)
    {
        for (int k = 0; k < 3; ++k)
        {
            const Rectangle<float> crest (496.0f + (float) (k - 1) * 30.0f - 12.0f, 86.0f, 24.0f, 24.0f);
            g.setColour (juce::Colours::white);
            g.drawEllipse (crest, 1.5f);
            g.fillEllipse (crest.reduced (8.0f));
        }
        drawText (g, "Triple Lindoned", below.translated (0, 2), th.label, 30.0f, sf.text, juce::Justification::centred);
    }
    else if (stateIndex < 0)
        drawText (g, juce::String::fromUTF8 (u8"БЕЗ ПРЕСЕТА"), above, f.manropeBold, 11.0f, sf.dim, juce::Justification::centred, 0.3f);
    else
    {
        const float h = stateIndex == (int) State::Molly ? 20.0f : (stateIndex == (int) State::Green ? 22.0f : 12.0f);
        drawText (g, "LINDONED", th.labelBelow ? below : above, th.label, h, labelCol, juce::Justification::centred, 0.3f);
    }

    for (int i = 0; i < numStages; ++i)
    {
        const auto r = stageButton (i);
        const bool on = stage == i + 1, passed = stage > i;
        const float rad = juce::jmin (th.radius, 10.0f);
        const auto& bs = sf.visible ? sf : th.side;
        g.setColour (on ? bs.accent : (passed ? bs.accent.withAlpha (0.3f) : bs.fill.withMultipliedAlpha (sf.visible ? 0.0f : 1.0f).overlaidWith (bs.text.withAlpha (i == hoverStage ? 0.14f : 0.07f))));
        g.fillRoundedRectangle (r, rad);
        if (stateIndex == (int) State::Trip)
        {
            g.setColour (juce::Colours::black);
            g.drawRoundedRectangle (r, rad, 2.5f);
        }
        drawText (g, juce::String (i + 1), r, f.manropeBold, 15.0f, on ? bs.onAccent : bs.text, juce::Justification::centred);
    }

    const Rectangle<float> desc (316, 530, 408, 64);
    if (! sf.visible)
    {
        g.setColour (th.side.fill);
        g.fillRoundedRectangle (desc.expanded (12.0f, 8.0f), juce::jmin (th.radius, 12.0f));
    }
    const auto& ds = sf.visible ? sf : th.side;
    g.setColour (ds.text.withAlpha (0.9f));
    g.setFont (Fonts::make (f.manrope, 14.5f));
    const bool modulesOn = proc.apvts.getRawParameterValue ("chop")->load() > 0.0f || proc.apvts.getRawParameterValue ("slow")->load() > 0.0f
                           || proc.apvts.getRawParameterValue ("warp")->load() > 0.0f;
    const auto text = stateIndex == noState && modulesOn ? juce::String::fromUTF8 (u8"Чистый звук + модули SLOW / CHOP. Каждый добавляет в стекло свой цвет.")
                                                         : stageDescription (stateIndex, d);
    g.drawFittedText (text, desc.toNearestInt(), juce::Justification::centred, 3, 1.0f);

    // CHOP card (side surface so it reads on every theme)
    const auto& cs = th.side;
    const Rectangle<float> card (300, 612, 440, 118);
    g.setColour (cs.fill.isTransparent() ? juce::Colours::black.withAlpha (0.25f) : cs.fill);
    g.fillRoundedRectangle (card, juce::jmin (th.radius, 12.0f));
    if (sf.visible)
    {
        g.setColour (cs.text.withAlpha (0.14f));
        g.drawRoundedRectangle (card.reduced (0.5f), juce::jmin (th.radius, 12.0f), 1.0f);
    }
    const bool chopOn = chopAmount.getValue() > 0.0;
    drawText (g, "CHOP", { 316, 622, 80, 16 }, f.manropeBold, 11.0f, cs.text, juce::Justification::centredLeft, 0.2f);
    drawText (g, chopOn ? juce::String::fromUTF8 (u8"нарезка включена") : juce::String::fromUTF8 (u8"выкл. — крути AMOUNT"), { 370, 622, 166, 16 },
              f.manrope, 10.5f, chopOn ? cs.accent.withAlpha (0.95f) : cs.dim, juce::Justification::centredLeft);
    const float rad = juce::jmin (th.radius, 9.0f);
    for (int i = 0; i < 4; ++i)
    {
        const auto r = chopSegment (i);
        const bool on = i == chopRateIndex;
        g.setColour (on ? cs.accent : cs.text.withAlpha (i == hoverChop ? 0.14f : 0.07f));
        g.fillRoundedRectangle (r, rad);
        drawText (g, chopRateChoices()[i], r, f.manropeBold, 12.0f, on ? cs.onAccent : cs.text, juce::Justification::centred);
    }
    drawText (g, juce::String::fromUTF8 (u8"сетка по темпу проекта"), { 316, 690, 220, 16 }, f.manrope, 10.5f, cs.dim, juce::Justification::centredLeft);
    const std::pair<const char*, juce::Slider*> knobs[] = { { "AMOUNT", &chopAmount }, { "REPEAT", &chopRepeat }, { "REVERSE", &chopReverse } };
    for (auto [label, s] : knobs)
    {
        const auto b = s->getBounds().toFloat();
        drawText (g, label, { b.getX() - 6.0f, 620.0f, b.getWidth() + 12.0f, 16.0f }, f.manropeBold, 9.5f, cs.dim, juce::Justification::centred, 0.1f);
        const auto v = s == &chopRepeat ? "x" + juce::String (juce::roundToInt (s->getValue())) : juce::String (juce::roundToInt (s->getValue())) + "%";
        drawText (g, v, { b.getX() - 6.0f, 700.0f, b.getWidth() + 12.0f, 16.0f }, f.manropeBold, 11.5f, cs.text, juce::Justification::centred);
    }
}

void MainView::paintControls (juce::Graphics& g)
{
    const auto& th = themeFor (stateIndex);
    const auto& sf = th.side;
    const auto& f = Fonts::get();
    const auto e = proc.makeTarget();
    const float rad = juce::jmin (th.radius, 9.0f);

    drawText (g, "REFERENCE PITCH  A4", { 786, 88, 220, 16 }, f.manropeBold, 10.5f, sf.dim, juce::Justification::centredLeft, 0.1f);
    for (int i = 0; i < 5; ++i)
    {
        const auto r = tuningSegment (i);
        const bool on = i == tuningIndex;
        g.setColour (on ? sf.accent : sf.text.withAlpha (i == hoverTuning ? 0.14f : 0.07f));
        g.fillRoundedRectangle (r, rad);
        drawText (g, i == 0 ? juce::String ("AUTO") : juce::String (juce::roundToInt (LindonatorProcessor::tuningHzForIndex (i))), r,
                  f.manropeBold, 12.0f, on ? sf.onAccent : sf.text, juce::Justification::centred);
    }

    drawText (g, "MIX", { 796, 166, 92, 16 }, f.manropeBold, 10.5f, sf.dim, juce::Justification::centred, 0.1f);
    drawText (g, "OUTPUT", { 904, 166, 92, 16 }, f.manropeBold, 10.5f, sf.dim, juce::Justification::centred, 0.1f);
    drawText (g, juce::String (juce::roundToInt (mix.getValue())) + "%", { 796, 284, 92, 18 }, f.manropeBold, 13.0f, sf.text, juce::Justification::centred);
    drawText (g, juce::String (output.getValue(), 1) + " dB", { 904, 284, 92, 18 }, f.manropeBold, 13.0f, sf.text, juce::Justification::centred);

    struct Bar { const char* name; float v; };
    const Bar bars[] = {
        { "SLOW", juce::jlimit (0.0f, 1.0f, -e[Pitch] / 8.0f) },
        { "WARP", juce::jlimit (0.0f, 1.0f, e[Wow] * 0.7f + e[Drunk] * 1.2f + e[Flutter]) },
        { "HAZE", juce::jlimit (0.0f, 1.0f, std::log2 (20000.0f / e[LpHz]) / 5.0f) },
        { "HEAT", juce::jlimit (0.0f, 1.0f, e[Drive] + e[Comp] * 0.5f) },
        { "ECHO", juce::jlimit (0.0f, 1.0f, e[EchoMix] * 2.0f) },
        { "SPACE", juce::jlimit (0.0f, 1.0f, e[ReverbMix] * 1.6f) },
        { "MORPH", juce::jlimit (0.0f, 1.0f, e[PhaserMix] + e[ShiftMix] + e[ChorusMix] * 0.5f + e[Wah]) },
        { "MOTION", juce::jlimit (0.0f, 1.0f, e[PanDepth] + e[Pump] + e[Trem]) },
        { "CHOP", juce::jlimit (0.0f, 1.0f, e[Stutter] * 1.5f) },
    };
    drawText (g, "LINDONED ENGINE", { 786, 326, 160, 16 }, f.manropeBold, 10.5f, sf.dim, juce::Justification::centredLeft, 0.1f);
    const float cents = e[Pitch] * 100.0f;
    drawText (g, (cents >= 0 ? "+" : "") + juce::String (juce::roundToInt (cents)) + " ct", { 900, 326, 106, 16 }, f.manropeBold, 10.5f, sf.dim,
              juce::Justification::centredRight);
    for (int i = 0; i < (int) std::size (bars); ++i)
    {
        const float y = 354.0f + (float) i * 30.0f;
        drawText (g, bars[i].name, { 786, y, 70, 14 }, f.manropeBold, 10.5f, sf.text);
        const Rectangle<float> track (786.0f, y + 18.0f, 220.0f, 6.0f);
        g.setColour (sf.text.withAlpha (0.12f));
        g.fillRoundedRectangle (track, 3.0f);
        if (bars[i].v > 0.001f)
        {
            g.setColour (sf.accent);
            g.fillRoundedRectangle (track.withWidth (juce::jmax (6.0f, track.getWidth() * bars[i].v)), 3.0f);
        }
    }

    // SLOW card
    const Rectangle<float> card (782, 630, 228, 102);
    g.setColour (sf.text.withAlpha (0.06f));
    g.fillRoundedRectangle (card, juce::jmin (th.radius, 12.0f));
    drawText (g, "SLOW", { 796, 642, 70, 16 }, f.manropeBold, 11.0f, sf.text, juce::Justification::centredLeft, 0.2f);
    drawText (g, juce::String::fromUTF8 (u8"тон вниз,\nкак плёнка"), { 796, 662, 76, 30 }, f.manrope, 10.0f, sf.dim, juce::Justification::topLeft);
    const std::pair<const char*, juce::Slider*> knobs[] = { { "SPEED", &slowSpeed }, { "WARP", &slowWarp } };
    for (auto [label, s] : knobs)
    {
        const auto b = s->getBounds().toFloat();
        drawText (g, label, { b.getX() - 6.0f, 636.0f, b.getWidth() + 12.0f, 16.0f }, f.manropeBold, 9.5f, sf.dim, juce::Justification::centred, 0.1f);
        const auto v = s == &slowSpeed ? (s->getValue() > 0.05 ? "-" : "") + juce::String (juce::roundToInt (s->getValue())) + "%"
                                       : juce::String (juce::roundToInt (s->getValue())) + "%";
        drawText (g, v, { b.getX() - 6.0f, 708.0f, b.getWidth() + 12.0f, 16.0f }, f.manropeBold, 11.5f, sf.text, juce::Justification::centred);
    }
}

void MainView::paint (juce::Graphics& g)
{
    paintBackground (g);
    paintPanels (g);
    paintHeader (g);
    paintStates (g);
    paintCentre (g);
    paintControls (g);
}

void MainView::paintOverChildren (juce::Graphics& g)
{
    const auto& th = themeFor (stateIndex);
    const auto& f = Fonts::get();
    const float d = proc.getDose01();
    const int stage = stageForDose (d);
    const auto c = dose.getBounds().toFloat().getCentre();
    const juce::String value = stateIndex == (int) State::Pills ? juce::String (d * 2.0f, 2).replaceCharacter ('.', ',') + " mg"
                                                                 : juce::String (juce::roundToInt (d * 100.0f));
    drawText (g, value, { c.x - 90.0f, c.y - 34.0f, 180.0f, 50.0f }, stateIndex == (int) State::Pills ? f.archivo : f.manropeBold,
              stateIndex == (int) State::Pills ? 26.0f : 42.0f, th.knobInk, juce::Justification::centred);
    drawText (g, stage == 0 ? juce::String ("SOBER") : "STAGE " + juce::String (stage) + " / 5", { c.x - 90.0f, c.y + 16.0f, 180.0f, 16.0f },
              f.manropeBold, 10.5f, th.knobInk.withAlpha (0.7f), juce::Justification::centred, 0.15f);
}

void MainView::mouseUp (const juce::MouseEvent& ev)
{
    const auto p = ev.position;
    for (int i = 0; i <= numStates; ++i)
        if (stateRow (i).contains (p))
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
    for (int i = 0; i < 4; ++i)
        if (chopSegment (i).contains (p))
        {
            chopRateAtt->setValueAsCompleteGesture ((float) i);
            return;
        }

    const int prog = proc.getCurrentProgram();
    const int n = numFactoryPresets();
    const int cur = isFactoryProgram (prog) ? prog - programForFactoryPreset (0) : -1;
    if (presetButton (0).contains (p))
        loadProgram (programForFactoryPreset (cur < 0 ? n - 1 : (cur + n - 1) % n));
    else if (presetButton (2).contains (p))
        loadProgram (programForFactoryPreset ((cur + 1) % n));
    else if (presetButton (1).contains (p))
    {
        juce::PopupMenu menu;
        menu.addSectionHeader ("LINDONED PRESETS");
        for (int i = 0; i < n; ++i)
            menu.addItem (programForFactoryPreset (i) + 1, factoryPreset (i).name, true, prog == programForFactoryPreset (i));
        juce::PopupMenu states;
        for (int k = 1; k < programForFactoryPreset (0); ++k)
            states.addItem (k + 1, programPreset (k).name, true, prog == k);
        menu.addSeparator();
        menu.addSubMenu ("States x Dose", states);
        menu.addItem (1, "Clean", true, prog == 0);
        juce::Component::SafePointer<MainView> safe (this);
        menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this).withTargetScreenArea (localAreaToGlobal (presetButton (1).toNearestInt())),
                            [safe] (int result)
                            {
                                if (safe != nullptr && result > 0)
                                    safe->loadProgram (result - 1);
                            });
    }
}

void MainView::loadProgram (int program)
{
    proc.setCurrentProgram (program);
    proc.updateHostDisplay (juce::AudioProcessor::ChangeDetails().withProgramChanged (true));
    repaint();
}

void MainView::mouseMove (const juce::MouseEvent& ev)
{
    const auto p = ev.position;
    hoverRow = hoverStage = hoverTuning = hoverChop = hoverPreset = -1;
    for (int i = 0; i <= numStates; ++i)
        if (stateRow (i).contains (p))
            hoverRow = i;
    for (int i = 0; i < numStages; ++i)
        if (stageButton (i).contains (p))
            hoverStage = i;
    for (int i = 0; i < 5; ++i)
        if (tuningSegment (i).contains (p))
            hoverTuning = i;
    for (int i = 0; i < 4; ++i)
        if (chopSegment (i).contains (p))
            hoverChop = i;
    for (int i = 0; i < 3; ++i)
        if (presetButton (i).contains (p))
            hoverPreset = i;
    setMouseCursor (hoverRow + hoverStage + hoverTuning + hoverChop + hoverPreset > -5 ? juce::MouseCursor::PointingHandCursor : juce::MouseCursor::NormalCursor);
}

void MainView::mouseExit (const juce::MouseEvent&) { hoverRow = hoverStage = hoverTuning = hoverChop = hoverPreset = -1; }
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
