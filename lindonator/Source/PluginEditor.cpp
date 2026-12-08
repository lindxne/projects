#include "PluginEditor.h"
#include "BinaryData.h"

namespace lnd::ui
{
namespace
{
using juce::Colour;
using juce::Rectangle;

juce::uint64 hashMix (juce::uint64 h, juce::uint64 v) { return (h ^ v) * 1099511628211ull; }

juce::uint64 paramKey (juce::AudioProcessor& p)
{
    juce::uint64 h = 1469598103934665603ull;
    for (auto* prm : p.getParameters())
        h = hashMix (h, (juce::uint64) juce::roundToInt (prm->getValue() * 100000.0f));
    return h;
}

juce::PropertiesFile::Options settingsOptions()
{
    juce::PropertiesFile::Options o;
    o.applicationName = "Lindonator";
    o.filenameSuffix = ".settings";
    o.folderName = "Lindonator";
    o.osxLibrarySubFolder = "Application Support";
    return o;
}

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

bool animated (int s)
{
    return s == (int) State::Green || s == (int) State::Lean || s == (int) State::Trip || s == (int) State::Origin || s == (int) State::Slowed
           || s == (int) State::SpedUp;
}

constexpr juce::uint32 moduleColours[numModules] = { 0xffa070ff, 0xff3cffd8, 0xff6fb8ff, 0xffff7a3c, 0xffff5ccf, 0xff3c6bff, 0xffd04cff, 0xffffe21f, 0xffc8ff3c };

constexpr juce::uint32 lsdPalette[] = { 0xffff4fa3, 0xffe0369a, 0xff2fbf4a, 0xff9be22d, 0xffffd43b, 0xffff8a2b };
constexpr juce::uint32 mollyPills[] = { 0xff9fd6c9, 0xfff4a9c0, 0xfff5e08a, 0xffa9c8f0, 0xfff7b38a };

Colour holo (float t) { return cyclic ({ 0xff3cffd8, 0xff7a5cff, 0xffff5ccf, 0xffc8ff3c, 0xff3cc8ff }, t); }

Theme makeLookTheme (const Look& l)
{
    const auto& f = Fonts::get();
    Theme t;
    const auto base = l.a.interpolatedWith (l.b, 0.35f);
    t.side = { base.darker (0.9f).withAlpha (0.62f), Colour (0x2effffff), Colour (0xfff4f4f6), Colour (0xa6ffffff), l.accent,
               l.accent.getPerceivedBrightness() > 0.55f ? Colour (0xff0b0b0d) : juce::Colours::white, 1.0f, true };
    t.centre = t.side;
    t.centre.visible = false;
    t.radius = 16.0f;
    t.title = Fonts::lookFont (l.font);
    t.label = f.manropeBold;
    t.titleFill = juce::Colours::white;
    t.titleShadow = Colour (0x88000000);
    t.titleHeight = 96.0f;
    t.ink = Colour (0xfff4f4f6);
    t.knobInk = juce::Colours::white;
    return t;
}

juce::Image renderLook (const Look& l, int w, int h, float t)
{
    juce::Image img (juce::Image::ARGB, w, h, false, juce::SoftwareImageType());
    juce::Image::BitmapData bd (img, juce::Image::BitmapData::writeOnly);
    const float sc = 2.4f / l.size;
    for (int y = 0; y < h; ++y)
        for (int x = 0; x < w; ++x)
        {
            const float u = (float) x / (float) w, v = (float) y / (float) h;
            const float px = u * sc * 1.6f, py = v * sc;
            const float qx = fbm (px + t * 0.03f, py, 3), qy = fbm (px + 5.2f, py + 1.3f - t * 0.02f, 10);
            const float rx = fbm (px + 4.0f * qx + 1.7f + t * 0.05f, py + 4.0f * qy + 9.2f, 16);
            const float ry = fbm (px + 4.0f * qx + 8.3f, py + 4.0f * qy + 2.8f, 24);
            const float n = fbm (px + 4.0f * rx, py + 4.0f * ry, 34);
            const auto grad = l.a.interpolatedWith (l.b, juce::jlimit (0.0f, 1.0f, u * 0.7f + v * 0.3f));
            const auto liq = l.a.interpolatedWith (l.b, smooth (0.2f, 0.8f, n)).interpolatedWith (l.accent, std::pow (smooth (0.55f, 0.95f, rx), 2.0f) * 0.8f);
            auto col = grad.interpolatedWith (liq, l.liquid);
            if (l.shimmer > 0.0f)
            {
                const float band = 0.5f + 0.5f * std::sin ((u * 1.4f - v * 0.9f + n * 1.6f + t * 0.04f) * 9.0f);
                col = col.interpolatedWith (holo (n * 1.5f + u * 0.6f + t * 0.01f), std::pow (smooth (0.55f, 1.0f, band), 3.0f) * l.shimmer * 0.7f);
            }
            bd.setPixelColour (x, y, col);
        }
    return img;
}
} // namespace

Fonts& Fonts::get()
{
    using namespace BinaryData;
    static Fonts f { load (ManropeMedium_ttf, ManropeMedium_ttfSize),        load (ManropeExtraBold_ttf, ManropeExtraBold_ttfSize),
                     load (ShrikhandRegular_ttf, ShrikhandRegular_ttfSize),  load (LilitaOneRegular_ttf, LilitaOneRegular_ttfSize),
                     load (DMSerifDisplayRegular_ttf, DMSerifDisplayRegular_ttfSize), load (GreatVibesRegular_ttf, GreatVibesRegular_ttfSize),
                     load (PoppinsExtraBold_ttf, PoppinsExtraBold_ttfSize),  load (LimelightRegular_ttf, LimelightRegular_ttfSize),
                     load (ArchivoBlackRegular_ttf, ArchivoBlackRegular_ttfSize), load (Cinzel_ttf, Cinzel_ttfSize),
                     load (Orbitron_ttf, Orbitron_ttfSize), load (RalewayLight_ttf, RalewayLight_ttfSize) };
    return f;
}

juce::Typeface::Ptr Fonts::lookFont (int index)
{
    const auto& f = get();
    const juce::Typeface::Ptr list[numLookFonts] = { f.raleway, f.shrikhand, f.lilita, f.dmSerif, f.vibes, f.poppins, f.limelight, f.archivo, f.cinzel, f.orbitron };
    return list[juce::jlimit (0, numLookFonts - 1, index)];
}

const char* Fonts::lookFontName (int index)
{
    static const char* names[numLookFonts] = { "Raleway", "Shrikhand", "Lilita", "DM Serif", "Vibes", "Poppins", "Limelight", "Archivo", "Cinzel", "Orbitron" };
    return names[juce::jlimit (0, numLookFonts - 1, index)];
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
        origin.side = { c (0x29ffffff), c (0x47ffffff), c (0xffffffff), c (0xb3ffffff), c (0xfff7f7f7), c (0xff111111), 1.0f, true };
        origin.centre = origin.side;
        origin.centre.visible = false;
        origin.radius = 22.0f;
        origin.title = f.lilita;
        origin.label = f.manropeBold;
        origin.titleFill = c (0xff2f9e3c);
        origin.titleStroke = c (0xffffd21f);
        origin.titleStroke_ = 5.0f;
        origin.titleShadow = c (0x59000000);
        origin.titleHeight = 98.0f;
        origin.ink = c (0xffffffff);
        origin.knobInk = c (0xff111111);

        auto& slowed = t[1 + (int) State::Slowed];
        slowed.side = { c (0x8c1a0c5c), c (0x33ffffff), c (0xffffffff), c (0xffc8b8ff), c (0xffe0d0ff), c (0xff2a1080), 1.0f, true };
        slowed.centre = slowed.side;
        slowed.centre.visible = false;
        slowed.radius = 18.0f;
        slowed.title = f.raleway;
        slowed.label = f.manropeBold;
        slowed.titleFill = c (0xfff6f2ff);
        slowed.titleShadow = c (0x55140660);
        slowed.titleHeight = 70.0f;
        slowed.ink = c (0xffffffff);
        slowed.knobInk = c (0xffffffff);

        auto& sped = t[1 + (int) State::SpedUp];
        sped.side = { c (0xa6070809), c (0x26ffffff), c (0xfff2f2f2), c (0xff9a9aa0), c (0xffffe21f), c (0xff0b0b0b), 1.0f, true };
        sped.centre = sped.side;
        sped.centre.visible = false;
        sped.radius = 10.0f;
        sped.title = f.poppins;
        sped.label = f.manropeBold;
        sped.titleFill = c (0xffffe21f);
        sped.titleShadow = c (0x66000000);
        sped.titleHeight = 96.0f;
        sped.titleSkew = -0.2f;
        sped.ink = c (0xfff2f2f2);
        sped.knobInk = c (0xffffe21f);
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
                // soft, out-of-focus warm brown / mauve, like a blurred photo behind frosted glass
                const float qx = fbm (u * 1.2f + t * 0.01f, v * 0.9f, s), qy = fbm (u * 1.2f + 3.1f, v * 0.9f + 1.7f - t * 0.008f, s + 5);
                const float n = fbm (u * 1.2f + 1.4f * qx, v * 0.9f + 1.4f * qy, s + 9);
                col = Colour (0xff2b2422).interpolatedWith (Colour (0xff5b4a4c), smooth (0.3f, 0.75f, n))
                          .interpolatedWith (Colour (0xff8a6f72), std::pow (smooth (0.55f, 0.95f, n), 2.0f) * 0.7f)
                          .interpolatedWith (Colour (0xffb08a74), std::pow (smooth (0.6f, 1.0f, qx), 2.0f) * 0.35f);
                col = col.interpolatedWith (Colour (0xff1e1a19), smooth (0.3f, 0.8f, std::hypot (u - 0.5f, v - 0.45f)) * 0.55f);
            }
            else if (state == (int) State::Slowed)
            {
                const float qx = fbm (u * 2.0f + t * 0.015f, v * 1.4f, s), qy = fbm (u * 2.0f + 4.1f, v * 1.4f + 2.2f - t * 0.01f, s + 5);
                const float n = fbm (u * 2.0f + 3.0f * qx, v * 1.4f + 3.0f * qy, s + 9);
                col = cyclic ({ 0xff1a0c7a, 0xff3a1fd6, 0xff7a2cf0, 0xffb04cff, 0xff5a24e0, 0xff2a12a8 }, n * 1.1f + qx * 0.4f + t * 0.004f);
                col = col.interpolatedWith (Colour (0xff0a0430), smooth (0.35f, 0.75f, std::hypot (u - 0.5f, v - 0.5f)) * 0.7f);
            }
            else if (state == (int) State::SpedUp)
            {
                const float warp = fbm (u * 1.3f - t * 0.12f, v * 5.0f, s) * 0.22f + fbm (u * 0.6f - t * 0.05f, v * 2.0f, s + 3) * 0.12f;
                col = cyclic ({ 0xff07080b, 0xff6a0d26, 0xffd0143f, 0xffff5a7a, 0xffe8dcff, 0xffff5a7a, 0xff8a0f2e, 0xff07080b, 0xff14262c,
                                0xff2a4a50, 0xff07080b, 0xffb0123f, 0xffff9a3c, 0xff07080b },
                              (v + warp) * 1.15f);
                col = col.withMultipliedBrightness (0.7f + 0.55f * fbm (u * 3.0f - t * 0.4f, v * 14.0f, s + 7));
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
    titleTex = state == (int) State::Trip ? render (state, 240, 90, time * 0.5f, 1) : juce::Image();
    forState = state;
    lastTime = time;
}

// ---------- knobs ----------
void LookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float start, float end, juce::Slider&)
{
    const auto& th = theme != nullptr ? *theme : themeFor (state);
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
                {
                    const auto sh = body.translated (0.0f, big ? 8.0f : 3.0f).expanded (big ? 22.0f : 8.0f);
                    g.setGradientFill (juce::ColourGradient (Colour (0x55000000), sh.getCentreX(), sh.getCentreY(), Colour (0x00000000),
                                                             sh.getRight(), sh.getCentreY(), true));
                    g.fillEllipse (sh);
                }
                g.setGradientFill (juce::ColourGradient (Colour (0xffffffff), c.x, body.getY(), Colour (0xffe9e6e4), c.x, body.getBottom(), false));
                g.fillEllipse (body);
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

void LookAndFeel::drawLinearSlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float minPos, float maxPos,
                                    juce::Slider::SliderStyle style, juce::Slider& s)
{
    if (! s.getProperties().contains ("fader"))
    {
        LookAndFeel_V4::drawLinearSlider (g, x, y, w, h, pos, minPos, maxPos, style, s);
        return;
    }
    const auto& sf = (theme != nullptr ? *theme : themeFor (state)).side;
    const bool active = s.isMouseOverOrDragging();
    const float cy = (float) y + (float) h * 0.5f, th = active ? 8.0f : 6.0f;
    const Rectangle<float> track ((float) x, cy - th * 0.5f, (float) w, th);
    g.setColour (sf.text.withAlpha (active ? 0.2f : 0.12f));
    g.fillRoundedRectangle (track, th * 0.5f);
    g.setColour (sf.accent);
    g.fillRoundedRectangle (track.withRight (juce::jmax (track.getX() + th, pos)), th * 0.5f);
    const float r = active ? 8.0f : 7.0f;
    const auto thumb = Rectangle<float> (r * 2.0f, r * 2.0f).withCentre ({ pos, cy });
    g.setColour (Colour (0x55000000));
    g.fillEllipse (thumb.translated (0.0f, 1.5f));
    g.setColour (sf.text);
    g.fillEllipse (thumb);
    g.setColour (sf.accent);
    g.fillEllipse (thumb.reduced (r * 0.55f));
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
    // SLOW uses horizontal faders: the value sits under the mouse, Shift drags finely
    for (auto* s : { &slowSpeed, &slowWarp })
    {
        s->setSliderStyle (juce::Slider::LinearHorizontal);
        s->getProperties().set ("fader", true);
        s->setVelocityModeParameters (1.0, 1, 0.0, true, juce::ModifierKeys::shiftModifier);
        s->onValueChange = [this] { repaint (slowCard().toNearestInt()); };
    }
    for (auto* s : { &mix, &output })
        s->onValueChange = [this] { repaint (790, 160, 220, 146); };
    for (auto* s : { &chopAmount, &chopRepeat, &chopReverse })
        s->onValueChange = [this] { repaint (530, 625, 230, 110); };
    dose.setMouseDragSensitivity (400);
    doseAtt = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, "dose", dose);
    mixAtt = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, "mix", mix);
    outAtt = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, "output", output);
    chopAtt = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, "chop", chopAmount);
    chopRepeatAtt = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, "chopRepeat", chopRepeat);
    chopReverseAtt = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, "chopReverse", chopReverse);
    slowAtt = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, "slow", slowSpeed);
    warpAtt = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, "warp", slowWarp);
    const std::pair<juce::Slider*, const char*> resets[] = { { &dose, "dose" }, { &mix, "mix" }, { &output, "output" }, { &chopAmount, "chop" },
                                                             { &chopRepeat, "chopRepeat" }, { &chopReverse, "chopReverse" },
                                                             { &slowSpeed, "slow" }, { &slowWarp, "warp" } };
    for (auto [s, id] : resets) // double-click returns a control to its default
        s->setDoubleClickReturnValue (true, proc.apvts.getParameterRange (id).convertFrom0to1 (proc.apvts.getParameter (id)->getDefaultValue()));

    stateAtt = std::make_unique<juce::ParameterAttachment> (*proc.apvts.getParameter ("state"), [this] (float v) { stateIndex = (int) v - 1; repaint(); });
    tuningAtt = std::make_unique<juce::ParameterAttachment> (*proc.apvts.getParameter ("tuning"), [this] (float v) { tuningIndex = (int) v; repaint(); });
    stateAtt->sendInitialUpdate();
    chopRateAtt = std::make_unique<juce::ParameterAttachment> (*proc.apvts.getParameter ("chopRate"), [this] (float v) { chopRateIndex = (int) v; repaint(); });
    tuningAtt->sendInitialUpdate();
    chopRateAtt->sendInitialUpdate();
    chopOnAtt = std::make_unique<juce::ParameterAttachment> (*proc.apvts.getParameter ("chopOn"), [this] (float v) { chopEnabled = v >= 0.5f; repaint(); });
    chopOnAtt->sendInitialUpdate();
    if (auto settings = std::make_unique<juce::PropertiesFile> (settingsOptions()))
        fxMode = juce::jlimit (0, 2, settings->getIntValue ("fx", 1));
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
            case (int) State::Origin:
            {
                g.setGradientFill (juce::ColourGradient (Colour (0xffded8cf), 0, 0, Colour (0xffaaa298), 112, 112, false));
                g.fillAll();
                for (auto [x0, col] : { std::pair { 20.0f, 0xffe86a6au }, { 34.0f, 0xff6ab0e8u }, { 48.0f, 0xff8fd06au }, { 62.0f, 0xffe8c46au } })
                {
                    g.setColour (Colour (col));
                    g.drawLine (x0 + 40.0f, 112.0f, x0 + 58.0f, 40.0f, 4.0f);
                }
                const juce::uint32 buns[] = { 0xfff3b58f, 0xffb59be8, 0xff8fb8f0 };
                for (int k = 0; k < 3; ++k)
                {
                    const Rectangle<float> bun (16.0f + (float) k * 2.0f, 74.0f - (float) k * 20.0f, 58.0f - (float) k * 4.0f, 28.0f);
                    g.setColour (Colour (buns[k]));
                    g.fillRoundedRectangle (bun, 14.0f);
                    g.setColour (Colour (buns[k]).darker (0.5f));
                    g.drawRoundedRectangle (bun, 14.0f, 1.5f);
                }
                g.setColour (Colour (0xff2a2a40));
                g.fillEllipse (34.0f, 43.0f, 4.0f, 4.0f);
                g.fillEllipse (50.0f, 43.0f, 4.0f, 4.0f);
                break;
            }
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

MainView::~MainView()
{
    if (lookEditor != nullptr)
    {
        proc.look = lookBeforeEdit;
        proc.userPresetName = nameBeforeEdit;
    }
    setLookAndFeel (nullptr);
}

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
    // full repaints only when something changed or the animation is due; the meter alone repaints every tick
    const auto key = uiKey();
    const bool animDue = isAnimated() && time - lastFullTime >= fxInterval() - 0.001f;
    const bool tintDue = (vis == noState || vis == customVis) && paramKey (proc) != bgKey && time - bgTime >= fxInterval() - 0.001f;
    if (key != lastKey || animDue || tintDue)
    {
        bgStale = bgStale || animDue;
        lastKey = key;
        lastFullTime = time;
        repaint();
    }
    else if (std::abs (level - lastLevel) > 0.0005f)
        repaint (850, 30, 132, 18);
    lastLevel = level;
}

juce::uint64 MainView::uiKey() const
{
    juce::uint64 h = paramKey (proc);
    for (int v : { vis, stateIndex, hoverRow, hoverStage, hoverTuning, hoverChop, hoverPreset, hoverBar, dragBar, fxMode,
                   proc.getCurrentProgram(), proc.userPresetName.hashCode(), (int) proc.look.active, (int) (lookEditor != nullptr) })
        h = hashMix (h, (juce::uint64) (juce::uint32) v);
    return h;
}

bool MainView::isAnimated() const
{
    const int v = proc.look.active ? customVis : stateIndex;
    return fxMode != 2 && v != (int) State::Alco && v != (int) State::Molly;
}

float MainView::fxInterval() const { return fxMode == 0 ? 1.0f / 30.0f : 1.0f / 12.0f; }

void MainView::setFxMode (int m)
{
    fxMode = juce::jlimit (0, 2, m);
    if (auto settings = std::make_unique<juce::PropertiesFile> (settingsOptions()))
        settings->setValue ("fx", fxMode);
    bgStale = true;
    repaint();
}

Rectangle<float> MainView::stateRow (int i) const { return { 30.0f, 86.0f + (float) i * 65.0f, 228.0f, 58.0f }; }

Rectangle<float> MainView::barArea (int i) const { return { 782.0f, 350.0f + (float) i * 30.0f, 228.0f, 28.0f }; }

const Theme& MainView::theme()
{
    if (! proc.look.active)
        return themeFor (stateIndex);
    lookTheme = makeLookTheme (proc.look);
    return lookTheme;
}

void MainView::paintLookBackground (juce::Graphics& g)
{
    const auto& l = proc.look;
    const auto bounds = getLocalBounds().toFloat();
    const float lt = time * (0.25f + 1.75f * l.speed);
    if (lookImg.isNull() || std::abs (time - lookImgTime) > 0.066f)
    {
        lookImg = renderLook (l, 260, 190, lt);
        lookImgTime = time;
    }
    g.setImageResamplingQuality (juce::Graphics::highResamplingQuality);
    g.drawImage (lookImg, bounds);
    // glowing orbs, procedural
    const int count = juce::roundToInt (2.0f + 10.0f * l.orbs);
    for (int k = 0; k < count && l.orbs > 0.001f; ++k)
    {
        const float ph = hash (k, 0, 41) * 6.283f, sp = (0.04f + 0.3f * l.speed) * (0.6f + hash (k, 1, 41));
        const float x = 520.0f + 470.0f * std::sin (time * sp + ph), y = 380.0f + 340.0f * std::sin (time * sp * 0.73f + ph * 1.7f);
        const float r = (26.0f + 64.0f * hash (k, 2, 41)) * l.size;
        const auto col = k % 3 == 0 ? l.accent : (k % 3 == 1 ? l.b.brighter (0.5f) : l.a.brighter (0.9f));
        const float pulse = 0.75f + 0.25f * std::sin (time * 1.3f + ph);
        g.setGradientFill (juce::ColourGradient (col.withAlpha (0.75f * l.orbs * pulse), x, y, col.withAlpha (0.0f), x + r * 2.0f, y, true));
        g.fillEllipse (x - r * 2.0f, y - r * 2.0f, r * 4.0f, r * 4.0f);
        g.setGradientFill (juce::ColourGradient (juce::Colours::white.withAlpha (0.7f * l.orbs), x, y, col.withAlpha (0.0f), x + r * 0.45f, y, true));
        g.fillEllipse (x - r * 0.45f, y - r * 0.45f, r * 0.9f, r * 0.9f);
    }
    g.setGradientFill (juce::ColourGradient (Colour (0x00000000), 520, 380, Colour (0x88000000), 1040, (float) baseHeight, true));
    g.fillAll();
}

void MainView::openLookEditor()
{
    if (lookEditor != nullptr)
        return;
    lookBeforeEdit = proc.look;
    nameBeforeEdit = proc.userPresetName;
    if (! proc.look.active)
    {
        auto l = Look {};
        l.name = proc.getPresetLabel().trimCharactersAtEnd (" *");
        if (l.name.isEmpty() || l.name == "Clean")
            l.name = "My Preset";
        if (stateIndex >= 0)
            l.b = Colour (stateInfo (stateIndex).colour);
        proc.look = l;
    }
    proc.look.active = true;
    lookEditor = std::make_unique<LookEditor> (proc.look, lookTheme);
    lookEditor->onChange = [this] { lookImg = {}; bgStale = true; repaint(); };
    lookEditor->onCancel = [this] { closeLookEditor (false); };
    lookEditor->onSave = [this] (const juce::String& name)
    {
        const auto file = LindonatorProcessor::userPresetDir().getChildFile (juce::File::createLegalFileName (name.isEmpty() ? "My Preset" : name) + ".lindonator");
        if (proc.saveUserPreset (file))
            closeLookEditor (true);
    };
    addAndMakeVisible (*lookEditor);
    lookEditor->setBounds (770, 76, 252, 666);
    repaint();
}

void MainView::closeLookEditor (bool keep)
{
    if (! keep)
    {
        proc.look = lookBeforeEdit;
        proc.userPresetName = nameBeforeEdit;
    }
    juce::MessageManager::callAsync ([safe = juce::Component::SafePointer<MainView> (this)]
    {
        if (safe != nullptr)
        {
            safe->lookEditor.reset();
            safe->lookImg = {};
            safe->repaint();
        }
    });
}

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
    slowSpeed.setBounds (788, 672, 216, 20);
    slowWarp.setBounds (788, 706, 216, 20);
}

void MainView::paintBackground (juce::Graphics& g)
{
    const auto bounds = getLocalBounds().toFloat();
    backdrop.update (vis, time);
    switch (vis)
    {
        case customVis:
            paintLookBackground (g);
            break;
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
            const auto levels = moduleLevels (proc.makeTarget());
            for (int m = 0; m < numModules; ++m)
            {
                const float a = levels[(size_t) m];
                if (a <= 0.001f)
                    continue;
                for (int k = 0; k < 3; ++k)
                {
                    const float ph = (float) m * 2.1f + (float) k * 3.7f, sp = (0.1f + 0.25f * a) * (1.0f + 0.3f * (float) k);
                    const float x = 520.0f + 400.0f * std::sin (time * sp + ph), y = 380.0f + 280.0f * std::cos (time * sp * 0.8f + ph * 1.3f);
                    const float rr = 180.0f + 170.0f * a + 50.0f * std::sin (time * 0.5f + ph);
                    g.setGradientFill (juce::ColourGradient (Colour (moduleColours[m]).withAlpha (0.16f + 0.4f * a), x, y,
                                                             Colour (moduleColours[m]).withAlpha (0.0f), x + rr, y, true));
                    g.fillEllipse (x - rr, y - rr * 0.8f, rr * 2.0f, rr * 1.6f);
                }
            }
            break;
        }
        default:
            g.setImageResamplingQuality (juce::Graphics::highResamplingQuality);
            g.drawImage (backdrop.image(), bounds);
            if (vis == (int) State::Green)
            {
                g.setGradientFill (juce::ColourGradient (Colour (0x00000000), 560, 300, Colour (0xcc000000), 1040, (float) baseHeight, true));
                g.fillAll();
            }
            if (vis == (int) State::SpedUp)
            {
                g.setGradientFill (juce::ColourGradient (Colour (0xb0000000), 0, 0, Colour (0x00000000), 0, 120, false));
                g.fillRect (bounds.withHeight (120.0f));
            }
            if (vis == (int) State::Origin)
            {
                // drifting pastel glows: blue, violet, peach
                const juce::uint32 glows[] = { 0x338fb8f0, 0x33b59be8, 0x33f3b58f };
                for (int k = 0; k < 3; ++k)
                {
                    const float ph = (float) k * 2.1f;
                    const float x = 520.0f + 330.0f * std::sin (time * 0.07f + ph), y = 400.0f + 220.0f * std::cos (time * 0.05f + ph * 1.3f), rr = 300.0f;
                    g.setGradientFill (juce::ColourGradient (Colour (glows[k]), x, y, Colour (glows[k]).withAlpha (0.0f), x + rr, y, true));
                    g.fillEllipse (x - rr, y - rr, rr * 2.0f, rr * 2.0f);
                }
            }
            break;
    }
    if (vis == (int) State::Trip || vis == (int) State::Green || vis == (int) State::SpedUp || vis == (int) State::Slowed)
    {
        g.setOpacity (vis == (int) State::Trip || vis == (int) State::SpedUp ? 0.6f : (vis == (int) State::Slowed ? 0.2f : 0.4f));
        g.drawImage (grain, bounds);
        g.setOpacity (1.0f);
    }
}

void MainView::paintPanels (juce::Graphics& g)
{
    const auto& th = theme();
    const Rectangle<float> left (18, 76, 252, 666), centre (286, 76, 468, 666), right (770, 76, 252, 666);
    for (auto [r, sf] : { std::pair { left, &th.side }, { centre, &th.centre }, { right, &th.side } })
    {
        if (! sf->visible)
            continue;
        if (vis == (int) State::Molly)
            juce::DropShadow (Colour (0x30304a66), 18, { 0, 6 }).drawForRectangle (g, r.toNearestInt());
        juce::Path shape;
        shape.addRoundedRectangle (r, th.radius);
        g.setColour (sf->fill);
        g.fillPath (shape);
        if (vis == noState)
        {
            g.setGradientFill (juce::ColourGradient (Colour (0x1cffffff), 0, r.getY(), Colour (0x00ffffff), 0, r.getY() + 140.0f, false));
            g.fillPath (shape);
        }
        if (vis == (int) State::Pills)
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
            if (vis == (int) State::Alco && r == centre)
                g.drawRoundedRectangle (r.reduced (9.0f), th.radius, 1.0f);
        }
    }

    if (vis == (int) State::Lean)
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

    if (vis == (int) State::Molly)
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
    const auto& th = theme();
    const auto& f = Fonts::get();
    drawText (g, "LINDONATOR", { 28, 22, 300, 36 }, f.manropeBold, 20.0f, th.ink, juce::Justification::centredLeft, 0.22f);
    drawText (g, "v0.4 trial", { 230, 22, 120, 36 }, f.manrope, 12.0f, th.ink.withAlpha (0.6f));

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
    const auto sv = saveButton();
    g.setColour (lookEditor != nullptr ? sf.accent : (sf.fill.isTransparent() ? juce::Colours::black.withAlpha (0.3f) : sf.fill));
    g.fillRoundedRectangle (sv, juce::jmin (th.radius, 16.0f));
    g.setColour (sf.lineWidth > 0.0f ? sf.line : sf.text.withAlpha (0.15f));
    g.drawRoundedRectangle (sv.reduced (0.5f), juce::jmin (th.radius, 16.0f), 1.0f);
    drawText (g, "SAVE", sv, f.manropeBold, 12.0f, lookEditor != nullptr ? sf.onAccent : sf.text, juce::Justification::centred, 0.15f);
    const auto fx = fxButton();
    g.setColour (sf.fill.isTransparent() ? juce::Colours::black.withAlpha (hoverPreset == 4 ? 0.4f : 0.3f) : sf.fill);
    g.fillRoundedRectangle (fx, juce::jmin (th.radius, 16.0f));
    g.setColour (sf.lineWidth > 0.0f ? sf.line : sf.text.withAlpha (hoverPreset == 4 ? 0.35f : 0.15f));
    g.drawRoundedRectangle (fx.reduced (0.5f), juce::jmin (th.radius, 16.0f), 1.0f);
    static const char* const fxNames[] = { "FX SMOOTH", "FX ECO", "FX STILL" };
    drawText (g, fxNames[fxMode], fx, f.manropeBold, 11.0f, sf.text, juce::Justification::centred, 0.1f);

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
    const auto& th = theme();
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
        const auto thumb = Rectangle<float> (r.getX() + 7.0f, r.getY() + 7.0f, 44.0f, 44.0f);
        g.drawImage (thumbs[(size_t) i], thumb);
        if (sel && vis == (int) State::Trip)
        {
            g.setColour (juce::Colours::white);
            g.drawRoundedRectangle (thumb, 9.0f, 2.0f);
        }

        drawText (g, s < 0 ? juce::String ("no preset") : juce::String (stateInfo (s).subtitle),
                  { r.getX() + 62.0f, r.getY() + 7.0f, 160.0f, 14.0f }, f.manropeBold, 10.5f, sel ? ink.withAlpha (0.75f) : sf.dim);
        Word w;
        w.face = f.manropeBold;
        w.height = 20.0f;
        w.fill = ink;
        w.just = juce::Justification::centredLeft;
        drawWord (g, s < 0 ? juce::String ("CLEAN") : juce::String (stateInfo (s).name), { r.getX() + 62.0f, r.getY() + 22.0f, 158.0f, 30.0f }, w);
    }
}

void MainView::paintCentre (juce::Graphics& g)
{
    const auto& th = theme();
    const auto& sf = th.centre;
    const auto& f = Fonts::get();
    const float d = proc.getDose01();
    const int stage = stageForDose (d);
    const Rectangle<float> titleArea (300, 104, 440, 108);
    const juce::String name = vis == customVis ? proc.look.name
                              : stateIndex < 0 ? juce::String ("LINDONATOR")
                                               : juce::String (stateInfo (stateIndex).name);
    Word w;
    w.face = th.title;
    w.height = th.titleHeight;
    w.scaleX = th.titleScaleX;
    w.skew = th.titleSkew;
    w.fill = th.titleFill;
    w.stroke = th.titleStroke;
    w.strokeW = th.titleStroke_;
    w.shadow = th.titleShadow;
    w.texture = vis == (int) State::Trip ? &backdrop.titleTexture() : nullptr;
    w.kerning = vis == noState ? 0.08f : 0.0f;
    drawWord (g, name, titleArea, w);

    const auto labelCol = vis == (int) State::Molly ? Colour (0xffc6a43f) : (vis == (int) State::Green ? th.titleFill : sf.dim);
    const Rectangle<float> above (300, 84, 440, 22), below (300, 212, 440, 30);
    if (vis == (int) State::Alco)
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
    else if (vis == noState)
        drawText (g, juce::String ("NO PRESET"), above, f.manropeBold, 11.0f, sf.dim, juce::Justification::centred, 0.3f);
    else
    {
        const float h = vis == (int) State::Molly ? 20.0f : (vis == (int) State::Green ? 22.0f : 12.0f);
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
        if (vis == (int) State::Trip)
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
    bool modulesOn = false;
    for (float v : moduleLevels (proc.makeTarget()))
        modulesOn = modulesOn || v > 0.001f;
    const auto text = stateIndex == noState && modulesOn ? juce::String ("Clean sound + modules. Every module pours its own colour into the glass.")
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
    const bool slicing = chopEnabled && chopAmount.getValue() > 0.0;
    drawText (g, "CHOP", { 316, 622, 80, 16 }, f.manropeBold, 11.0f, cs.text, juce::Justification::centredLeft, 0.2f);
    {
        const auto t = chopToggle();
        g.setColour (chopEnabled ? cs.accent : cs.text.withAlpha (hoverChop == 4 ? 0.2f : 0.1f));
        g.fillRoundedRectangle (t, t.getHeight() * 0.5f);
        drawText (g, chopEnabled ? "ON" : "OFF", t, f.manropeBold, 11.0f, chopEnabled ? cs.onAccent : cs.text, juce::Justification::centred, 0.1f);
    }
    drawText (g, ! chopEnabled ? juce::String ("bypassed - no slicing") : slicing ? juce::String ("slicing on") : juce::String ("turn AMOUNT"),
              { 422, 622, 120, 16 }, f.manrope, 10.5f, slicing ? cs.accent.withAlpha (0.95f) : cs.dim, juce::Justification::centredLeft);
    const float rad = juce::jmin (th.radius, 9.0f);
    for (int i = 0; i < 4; ++i)
    {
        const auto r = chopSegment (i);
        const bool on = i == chopRateIndex;
        g.setColour (on ? cs.accent : cs.text.withAlpha (i == hoverChop ? 0.14f : 0.07f));
        g.fillRoundedRectangle (r, rad);
        drawText (g, chopRateChoices()[i], r, f.manropeBold, 12.0f, on ? cs.onAccent : cs.text, juce::Justification::centred);
    }
    drawText (g, juce::String ("grid follows project tempo"), { 316, 690, 220, 16 }, f.manrope, 10.5f, cs.dim, juce::Justification::centredLeft);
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
    const auto& th = theme();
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

    const auto levels = moduleLevels (e);
    drawText (g, "LINDONED ENGINE", { 786, 326, 160, 16 }, f.manropeBold, 10.5f, sf.dim, juce::Justification::centredLeft, 0.1f);
    const float cents = e[Pitch] * 100.0f;
    drawText (g, (cents >= 0 ? "+" : "") + juce::String (juce::roundToInt (cents)) + " ct", { 900, 326, 106, 16 }, f.manropeBold, 10.5f, sf.dim,
              juce::Justification::centredRight);
    for (int i = 0; i < numModules; ++i)
    {
        const float y = 354.0f + (float) i * 30.0f;
        const float trim = proc.apvts.getRawParameterValue (moduleParamIds[i])->load();
        const bool active = i == dragBar || i == hoverBar;
        drawText (g, moduleNames[i], { 786, y, 70, 14 }, f.manropeBold, 10.5f, sf.text);
        if (std::abs (trim) >= 0.5f || active)
            drawText (g, (trim > 0.0f ? "+" : "") + juce::String (juce::roundToInt (trim)) + "%", { 900, y, 106, 14 }, f.manropeBold, 10.5f,
                      std::abs (trim) >= 0.5f ? sf.accent : sf.dim, juce::Justification::centredRight);
        const Rectangle<float> track (786.0f, y + 18.0f, 220.0f, active ? 8.0f : 6.0f);
        g.setColour (sf.text.withAlpha (active ? 0.2f : 0.12f));
        g.fillRoundedRectangle (track, 3.0f);
        if (levels[(size_t) i] > 0.001f)
        {
            g.setColour (sf.accent);
            g.fillRoundedRectangle (track.withWidth (juce::jmax (6.0f, track.getWidth() * levels[(size_t) i])), 3.0f);
        }
    }

    // SLOW card
    const auto card = slowCard();
    g.setColour (sf.text.withAlpha (0.06f));
    g.fillRoundedRectangle (card, juce::jmin (th.radius, 12.0f));
    drawText (g, "SLOW", { 796, 638, 60, 16 }, f.manropeBold, 11.0f, sf.text, juce::Justification::centredLeft, 0.2f);
    drawText (g, "tape slowdown", { 850, 638, 150, 16 }, f.manrope, 10.0f, sf.dim, juce::Justification::centredRight);
    const float slow = (float) slowSpeed.getValue(), warp = (float) slowWarp.getValue();
    const juce::String speedText = slow < 0.05f ? juce::String ("off")
                                                : "-" + juce::String (slow, 1) + "%   " + juce::String (12.0f * std::log2 (1.0f - slow * 0.01f), 1) + " st";
    const juce::String warpText = warp < 0.05f ? juce::String ("off") : juce::String (juce::roundToInt (warp)) + "%";
    const std::tuple<const char*, juce::String, float> rows[] = { { "SPEED", speedText, 658.0f }, { "WARP", warpText, 692.0f } };
    for (auto& [label, value, y] : rows)
    {
        drawText (g, label, { 796, y, 60, 14 }, f.manropeBold, 9.5f, sf.dim, juce::Justification::centredLeft, 0.1f);
        drawText (g, value, { 856, y, 144, 14 }, f.manropeBold, 10.5f, value == "off" ? sf.dim : sf.text, juce::Justification::centredRight);
    }
}

void MainView::paint (juce::Graphics& g)
{
    vis = proc.look.active ? customVis : stateIndex;
    lnf.theme = proc.look.active ? &theme() : nullptr;
    lnf.state = vis;
    lnf.stage = stageForDose (proc.getDose01());
    lnf.time = time;
    const float scale = juce::jmax (1.0f, g.getInternalContext().getPhysicalPixelScaleFactor());
    const auto pk = (vis == noState || vis == customVis) ? paramKey (proc) : 0;
    const bool tintDue = pk != bgKey && time - bgTime >= fxInterval() - 0.001f; // knob-driven tint follows at the FX rate, not per mouse move
    if (bgCache.isNull() || bgStale || bgVis != vis || std::abs (bgScale - scale) > 0.01f || tintDue)
    {
        // the background is soft (gradients, blurred noise): compose it at half resolution, upscale once into the cache
        const int w = juce::roundToInt ((float) getWidth() * scale), h = juce::roundToInt ((float) getHeight() * scale);
        const float lowScale = juce::jmax (0.6f, 0.5f * scale);
        const int lw = juce::roundToInt ((float) getWidth() * lowScale), lh = juce::roundToInt ((float) getHeight() * lowScale);
        if (bgCache.getWidth() != w || bgCache.getHeight() != h)
            bgCache = juce::Image (juce::Image::RGB, w, h, false, juce::SoftwareImageType());
        if (bgLow.getWidth() != lw || bgLow.getHeight() != lh)
            bgLow = juce::Image (juce::Image::RGB, lw, lh, false, juce::SoftwareImageType());
        {
            juce::Graphics low (bgLow);
            low.addTransform (juce::AffineTransform::scale (lowScale));
            paintBackground (low);
        }
        juce::Graphics bg (bgCache);
        bg.setImageResamplingQuality (juce::Graphics::mediumResamplingQuality);
        bg.drawImage (bgLow, juce::Rectangle<float> (0.0f, 0.0f, (float) w, (float) h));
        bgVis = vis;
        bgScale = scale;
        bgKey = pk;
        bgTime = time;
        bgStale = false;
    }
    g.setImageResamplingQuality (juce::Graphics::lowResamplingQuality);
    g.drawImage (bgCache, getLocalBounds().toFloat());
    paintPanels (g);
    paintHeader (g);
    paintStates (g);
    paintCentre (g);
    if (lookEditor == nullptr)
        paintControls (g);
}

void MainView::paintOverChildren (juce::Graphics& g)
{
    const auto& th = theme();
    const auto& f = Fonts::get();
    const float d = proc.getDose01();
    const int stage = stageForDose (d);
    const auto c = dose.getBounds().toFloat().getCentre();
    const juce::String value = vis == (int) State::Pills ? juce::String (d * 2.0f, 2).replaceCharacter ('.', ',') + " mg"
                                                                 : juce::String (juce::roundToInt (d * 100.0f));
    drawText (g, value, { c.x - 90.0f, c.y - 34.0f, 180.0f, 50.0f }, vis == (int) State::Pills ? f.archivo : f.manropeBold,
              vis == (int) State::Pills ? 26.0f : 42.0f, th.knobInk, juce::Justification::centred);
    drawText (g, stage == 0 ? juce::String ("SOBER") : "STAGE " + juce::String (stage) + " / 5", { c.x - 90.0f, c.y + 16.0f, 180.0f, 16.0f },
              f.manropeBold, 10.5f, th.knobInk.withAlpha (0.7f), juce::Justification::centred, 0.15f);
}

void MainView::mouseDown (const juce::MouseEvent& ev)
{
    for (int i = 0; i < numModules; ++i)
        if (barArea (i).contains (ev.position) && lookEditor == nullptr)
        {
            auto* prm = proc.apvts.getParameter (moduleParamIds[i]);
            dragBar = i;
            dragValue = prm->convertFrom0to1 (prm->getValue());
            dragLastX = ev.position.x;
            prm->beginChangeGesture();
        }
}

void MainView::mouseDrag (const juce::MouseEvent& ev)
{
    if (dragBar < 0)
        return;
    auto* prm = proc.apvts.getParameter (moduleParamIds[dragBar]);
    const float sens = ev.mods.isShiftDown() ? 0.15f : 0.9f;
    dragValue = juce::jlimit (-100.0f, 100.0f, dragValue + (ev.position.x - dragLastX) * sens);
    dragLastX = ev.position.x;
    prm->setValueNotifyingHost (prm->convertTo0to1 (dragValue));
    repaint();
}

void MainView::mouseDoubleClick (const juce::MouseEvent& ev)
{
    for (int i = 0; i < numModules; ++i)
        if (barArea (i).contains (ev.position))
        {
            auto* prm = proc.apvts.getParameter (moduleParamIds[i]);
            prm->beginChangeGesture();
            prm->setValueNotifyingHost (prm->convertTo0to1 (0.0f));
            prm->endChangeGesture();
            repaint();
        }
}

void MainView::mouseUp (const juce::MouseEvent& ev)
{
    if (dragBar >= 0)
    {
        proc.apvts.getParameter (moduleParamIds[dragBar])->endChangeGesture();
        dragBar = -1;
        return;
    }
    const auto p = ev.position;
    if (saveButton().contains (p))
    {
        if (lookEditor == nullptr)
            openLookEditor();
        else
            closeLookEditor (false);
        return;
    }
    for (int i = 0; i <= numStates; ++i)
        if (stateRow (i).contains (p))
        {
            if (lookEditor == nullptr)
            {
                proc.look.active = false;
                proc.userPresetName = {};
            }
            stateAtt->setValueAsCompleteGesture ((float) i);
            repaint();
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
    if (chopToggle().contains (p))
    {
        chopOnAtt->setValueAsCompleteGesture (chopEnabled ? 0.0f : 1.0f);
        return;
    }
    if (fxButton().contains (p))
    {
        setFxMode ((fxMode + 1) % 3);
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
        static constexpr int userBase = 100000, saveId = 200000;
        const auto files = LindonatorProcessor::userPresetFiles();
        menu.addSeparator();
        menu.addSectionHeader ("MY PRESETS");
        for (int i = 0; i < files.size(); ++i)
            menu.addItem (userBase + i, files[i].getFileNameWithoutExtension(), true, proc.userPresetName == files[i].getFileNameWithoutExtension());
        menu.addItem (saveId, juce::String ("Save as my preset..."));
        juce::Component::SafePointer<MainView> safe (this);
        menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this).withTargetScreenArea (localAreaToGlobal (presetButton (1).toNearestInt())),
                            [safe, files] (int result)
                            {
                                if (safe == nullptr || result <= 0)
                                    return;
                                if (result == saveId)
                                    safe->openLookEditor();
                                else if (result >= userBase)
                                {
                                    if (safe->lookEditor != nullptr)
                                        safe->closeLookEditor (true);
                                    safe->proc.loadUserPreset (files[result - userBase]);
                                    safe->proc.updateHostDisplay();
                                    safe->lookImg = {};
                                    safe->repaint();
                                }
                                else
                                    safe->loadProgram (result - 1);
                            });
    }
}

void MainView::loadProgram (int program)
{
    if (lookEditor != nullptr)
        closeLookEditor (true);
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
    if (saveButton().contains (p))
        hoverPreset = 3;
    if (fxButton().contains (p))
        hoverPreset = 4;
    if (chopToggle().contains (p))
        hoverChop = 4;
    const int prevBar = hoverBar;
    hoverBar = -1;
    for (int i = 0; i < numModules; ++i)
        if (barArea (i).contains (p) && lookEditor == nullptr)
            hoverBar = i;
    if (prevBar != hoverBar)
        repaint();
    setMouseCursor (hoverBar >= 0 ? juce::MouseCursor::LeftRightResizeCursor
                    : hoverRow + hoverStage + hoverTuning + hoverChop + hoverPreset > -5 ? juce::MouseCursor::PointingHandCursor
                                                                                         : juce::MouseCursor::NormalCursor);
}

void MainView::mouseExit (const juce::MouseEvent&) { hoverRow = hoverStage = hoverTuning = hoverChop = hoverPreset = hoverBar = -1; }

namespace
{
constexpr juce::uint32 swatches[LookEditor::numSwatches] = { 0xff07080b, 0xff1b2a6b, 0xff2f6fae, 0xff6fb8ff, 0xff3cffd8, 0xff2fb36b, 0xffc8ff3c, 0xffffe21f, 0xffff9a3c, 0xffff5a3c,
                                                             0xffd0143f, 0xffff5ccf, 0xffb04cff, 0xff7a2cff, 0xff3a1fd6, 0xff4a2b1c, 0xffa3abb0, 0xffdfe3e6, 0xfff4f4f6, 0xff55585e };
const char* const slotNames[] = { "COLOUR A", "COLOUR B", "GLOW" };
} // namespace

LookEditor::LookEditor (Look& l, const Theme& t) : look (l), theme (t)
{
    name.setText (look.name, false);
    name.setFont (Fonts::make (Fonts::get().manropeBold, 15.0f));
    name.setColour (juce::TextEditor::backgroundColourId, Colour (0xff1f2026));
    name.setColour (juce::TextEditor::outlineColourId, Colour (0x33ffffff));
    name.setColour (juce::TextEditor::focusedOutlineColourId, look.accent);
    name.setColour (juce::TextEditor::textColourId, juce::Colours::white);
    name.setIndents (8, 5);
    name.onTextChange = [this] { look.name = name.getText(); changed(); };
    addAndMakeVisible (name);
    const std::pair<juce::Slider*, float*> sliders[] = { { &liquid, &look.liquid }, { &orbs, &look.orbs }, { &shimmer, &look.shimmer }, { &size, &look.size }, { &speed, &look.speed } };
    for (auto [sl, v] : sliders)
    {
        sl->setSliderStyle (juce::Slider::LinearHorizontal);
        sl->setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
        sl->setRange (sl == &size ? 0.3 : 0.0, sl == &size ? 2.0 : 1.0);
        sl->setValue (*v, juce::dontSendNotification);
        sl->setColour (juce::Slider::trackColourId, Colour (0xccffffff));
        sl->setColour (juce::Slider::backgroundColourId, Colour (0x26ffffff));
        sl->setColour (juce::Slider::thumbColourId, juce::Colours::white);
        sl->onValueChange = [this, sl = sl, v = v] { *v = (float) sl->getValue(); changed(); };
        addAndMakeVisible (*sl);
    }
    for (auto* b : { &save, &cancel })
    {
        b->setColour (juce::TextButton::buttonColourId, b == &save ? juce::Colours::white : Colour (0x22ffffff));
        b->setColour (juce::TextButton::textColourOffId, b == &save ? juce::Colours::black : juce::Colours::white);
        addAndMakeVisible (*b);
    }
    save.onClick = [this] { if (onSave) onSave (name.getText().trim()); };
    cancel.onClick = [this] { if (onCancel) onCancel(); };
}

Rectangle<float> LookEditor::swatch (int slot, int i) const
{
    return { 16.0f + (float) (i % 10) * 22.0f, 90.0f + (float) slot * 56.0f + (float) (i / 10) * 21.0f, 19.0f, 18.0f };
}

Rectangle<float> LookEditor::fontButton (int i) const { return { 16.0f + (float) (i % 2) * 112.0f, 404.0f + (float) (i / 2) * 34.0f, 106.0f, 30.0f }; }

void LookEditor::resized()
{
    name.setBounds (16, 36, 220, 30);
    juce::Slider* sl[] = { &liquid, &orbs, &shimmer, &size, &speed };
    for (int i = 0; i < 5; ++i)
        sl[i]->setBounds (90, 254 + i * 26, 146, 20);
    save.setBounds (16, 606, 106, 36);
    cancel.setBounds (130, 606, 106, 36);
}

void LookEditor::paint (juce::Graphics& g)
{
    const auto& f = Fonts::get();
    const auto r = getLocalBounds().toFloat();
    g.setColour (Colour (0xff0d0e12));
    g.fillRoundedRectangle (r, 14.0f);
    g.setColour (Colour (0x33ffffff));
    g.drawRoundedRectangle (r.reduced (0.5f), 14.0f, 1.0f);
    const auto dim = Colour (0xa6ffffff);
    drawText (g, juce::String ("MY PRESET: SOUND + LOOK"), { 16, 12, 220, 16 }, f.manropeBold, 10.5f, juce::Colours::white, juce::Justification::centredLeft, 0.1f);
    const Colour cur[] = { look.a, look.b, look.accent };
    for (int slot = 0; slot < 3; ++slot)
    {
        drawText (g, slotNames[slot], { 16, 74.0f + (float) slot * 56.0f, 120, 14 }, f.manropeBold, 9.5f, dim, juce::Justification::centredLeft, 0.1f);
        for (int i = 0; i < numSwatches; ++i)
        {
            const auto sw = swatch (slot, i);
            g.setColour (Colour (swatches[i]));
            g.fillRoundedRectangle (sw, 4.0f);
            if (cur[slot].getARGB() == swatches[i])
            {
                g.setColour (juce::Colours::white);
                g.drawRoundedRectangle (sw.expanded (1.5f), 5.0f, 2.0f);
            }
        }
    }
    const char* names[] = { "LIQUID", "ORBS", "SHIMMER", "SIZE", "SPEED" };
    for (int i = 0; i < 5; ++i)
        drawText (g, names[i], { 16, 254.0f + (float) i * 26.0f, 72, 20 }, f.manropeBold, 9.5f, dim, juce::Justification::centredLeft, 0.1f);
    drawText (g, "FONT", { 16, 386, 120, 14 }, f.manropeBold, 9.5f, dim, juce::Justification::centredLeft, 0.1f);
    for (int i = 0; i < numLookFonts; ++i)
    {
        const auto b = fontButton (i);
        const bool on = i == look.font;
        g.setColour (on ? juce::Colours::white : Colour (0x1affffff));
        g.fillRoundedRectangle (b, 8.0f);
        drawText (g, Fonts::lookFontName (i), b.reduced (4.0f, 0.0f), Fonts::lookFont (i), 15.0f, on ? juce::Colours::black : juce::Colours::white,
                  juce::Justification::centred);
    }
    drawText (g, juce::String ("Rendered live in code. Saved to Documents/Lindonator/Presets"), { 16, 576, 220, 26 }, f.manrope, 9.0f, dim,
              juce::Justification::centredLeft);
}

void LookEditor::mouseUp (const juce::MouseEvent& ev)
{
    for (int slot = 0; slot < 3; ++slot)
        for (int i = 0; i < numSwatches; ++i)
            if (swatch (slot, i).expanded (1.0f).contains (ev.position))
            {
                (slot == 0 ? look.a : slot == 1 ? look.b : look.accent) = Colour (swatches[i]);
                changed();
                return;
            }
    for (int i = 0; i < numLookFonts; ++i)
        if (fontButton (i).contains (ev.position))
        {
            look.font = i;
            changed();
            return;
        }
}

void LookEditor::changed()
{
    repaint();
    if (onChange)
        onChange();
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
