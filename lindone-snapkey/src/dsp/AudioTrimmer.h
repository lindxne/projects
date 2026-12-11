#pragma once

#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_core/juce_core.h>

namespace snapkey
{

struct TrimResult
{
    bool success = false;
    int trimmedSamples = 0;
    double trimmedMs = 0.0;
    juce::File outputFile;
    bool convertedToWav = false;
    juce::String message;
};

class AudioTrimmer
{
public:
    // Detects the sample index where the first real musical transient begins.
    // Ignores MP3 MDCT pre-echo and stray single-sample clicks using a 2-block sustained
    // peak check against thresholdDb, backs up by preRollMs, and snaps to nearest zero-crossing.
    static int detectStartSample(const juce::AudioBuffer<float>& buffer,
                                 double sampleRate,
                                 float thresholdDb = -18.0f,
                                 float preRollMs = 1.0f);

    // Sample-accurate trim (0.0 ms leading silence):
    // - WAV / AIFF / FLAC: rewrites targetFile atomically in-place (lossless, sample-accurate).
    // - MP3 / OGG: writes a sample-accurate 24-bit WAV to Snapkey's cache directory
    //   (<temp>/LindoneSnapkey/<name>.wav) so there is zero MP3 frame/decoder delay
    //   and zero duplicate files in the user's beats folder.
    static TrimResult trimFileInPlace(const juce::File& targetFile,
                                      const juce::MemoryBlock& originalBytes,
                                      const juce::AudioBuffer<float>& decodedOriginal,
                                      double sampleRate,
                                      int bitsPerSample,
                                      int trimSample);

    // Restores originalBytes atomically to targetFile.
    static bool restoreOriginalInPlace(const juce::File& targetFile,
                                       const juce::MemoryBlock& originalBytes,
                                       juce::String& errorOut);

    // Atomically replaces targetFile with data (writes temp file in same dir, then moves).
    static bool atomicWriteFile(const juce::File& targetFile,
                                const void* data,
                                size_t numBytes,
                                juce::String& errorOut);

    // Cache directory for sample-accurate WAV exports of MP3/OGG beats.
    static juce::File getCacheDirectory();

private:
    static TrimResult writeSampleAccurateWav(const juce::File& outFile,
                                             const juce::AudioBuffer<float>& decodedOriginal,
                                             double sampleRate,
                                             int bitsPerSample,
                                             int trimSample,
                                             bool isCacheWav);

    static TrimResult trimPcmInPlace(const juce::File& targetFile,
                                     const juce::AudioBuffer<float>& decodedOriginal,
                                     double sampleRate,
                                     int bitsPerSample,
                                     int trimSample);
};

} // namespace snapkey
