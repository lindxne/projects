#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <juce_audio_basics/juce_audio_basics.h>
#include <vector>
#include <functional>

namespace snapkey
{

class WaveformView : public juce::Component
{
public:
    enum class ZoomMode
    {
        First2Sec = 0,
        First5Sec,
        FullTrack
    };

    WaveformView();

    void setWaveformData(const juce::AudioBuffer<float>& buffer,
                         double sampleRate,
                         int trimSample);
    void clearWaveform();

    void setTrimSample(int sample);
    int getTrimSample() const { return trimSample; }

    void setZoomMode(ZoomMode mode);
    ZoomMode getZoomMode() const { return zoomMode; }

    void setDragHover(bool hovering);

    std::function<void(int newTrimSample)> onTrimSampleChanged;

    void paint(juce::Graphics& g) override;
    void mouseDown(const juce::MouseEvent& e) override;
    void mouseDrag(const juce::MouseEvent& e) override;

private:
    void rebuildPeaks();
    int xToSample(float x) const;
    float sampleToX(int sample) const;
    int getVisibleSampleCount() const;

    const juce::AudioBuffer<float>* sourceBuffer = nullptr;
    std::vector<float> minPeaks;
    std::vector<float> maxPeaks;

    double sampleRate = 44100.0;
    int totalSamples = 0;
    int trimSample = 0;
    ZoomMode zoomMode = ZoomMode::First2Sec;
    bool hasFile = false;
    bool dragHover = false;
};

} // namespace snapkey
