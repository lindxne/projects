#include "WaveformView.h"
#include <algorithm>
#include <cmath>

namespace snapkey
{

WaveformView::WaveformView(const SnapkeyFonts& f) : fonts(f)
{
    setMouseCursor(juce::MouseCursor::IBeamCursor);
}

void WaveformView::setWaveformData(const juce::AudioBuffer<float>& buffer,
                                   double sr,
                                   int trim)
{
    sampleRate = sr > 0.0 ? sr : 44100.0;
    totalSamples = buffer.getNumSamples();
    trimSample = std::clamp(trim, 0, std::max(0, totalSamples - 1));
    hasFile = totalSamples > 0;

    if (hasFile)
    {
        zoomCaches[0] = buildPeaksForRange(buffer, getVisibleSampleCount(ZoomMode::First2Sec));
        zoomCaches[1] = buildPeaksForRange(buffer, getVisibleSampleCount(ZoomMode::First5Sec));
        zoomCaches[2] = buildPeaksForRange(buffer, getVisibleSampleCount(ZoomMode::FullTrack));
    }
    else
    {
        for (auto& c : zoomCaches)
        {
            c.minPeaks.clear();
            c.maxPeaks.clear();
        }
    }

    repaint();
}

void WaveformView::clearWaveform()
{
    totalSamples = 0;
    trimSample = 0;
    hasFile = false;
    for (auto& c : zoomCaches)
    {
        c.minPeaks.clear();
        c.maxPeaks.clear();
    }
    repaint();
}

void WaveformView::setTrimSample(int sample)
{
    trimSample = std::clamp(sample, 0, std::max(0, totalSamples - 1));
    repaint();
}

void WaveformView::setZoomMode(ZoomMode mode)
{
    if (zoomMode == mode)
        return;
    zoomMode = mode;
    repaint();
}

void WaveformView::setDragHover(bool hovering)
{
    if (dragHover != hovering)
    {
        dragHover = hovering;
        repaint();
    }
}

int WaveformView::getVisibleSampleCount(ZoomMode mode) const
{
    if (totalSamples <= 0)
        return 0;
    switch (mode)
    {
        case ZoomMode::First2Sec:
            return std::min(totalSamples, static_cast<int>(sampleRate * 2.0));
        case ZoomMode::First5Sec:
            return std::min(totalSamples, static_cast<int>(sampleRate * 5.0));
        case ZoomMode::FullTrack:
        default:
            return totalSamples;
    }
}

WaveformView::PeakCache WaveformView::buildPeaksForRange(const juce::AudioBuffer<float>& buffer,
                                                         int visible)
{
    PeakCache cache;
    if (visible <= 0 || buffer.getNumSamples() <= 0 || buffer.getNumChannels() <= 0)
        return cache;

    const int numBins = 480;
    cache.minPeaks.assign(static_cast<size_t>(numBins), 0.0f);
    cache.maxPeaks.assign(static_cast<size_t>(numBins), 0.0f);

    const int numCh = buffer.getNumChannels();
    const double samplesPerBin = static_cast<double>(visible) / static_cast<double>(numBins);

    for (int b = 0; b < numBins; ++b)
    {
        const int s0 = static_cast<int>(std::floor(b * samplesPerBin));
        const int s1 = std::min(visible, std::max(s0 + 1, static_cast<int>(std::floor((b + 1) * samplesPerBin))));

        float mn = 0.0f;
        float mx = 0.0f;
        const int step = std::max(1, (s1 - s0) / 64);

        for (int s = s0; s < s1; s += step)
        {
            float v = 0.0f;
            for (int ch = 0; ch < numCh; ++ch)
                v += buffer.getSample(ch, s);
            v /= static_cast<float>(numCh);
            mn = std::min(mn, v);
            mx = std::max(mx, v);
        }

        cache.minPeaks[static_cast<size_t>(b)] = mn;
        cache.maxPeaks[static_cast<size_t>(b)] = mx;
    }

    return cache;
}

int WaveformView::xToSample(float x) const
{
    const auto r = getLocalBounds().toFloat().reduced(8.0f);
    if (r.getWidth() <= 1.0f || totalSamples <= 0)
        return 0;

    const float norm = std::clamp((x - r.getX()) / r.getWidth(), 0.0f, 1.0f);
    return static_cast<int>(std::round(norm * static_cast<float>(getVisibleSampleCount(zoomMode))));
}

float WaveformView::sampleToX(int sample) const
{
    const auto r = getLocalBounds().toFloat().reduced(8.0f);
    const int visible = getVisibleSampleCount(zoomMode);
    if (visible <= 0)
        return r.getX();

    const float norm = std::clamp(static_cast<float>(sample) / static_cast<float>(visible), 0.0f, 1.0f);
    return r.getX() + norm * r.getWidth();
}

void WaveformView::paint(juce::Graphics& g)
{
    const auto bounds = getLocalBounds().toFloat();

    // Recessed bright frosted glass well
    {
        juce::ColourGradient wellGrad(
            juce::Colours::white.withAlpha(dragHover ? 0.22f : 0.11f), bounds.getX(), bounds.getY(),
            juce::Colours::white.withAlpha(dragHover ? 0.12f : 0.05f), bounds.getX(), bounds.getBottom(),
            false);
        g.setGradientFill(wellGrad);
        g.fillRoundedRectangle(bounds, 12.0f);

        g.setColour(juce::Colours::white.withAlpha(dragHover ? 0.72f : 0.24f));
        g.drawRoundedRectangle(bounds.reduced(0.5f), 12.0f, dragHover ? 1.8f : 1.0f);
    }

    const auto inner = bounds.reduced(8.0f);
    const auto& cache = zoomCaches[static_cast<size_t>(zoomMode)];

    if (!hasFile || cache.minPeaks.empty())
    {
        g.setColour(juce::Colours::white.withAlpha(dragHover ? 0.98f : 0.86f));
        g.setFont(fonts.makeBold(13.5f, 0.14f));
        g.drawText(dragHover ? "DROP BEAT TO DETECT KEY & TRIM SILENCE"
                             : "DROP MP3 / WAV / FLAC BEAT HERE",
                   inner.withTrimmedBottom(inner.getHeight() * 0.20f),
                   juce::Justification::centred);

        g.setColour(juce::Colours::white.withAlpha(0.52f));
        g.setFont(fonts.makeMedium(11.0f, 0.04f));
        g.drawText("Trims leading silence in-place (no duplicate files)  |  Or play audio on track for Live Key",
                   inner.withTrimmedTop(inner.getHeight() * 0.56f),
                   juce::Justification::centredTop);
        return;
    }

    // Subtle frosted center axis
    const float midY = inner.getCentreY();
    g.setColour(juce::Colours::white.withAlpha(0.16f));
    g.drawHorizontalLine(static_cast<int>(midY), inner.getX(), inner.getRight());

    const float trimX = sampleToX(trimSample);

    // Frosted white-ice veil over trimmed leading silence
    if (trimX > inner.getX())
    {
        juce::ColourGradient trimGrad(
            juce::Colours::white.withAlpha(0.20f), inner.getX(), inner.getY(),
            juce::Colours::white.withAlpha(0.08f), inner.getX(), inner.getBottom(),
            false);
        g.setGradientFill(trimGrad);
        g.fillRoundedRectangle(inner.getX(), inner.getY(), trimX - inner.getX(), inner.getHeight(), 6.0f);
    }

    // Waveform bars: muted frost before trim marker, crisp bright white after
    const int numBins = static_cast<int>(cache.minPeaks.size());
    const float binW = inner.getWidth() / static_cast<float>(numBins);
    const float halfH = inner.getHeight() * 0.44f;

    for (int i = 0; i < numBins; ++i)
    {
        const float x = inner.getX() + static_cast<float>(i) * binW;
        const float yTop = midY - cache.maxPeaks[static_cast<size_t>(i)] * halfH;
        const float yBot = midY - cache.minPeaks[static_cast<size_t>(i)] * halfH;
        const float h = std::max(1.5f, yBot - yTop);

        g.setColour(x < trimX ? juce::Colours::white.withAlpha(0.26f)
                              : juce::Colours::white.withAlpha(0.90f));
        g.fillRect(x, yTop, std::max(1.0f, binW - 0.35f), h);
    }

    // Luminous pure-white trim marker line with subtle halo
    g.setColour(juce::Colours::white.withAlpha(0.28f));
    g.drawLine(trimX, inner.getY(), trimX, inner.getBottom(), 5.0f);
    g.setColour(juce::Colours::white);
    g.drawLine(trimX, inner.getY(), trimX, inner.getBottom(), 1.8f);

    // Top marker triangle
    juce::Path handle;
    handle.addTriangle(trimX - 5.5f, inner.getY(),
                       trimX + 5.5f, inner.getY(),
                       trimX, inner.getY() + 8.0f);
    g.fillPath(handle);

    // Crisp solid white pill badge for start time
    const double trimMs = (static_cast<double>(trimSample) / sampleRate) * 1000.0;
    const auto badgeText = "START " + juce::String(trimMs, 1) + " MS";
    g.setFont(fonts.makeBold(10.0f, 0.08f));
    const float badgeW = 98.0f;
    const float badgeX = std::clamp(trimX + 8.0f, inner.getX() + 4.0f, inner.getRight() - badgeW - 4.0f);
    const juce::Rectangle<float> badgeRect(badgeX, inner.getY() + 4.0f, badgeW, 19.0f);

    g.setColour(juce::Colour(0xFFF4F6FA));
    g.fillRoundedRectangle(badgeRect, badgeRect.getHeight() * 0.5f);
    g.setColour(juce::Colour(0xFF14161B));
    g.drawText(badgeText, badgeRect, juce::Justification::centred);
}

void WaveformView::mouseDown(const juce::MouseEvent& e)
{
    if (!hasFile)
        return;

    const int s = xToSample(e.position.x);
    setTrimSample(s);
    if (onTrimSampleChanged)
        onTrimSampleChanged(trimSample);
}

void WaveformView::mouseDrag(const juce::MouseEvent& e)
{
    if (!hasFile)
        return;

    const int s = xToSample(e.position.x);
    setTrimSample(s);
    if (onTrimSampleChanged)
        onTrimSampleChanged(trimSample);
}

} // namespace snapkey
