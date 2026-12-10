#include "AudioTrimmer.h"
#include <cmath>
#include <algorithm>
#include <cstring>

namespace snapkey
{

namespace
{
struct MpegFrameInfo
{
    size_t offset = 0;
    size_t length = 0;
    int sampleRate = 0;
    int samplesPerFrame = 0;
    int bitrateBps = 0;
    int mainDataBegin = 0;
    bool isXingOrVbri = false;
};

bool parseMpegFrameHeader(const uint8_t* data, size_t dataSize, size_t pos, MpegFrameInfo& out)
{
    if (pos + 4 > dataSize)
        return false;

    const uint8_t b0 = data[pos];
    const uint8_t b1 = data[pos + 1];
    const uint8_t b2 = data[pos + 2];

    if (b0 != 0xFF || (b1 & 0xE0) != 0xE0)
        return false;

    const int versionId = (b1 >> 3) & 0x03; // 0=2.5, 1=reserved, 2=2, 3=1
    const int layerId   = (b1 >> 1) & 0x03; // 0=reserved, 1=III, 2=II, 3=I
    const int bitrateIdx = (b2 >> 4) & 0x0F;
    const int srIdx      = (b2 >> 2) & 0x03;
    const int padding    = (b2 >> 1) & 0x01;

    if (versionId == 1 || layerId == 0 || bitrateIdx == 0 || bitrateIdx == 15 || srIdx == 3)
        return false;

    static const int kSampleRates[4][3] = {
        { 11025, 12000,  8000 }, // MPEG 2.5 (id 0)
        {     0,     0,     0 }, // reserved (id 1)
        { 22050, 24000, 16000 }, // MPEG 2   (id 2)
        { 44100, 48000, 32000 }  // MPEG 1   (id 3)
    };

    static const int kBitratesMpeg1L3[16] = {
        0, 32, 40, 48, 56, 64, 80, 96, 112, 128, 160, 192, 224, 256, 320, 0
    };
    static const int kBitratesMpeg2L3[16] = {
        0, 8, 16, 24, 32, 40, 48, 56, 64, 80, 96, 112, 128, 144, 160, 0
    };
    static const int kBitratesMpeg1L2[16] = {
        0, 32, 48, 56, 64, 80, 96, 112, 128, 160, 192, 224, 256, 320, 384, 0
    };
    static const int kBitratesMpeg1L1[16] = {
        0, 32, 64, 96, 128, 160, 192, 224, 256, 288, 320, 352, 384, 416, 448, 0
    };
    static const int kBitratesMpeg2L1[16] = {
        0, 32, 48, 56, 64, 80, 96, 112, 128, 144, 160, 176, 192, 224, 256, 0
    };

    const int sr = kSampleRates[versionId][srIdx];
    if (sr <= 0)
        return false;

    int kbps = 0;
    int samplesPerFrame = 0;
    size_t frameLen = 0;

    if (layerId == 1) // Layer III
    {
        kbps = (versionId == 3) ? kBitratesMpeg1L3[bitrateIdx] : kBitratesMpeg2L3[bitrateIdx];
        samplesPerFrame = (versionId == 3) ? 1152 : 576;
        const int coeff = (versionId == 3) ? 144 : 72;
        frameLen = static_cast<size_t>((coeff * kbps * 1000) / sr + padding);
    }
    else if (layerId == 2) // Layer II
    {
        kbps = (versionId == 3) ? kBitratesMpeg1L2[bitrateIdx] : kBitratesMpeg2L3[bitrateIdx];
        samplesPerFrame = 1152;
        frameLen = static_cast<size_t>((144 * kbps * 1000) / sr + padding);
    }
    else // Layer I
    {
        kbps = (versionId == 3) ? kBitratesMpeg1L1[bitrateIdx] : kBitratesMpeg2L1[bitrateIdx];
        samplesPerFrame = 384;
        frameLen = static_cast<size_t>(((12 * kbps * 1000) / sr + padding) * 4);
    }

    if (kbps <= 0 || frameLen < 24 || pos + frameLen > dataSize)
        return false;

    // Check for Xing / Info / VBRI metadata header inside this frame
    bool isMeta = false;
    const size_t scanLimit = std::min(frameLen, static_cast<size_t>(64));
    if (scanLimit >= 8)
    {
        const uint8_t* fptr = data + pos;
        for (size_t i = 4; i + 4 <= scanLimit; ++i)
        {
            if ((std::memcmp(fptr + i, "Xing", 4) == 0)
                || (std::memcmp(fptr + i, "Info", 4) == 0)
                || (std::memcmp(fptr + i, "VBRI", 4) == 0))
            {
                isMeta = true;
                break;
            }
        }
    }

    int mainDataBegin = 0;
    if (layerId == 1)
    {
        const bool hasCrc = (b1 & 0x01) == 0;
        const size_t sideOff = pos + (hasCrc ? 6u : 4u);
        if (sideOff + 2 <= pos + frameLen)
        {
            if (versionId == 3) // MPEG-1 Layer III: 9-bit main_data_begin
                mainDataBegin = (static_cast<int>(data[sideOff]) << 1) | ((data[sideOff + 1] >> 7) & 0x01);
            else // MPEG-2 / 2.5 Layer III: 8-bit main_data_begin
                mainDataBegin = static_cast<int>(data[sideOff]);
        }
    }

    out.offset = pos;
    out.length = frameLen;
    out.sampleRate = sr;
    out.samplesPerFrame = samplesPerFrame;
    out.bitrateBps = kbps * 1000;
    out.mainDataBegin = mainDataBegin;
    out.isXingOrVbri = isMeta;
    return true;
}

size_t getId3v2Size(const uint8_t* data, size_t dataSize)
{
    if (dataSize < 10)
        return 0;
    if (data[0] != 'I' || data[1] != 'D' || data[2] != '3')
        return 0;

    const uint8_t flags = data[5];
    const size_t tagSize = (static_cast<size_t>(data[6] & 0x7F) << 21)
                         | (static_cast<size_t>(data[7] & 0x7F) << 14)
                         | (static_cast<size_t>(data[8] & 0x7F) << 7)
                         |  static_cast<size_t>(data[9] & 0x7F);
    const size_t total = 10 + tagSize + ((flags & 0x10) ? 10 : 0);
    return std::min(total, dataSize);
}

juce::File makeHiddenTempFile(const juce::File& targetFile)
{
    const auto randHex = juce::String::toHexString(juce::Random::getSystemRandom().nextInt64());
    return targetFile.getParentDirectory().getChildFile(
        ".lindone_snapkey_tmp_" + randHex + targetFile.getFileExtension());
}
} // namespace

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

    int detected = 0;
    bool found = false;

    for (int i = 0; i < numSamples; i += winSamples)
    {
        const int end = std::min(numSamples, i + winSamples);
        float blockPeak = 0.0f;
        for (int ch = 0; ch < numChannels; ++ch)
        {
            const float* ptr = buffer.getReadPointer(ch);
            for (int s = i; s < end; ++s)
                blockPeak = std::max(blockPeak, std::abs(ptr[s]));
        }

        if (blockPeak >= thresholdLin)
        {
            // Refine to the exact first sample inside this 2ms block crossing threshold
            detected = i;
            for (int s = i; s < end; ++s)
            {
                float samplePeak = 0.0f;
                for (int ch = 0; ch < numChannels; ++ch)
                    samplePeak = std::max(samplePeak, std::abs(buffer.getSample(ch, s)));
                if (samplePeak >= thresholdLin)
                {
                    detected = s;
                    break;
                }
            }
            found = true;
            break;
        }
    }

    if (!found)
        return 0;

    const int preRollSamples = std::max(0, static_cast<int>(std::round(sampleRate * (preRollMs / 1000.0))));
    int start = std::max(0, detected - preRollSamples);

    // Snap backward up to 2ms to nearest zero-crossing on channel 0 for click-free trim
    const int searchBack = std::min(start, winSamples);
    const float* ch0 = buffer.getReadPointer(0);
    for (int s = start; s > start - searchBack && s > 0; --s)
    {
        if ((ch0[s] >= 0.0f && ch0[s - 1] <= 0.0f) || (ch0[s] <= 0.0f && ch0[s - 1] >= 0.0f))
        {
            start = s;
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
    auto tmpFile = makeHiddenTempFile(targetFile);
    {
        juce::FileOutputStream out(tmpFile);
        if (!out.openedOk())
        {
            errorOut = "Could not open temp file for writing.";
            return false;
        }

        if (!out.write(data, numBytes))
        {
            out.flush();
            tmpFile.deleteFile();
            errorOut = "Failed writing trimmed audio data.";
            return false;
        }
        out.flush();
    }

    const bool replaced = targetFile.existsAsFile()
                              ? tmpFile.replaceFileIn(targetFile)
                              : tmpFile.moveFileTo(targetFile);
    if (!replaced)
    {
        if (targetFile.existsAsFile())
            tmpFile.deleteFile();
        errorOut = "Cannot overwrite file (it may be open/locked by your DAW).";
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

TrimResult AudioTrimmer::trimMp3InPlace(const juce::File& targetFile,
                                        const juce::MemoryBlock& originalBytes,
                                        double sampleRate,
                                        int trimSample)
{
    TrimResult res;
    const auto* data = static_cast<const uint8_t*>(originalBytes.getData());
    const size_t dataSize = originalBytes.getSize();

    if (data == nullptr || dataSize < 64)
    {
        res.message = "Empty or invalid MP3 file.";
        return res;
    }

    const size_t id3Size = getId3v2Size(data, dataSize);

    // Find first valid MPEG frame (confirming sync on next frame if possible)
    size_t scanPos = id3Size;
    std::vector<MpegFrameInfo> frames;
    frames.reserve(4096);

    while (scanPos + 4 <= dataSize)
    {
        MpegFrameInfo info;
        if (parseMpegFrameHeader(data, dataSize, scanPos, info))
        {
            // Confirm next frame header (or EOF / ID3v1 TAG) when starting out
            if (frames.empty() && scanPos + info.length + 4 <= dataSize)
            {
                MpegFrameInfo nextInfo;
                const bool nextValid = parseMpegFrameHeader(data, dataSize, scanPos + info.length, nextInfo);
                const bool isId3v1 = std::memcmp(data + scanPos + info.length, "TAG", 3) == 0;
                if (!nextValid && !isId3v1)
                {
                    ++scanPos;
                    continue;
                }
            }

            frames.push_back(info);
            scanPos += info.length;
        }
        else
        {
            // Stop at ID3v1 trailer if we already parsed audio frames
            if (!frames.empty() && scanPos + 3 <= dataSize && std::memcmp(data + scanPos, "TAG", 3) == 0)
                break;

            if (frames.empty())
                ++scanPos;
            else
                break;
        }
    }

    if (frames.empty())
    {
        res.message = "Could not parse MPEG frames in MP3.";
        return res;
    }

    size_t firstAudioFrameIdx = 0;
    if (frames[0].isXingOrVbri && frames.size() > 1)
        firstAudioFrameIdx = 1;

    const int spf = frames[firstAudioFrameIdx].samplesPerFrame;
    const double mp3Sr = frames[firstAudioFrameIdx].sampleRate > 0
                             ? static_cast<double>(frames[firstAudioFrameIdx].sampleRate)
                             : sampleRate;

    // Leave a tiny safety margin (~half a frame) so bit-reservoir / decoder delay never clips the first kick
    const int safeTrimSamples = std::max(0, trimSample - (spf / 3));
    const int framesToDrop = safeTrimSamples / spf;

    if (framesToDrop <= 0)
    {
        res.success = true;
        res.trimmedSamples = 0;
        res.trimmedMs = 0.0;
        res.message = "Already starts on beat (no leading silence to trim).";
        return res;
    }

    size_t cutFrameIdx = firstAudioFrameIdx + static_cast<size_t>(framesToDrop);
    if (cutFrameIdx >= frames.size())
    {
        res.message = "Trim point exceeds audio length.";
        return res;
    }

    // Back up to a frame with main_data_begin == 0 so decoders never mute the onset due to missing bit reservoir
    while (cutFrameIdx > firstAudioFrameIdx && frames[cutFrameIdx].mainDataBegin > 0)
        --cutFrameIdx;

    const int actualFramesDropped = static_cast<int>(cutFrameIdx - firstAudioFrameIdx);
    if (actualFramesDropped <= 0)
    {
        res.success = true;
        res.trimmedSamples = 0;
        res.trimmedMs = 0.0;
        res.message = "Already starts on beat (no self-contained silent frames to trim).";
        return res;
    }

    const size_t cutByteOffset = frames[cutFrameIdx].offset;

    const size_t outSize = id3Size + (dataSize - cutByteOffset);
    juce::MemoryBlock outBlock(outSize);
    auto* dst = static_cast<uint8_t*>(outBlock.getData());
    if (id3Size > 0)
        std::memcpy(dst, data, id3Size);
    std::memcpy(dst + id3Size, data + cutByteOffset, dataSize - cutByteOffset);

    juce::String err;
    if (!atomicWriteFile(targetFile, outBlock.getData(), outBlock.getSize(), err))
    {
        res.message = err;
        return res;
    }

    res.success = true;
    res.trimmedSamples = actualFramesDropped * spf;
    res.trimmedMs = (static_cast<double>(res.trimmedSamples) / mp3Sr) * 1000.0;
    res.message = "Trimmed " + juce::String(res.trimmedMs, 1) + " ms in-place (lossless MP3)";
    return res;
}

TrimResult AudioTrimmer::trimPcmInPlace(const juce::File& targetFile,
                                        const juce::AudioBuffer<float>& decodedOriginal,
                                        double sampleRate,
                                        int bitsPerSample,
                                        int trimSample)
{
    TrimResult res;
    const int totalSamples = decodedOriginal.getNumSamples();
    const int numChannels = decodedOriginal.getNumChannels();

    if (trimSample <= 0)
    {
        res.success = true;
        res.trimmedSamples = 0;
        res.trimmedMs = 0.0;
        res.message = "Already starts on beat (no leading silence to trim).";
        return res;
    }

    if (trimSample >= totalSamples)
    {
        res.message = "Trim point exceeds audio length.";
        return res;
    }

    const int remaining = totalSamples - trimSample;
    const auto ext = targetFile.getFileExtension().toLowerCase();

    std::unique_ptr<juce::AudioFormat> format;
    if (ext == ".wav")
        format = std::make_unique<juce::WavAudioFormat>();
    else if (ext == ".aif" || ext == ".aiff")
        format = std::make_unique<juce::AiffAudioFormat>();
    else if (ext == ".flac")
        format = std::make_unique<juce::FlacAudioFormat>();
    else
    {
        res.message = "In-place trimming is supported for MP3, WAV, FLAC, and AIFF.";
        return res;
    }

    auto tmpFile = makeHiddenTempFile(targetFile);
    {
        auto outStream = std::make_unique<juce::FileOutputStream>(tmpFile);
        if (!outStream->openedOk())
        {
            res.message = "Could not open temp file for writing.";
            return res;
        }

        const int bitDepth = (bitsPerSample == 16 || bitsPerSample == 24 || bitsPerSample == 32)
                                 ? bitsPerSample
                                 : 24;

        std::unique_ptr<juce::AudioFormatWriter> writer(
            format->createWriterFor(outStream.get(),
                                    sampleRate,
                                    static_cast<unsigned int>(numChannels),
                                    bitDepth,
                                    {},
                                    0));
        if (writer == nullptr)
        {
            tmpFile.deleteFile();
            res.message = "Could not create audio writer for " + ext;
            return res;
        }
        outStream.release(); // writer now owns outStream

        if (!writer->writeFromAudioSampleBuffer(decodedOriginal, trimSample, remaining))
        {
            writer.reset();
            tmpFile.deleteFile();
            res.message = "Failed writing trimmed audio.";
            return res;
        }
    }

    const bool replaced = targetFile.existsAsFile()
                              ? tmpFile.replaceFileIn(targetFile)
                              : tmpFile.moveFileTo(targetFile);
    if (!replaced)
    {
        if (targetFile.existsAsFile())
            tmpFile.deleteFile();
        res.message = "Cannot overwrite file (it may be open/locked by your DAW).";
        return res;
    }

    res.success = true;
    res.trimmedSamples = trimSample;
    res.trimmedMs = (static_cast<double>(trimSample) / sampleRate) * 1000.0;
    res.message = "Trimmed " + juce::String(res.trimmedMs, 1) + " ms in-place";
    return res;
}

TrimResult AudioTrimmer::trimFileInPlace(const juce::File& targetFile,
                                         const juce::MemoryBlock& originalBytes,
                                         const juce::AudioBuffer<float>& decodedOriginal,
                                         double sampleRate,
                                         int bitsPerSample,
                                         int trimSample)
{
    const auto ext = targetFile.getFileExtension().toLowerCase();
    if (ext == ".mp3")
        return trimMp3InPlace(targetFile, originalBytes, sampleRate, trimSample);

    return trimPcmInPlace(targetFile, decodedOriginal, sampleRate, bitsPerSample, trimSample);
}

} // namespace snapkey
