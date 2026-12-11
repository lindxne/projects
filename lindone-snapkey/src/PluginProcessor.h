#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_formats/juce_audio_formats.h>
#include "dsp/KeyDetector.h"
#include "dsp/BpmDetector.h"
#include "dsp/AudioTrimmer.h"
#include <atomic>
#include <memory>

class LindoneSnapkeyProcessor : public juce::AudioProcessor
{
public:
    struct LoadedBeatState
    {
        bool hasFile = false;
        juce::File file;
        juce::File outputFile; // File dragged to DAW (exact cache WAV for trimmed MP3, or file itself)
        bool outputIsCacheWav = false;
        juce::MemoryBlock originalBytes;
        juce::AudioBuffer<float> decodedOriginal;
        double sampleRate = 44100.0;
        int bitsPerSample = 24;
        bool wasTruncated = false;

        snapkey::KeyResult fileKey;
        float bpm = 0.0f;

        int detectedStartSample = 0;
        int currentTrimSample = 0;
        int lastTrimmedSample = -1;
        bool isTrimmed = false;
        double lastTrimmedMs = 0.0;
        juce::String statusMessage;

        juce::File getFileForDawDrag() const
        {
            if (isTrimmed && outputFile.existsAsFile())
                return outputFile;
            return file;
        }
    };

    LindoneSnapkeyProcessor();
    ~LindoneSnapkeyProcessor() override;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;

    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;
    using juce::AudioProcessor::processBlock;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}

    void getStateInformation(juce::MemoryBlock& destData) override;
    void setStateInformation(const void* data, int sizeInBytes) override;

    // Live key detection
    snapkey::KeyDetector& getKeyDetector() { return keyDetector; }
    bool isShowingFileKey() const { return showingFileKey.load(); }
    void setShowingFileKey(bool showFile) { showingFileKey.store(showFile); }

    // File analysis & trimming operations (called on worker thread or UI)
    void loadAndAnalyzeFileAsync(const juce::File& file,
                                 std::function<void()> onStateUpdated);
    void reDetectStartSample();
    bool trimCurrentFileInPlace(int customStartSample = -1);
    bool syncTrimToCurrentMarker(juce::File* outFileToDrag = nullptr);
    void restoreOriginalFile();

    // Settings
    float getThresholdDb() const { return thresholdDb.load(); }
    void setThresholdDb(float db) { thresholdDb.store(juce::jlimit(-50.0f, -6.0f, db)); }

    bool getAutoTrim() const { return autoTrimOnDrop.load(); }
    void setAutoTrim(bool enabled) { autoTrimOnDrop.store(enabled); }

    bool isBusy() const { return busy.load(); }

    // Thread-safe access to beat state (locked with stateLock)
    juce::CriticalSection& getStateLock() { return stateLock; }
    LoadedBeatState& getBeatState() { return beatState; }
    const LoadedBeatState& getBeatState() const { return beatState; }

private:
    juce::AudioFormatManager formatManager;
    snapkey::KeyDetector keyDetector;

    juce::ThreadPool workerPool { 1 };
    juce::CriticalSection stateLock;
    LoadedBeatState beatState;

    std::atomic<bool> showingFileKey { false };
    std::atomic<bool> autoTrimOnDrop { true };
    std::atomic<float> thresholdDb { -18.0f };
    std::atomic<bool> busy { false };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(LindoneSnapkeyProcessor)
};
