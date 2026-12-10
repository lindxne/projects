#include "WaveformView.h"
#include <algorithm>
#include <cmath>

namespace snapkey
{

WaveformView::WaveformView()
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
    const auto r = getLocalBounds().toFloat().reduced(6.0f);
    if (r.getWidth() <= 1.0f || totalSamples <= 0)
        return 0;

    const float norm = std::clamp((x - r.getX()) / r.getWidth(), 0.0f, 1.0f);
    return static_cast<int>(std::round(norm * static_cast<float>(getVisibleSampleCount(zoomMode))));
}

float WaveformView::sampleToX(int sample) const
{
    const auto r = getLocalBounds().toFloat().reduced(6.0f);
    const int visible = getVisibleSampleCount(zoomMode);
    if (visible <= 0)
        return r.getX();

    const float norm = std::clamp(static_cast<float>(sample) / static_cast<float>(visible), 0.0f, 1.0f);
    return r.getX() + norm * r.getWidth();
}

void WaveformView::paint(juce::Graphics& g)
{
    const auto bounds = getLocalBounds().toFloat();

    // Background card
    g.setColour(juce::Colour(0xFF12151E));
    g.fillRoundedRectangle(bounds, 10.0f);

    // Border (highlighted on file drag-over)
    g.setColour(dragHover ? juce::Colour(0xFF00D4AA) : juce::Colour(0xFF282E3E));
    g.drawRoundedRectangle(bounds.reduced(0.5f), 10.0f, dragHover ? 2.0f : 1.0f);

    const auto inner = bounds.reduced(6.0f);
    const auto& cache = zoomCaches[static_cast<size_t>(zoomMode)];

    if (!hasFile || cache.minPeaks.empty())
    {
        g.setColour(dragHover ? juce::Colour(0xFF00D4AA) : juce::Colour(0xFF7E879D));
        g.setFont(juce::FontOptions(14.5f, juce::Font::bold));
        g.drawText(dragHover ? "Drop beat here to detect Key & trim silence"
                             : "Drop MP3 / WAV / FLAC beat here",
                   inner, juce::Justification::centred);

        g.setColour(juce::Colour(0xFF535B70));
        g.setFont(juce::FontOptions(11.5f));
        g.drawText("Trims leading silence in-place (no duplicate files)  |  Or play audio on track for Live Key",
                   inner.withTrimmedTop(inner.getHeight() * 0.56f),
                   juce::Justification::centredTop);
        return;
    }

    // Center zero line
    const float midY = inner.getCentreY();
    g.setColour(juce::Colour(0xFF232838));
    g.drawHorizontalLine(static_cast<int>(midY), inner.getX(), inner.getRight());

    const float trimX = sampleToX(trimSample);

    // Shaded trimmed silence region
    if (trimX > inner.getX())
    {
        g.setColour(juce::Colour(0x38FF5A6E));
        g.fillRoundedRectangle(inner.getX(), inner.getY(), trimX - inner.getX(), inner.getHeight(), 4.0f);
    }

    // Draw waveform bars
    const int numBins = static_cast<int>(cache.minPeaks.size());
    const float binW = inner.getWidth() / static_cast<float>(numBins);
    const float halfH = inner.getHeight() * 0.44f;

    for (int i = 0; i < numBins; ++i)
    {
        const float x = inner.getX() + static_cast<float>(i) * binW;
        const float yTop = midY - cache.maxPeaks[static_cast<size_t>(i)] * halfH;
        const float yBot = midY - cache.minPeaks[static_cast<size_t>(i)] * halfH;
        const float h = std::max(1.5f, yBot - yTop);

        g.setColour(x < trimX ? juce::Colour(0xFF7B4858) : juce::Colour(0xFF7C5CFF));
        g.fillRect(x, yTop, std::max(1.0f, binW - 0.3f), h);
    }

    // Trim marker vertical line + handle
    g.setColour(juce::Colour(0xFF00D4AA));
    g.drawLine(trimX, inner.getY(), trimX, inner.getBottom(), 2.0f);

    juce::Path handle;
    handle.addTriangle(trimX - 6.0f, inner.getY(),
                       trimX + 6.0f, inner.getY(),
                       trimX, inner.getY() + 9.0f);
    g.fillPath(handle);

    // Trim ms badge
    const double trimMs = (static_cast<double>(trimSample) / sampleRate) * 1000.0;
    const auto badgeText = "Start: " + juce::String(trimMs, 1) + " ms";
    g.setFont(juce::FontOptions(11.0f, juce::Font::bold));
    const float badgeW = 92.0f;
    const float badgeX = std::clamp(trimX + 6.0f, inner.getX() + 4.0f, inner.getRight() - badgeW - 4.0f);
    const juce::Rectangle<float> badgeRect(badgeX, inner.getY() + 4.0f, badgeW, 18.0f);
    g.setColour(juce::Colour(0xCC0F1117));
    g.fillRoundedRectangle(badgeRect, 4.0f);
    g.setColour(juce::Colour(0xFF00D4AA));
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
