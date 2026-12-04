#include "PluginProcessor.h"
#include "PluginEditor.h"

LindonatorProcessor::LindonatorProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput ("Input", juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "LINDONATOR", createLayout())
{
    stateParam = apvts.getRawParameterValue ("state");
    doseParam = apvts.getRawParameterValue ("dose");
    tuningParam = apvts.getRawParameterValue ("tuning");
    mixParam = apvts.getRawParameterValue ("mix");
    outputParam = apvts.getRawParameterValue ("output");
}

const juce::StringArray& LindonatorProcessor::tuningChoices()
{
    static const juce::StringArray choices { "Auto", "432 Hz", "440 Hz", "442 Hz", "444 Hz" };
    return choices;
}

float LindonatorProcessor::tuningHzForIndex (int index)
{
    static const float hz[] = { 0.0f, 432.0f, 440.0f, 442.0f, 444.0f };
    return hz[juce::jlimit (0, 4, index)];
}

juce::AudioProcessorValueTreeState::ParameterLayout LindonatorProcessor::createLayout()
{
    juce::StringArray stateNames { lnd::stateDisplayName (lnd::noState) };
    for (int i = 0; i < lnd::numStates; ++i)
        stateNames.add (lnd::stateDisplayName (i));

    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;
    params.push_back (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { "state", 1 }, "State", stateNames, 0));
    params.push_back (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { "dose", 1 }, "Dose",
                                                                   juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f), 20.0f,
                                                                   juce::AudioParameterFloatAttributes().withLabel ("%")));
    params.push_back (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { "tuning", 1 }, "Tuning", tuningChoices(), 0));
    params.push_back (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { "mix", 1 }, "Mix",
                                                                   juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f), 100.0f,
                                                                   juce::AudioParameterFloatAttributes().withLabel ("%")));
    params.push_back (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { "output", 1 }, "Output",
                                                                   juce::NormalisableRange<float> (-24.0f, 12.0f, 0.1f), 0.0f,
                                                                   juce::AudioParameterFloatAttributes().withLabel ("dB")));
    return { params.begin(), params.end() };
}

void LindonatorProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    engine.prepare (sampleRate, samplesPerBlock);
    dryBuffer.setSize (2, samplesPerBlock);
    mixSmoothed.reset (sampleRate, 0.05);
    outSmoothed.reset (sampleRate, 0.05);
    mixSmoothed.setCurrentAndTargetValue (mixParam->load() * 0.01f);
    outSmoothed.setCurrentAndTargetValue (juce::Decibels::decibelsToGain (outputParam->load()));
}

bool LindonatorProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto out = layouts.getMainOutputChannelSet();
    if (out != juce::AudioChannelSet::stereo() && out != juce::AudioChannelSet::mono())
        return false;
    return layouts.getMainInputChannelSet() == out;
}

int LindonatorProcessor::getStateIndex() const { return (int) stateParam->load() - 1; }
float LindonatorProcessor::getDose01() const { return doseParam->load() * 0.01f; }
float LindonatorProcessor::getTuningHz() const { return tuningHzForIndex ((int) tuningParam->load()); }

void LindonatorProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    const int n = buffer.getNumSamples();
    const int numCh = buffer.getNumChannels();
    if (n == 0 || numCh == 0)
        return;

    if (dryBuffer.getNumSamples() < n)
        dryBuffer.setSize (2, n, false, false, true);

    double bpm = 120.0, ppq = -1.0;
    if (auto* ph = getPlayHead())
        if (auto pos = ph->getPosition())
        {
            if (auto b = pos->getBpm())
                bpm = *b;
            if (pos->getIsPlaying())
                if (auto p = pos->getPpqPosition())
                    ppq = *p;
        }

    float* left = buffer.getWritePointer (0);
    float* right = numCh > 1 ? buffer.getWritePointer (1) : dryBuffer.getWritePointer (1);
    if (numCh == 1)
        std::copy (left, left + n, right);
    dryBuffer.copyFrom (0, 0, left, n);
    if (numCh > 1)
        dryBuffer.copyFrom (1, 0, right, n);

    const auto target = lnd::makeParams (getStateIndex(), getDose01(), getTuningHz());
    engine.process (left, right, n, target, bpm, ppq);

    mixSmoothed.setTargetValue (mixParam->load() * 0.01f);
    outSmoothed.setTargetValue (juce::Decibels::decibelsToGain (outputParam->load()));
    const float* dl = dryBuffer.getReadPointer (0);
    const float* dr = numCh > 1 ? dryBuffer.getReadPointer (1) : dl;
    float peak = 0.0f;
    for (int i = 0; i < n; ++i)
    {
        const float m = mixSmoothed.getNextValue();
        const float g = outSmoothed.getNextValue();
        if (m < 1.0f)
        {
            left[i] = dl[i] + (left[i] - dl[i]) * m;
            right[i] = dr[i] + (right[i] - dr[i]) * m;
        }
        left[i] *= g;
        right[i] *= g;
        peak = juce::jmax (peak, std::abs (left[i]), std::abs (right[i]));
    }
    if (numCh == 1)
        for (int i = 0; i < n; ++i)
            left[i] = 0.5f * (left[i] + right[i]);
    for (int c = 2; c < numCh; ++c)
        buffer.clear (c, 0, n);

    outputLevel.store (juce::jmax (peak, outputLevel.load() * 0.9f));
}

void LindonatorProcessor::setCurrentProgram (int index)
{
    index = juce::jlimit (0, getNumPrograms() - 1, index);
    currentProgram = index;
    const int choice = index == 0 ? 0 : (index - 1) / lnd::numStages + 1;
    const int stage = index == 0 ? 0 : (index - 1) % lnd::numStages + 1;
    if (auto* p = apvts.getParameter ("state"))
        p->setValueNotifyingHost (p->convertTo0to1 ((float) choice));
    if (stage > 0)
        if (auto* p = apvts.getParameter ("dose"))
        p->setValueNotifyingHost (p->convertTo0to1 ((float) stage * 100.0f / (float) lnd::numStages));
}

const juce::String LindonatorProcessor::getProgramName (int index)
{
    if (index <= 0)
        return lnd::stateDisplayName (lnd::noState);
    return lnd::stateDisplayName ((index - 1) / lnd::numStages) + " " + juce::String ((index - 1) % lnd::numStages + 1);
}

void LindonatorProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    state.setProperty ("schema", 2, nullptr);
    if (auto xml = state.createXml())
        copyXmlToBinary (*xml, destData);
}

void LindonatorProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (apvts.state.getType()))
        {
            auto tree = juce::ValueTree::fromXml (*xml);
            if ((int) tree.getProperty ("schema", 1) < 2)
            {
                // v0.1 order: Green, Drunk, Pills, Molly, Trip, K, Rush, Gas -> v0.2 choices (0 = Clean)
                static const int remap[] = { 1, 3, 6, 5, 4, 2, 0, 0 };
                auto param = tree.getChildWithProperty ("id", "state");
                if (param.isValid())
                    param.setProperty ("value", remap[juce::jlimit (0, 7, (int) param.getProperty ("value"))], nullptr);
            }
            apvts.replaceState (tree);
        }
}

juce::AudioProcessorEditor* LindonatorProcessor::createEditor() { return new LindonatorEditor (*this); }

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new LindonatorProcessor(); }
