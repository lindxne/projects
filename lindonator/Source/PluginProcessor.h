#pragma once

#include "Engine.h"
#include "Look.h"
#include "Presets.h"
#include "States.h"
#include <juce_audio_processors/juce_audio_processors.h>

class LindonatorProcessor : public juce::AudioProcessor
{
public:
    LindonatorProcessor();

    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    static const juce::StringArray& tuningChoices();
    static float tuningHzForIndex (int index);

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    void reset() override { engine.reset(); }
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "Lindonator"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 20.0; }

    int getNumPrograms() override { return lnd::numPrograms(); }
    int getCurrentProgram() override { return currentProgram; }
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    int getStateIndex() const;
    float getDose01() const;
    float getTuningHz() const;
    bool isChopEnabled() const;
    lnd::EngineParams makeTarget() const; // state params + CHOP overlay
    juce::String getPresetLabel() const;

    // user presets: sound + look, stored as files
    static juce::File userPresetDir();
    static juce::Array<juce::File> userPresetFiles();
    bool saveUserPreset (const juce::File&);
    bool loadUserPreset (const juce::File&);
    lnd::Look look; // message thread only
    juce::String userPresetName; // non-empty while a user preset is loaded
    float getOutputLevel() const noexcept { return outputLevel.load(); }

    juce::AudioProcessorValueTreeState apvts;

private:
    lnd::Engine engine;
    juce::AudioBuffer<float> dryBuffer;
    juce::LinearSmoothedValue<float> mixSmoothed, outSmoothed;
    std::atomic<float> outputLevel { 0.0f };
    int currentProgram = 0;

    std::atomic<float>* stateParam = nullptr;
    std::atomic<float>* doseParam = nullptr;
    std::atomic<float>* tuningParam = nullptr;
    std::atomic<float>* mixParam = nullptr;
    std::atomic<float>* outputParam = nullptr;
    std::atomic<float>* chopParam = nullptr;
    std::atomic<float>* chopOnParam = nullptr;
    std::atomic<float>* chopRateParam = nullptr;
    std::atomic<float>* chopRepeatParam = nullptr;
    std::atomic<float>* chopReverseParam = nullptr;
    std::atomic<float>* slowParam = nullptr;
    std::atomic<float>* warpParam = nullptr;
    std::array<std::atomic<float>*, lnd::numModules> trimParams {};

    bool matchesPreset (const lnd::Preset&) const;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (LindonatorProcessor)
};
