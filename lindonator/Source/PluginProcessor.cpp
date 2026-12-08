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
    chopParam = apvts.getRawParameterValue ("chop");
    chopRateParam = apvts.getRawParameterValue ("chopRate");
    chopRepeatParam = apvts.getRawParameterValue ("chopRepeat");
    chopReverseParam = apvts.getRawParameterValue ("chopReverse");
    chopOnParam = apvts.getRawParameterValue ("chopOn");
    slowParam = apvts.getRawParameterValue ("slow");
    warpParam = apvts.getRawParameterValue ("warp");
    for (int m = 0; m < lnd::numModules; ++m)
        trimParams[(size_t) m] = apvts.getRawParameterValue (lnd::moduleParamIds[m]);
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
    params.push_back (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { "chop", 1 }, "Chop",
                                                                   juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f), 0.0f,
                                                                   juce::AudioParameterFloatAttributes().withLabel ("%")));
    params.push_back (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { "chopRate", 1 }, "Chop Rate", lnd::chopRateChoices(), 1));
    params.push_back (std::make_unique<juce::AudioParameterInt> (juce::ParameterID { "chopRepeat", 1 }, "Chop Repeat", 1, 8, 2));
    params.push_back (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { "chopReverse", 1 }, "Chop Reverse",
                                                                   juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f), 0.0f,
                                                                   juce::AudioParameterFloatAttributes().withLabel ("%")));
    params.push_back (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { "chopOn", 1 }, "Chop On", true));
    params.push_back (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { "slow", 1 }, "Slow",
                                                                   juce::NormalisableRange<float> (0.0f, 50.0f, 0.1f), 0.0f,
                                                                   juce::AudioParameterFloatAttributes().withLabel ("%")));
    params.push_back (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { "warp", 1 }, "Warp",
                                                                   juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f), 0.0f,
                                                                   juce::AudioParameterFloatAttributes().withLabel ("%")));
    for (int m = 0; m < lnd::numModules; ++m)
        params.push_back (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { lnd::moduleParamIds[m], 1 },
                                                                       juce::String (lnd::moduleNames[m]) + " Trim",
                                                                       juce::NormalisableRange<float> (-100.0f, 100.0f, 0.1f), 0.0f,
                                                                       juce::AudioParameterFloatAttributes().withLabel ("%")));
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
bool LindonatorProcessor::isChopEnabled() const { return chopOnParam->load() >= 0.5f; }
float LindonatorProcessor::getTuningHz() const { return tuningHzForIndex ((int) tuningParam->load()); }

lnd::EngineParams LindonatorProcessor::makeTarget() const
{
    auto e = lnd::makeParams (getStateIndex(), getDose01(), getTuningHz());
    const float chop = chopParam->load() * 0.01f;
    if (chop > 0.0f)
    {
        e[lnd::Stutter] = chop; // explicit CHOP takes over the state's own stutter
        e[lnd::StutGrid] = lnd::chopGridForIndex ((int) chopRateParam->load());
        e[lnd::StutRepeats] = std::round (chopRepeatParam->load());
        e[lnd::StutReverse] = chopReverseParam->load() * 0.01f;
    }
    // SLOW: tape played slower = everything lower, top end follows the speed
    const float slow = slowParam->load() * 0.01f;
    if (slow > 0.0f)
    {
        e[lnd::Pitch] += 12.0f * std::log2 (1.0f - slow);
        e[lnd::LpHz] = juce::jmin (e[lnd::LpHz], 20000.0f * (1.0f - slow));
    }
    const float warp = warpParam->load() * 0.01f;
    if (warp > 0.0f)
    {
        e[lnd::Wow] = juce::jmax (e[lnd::Wow], 0.6f * warp);
        e[lnd::Drunk] = juce::jmax (e[lnd::Drunk], 0.4f * warp);
        e[lnd::Flutter] = juce::jmax (e[lnd::Flutter], 0.15f * warp);
    }
    float trims[lnd::numModules];
    for (int m = 0; m < lnd::numModules; ++m)
        trims[m] = trimParams[(size_t) m]->load() * 0.01f;
    lnd::applyTrims (e, trims);
    if (! isChopEnabled())
        e[lnd::Stutter] = 0.0f; // CHOP off: no slicing at all, including the state's own
    return e;
}

bool LindonatorProcessor::matchesPreset (const lnd::Preset& p) const
{
    const auto near = [] (float a, float b) { return std::abs (a - b) < 0.5f; };
    if (! isChopEnabled() || (int) stateParam->load() != p.stateChoice || ! near (chopParam->load(), p.chop) || ! near (slowParam->load(), p.slow)
        || ! near (warpParam->load(), p.warp))
        return false;
    for (auto* t : trimParams)
        if (! near (t->load(), 0.0f))
            return false;
    if (p.dose >= 0.0f && ! near (doseParam->load(), p.dose))
        return false;
    if (p.mix >= 0.0f && ! near (mixParam->load(), p.mix))
        return false;
    if (p.tuning >= 0 && (int) tuningParam->load() != p.tuning)
        return false;
    return p.chop <= 0.0f
           || ((int) chopRateParam->load() == p.chopRate && (int) std::round (chopRepeatParam->load()) == p.chopRepeat
               && near (chopReverseParam->load(), p.chopReverse));
}

juce::String LindonatorProcessor::getPresetLabel() const
{
    if (userPresetName.isNotEmpty())
        return userPresetName;
    const auto p = lnd::programPreset (currentProgram);
    if (matchesPreset (p))
        return p.name;
    if (lnd::isFactoryProgram (currentProgram))
        return p.name + " *";
    const int s = getStateIndex();
    auto name = s < 0 ? lnd::stateDisplayName (s) : lnd::stateDisplayName (s) + " " + juce::String (lnd::stageForDose (getDose01()));
    if (slowParam->load() > 0.0f || warpParam->load() > 0.0f)
        name += " + Slow";
    return chopParam->load() > 0.0f && isChopEnabled() ? name + " + Chop" : name;
}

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

    const auto target = makeTarget();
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
    currentProgram = juce::jlimit (0, getNumPrograms() - 1, index);
    const auto p = lnd::programPreset (currentProgram);
    const auto set = [this] (const char* id, float plain)
    {
        if (auto* prm = apvts.getParameter (id))
            prm->setValueNotifyingHost (prm->convertTo0to1 (plain));
    };
    set ("state", (float) p.stateChoice);
    if (p.dose >= 0.0f)
        set ("dose", p.dose);
    if (p.tuning >= 0)
        set ("tuning", (float) p.tuning);
    if (p.mix >= 0.0f)
        set ("mix", p.mix);
    set ("chop", p.chop);
    set ("chopRate", (float) p.chopRate);
    set ("chopRepeat", (float) p.chopRepeat);
    set ("chopReverse", p.chopReverse);
    set ("chopOn", 1.0f);
    set ("slow", p.slow);
    set ("warp", p.warp);
    for (int m = 0; m < lnd::numModules; ++m)
        set (lnd::moduleParamIds[m], 0.0f);
    look.active = false;
    userPresetName = {};
}

juce::File LindonatorProcessor::userPresetDir()
{
    return juce::File::getSpecialLocation (juce::File::userDocumentsDirectory).getChildFile ("Lindonator").getChildFile ("Presets");
}

juce::Array<juce::File> LindonatorProcessor::userPresetFiles()
{
    auto files = userPresetDir().findChildFiles (juce::File::findFiles, false, "*.lindonator");
    files.sort();
    return files;
}

bool LindonatorProcessor::saveUserPreset (const juce::File& file)
{
    auto state = apvts.copyState();
    state.removeChild (state.getChildWithName ("LOOK"), nullptr);
    state.setProperty ("schema", 3, nullptr);
    auto l = look;
    l.active = true;
    l.name = file.getFileNameWithoutExtension();
    state.appendChild (l.toTree(), nullptr);
    auto xml = state.createXml();
    if (xml == nullptr || ! file.getParentDirectory().createDirectory() || ! xml->writeTo (file))
        return false;
    look = l;
    userPresetName = l.name;
    return true;
}

bool LindonatorProcessor::loadUserPreset (const juce::File& file)
{
    auto xml = juce::XmlDocument::parse (file);
    if (xml == nullptr || ! xml->hasTagName (apvts.state.getType()))
        return false;
    const auto tree = juce::ValueTree::fromXml (*xml);
    for (auto* prm : getParameters())
        if (auto* rp = dynamic_cast<juce::RangedAudioParameter*> (prm))
        {
            const auto child = tree.getChildWithProperty ("id", rp->getParameterID());
            const float plain = child.isValid() ? (float) child.getProperty ("value") : rp->convertFrom0to1 (rp->getDefaultValue());
            rp->setValueNotifyingHost (rp->convertTo0to1 (plain));
        }
    look = lnd::Look::fromTree (tree.getChildWithName ("LOOK"));
    look.active = true;
    look.name = file.getFileNameWithoutExtension();
    userPresetName = look.name;
    return true;
}

const juce::String LindonatorProcessor::getProgramName (int index) { return lnd::programPreset (index).name; }

void LindonatorProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    state.setProperty ("schema", 3, nullptr);
    state.setProperty ("program", currentProgram, nullptr);
    state.setProperty ("userPreset", userPresetName, nullptr);
    state.removeChild (state.getChildWithName ("LOOK"), nullptr);
    state.appendChild (look.toTree(), nullptr);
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
            int program = (int) tree.getProperty ("program", 0);
            // schema 2 had 7 states: its named presets started at 1 + 7 * 5
            if ((int) tree.getProperty ("schema", 1) == 2 && program >= 1 + 7 * lnd::numStages)
                program += (lnd::numStates - 7) * lnd::numStages;
            currentProgram = juce::jlimit (0, getNumPrograms() - 1, program);
            userPresetName = tree.getProperty ("userPreset", "").toString();
            look = lnd::Look::fromTree (tree.getChildWithName ("LOOK"));
            tree.removeChild (tree.getChildWithName ("LOOK"), nullptr);
            apvts.replaceState (tree);
        }
}

juce::AudioProcessorEditor* LindonatorProcessor::createEditor() { return new LindonatorEditor (*this); }

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new LindonatorProcessor(); }
