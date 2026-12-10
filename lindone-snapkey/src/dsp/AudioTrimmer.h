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
    juce::String message;
};

class AudioTrimmer
{
public:
    // Detects the sample index where audible audio begins.
    // Scans with a 2 ms peak/RMS window against thresholdDb, backs up by preRollMs,
    // and snaps to the nearest zero-crossing.
    static int detectStartSample(const juce::AudioBuffer<float>& buffer,
                                 double sampleRate,
                                 float thresholdDb = -40.0f,
                                 float preRollMs = 2.0f);

    // Trims leading silence IN-PLACE on targetFile using originalBytes as source.
    // Never creates duplicate files (uses an atomic temp file that replaces targetFile).
    // - MP3: lossless MPEG frame-level trim (preserves ID3v2, skips stale Xing/Info).
    // - WAV / AIFF / FLAC: sample-accurate lossless PCM rewrite in-place.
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

private:
    static TrimResult trimMp3InPlace(const juce::File& targetFile,
                                     const juce::MemoryBlock& originalBytes,
                                     double sampleRate,
                                     int trimSample);

    static TrimResult trimPcmInPlace(const juce::File& targetFile,
                                     const juce::AudioBuffer<float>& decodedOriginal,
                                     double sampleRate,
                                     int bitsPerSample,
                                     int trimSample);
};

} // namespace snapkey
