#include "PluginProcessor.h"
#include "PluginEditor.h"

LindoneSnapkeyProcessor::LindoneSnapkeyProcessor()
    : AudioProcessor(BusesProperties()
                         .withInput("Input", juce::AudioChannelSet::stereo(), true)
                         .withOutput("Output", juce::AudioChannelSet::stereo(), true))
{
    formatManager.registerBasicFormats();
}

LindoneSnapkeyProcessor::~LindoneSnapkeyProcessor()
{
    workerPool.removeAllJobs(true, 4000);
}

void LindoneSnapkeyProcessor::prepareToPlay(double sampleRate, int /*samplesPerBlock*/)
{
    keyDetector.prepareLive(sampleRate);
}

void LindoneSnapkeyProcessor::releaseResources()
{
}

bool LindoneSnapkeyProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    const auto& out = layouts.getMainOutputChannelSet();
    if (out != juce::AudioChannelSet::mono() && out != juce::AudioChannelSet::stereo())
        return false;

    if (layouts.getMainInputChannelSet() != out)
        return false;

    return true;
}

void LindoneSnapkeyProcessor::processBlock(juce::AudioBuffer<float>& buffer,
                                           juce::MidiBuffer& midiMessages)
{
    juce::ScopedNoDenormals noDenormals;
    midiMessages.clear();

    // Transparent pass-through: never alters the DAW audio stream.
    keyDetector.pushLiveAudio(buffer);
}

juce::AudioProcessorEditor* LindoneSnapkeyProcessor::createEditor()
{
    return new LindoneSnapkeyEditor(*this);
}

void LindoneSnapkeyProcessor::getStateInformation(juce::MemoryBlock& destData)
{
    juce::ValueTree state("LindoneSnapkeyState");
    state.setProperty("thresholdDb", thresholdDb.load(), nullptr);
    state.setProperty("autoTrim", autoTrimOnDrop.load(), nullptr);

    if (auto xml = state.createXml())
        copyXmlToBinary(*xml, destData);
}

void LindoneSnapkeyProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary(data, sizeInBytes))
    {
        auto state = juce::ValueTree::fromXml(*xml);
        if (state.isValid())
        {
            setThresholdDb(static_cast<float>(state.getProperty("thresholdDb", -18.0f)));
            setAutoTrim(static_cast<bool>(state.getProperty("autoTrim", true)));
        }
    }
}

void LindoneSnapkeyProcessor::loadAndAnalyzeFileAsync(const juce::File& file,
                                                      std::function<void()> onStateUpdated)
{
    if (!file.existsAsFile())
        return;

    busy.store(true);
    const float thresh = thresholdDb.load();
    const bool doAutoTrim = autoTrimOnDrop.load();

    workerPool.addJob([this, file, thresh, doAutoTrim, cb = std::move(onStateUpdated)]()
    {
        LoadedBeatState next;
        next.file = file;

        bool reusedExistingBackup = false;
        {
            const juce::ScopedLock sl(stateLock);
            if (beatState.hasFile && beatState.file == file && beatState.isTrimmed && beatState.originalBytes.getSize() > 0)
            {
                next.originalBytes = beatState.originalBytes;
                next.isTrimmed = true;
                next.lastTrimmedMs = beatState.lastTrimmedMs;
                reusedExistingBackup = true;
            }
        }

        if (!reusedExistingBackup)
        {
            if (!file.loadFileAsData(next.originalBytes) || next.originalBytes.getSize() == 0)
            {
                next.statusMessage = "Failed to read file bytes.";
                {
                    const juce::ScopedLock sl(stateLock);
                    beatState = std::move(next);
                }
                busy.store(false);
                juce::MessageManager::callAsync(cb);
                return;
            }
        }

        std::unique_ptr<juce::AudioFormatReader> reader;
        if (reusedExistingBackup)
        {
            auto memStream = std::make_unique<juce::MemoryInputStream>(next.originalBytes, false);
            reader.reset(formatManager.createReaderFor(std::move(memStream)));
        }
        else
        {
            reader.reset(formatManager.createReaderFor(file));
        }
        if (reader == nullptr)
        {
            next.statusMessage = "Unsupported audio format: " + file.getFileExtension();
            {
                const juce::ScopedLock sl(stateLock);
                beatState = std::move(next);
            }
            busy.store(false);
            juce::MessageManager::callAsync(cb);
            return;
        }

        const int numChannels = static_cast<int>(reader->numChannels);
        const int64_t totalLen = reader->lengthInSamples;
        // Cap safety at 20 minutes to avoid accidental huge memory spikes
        const int64_t capSamples = static_cast<int64_t>(reader->sampleRate * 1200.0);
        next.wasTruncated = (totalLen > capSamples);
        const int maxSamples = static_cast<int>(std::min<int64_t>(totalLen, capSamples));

        next.sampleRate = reader->sampleRate;
        next.bitsPerSample = static_cast<int>(reader->bitsPerSample);
        next.decodedOriginal.setSize(numChannels, maxSamples);
        reader->read(&next.decodedOriginal, 0, maxSamples, 0, true, true);
        reader.reset(); // Close file handle BEFORE any in-place overwrite (critical on Windows!)

        next.hasFile = true;
        next.outputFile = file;
        next.detectedStartSample = snapkey::AudioTrimmer::detectStartSample(
            next.decodedOriginal, next.sampleRate, thresh, 1.0f);
        next.currentTrimSample = next.detectedStartSample;

        next.fileKey = snapkey::KeyDetector::analyzeBuffer(
            next.decodedOriginal, next.sampleRate, next.detectedStartSample);
        next.bpm = snapkey::BpmDetector::estimateBpm(
            next.decodedOriginal, next.sampleRate, next.detectedStartSample);

        if (next.wasTruncated)
        {
            next.statusMessage = "File exceeds 20-minute limit for trimming (key/BPM detected only).";
        }
        else if (doAutoTrim && next.detectedStartSample > 0)
        {
            auto trimRes = snapkey::AudioTrimmer::trimFileInPlace(
                next.file,
                next.originalBytes,
                next.decodedOriginal,
                next.sampleRate,
                next.bitsPerSample,
                next.detectedStartSample);

            next.isTrimmed = trimRes.success && trimRes.trimmedSamples > 0;
            next.lastTrimmedSample = next.isTrimmed ? trimRes.trimmedSamples : -1;
            next.lastTrimmedMs = trimRes.trimmedMs;
            next.outputFile = trimRes.outputFile.existsAsFile() ? trimRes.outputFile : next.file;
            next.outputIsCacheWav = trimRes.convertedToWav;
            next.statusMessage = trimRes.message;
        }
        else if (next.detectedStartSample > 0)
        {
            const double ms = (static_cast<double>(next.detectedStartSample) / next.sampleRate) * 1000.0;
            next.statusMessage = "Leading silence detected: " + juce::String(ms, 1) + " ms (ready to trim)";
        }
        else
        {
            next.statusMessage = "Clean start — no leading silence detected.";
        }

        {
            const juce::ScopedLock sl(stateLock);
            beatState = std::move(next);
        }

        showingFileKey.store(true);
        busy.store(false);
        juce::MessageManager::callAsync(cb);
    });
}

void LindoneSnapkeyProcessor::reDetectStartSample()
{
    const juce::ScopedLock sl(stateLock);
    if (!beatState.hasFile)
        return;

    beatState.detectedStartSample = snapkey::AudioTrimmer::detectStartSample(
        beatState.decodedOriginal, beatState.sampleRate, thresholdDb.load(), 1.0f);
    beatState.currentTrimSample = beatState.detectedStartSample;
}

bool LindoneSnapkeyProcessor::trimCurrentFileInPlace(int customStartSample)
{
    const juce::ScopedLock sl(stateLock);
    if (!beatState.hasFile)
        return false;

    const int startSample = (customStartSample >= 0) ? customStartSample : beatState.currentTrimSample;
    beatState.currentTrimSample = startSample;

    if (beatState.wasTruncated)
    {
        beatState.statusMessage = "Cannot trim file longer than 20 minutes.";
        return false;
    }

    auto res = snapkey::AudioTrimmer::trimFileInPlace(
        beatState.file,
        beatState.originalBytes,
        beatState.decodedOriginal,
        beatState.sampleRate,
        beatState.bitsPerSample,
        startSample);

    if (!res.success)
    {
        beatState.statusMessage = res.message;
        return false;
    }

    if (res.trimmedSamples > 0)
    {
        beatState.isTrimmed = true;
        beatState.lastTrimmedSample = res.trimmedSamples;
        beatState.lastTrimmedMs = res.trimmedMs;
        beatState.outputFile = res.outputFile.existsAsFile() ? res.outputFile : beatState.file;
        beatState.outputIsCacheWav = res.convertedToWav;
        beatState.statusMessage = res.message;
        return true;
    }
    else if (beatState.isTrimmed)
    {
        if (beatState.outputIsCacheWav)
        {
            beatState.isTrimmed = false;
            beatState.lastTrimmedSample = -1;
            beatState.lastTrimmedMs = 0.0;
            beatState.outputFile = beatState.file;
            beatState.outputIsCacheWav = false;
            beatState.statusMessage = "Trim set to 0 ms - using original file.";
            return true;
        }
        else
        {
            juce::String err;
            if (snapkey::AudioTrimmer::restoreOriginalInPlace(beatState.file, beatState.originalBytes, err))
            {
                beatState.isTrimmed = false;
                beatState.lastTrimmedSample = -1;
                beatState.lastTrimmedMs = 0.0;
                beatState.outputFile = beatState.file;
                beatState.statusMessage = "Trim set to 0 ms - restored original file.";
                return true;
            }
            else
            {
                beatState.statusMessage = err;
                return false;
            }
        }
    }
    else
    {
        beatState.lastTrimmedSample = -1;
        beatState.lastTrimmedMs = 0.0;
        beatState.outputFile = beatState.file;
        beatState.statusMessage = res.message;
        return true;
    }
}

bool LindoneSnapkeyProcessor::syncTrimToCurrentMarker(juce::File* outFileToDrag)
{
    const juce::ScopedLock sl(stateLock);
    if (!beatState.hasFile)
        return false;

    const bool needsTrim = beatState.currentTrimSample > 0
                           && (!beatState.isTrimmed || beatState.lastTrimmedSample != beatState.currentTrimSample);
    const bool needsZeroRestore = beatState.currentTrimSample == 0 && beatState.isTrimmed;

    if (!beatState.wasTruncated && (needsTrim || needsZeroRestore))
    {
        if (!trimCurrentFileInPlace(beatState.currentTrimSample))
            return false;
    }

    if (outFileToDrag != nullptr)
        *outFileToDrag = beatState.getFileForDawDrag();
    return true;
}

void LindoneSnapkeyProcessor::restoreOriginalFile()
{
    const juce::ScopedLock sl(stateLock);
    if (!beatState.hasFile)
        return;

    if (beatState.outputIsCacheWav)
    {
        beatState.isTrimmed = false;
        beatState.lastTrimmedSample = -1;
        beatState.lastTrimmedMs = 0.0;
        beatState.currentTrimSample = 0;
        beatState.outputFile = beatState.file;
        beatState.outputIsCacheWav = false;
        beatState.statusMessage = "Restored original untouched file.";
        return;
    }

    juce::String err;
    if (snapkey::AudioTrimmer::restoreOriginalInPlace(beatState.file, beatState.originalBytes, err))
    {
        beatState.isTrimmed = false;
        beatState.lastTrimmedSample = -1;
        beatState.lastTrimmedMs = 0.0;
        beatState.currentTrimSample = 0;
        beatState.outputFile = beatState.file;
        beatState.statusMessage = "Restored original untouched file.";
    }
    else
    {
        beatState.statusMessage = err;
    }
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new LindoneSnapkeyProcessor();
}
