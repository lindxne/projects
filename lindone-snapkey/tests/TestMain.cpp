#include <juce_core/juce_core.h>
#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_audio_formats/juce_audio_formats.h>
#include "dsp/KeyDetector.h"
#include "dsp/BpmDetector.h"
#include "dsp/AudioTrimmer.h"
#include <iostream>
#include <cmath>
#include <vector>

namespace
{

double midiToHz(int midiNote)
{
    return 440.0 * std::pow(2.0, (midiNote - 69) / 12.0);
}

// Synthesizes a warm multi-harmonic chord progression
juce::AudioBuffer<float> synthesizeProgression(const std::vector<std::vector<int>>& chords,
                                               double secondsPerChord,
                                               double sampleRate)
{
    const int samplesPerChord = static_cast<int>(secondsPerChord * sampleRate);
    const int totalSamples = samplesPerChord * static_cast<int>(chords.size());
    juce::AudioBuffer<float> buf(2, totalSamples);
    buf.clear();

    for (size_t c = 0; c < chords.size(); ++c)
    {
        const int offset = static_cast<int>(c) * samplesPerChord;
        for (int note : chords[c])
        {
            const double f0 = midiToHz(note);
            for (int i = 0; i < samplesPerChord; ++i)
            {
                const double t = static_cast<double>(i) / sampleRate;
                const float env = std::min(1.0f, static_cast<float>(i) / 441.0f)
                                * std::min(1.0f, static_cast<float>(samplesPerChord - i) / 441.0f);
                const float val = env * 0.12f * (
                    static_cast<float>(std::sin(2.0 * juce::MathConstants<double>::pi * f0 * t)) +
                    0.45f * static_cast<float>(std::sin(2.0 * juce::MathConstants<double>::pi * 2.0 * f0 * t)) +
                    0.20f * static_cast<float>(std::sin(2.0 * juce::MathConstants<double>::pi * 3.0 * f0 * t))
                );
                buf.addSample(0, offset + i, val);
                buf.addSample(1, offset + i, val);
            }
        }
    }

    return buf;
}

bool testKeyDetection()
{
    constexpr double sr = 44100.0;

    // 1. C Major: C - F - G - C
    {
        auto buf = synthesizeProgression({
            { 48, 60, 64, 67 },
            { 53, 60, 65, 69 },
            { 55, 59, 62, 67 },
            { 48, 60, 64, 67 }
        }, 1.0, sr);
        auto res = snapkey::KeyDetector::analyzeBuffer(buf, sr);
        std::cout << "[KeyTest C Major] detected: " << res.keyName << " (" << res.camelot << ", conf=" << res.confidence << ")\n";
        if (!res.valid || res.root != 0 || res.isMinor)
        {
            std::cerr << "FAIL: Expected C Major, got " << res.keyName << "\n";
            return false;
        }
    }

    // 2. A Minor: Am - Dm - E - Am
    {
        auto buf = synthesizeProgression({
            { 45, 57, 60, 64 },
            { 50, 57, 62, 65 },
            { 52, 56, 59, 64 },
            { 45, 57, 60, 64 }
        }, 1.0, sr);
        auto res = snapkey::KeyDetector::analyzeBuffer(buf, sr);
        std::cout << "[KeyTest A Minor] detected: " << res.keyName << " (" << res.camelot << ", conf=" << res.confidence << ")\n";
        if (!res.valid || res.root != 9 || !res.isMinor)
        {
            std::cerr << "FAIL: Expected A Minor, got " << res.keyName << "\n";
            return false;
        }
    }

    // 3. F# Minor: F#m - Bm - C#m - F#m
    {
        auto buf = synthesizeProgression({
            { 42, 54, 57, 61 },
            { 47, 54, 59, 62 },
            { 49, 56, 61, 64 },
            { 42, 54, 57, 61 }
        }, 1.0, sr);
        auto res = snapkey::KeyDetector::analyzeBuffer(buf, sr);
        std::cout << "[KeyTest F# Minor] detected: " << res.keyName << " (" << res.camelot << ", conf=" << res.confidence << ")\n";
        if (!res.valid || res.root != 6 || !res.isMinor)
        {
            std::cerr << "FAIL: Expected F# Minor, got " << res.keyName << "\n";
            return false;
        }
    }

    // 4. Eb Major: Eb - Ab - Bb - Eb
    {
        auto buf = synthesizeProgression({
            { 51, 63, 67, 70 },
            { 56, 63, 68, 72 },
            { 58, 62, 65, 70 },
            { 51, 63, 67, 70 }
        }, 1.0, sr);
        auto res = snapkey::KeyDetector::analyzeBuffer(buf, sr);
        std::cout << "[KeyTest Eb Major] detected: " << res.keyName << " (" << res.camelot << ", conf=" << res.confidence << ")\n";
        if (!res.valid || res.root != 3 || res.isMinor)
        {
            std::cerr << "FAIL: Expected Eb Major, got " << res.keyName << "\n";
            return false;
        }
    }

    // 5. Live stream key detection
    {
        auto buf = synthesizeProgression({
            { 48, 60, 64, 67 },
            { 53, 60, 65, 69 },
            { 55, 59, 62, 67 },
            { 48, 60, 64, 67 }
        }, 0.8, sr);

        snapkey::KeyDetector live;
        live.prepareLive(sr);

        const int blockSize = 512;
        juce::AudioBuffer<float> block(2, blockSize);
        for (int pos = 0; pos + blockSize <= buf.getNumSamples(); pos += blockSize)
        {
            block.copyFrom(0, 0, buf, 0, pos, blockSize);
            block.copyFrom(1, 0, buf, 1, pos, blockSize);
            live.pushLiveAudio(block);
            live.processLivePending();
        }
        auto res = live.getLiveResult();
        std::cout << "[KeyTest Live C Major] detected: " << res.keyName << "\n";
        if (!res.valid || res.root != 0 || res.isMinor)
        {
            std::cerr << "FAIL: Live expected C Major, got " << res.keyName << "\n";
            return false;
        }
    }

    return true;
}

bool testBpmDetection()
{
    constexpr double sr = 44100.0;
    const int totalSamples = static_cast<int>(sr * 8.0);
    juce::AudioBuffer<float> buf(2, totalSamples);
    buf.clear();

    // 120 BPM -> pulse every 0.5 seconds
    const int beatPeriod = static_cast<int>(sr * 0.5);
    for (int b = 0; b * beatPeriod < totalSamples; ++b)
    {
        const int start = b * beatPeriod;
        const int len = std::min(static_cast<int>(sr * 0.08), totalSamples - start);
        for (int i = 0; i < len; ++i)
        {
            const float env = std::exp(-static_cast<float>(i) / 600.0f);
            const float s = env * 0.8f * std::sin(2.0f * juce::MathConstants<float>::pi * 80.0f * static_cast<float>(i) / static_cast<float>(sr));
            buf.setSample(0, start + i, s);
            buf.setSample(1, start + i, s);
        }
    }

    const float bpm = snapkey::BpmDetector::estimateBpm(buf, sr);
    std::cout << "[BpmTest 120 BPM] detected: " << bpm << " BPM\n";
    if (std::abs(bpm - 120.0f) > 3.0f)
    {
        std::cerr << "FAIL: Expected ~120 BPM, got " << bpm << "\n";
        return false;
    }
    return true;
}

bool testWavInPlaceTrim()
{
    constexpr double sr = 44100.0;
    const int silenceSamples = static_cast<int>(sr * 0.30); // 300 ms
    const int toneSamples = static_cast<int>(sr * 1.0);
    juce::AudioBuffer<float> buf(2, silenceSamples + toneSamples);
    buf.clear();

    for (int i = 0; i < toneSamples; ++i)
    {
        const float s = 0.6f * std::sin(2.0f * juce::MathConstants<float>::pi * 440.0f * static_cast<float>(i) / static_cast<float>(sr));
        buf.setSample(0, silenceSamples + i, s);
        buf.setSample(1, silenceSamples + i, s);
    }

    auto tempDir = juce::File::getSpecialLocation(juce::File::tempDirectory)
                       .getChildFile("lindone_snapkey_wav_test_" + juce::String::toHexString(juce::Random::getSystemRandom().nextInt()));
    tempDir.createDirectory();
    auto wavFile = tempDir.getChildFile("beat.wav");

    {
        juce::WavAudioFormat wav;
        auto stream = std::make_unique<juce::FileOutputStream>(wavFile);
        std::unique_ptr<juce::AudioFormatWriter> writer(wav.createWriterFor(stream.get(), sr, 2, 16, {}, 0));
        stream.release();
        writer->writeFromAudioSampleBuffer(buf, 0, buf.getNumSamples());
    }

    juce::MemoryBlock originalBytes;
    wavFile.loadFileAsData(originalBytes);

    const int detected = snapkey::AudioTrimmer::detectStartSample(buf, sr, -40.0f, 2.0f);
    const double detectedMs = (static_cast<double>(detected) / sr) * 1000.0;
    std::cout << "[WavTrimTest] detected start: " << detectedMs << " ms\n";
    if (std::abs(detectedMs - 298.0) > 10.0)
    {
        std::cerr << "FAIL: Expected ~298ms start, got " << detectedMs << " ms\n";
        tempDir.deleteRecursively();
        return false;
    }

    auto res = snapkey::AudioTrimmer::trimFileInPlace(wavFile, originalBytes, buf, sr, 16, detected);
    if (!res.success)
    {
        std::cerr << "FAIL: trimFileInPlace failed: " << res.message << "\n";
        tempDir.deleteRecursively();
        return false;
    }

    // Verify NO duplicate files exist in tempDir
    auto files = tempDir.findChildFiles(juce::File::findFiles, false);
    if (files.size() != 1 || files[0] != wavFile)
    {
        std::cerr << "FAIL: Expected exactly 1 file in dir (no duplicates), found " << files.size() << "\n";
        tempDir.deleteRecursively();
        return false;
    }

    // Verify trimmed WAV starts almost immediately
    juce::AudioFormatManager fm;
    fm.registerBasicFormats();
    {
        std::unique_ptr<juce::AudioFormatReader> reader(fm.createReaderFor(wavFile));
        juce::AudioBuffer<float> trimmedBuf(static_cast<int>(reader->numChannels), static_cast<int>(reader->lengthInSamples));
        reader->read(&trimmedBuf, 0, trimmedBuf.getNumSamples(), 0, true, true);
        const int postStart = snapkey::AudioTrimmer::detectStartSample(trimmedBuf, reader->sampleRate, -40.0f, 0.0f);
        const double postMs = (static_cast<double>(postStart) / reader->sampleRate) * 1000.0;
        std::cout << "[WavTrimTest] post-trim leading silence: " << postMs << " ms\n";
        if (postMs > 6.0)
        {
            std::cerr << "FAIL: Post-trim silence too long: " << postMs << " ms\n";
            tempDir.deleteRecursively();
            return false;
        }
    }

    // Verify Restore Original
    juce::String err;
    if (!snapkey::AudioTrimmer::restoreOriginalInPlace(wavFile, originalBytes, err))
    {
        std::cerr << "FAIL: restoreOriginalInPlace failed: " << err << "\n";
        tempDir.deleteRecursively();
        return false;
    }
    juce::MemoryBlock restoredBytes;
    wavFile.loadFileAsData(restoredBytes);
    if (restoredBytes != originalBytes)
    {
        std::cerr << "FAIL: Restored WAV bytes do not match original!\n";
        tempDir.deleteRecursively();
        return false;
    }

    tempDir.deleteRecursively();
    return true;
}

bool testMp3InPlaceTrim()
{
    auto tempDir = juce::File::getSpecialLocation(juce::File::tempDirectory)
                       .getChildFile("lindone_snapkey_mp3_test_" + juce::String::toHexString(juce::Random::getSystemRandom().nextInt()));
    tempDir.createDirectory();
    auto wavSrc = tempDir.getChildFile("src.wav");
    auto mp3File = tempDir.getChildFile("yt_beat.mp3");

    constexpr double sr = 44100.0;
    const int silenceSamples = static_cast<int>(sr * 0.50); // 500 ms YouTube tail
    const int toneSamples = static_cast<int>(sr * 2.0);
    juce::AudioBuffer<float> buf(2, silenceSamples + toneSamples);
    buf.clear();
    for (int i = 0; i < toneSamples; ++i)
    {
        const float s = 0.55f * std::sin(2.0f * juce::MathConstants<float>::pi * 220.0f * static_cast<float>(i) / static_cast<float>(sr));
        buf.setSample(0, silenceSamples + i, s);
        buf.setSample(1, silenceSamples + i, s);
    }

    {
        juce::WavAudioFormat wav;
        auto stream = std::make_unique<juce::FileOutputStream>(wavSrc);
        std::unique_ptr<juce::AudioFormatWriter> writer(wav.createWriterFor(stream.get(), sr, 2, 16, {}, 0));
        stream.release();
        writer->writeFromAudioSampleBuffer(buf, 0, buf.getNumSamples());
    }

    // Encode to real MP3 using ffmpeg if available
    juce::ChildProcess proc;
    const bool launched = proc.start(juce::StringArray {
        "ffmpeg", "-y", "-v", "error",
        "-i", wavSrc.getFullPathName(),
        "-b:a", "192k",
        mp3File.getFullPathName()
    });
    if (!launched || !proc.waitForProcessToFinish(15000) || proc.getExitCode() != 0 || !mp3File.existsAsFile())
    {
        std::cout << "[Mp3TrimTest] ffmpeg not available on this runner — skipping live MP3 encode check.\n";
        tempDir.deleteRecursively();
        return true;
    }

    wavSrc.deleteFile(); // Leave ONLY yt_beat.mp3 in tempDir

    juce::MemoryBlock originalBytes;
    mp3File.loadFileAsData(originalBytes);

    juce::AudioFormatManager fm;
    fm.registerBasicFormats();

    juce::AudioBuffer<float> decoded;
    double mp3Sr = 44100.0;
    {
        std::unique_ptr<juce::AudioFormatReader> reader(fm.createReaderFor(mp3File));
        if (reader == nullptr)
        {
            std::cerr << "FAIL: JUCE could not decode generated MP3!\n";
            tempDir.deleteRecursively();
            return false;
        }
        mp3Sr = reader->sampleRate;
        decoded.setSize(static_cast<int>(reader->numChannels), static_cast<int>(reader->lengthInSamples));
        reader->read(&decoded, 0, decoded.getNumSamples(), 0, true, true);
    }

    const int detected = snapkey::AudioTrimmer::detectStartSample(decoded, mp3Sr, -40.0f, 2.0f);
    std::cout << "[Mp3TrimTest] initial MP3 silence: " << (detected / mp3Sr * 1000.0) << " ms\n";

    auto res = snapkey::AudioTrimmer::trimFileInPlace(mp3File, originalBytes, decoded, mp3Sr, 16, detected);
    std::cout << "[Mp3TrimTest] trim result: " << res.message << "\n";
    if (!res.success || res.trimmedMs < 400.0)
    {
        std::cerr << "FAIL: MP3 trim failed or trimmed too little: " << res.message << "\n";
        tempDir.deleteRecursively();
        return false;
    }

    // Confirm ZERO duplicate files in tempDir
    auto files = tempDir.findChildFiles(juce::File::findFiles, false);
    if (files.size() != 1 || files[0] != mp3File)
    {
        std::cerr << "FAIL: Expected exactly 1 MP3 in dir, found " << files.size() << "\n";
        tempDir.deleteRecursively();
        return false;
    }

    // Re-decode trimmed sample-accurate WAV output and confirm leading silence is < 5 ms (0 ms MP3 delay!)
    {
        if (!res.outputFile.existsAsFile() || !res.convertedToWav)
        {
            std::cerr << "FAIL: Expected sample-accurate WAV output file for MP3 trim!\n";
            tempDir.deleteRecursively();
            return false;
        }
        std::unique_ptr<juce::AudioFormatReader> reader(fm.createReaderFor(res.outputFile));
        if (reader == nullptr)
        {
            std::cerr << "FAIL: Trimmed WAV output could not be decoded!\n";
            tempDir.deleteRecursively();
            return false;
        }
        juce::AudioBuffer<float> postBuf(static_cast<int>(reader->numChannels), static_cast<int>(reader->lengthInSamples));
        reader->read(&postBuf, 0, postBuf.getNumSamples(), 0, true, true);
        const int postStart = snapkey::AudioTrimmer::detectStartSample(postBuf, reader->sampleRate, -18.0f, 0.0f);
        const double postMs = (static_cast<double>(postStart) / reader->sampleRate) * 1000.0;
        std::cout << "[Mp3TrimTest] post-trim exact WAV leading silence: " << postMs << " ms\n";
        if (postMs > 5.0)
        {
            std::cerr << "FAIL: Post-trim WAV silence still too long: " << postMs << " ms\n";
            res.outputFile.deleteFile();
            tempDir.deleteRecursively();
            return false;
        }
        res.outputFile.deleteFile();
    }

    // Confirm Restore Original
    juce::String err;
    if (!snapkey::AudioTrimmer::restoreOriginalInPlace(mp3File, originalBytes, err))
    {
        std::cerr << "FAIL: MP3 restore failed: " << err << "\n";
        tempDir.deleteRecursively();
        return false;
    }
    juce::MemoryBlock restoredBytes;
    mp3File.loadFileAsData(restoredBytes);
    if (restoredBytes != originalBytes)
    {
        std::cerr << "FAIL: Restored MP3 bytes mismatch!\n";
        tempDir.deleteRecursively();
        return false;
    }

    tempDir.deleteRecursively();
    return true;
}

} // namespace

int main()
{
    bool ok = true;
    ok = testKeyDetection() && ok;
    ok = testBpmDetection() && ok;
    ok = testWavInPlaceTrim() && ok;
    ok = testMp3InPlaceTrim() && ok;

    if (ok)
    {
        std::cout << "\nALL LINDONE SNAPKEY TESTS PASSED!\n";
        return 0;
    }

    std::cerr << "\nSOME TESTS FAILED!\n";
    return 1;
}
