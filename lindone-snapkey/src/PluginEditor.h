#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include "PluginProcessor.h"
#include "ui/WaveformView.h"

class LindoneSnapkeyEditor : public juce::AudioProcessorEditor,
                             public juce::FileDragAndDropTarget,
                             public juce::DragAndDropContainer,
                             private juce::Timer
{
public:
    explicit LindoneSnapkeyEditor(LindoneSnapkeyProcessor&);
    ~LindoneSnapkeyEditor() override;

    void paint(juce::Graphics&) override;
    void resized() override;

    // FileDragAndDropTarget
    bool isInterestedInFileDrag(const juce::StringArray& files) override;
    void fileDragEnter(const juce::StringArray& files, int x, int y) override;
    void fileDragExit(const juce::StringArray& files) override;
    void filesDropped(const juce::StringArray& files, int x, int y) override;

private:
    class DragToDawHandle : public juce::Component
    {
    public:
        std::function<juce::File()> getFileToDrag;
        bool enabled = false;

        void paint(juce::Graphics& g) override;
        void mouseEnter(const juce::MouseEvent&) override { hovered = true; repaint(); }
        void mouseExit(const juce::MouseEvent&) override { hovered = false; repaint(); }
        void mouseDown(const juce::MouseEvent&) override { dragStarted = false; }
        void mouseDrag(const juce::MouseEvent& e) override;

    private:
        bool hovered = false;
        bool dragStarted = false;
    };

    void timerCallback() override;
    void refreshFromProcessor();
    void openFileChooser();
    static bool isSupportedAudioFile(const juce::String& path);

    LindoneSnapkeyProcessor& processor;

    // Header controls
    juce::TextButton liveModeButton { "Live" };
    juce::TextButton resetLiveButton { "Reset" };
    juce::TextButton openFileButton { "Open Beat..." };

    // Key card controls
    juce::TextButton copyKeyButton { "Copy Key" };
    int copyFeedbackTicks = 0;

    // Waveform + zoom
    snapkey::WaveformView waveformView;
    juce::TextButton zoom2sBtn { "2s" };
    juce::TextButton zoom5sBtn { "5s" };
    juce::TextButton zoomFullBtn { "Full" };

    // Trim controls
    juce::Label threshLabel { {}, "Threshold" };
    juce::Slider thresholdSlider;
    juce::ToggleButton autoTrimToggle { "Auto-Trim" };
    juce::TextButton trimButton { "Trim In-Place" };
    juce::TextButton restoreButton { "Restore" };
    DragToDawHandle dragToDawHandle;

    // Cached display values
    snapkey::KeyResult displayedKey;
    float displayedBpm = 0.0f;
    bool showingFile = false;
    juce::String currentFileName;
    juce::String statusText { "Drop an MP3/WAV beat or play audio on the track" };

    std::unique_ptr<juce::FileChooser> fileChooser;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(LindoneSnapkeyEditor)
};
