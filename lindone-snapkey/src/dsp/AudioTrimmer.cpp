#include "AudioTrimmer.h"
#include <cmath>
#include <cstring>
#include <algorithm>
#include <vector>

namespace snapkey
{

juce::File AudioTrimmer::getCacheDirectory()
{
    auto dir = juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory)
                   .getChildFile("Lindone")
                   .getChildFile("Snapkey")
                   .getChildFile("Cache");
    if (!dir.exists())
        dir.createDirectory();
    return dir;
}

int AudioTrimmer::detectStartSample(const juce::AudioBuffer<float>& buffer,
                                    double sampleRate,
                                    float thresholdDb,
                                    float preRollMs)
{
    const int numSamples = buffer.getNumSamples();
    const int numChannels = buffer.getNumChannels();
    if (numSamples <= 0 || numChannels <= 0 || sampleRate <= 0.0)
        return 0;

    const float thresholdLin = juce::Decibels::decibelsToGain(thresholdDb);
    const int winSamples = std::max(1, static_cast<int>(std::round(sampleRate * 0.002))); // 2 ms window

    auto blockPeak = [&](int pos, int len) -> float
    {
        float peak = 0.0f;
        const int end = std::min(numSamples, pos + len);
        for (int ch = 0; ch < numChannels; ++ch)
        {
            const float* ptr = buffer.getReadPointer(ch);
            for (int i = pos; i < end; ++i)
                peak = std::max(peak, std::abs(ptr[i]));
        }
        return peak;
    };

    int detected = -1;

    for (int pos = 0; pos < numSamples; pos += winSamples)
    {
        const float peak = blockPeak(pos, winSamples);
        if (peak >= thresholdLin)
        {
            // Confirm it's a real transient rather than an isolated 1-sample click:
            // require either sustained energy in the next 2 ms block or strong peak (> 2x threshold)
            const float nextPeak = (pos + winSamples < numSamples) ? blockPeak(pos + winSamples, winSamples) : peak;
            if (nextPeak < thresholdLin * 0.45f && peak < thresholdLin * 2.5f)
                continue;

            // Refine to exact first sample in this 2 ms window that crosses threshold
            const int end = std::min(numSamples, pos + winSamples);
            for (int i = pos; i < end; ++i)
            {
                float sMax = 0.0f;
                for (int ch = 0; ch < numChannels; ++ch)
                    sMax = std::max(sMax, std::abs(buffer.getSample(ch, i)));
                if (sMax >= thresholdLin)
                {
                    detected = i;
                    break;
                }
            }
            if (detected < 0)
                detected = pos;
            break;
        }
    }

    if (detected <= 0)
        return 0;

    const int preRollSamples = std::max(0, static_cast<int>(std::round(sampleRate * (preRollMs / 1000.0))));
    int start = std::max(0, detected - preRollSamples);

    // Snap backward up to 1.5 ms to nearest zero-crossing on channel 0 for click-free trim
    const int maxBack = std::max(1, static_cast<int>(std::round(sampleRate * 0.0015)));
    const int searchBack = std::min(start, maxBack);
    const float* ch0 = buffer.getReadPointer(0);
    for (int offset = 0; offset < searchBack; ++offset)
    {
        const int idx = start - offset;
        if (idx <= 0)
            break;
        if ((ch0[idx] >= 0.0f && ch0[idx - 1] <= 0.0f) ||
            (ch0[idx] <= 0.0f && ch0[idx - 1] >= 0.0f))
        {
            start = idx;
            break;
        }
    }

    return start;
}

bool AudioTrimmer::atomicWriteFile(const juce::File& targetFile,
                                   const void* data,
                                   size_t numBytes,
                                   juce::String& errorOut)
{
    auto parent = targetFile.getParentDirectory();
    if (!parent.exists())
        parent.createDirectory();

    auto tempFile = parent.getNonexistentChildFile(".snapkey_tmp_" + targetFile.getFileNameWithoutExtension(),
                                                   targetFile.getFileExtension(), false);

    {
        juce::FileOutputStream out(tempFile);
        if (!out.openedOk())
        {
            errorOut = "Could not open temporary file for writing.";
            return false;
        }
        if (!out.write(data, numBytes))
        {
            errorOut = "Failed writing trimmed audio data.";
            tempFile.deleteFile();
            return false;
        }
        out.flush();
    }

    if (targetFile.existsAsFile())
    {
        if (!tempFile.replaceFileIn(targetFile))
        {
            tempFile.deleteFile();
            errorOut = "Could not replace target file (is it locked by another app?).";
            return false;
        }
    }
    else if (!tempFile.moveFileTo(targetFile))
    {
        tempFile.deleteFile();
        errorOut = "Could not write target file.";
        return false;
    }

    return true;
}

bool AudioTrimmer::restoreOriginalInPlace(const juce::File& targetFile,
                                          const juce::MemoryBlock& originalBytes,
                                          juce::String& errorOut)
{
    if (originalBytes.getSize() == 0)
    {
        errorOut = "No original backup in memory.";
        return false;
    }

    return atomicWriteFile(targetFile, originalBytes.getData(), originalBytes.getSize(), errorOut);
}

TrimResult AudioTrimmer::writeSampleAccurateWav(const juce::File& outFile,
                                                const juce::AudioBuffer<float>& decodedOriginal,
                                                double sampleRate,
                                                int bitsPerSample,
                                                int trimSample,
                                                bool isCacheWav)
{
    TrimResult res;
    const int totalSamples = decodedOriginal.getNumSamples();
    const int numChannels = decodedOriginal.getNumChannels();
    if (totalSamples <= 0 || numChannels <= 0 || sampleRate <= 0.0)
    {
        res.message = "Invalid audio buffer.";
        return res;
    }

    const int start = std::clamp(trimSample, 0, std::max(0, totalSamples - 1));
    const int remaining = totalSamples - start;
    if (remaining <= 0)
    {
        res.message = "Trim point is past end of file.";
        return res;
    }

    // Copy trimmed audio and apply a tiny 0.5 ms micro-fade-in to guarantee zero click
    juce::AudioBuffer<float> trimmed(numChannels, remaining);
    for (int ch = 0; ch < numChannels; ++ch)
        trimmed.copyFrom(ch, 0, decodedOriginal, ch, start, remaining);

    if (start > 0)
    {
        const int fadeLen = std::min(remaining, std::max(1, static_cast<int>(std::round(sampleRate * 0.0005))));
        for (int ch = 0; ch < numChannels; ++ch)
        {
            float* ptr = trimmed.getWritePointer(ch);
            for (int i = 0; i < fadeLen; ++i)
                ptr[i] *= static_cast<float>(i) / static_cast<float>(fadeLen);
        }
    }

    auto parent = outFile.getParentDirectory();
    if (!parent.exists())
        parent.createDirectory();

    auto tempFile = parent.getNonexistentChildFile(".snapkey_tmp_" + outFile.getFileNameWithoutExtension(),
                                                   ".wav", false);

    juce::WavAudioFormat wavFormat;
    const int outBits = (bitsPerSample == 16 || bitsPerSample == 24 || bitsPerSample == 32) ? bitsPerSample : 24;

    bool writeOk = false;
    {
        auto outStream = std::make_unique<juce::FileOutputStream>(tempFile);
        if (!outStream->openedOk())
        {
            res.message = "Could not create temp WAV file.";
            return res;
        }

        std::unique_ptr<juce::AudioFormatWriter> writer(
            wavFormat.createWriterFor(outStream.get(), sampleRate,
                                      static_cast<unsigned int>(numChannels), outBits, {}, 0));
        if (writer == nullptr)
        {
            res.message = "Could not create WAV writer.";
            tempFile.deleteFile();
            return res;
        }

        outStream.release(); // writer now owns outStream
        writeOk = writer->writeFromAudioSampleBuffer(trimmed, 0, remaining);
    }

    if (!writeOk)
    {
        tempFile.deleteFile();
        res.message = "Failed writing trimmed WAV audio.";
        return res;
    }

    juce::File finalOutFile = outFile;
    if (outFile.existsAsFile())
    {
        if (!tempFile.replaceFileIn(outFile))
        {
            if (isCacheWav)
            {
                auto fallback = outFile.getParentDirectory().getNonexistentChildFile(
                    outFile.getFileNameWithoutExtension(), ".wav", false);
                if (tempFile.moveFileTo(fallback))
                {
                    finalOutFile = fallback;
                }
                else
                {
                    tempFile.deleteFile();
                    res.message = "Could not save cached WAV file.";
                    return res;
                }
            }
            else
            {
                tempFile.deleteFile();
                res.message = "Could not replace output file (is it locked by your DAW?).";
                return res;
            }
        }
    }
    else if (!tempFile.moveFileTo(outFile))
    {
        tempFile.deleteFile();
        res.message = "Could not save output WAV file.";
        return res;
    }

    res.success = true;
    res.trimmedSamples = start;
    res.trimmedMs = (static_cast<double>(start) / sampleRate) * 1000.0;
    res.outputFile = finalOutFile;
    res.convertedToWav = isCacheWav;
    res.message = isCacheWav
        ? ("Trimmed " + juce::String(res.trimmedMs, 1) + " ms (exact WAV, 0 ms tail)")
        : ("Trimmed " + juce::String(res.trimmedMs, 1) + " ms in-place (sample-accurate)");
    return res;
}

TrimResult AudioTrimmer::trimPcmInPlace(const juce::File& targetFile,
                                        const juce::AudioBuffer<float>& decodedOriginal,
                                        double sampleRate,
                                        int bitsPerSample,
                                        int trimSample)
{
    const auto ext = targetFile.getFileExtension().toLowerCase();
    if (ext == ".wav")
        return writeSampleAccurateWav(targetFile, decodedOriginal, sampleRate, bitsPerSample, trimSample, false);

    TrimResult res;
    const int totalSamples = decodedOriginal.getNumSamples();
    const int numChannels = decodedOriginal.getNumChannels();
    if (totalSamples <= 0 || numChannels <= 0 || sampleRate <= 0.0)
    {
        res.message = "Invalid audio buffer.";
        return res;
    }

    const int start = std::clamp(trimSample, 0, std::max(0, totalSamples - 1));
    const int remaining = totalSamples - start;
    if (remaining <= 0)
    {
        res.message = "Trim point is past end of file.";
        return res;
    }

    std::unique_ptr<juce::AudioFormat> format;
    if (ext == ".aiff" || ext == ".aif")
        format = std::make_unique<juce::AiffAudioFormat>();
    else if (ext == ".flac")
        format = std::make_unique<juce::FlacAudioFormat>();
    else
    {
        res.message = "Unsupported format for in-place trim: " + ext;
        return res;
    }

    juce::AudioBuffer<float> trimmed(numChannels, remaining);
    for (int ch = 0; ch < numChannels; ++ch)
        trimmed.copyFrom(ch, 0, decodedOriginal, ch, start, remaining);

    if (start > 0)
    {
        const int fadeLen = std::min(remaining, std::max(1, static_cast<int>(std::round(sampleRate * 0.0005))));
        for (int ch = 0; ch < numChannels; ++ch)
        {
            float* ptr = trimmed.getWritePointer(ch);
            for (int i = 0; i < fadeLen; ++i)
                ptr[i] *= static_cast<float>(i) / static_cast<float>(fadeLen);
        }
    }

    auto tempFile = targetFile.getParentDirectory().getNonexistentChildFile(
        ".snapkey_tmp_" + targetFile.getFileNameWithoutExtension(), ext, false);

    const int outBits = (bitsPerSample == 16 || bitsPerSample == 24 || bitsPerSample == 32) ? bitsPerSample : 24;
    bool writeOk = false;
    {
        auto outStream = std::make_unique<juce::FileOutputStream>(tempFile);
        if (!outStream->openedOk())
        {
            res.message = "Could not create temp file.";
            return res;
        }

        std::unique_ptr<juce::AudioFormatWriter> writer(
            format->createWriterFor(outStream.get(), sampleRate,
                                    static_cast<unsigned int>(numChannels), outBits, {}, 0));
        if (writer == nullptr)
        {
            res.message = "Could not create audio writer for " + ext;
            tempFile.deleteFile();
            return res;
        }

        outStream.release();
        writeOk = writer->writeFromAudioSampleBuffer(trimmed, 0, remaining);
    }

    if (!writeOk)
    {
        tempFile.deleteFile();
        res.message = "Failed writing trimmed PCM audio.";
        return res;
    }

    if (!tempFile.replaceFileIn(targetFile))
    {
        tempFile.deleteFile();
        res.message = "Could not replace target file (is it locked by another app?).";
        return res;
    }

    res.success = true;
    res.trimmedSamples = start;
    res.trimmedMs = (static_cast<double>(start) / sampleRate) * 1000.0;
    res.outputFile = targetFile;
    res.message = "Trimmed " + juce::String(res.trimmedMs, 1) + " ms in-place (sample-accurate)";
    return res;
}

TrimResult AudioTrimmer::trimFileInPlace(const juce::File& targetFile,
                                         const juce::MemoryBlock& /*originalBytes*/,
                                         const juce::AudioBuffer<float>& decodedOriginal,
                                         double sampleRate,
                                         int bitsPerSample,
                                         int trimSample)
{
    if (trimSample <= 0)
    {
        TrimResult res;
        res.success = true;
        res.outputFile = targetFile;
        res.message = "No leading silence to trim.";
        return res;
    }

    const auto ext = targetFile.getFileExtension().toLowerCase();
    if (ext == ".mp3" || ext == ".ogg")
    {
        // Exact sample-accurate trim: write 24-bit WAV into per-user, per-source-path cache dir
        // so the DAW clip keeps the clean "<stem>.wav" name without collisions across folders.
        const auto pathHash = juce::String::toHexString(targetFile.getFullPathName().hashCode64());
        const auto cacheWav = getCacheDirectory()
                                  .getChildFile(pathHash)
                                  .getChildFile(targetFile.getFileNameWithoutExtension() + ".wav");
        return writeSampleAccurateWav(cacheWav, decodedOriginal, sampleRate, 24, trimSample, true);
    }

    return trimPcmInPlace(targetFile, decodedOriginal, sampleRate, bitsPerSample, trimSample);
}

} // namespace snapkey
