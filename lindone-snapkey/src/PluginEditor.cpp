#include "PluginEditor.h"

namespace
{
void setButtonActive(juce::TextButton& btn, bool active)
{
    btn.getProperties().set("active", active);
    btn.repaint();
}

// Uppercases key display strings while keeping flat accidentals lowercase ("Bb Major" -> "Bb MAJOR")
juce::String formatKeyUpper(const juce::String& text)
{
    auto out = text.toUpperCase();
    for (int i = 1; i < text.length(); ++i)
    {
        if (text[i] == 'b' && text[i - 1] >= 'A' && text[i - 1] <= 'G')
            out = out.replaceSection(i, 1, "b");
    }
    return out;
}
} // namespace

//==============================================================================
void LindoneSnapkeyEditor::DragToDawHandle::paint(juce::Graphics& g)
{
    const auto r = getLocalBounds().toFloat().reduced(0.5f);
    const float radius = r.getHeight() * 0.5f;

    if (enabled)
    {
        // Soft white glow behind active primary drag pill
        g.setColour(juce::Colours::white.withAlpha(hovered ? 0.30f : 0.18f));
        g.fillRoundedRectangle(r.expanded(1.5f), radius + 1.5f);

        auto fill = hovered ? juce::Colours::white : juce::Colour(0xFFF3F5F9);
        g.setColour(fill);
        g.fillRoundedRectangle(r, radius);

        g.setColour(juce::Colour(0xFF14161B));
        g.setFont(fonts.makeBold(11.5f, 0.12f));
        g.drawText("DRAG BEAT TO DAW  ->", r, juce::Justification::centred);
    }
    else
    {
        juce::ColourGradient grad(
            juce::Colours::white.withAlpha(0.11f), r.getX(), r.getY(),
            juce::Colours::white.withAlpha(0.05f), r.getX(), r.getBottom(),
            false);
        g.setGradientFill(grad);
        g.fillRoundedRectangle(r, radius);

        g.setColour(juce::Colours::white.withAlpha(0.18f));
        g.drawRoundedRectangle(r, radius, 1.0f);

        g.setColour(juce::Colours::white.withAlpha(0.42f));
        g.setFont(fonts.makeMedium(11.0f, 0.10f));
        g.drawText("DROP A BEAT FIRST", r, juce::Justification::centred);
    }
}

void LindoneSnapkeyEditor::DragToDawHandle::mouseDrag(const juce::MouseEvent& e)
{
    if (!enabled || dragStarted || e.getDistanceFromDragStart() < 4)
        return;

    if (getFileToDrag)
    {
        const auto file = getFileToDrag();
        if (file.existsAsFile())
        {
            dragStarted = true;
            juce::DragAndDropContainer::performExternalDragDropOfFiles(
                { file.getFullPathName() }, false, this);
        }
    }
}

//==============================================================================
LindoneSnapkeyEditor::LindoneSnapkeyEditor(LindoneSnapkeyProcessor& p)
    : AudioProcessorEditor(&p), processor(p)
{
    setLookAndFeel(&glassLookAndFeel);
    setSize(620, 504);

    // Header buttons
    openFileButton.getProperties().set("fontSize", 10.5f);
    openFileButton.getProperties().set("kerning", 0.12f);
    openFileButton.onClick = [this] { openFileChooser(); };
    addAndMakeVisible(openFileButton);

    liveModeButton.getProperties().set("fontSize", 10.5f);
    liveModeButton.getProperties().set("kerning", 0.14f);
    liveModeButton.onClick = [this]
    {
        processor.setShowingFileKey(false);
        refreshFromProcessor();
    };
    addAndMakeVisible(liveModeButton);

    resetLiveButton.getProperties().set("fontSize", 10.5f);
    resetLiveButton.getProperties().set("kerning", 0.12f);
    resetLiveButton.onClick = [this]
    {
        processor.getKeyDetector().resetLive();
        processor.setShowingFileKey(false);
        refreshFromProcessor();
    };
    addAndMakeVisible(resetLiveButton);

    // Copy Key button
    copyKeyButton.getProperties().set("fontSize", 10.5f);
    copyKeyButton.getProperties().set("kerning", 0.13f);
    copyKeyButton.onClick = [this]
    {
        if (displayedKey.valid)
        {
            juce::SystemClipboard::copyTextToClipboard(displayedKey.keyName);
            copyKeyButton.setButtonText("COPIED");
            setButtonActive(copyKeyButton, true);
            copyFeedbackTicks = 12;
        }
    };
    addAndMakeVisible(copyKeyButton);

    // Waveform & zoom buttons
    addAndMakeVisible(waveformView);
    waveformView.onTrimSampleChanged = [this](int newSample)
    {
        const juce::ScopedLock sl(processor.getStateLock());
        processor.getBeatState().currentTrimSample = newSample;
    };

    auto setupZoomBtn = [this](juce::TextButton& btn, snapkey::WaveformView::ZoomMode mode)
    {
        btn.getProperties().set("fontSize", 10.0f);
        btn.getProperties().set("kerning", 0.12f);
        btn.onClick = [this, mode]
        {
            waveformView.setZoomMode(mode);
            setButtonActive(zoom2sBtn,   mode == snapkey::WaveformView::ZoomMode::First2Sec);
            setButtonActive(zoom5sBtn,   mode == snapkey::WaveformView::ZoomMode::First5Sec);
            setButtonActive(zoomFullBtn, mode == snapkey::WaveformView::ZoomMode::FullTrack);
        };
        addAndMakeVisible(btn);
    };
    setupZoomBtn(zoom2sBtn, snapkey::WaveformView::ZoomMode::First2Sec);
    setupZoomBtn(zoom5sBtn, snapkey::WaveformView::ZoomMode::First5Sec);
    setupZoomBtn(zoomFullBtn, snapkey::WaveformView::ZoomMode::FullTrack);
    setButtonActive(zoom2sBtn, true);

    // Threshold slider
    thresholdSlider.setSliderStyle(juce::Slider::LinearHorizontal);
    thresholdSlider.setTextBoxStyle(juce::Slider::TextBoxRight, false, 54, 24);
    thresholdSlider.setRange(-50.0, -6.0, 1.0);
    thresholdSlider.setValue(processor.getThresholdDb(), juce::dontSendNotification);
    thresholdSlider.setTextValueSuffix(" dB");
    thresholdSlider.setColour(juce::Slider::textBoxTextColourId, juce::Colour(0xFFF6F8FB));
    thresholdSlider.setColour(juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack);
    thresholdSlider.setColour(juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    thresholdSlider.onValueChange = [this]
    {
        processor.setThresholdDb(static_cast<float>(thresholdSlider.getValue()));
        processor.reDetectStartSample();
        const juce::ScopedLock sl(processor.getStateLock());
        if (processor.getBeatState().hasFile)
            waveformView.setTrimSample(processor.getBeatState().currentTrimSample);
    };
    addAndMakeVisible(thresholdSlider);

    // Auto-trim pill toggle
    autoTrimButton.setClickingTogglesState(true);
    autoTrimButton.setToggleState(processor.getAutoTrim(), juce::dontSendNotification);
    autoTrimButton.getProperties().set("fontSize", 10.0f);
    autoTrimButton.getProperties().set("kerning", 0.12f);
    autoTrimButton.onClick = [this]
    {
        const bool enabled = autoTrimButton.getToggleState();
        processor.setAutoTrim(enabled);
        if (enabled)
        {
            bool needsTrim = false;
            int targetSample = 0;
            {
                const juce::ScopedLock sl(processor.getStateLock());
                const auto& st = processor.getBeatState();
                if (st.hasFile && st.currentTrimSample > 0
                    && (!st.isTrimmed || st.lastTrimmedSample != st.currentTrimSample))
                {
                    needsTrim = true;
                    targetSample = st.currentTrimSample;
                }
            }
            if (needsTrim)
            {
                processor.trimCurrentFileInPlace(targetSample);
                refreshFromProcessor();
            }
        }
    };
    addAndMakeVisible(autoTrimButton);

    // Trim & Restore buttons
    trimButton.getProperties().set("fontSize", 10.5f);
    trimButton.getProperties().set("kerning", 0.12f);
    trimButton.onClick = [this]
    {
        processor.trimCurrentFileInPlace(waveformView.getTrimSample());
        refreshFromProcessor();
    };
    addAndMakeVisible(trimButton);

    restoreButton.getProperties().set("fontSize", 10.5f);
    restoreButton.getProperties().set("kerning", 0.12f);
    restoreButton.onClick = [this]
    {
        processor.restoreOriginalFile();
        refreshFromProcessor();
    };
    addAndMakeVisible(restoreButton);

    // Drag to DAW handle — auto-applies current trim point if not yet trimmed or marker moved
    dragToDawHandle.getFileToDrag = [this]() -> juce::File
    {
        bool needsTrim = false;
        int targetSample = 0;
        {
            const juce::ScopedLock sl(processor.getStateLock());
            const auto& st = processor.getBeatState();
            if (st.hasFile && st.currentTrimSample > 0
                && (!st.isTrimmed || st.lastTrimmedSample != st.currentTrimSample))
            {
                needsTrim = true;
                targetSample = st.currentTrimSample;
            }
        }

        if (needsTrim)
        {
            processor.trimCurrentFileInPlace(targetSample);
            refreshFromProcessor();
        }

        const juce::ScopedLock sl(processor.getStateLock());
        return processor.getBeatState().getFileForDawDrag();
    };
    addAndMakeVisible(dragToDawHandle);

    refreshFromProcessor();
    startTimerHz(12);
}

LindoneSnapkeyEditor::~LindoneSnapkeyEditor()
{
    stopTimer();
    setLookAndFeel(nullptr);
}

bool LindoneSnapkeyEditor::isSupportedAudioFile(const juce::String& path)
{
    const auto ext = juce::File(path).getFileExtension().toLowerCase();
    return ext == ".mp3" || ext == ".wav" || ext == ".flac" || ext == ".aif" || ext == ".aiff" || ext == ".ogg";
}

bool LindoneSnapkeyEditor::isInterestedInFileDrag(const juce::StringArray& files)
{
    for (const auto& f : files)
        if (isSupportedAudioFile(f))
            return true;
    return false;
}

void LindoneSnapkeyEditor::fileDragEnter(const juce::StringArray&, int, int)
{
    waveformView.setDragHover(true);
}

void LindoneSnapkeyEditor::fileDragExit(const juce::StringArray&)
{
    waveformView.setDragHover(false);
}

void LindoneSnapkeyEditor::filesDropped(const juce::StringArray& files, int, int)
{
    waveformView.setDragHover(false);
    for (const auto& path : files)
    {
        if (isSupportedAudioFile(path))
        {
            statusText = "Analyzing " + juce::File(path).getFileName() + "...";
            repaint();
            processor.loadAndAnalyzeFileAsync(juce::File(path), [safeThis = juce::Component::SafePointer<LindoneSnapkeyEditor>(this)]
            {
                if (safeThis != nullptr)
                    safeThis->refreshFromProcessor();
            });
            break;
        }
    }
}

void LindoneSnapkeyEditor::openFileChooser()
{
    fileChooser = std::make_unique<juce::FileChooser>(
        "Select Beat (MP3 / WAV / FLAC / AIFF)",
        juce::File::getSpecialLocation(juce::File::userHomeDirectory),
        "*.mp3;*.wav;*.flac;*.aif;*.aiff");

    fileChooser->launchAsync(juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                             [this](const juce::FileChooser& fc)
    {
        const auto file = fc.getResult();
        if (file.existsAsFile())
        {
            statusText = "Analyzing " + file.getFileName() + "...";
            repaint();
            processor.loadAndAnalyzeFileAsync(file, [safeThis = juce::Component::SafePointer<LindoneSnapkeyEditor>(this)]
            {
                if (safeThis != nullptr)
                    safeThis->refreshFromProcessor();
            });
        }
    });
}

void LindoneSnapkeyEditor::timerCallback()
{
    if (copyFeedbackTicks > 0)
    {
        if (--copyFeedbackTicks == 0)
        {
            copyKeyButton.setButtonText("COPY KEY");
            setButtonActive(copyKeyButton, false);
        }
    }

    if (processor.getKeyDetector().processLivePending())
    {
        if (!processor.isShowingFileKey())
            refreshFromProcessor();
    }
}

void LindoneSnapkeyEditor::refreshFromProcessor()
{
    showingFile = processor.isShowingFileKey();

    {
        const juce::ScopedLock sl(processor.getStateLock());
        const auto& st = processor.getBeatState();

        if (st.hasFile)
        {
            currentFileName = st.file.getFileName();
            statusText = st.statusMessage;
            waveformView.setWaveformData(st.decodedOriginal, st.sampleRate, st.currentTrimSample);
            trimButton.setEnabled(true);
            trimButton.setButtonText(st.isTrimmed ? "RE-TRIM" : "TRIM IN-PLACE");
            restoreButton.setEnabled(st.isTrimmed);
            dragToDawHandle.enabled = true;
            dragToDawHandle.repaint();

            if (showingFile)
            {
                displayedKey = st.fileKey;
                displayedBpm = st.bpm;
            }
        }
        else
        {
            currentFileName = {};
            waveformView.clearWaveform();
            trimButton.setEnabled(false);
            trimButton.setButtonText("TRIM IN-PLACE");
            restoreButton.setEnabled(false);
            dragToDawHandle.enabled = false;
            dragToDawHandle.repaint();
        }
    }

    if (!showingFile)
    {
        displayedKey = processor.getKeyDetector().getLiveResult();
        displayedBpm = 0.0f;
    }

    copyKeyButton.setEnabled(displayedKey.valid);
    setButtonActive(liveModeButton, !showingFile);

    repaint();
}

void LindoneSnapkeyEditor::paint(juce::Graphics& g)
{
    const auto bounds = getLocalBounds().toFloat();

    // Smooth dark charcoal base so bright frosted white glass pops cleanly
    {
        juce::ColourGradient bg(
            juce::Colour(0xFF23262C), 0.0f, 0.0f,
            juce::Colour(0xFF15171B), 0.0f, bounds.getBottom(),
            false);
        g.setGradientFill(bg);
        g.fillAll();
    }

    // Soft luminous white studio light blooms behind the glass panels (makes the glass read bright white, not murky grey)
    {
        juce::ColourGradient topBloom(
            juce::Colours::white.withAlpha(0.32f), bounds.getWidth() * 0.24f, 90.0f,
            juce::Colours::white.withAlpha(0.0f),  bounds.getWidth() * 0.24f, 380.0f,
            true);
        g.setGradientFill(topBloom);
        g.fillRect(bounds);

        juce::ColourGradient bottomBloom(
            juce::Colours::white.withAlpha(0.24f), bounds.getWidth() * 0.78f, bounds.getHeight() * 0.76f,
            juce::Colours::white.withAlpha(0.0f),  bounds.getWidth() * 0.78f, bounds.getHeight() * 0.18f,
            true);
        g.setGradientFill(bottomBloom);
        g.fillRect(bounds);
    }

    // Header brand: wide-tracked Lindonator-style wordmark
    {
        const auto titleArea = juce::Rectangle<float>(20.0f, 16.0f, 330.0f, 30.0f);
        g.setColour(juce::Colour(0xFFFAFBFD));
        g.setFont(fonts.makeBold(16.5f, 0.26f));
        g.drawText("LINDONE SNAPKEY", titleArea, juce::Justification::centredLeft);
    }

    // 1. Hero Key Readout Glass Card
    const auto keyCard = juce::Rectangle<float>(18.0f, 58.0f, bounds.getWidth() - 36.0f, 120.0f);
    snapkey::GlassLookAndFeel::drawGlassPanel(g, keyCard, 16.0f, 0.30f, 0.16f, 0.46f);

    // Mode pill inside Key card
    const auto pillRect = juce::Rectangle<float>(keyCard.getX() + 16.0f, keyCard.getY() + 14.0f, 52.0f, 20.0f);
    g.setColour(juce::Colour(0xFFF4F6FA));
    g.fillRoundedRectangle(pillRect, pillRect.getHeight() * 0.5f);
    g.setColour(juce::Colour(0xFF14161B));
    g.setFont(fonts.makeBold(9.5f, 0.16f));
    g.drawText(showingFile ? "FILE" : "LIVE", pillRect, juce::Justification::centred);

    if (currentFileName.isNotEmpty() && showingFile)
    {
        g.setColour(juce::Colours::white.withAlpha(0.76f));
        g.setFont(fonts.makeMedium(11.5f, 0.04f));
        g.drawText(currentFileName,
                   juce::Rectangle<float>(pillRect.getRight() + 10.0f, pillRect.getY(), 350.0f, 20.0f),
                   juce::Justification::centredLeft, true);
    }
    else if (!showingFile)
    {
        g.setColour(juce::Colours::white.withAlpha(0.62f));
        g.setFont(fonts.makeMedium(10.5f, 0.14f));
        g.drawText("REAL-TIME TRACK INPUT",
                   juce::Rectangle<float>(pillRect.getRight() + 10.0f, pillRect.getY(), 260.0f, 20.0f),
                   juce::Justification::centredLeft);
    }

    // Main Key display
    if (displayedKey.valid)
    {
        g.setColour(juce::Colours::white);
        g.setFont(fonts.makeBold(36.0f, 0.04f));
        g.drawText(formatKeyUpper(displayedKey.keyName),
                   juce::Rectangle<float>(keyCard.getX() + 16.0f, keyCard.getY() + 38.0f, 340.0f, 44.0f),
                   juce::Justification::centredLeft);

        // Camelot solid white pill
        const auto camRect = juce::Rectangle<float>(keyCard.getX() + 16.0f, keyCard.getY() + 86.0f, 46.0f, 22.0f);
        g.setColour(juce::Colour(0xFFF4F6FA));
        g.fillRoundedRectangle(camRect, camRect.getHeight() * 0.5f);
        g.setColour(juce::Colour(0xFF14161B));
        g.setFont(fonts.makeBold(11.0f, 0.08f));
        g.drawText(displayedKey.camelot, camRect, juce::Justification::centred);

        // Relative key frosted pill
        const auto relText = "REL  " + formatKeyUpper(displayedKey.relativeKey);
        const auto relRect = juce::Rectangle<float>(camRect.getRight() + 8.0f, camRect.getY(), 124.0f, 22.0f);
        g.setColour(juce::Colours::white.withAlpha(0.16f));
        g.fillRoundedRectangle(relRect, relRect.getHeight() * 0.5f);
        g.setColour(juce::Colours::white.withAlpha(0.32f));
        g.drawRoundedRectangle(relRect, relRect.getHeight() * 0.5f, 1.0f);
        g.setColour(juce::Colours::white.withAlpha(0.92f));
        g.setFont(fonts.makeMedium(10.5f, 0.08f));
        g.drawText(relText, relRect, juce::Justification::centred);

        // BPM frosted pill
        if (displayedBpm >= 60.0f)
        {
            const auto bpmText = juce::String(static_cast<int>(std::round(displayedBpm))) + " BPM";
            const auto bpmRect = juce::Rectangle<float>(relRect.getRight() + 8.0f, camRect.getY(), 76.0f, 22.0f);
            g.setColour(juce::Colours::white.withAlpha(0.16f));
            g.fillRoundedRectangle(bpmRect, bpmRect.getHeight() * 0.5f);
            g.setColour(juce::Colours::white.withAlpha(0.32f));
            g.drawRoundedRectangle(bpmRect, bpmRect.getHeight() * 0.5f, 1.0f);
            g.setColour(juce::Colours::white.withAlpha(0.92f));
            g.setFont(fonts.makeMedium(10.5f, 0.08f));
            g.drawText(bpmText, bpmRect, juce::Justification::centred);
        }

        // Confidence micro-label + white glass bar
        const auto confLabelRect = juce::Rectangle<float>(keyCard.getRight() - 126.0f, keyCard.getY() + 74.0f, 110.0f, 14.0f);
        g.setColour(juce::Colours::white.withAlpha(0.60f));
        g.setFont(fonts.makeMedium(9.0f, 0.14f));
        g.drawText("CONFIDENCE", confLabelRect, juce::Justification::centredRight);

        const auto confBar = juce::Rectangle<float>(keyCard.getRight() - 126.0f, keyCard.getY() + 92.0f, 110.0f, 6.0f);
        g.setColour(juce::Colours::white.withAlpha(0.20f));
        g.fillRoundedRectangle(confBar, 3.0f);
        g.setColour(juce::Colours::white.withAlpha(0.92f));
        g.fillRoundedRectangle(confBar.withWidth(confBar.getWidth() * displayedKey.confidence), 3.0f);
    }
    else
    {
        g.setColour(juce::Colours::white.withAlpha(0.72f));
        g.setFont(fonts.makeBold(22.0f, 0.10f));
        g.drawText(processor.isBusy() ? "ANALYZING..." : "WAITING FOR AUDIO...",
                   juce::Rectangle<float>(keyCard.getX() + 16.0f, keyCard.getY() + 48.0f, 380.0f, 36.0f),
                   juce::Justification::centredLeft);
    }

    // 2. Waveform Glass Card
    const auto waveCard = juce::Rectangle<float>(18.0f, 190.0f, bounds.getWidth() - 36.0f, 174.0f);
    snapkey::GlassLookAndFeel::drawGlassPanel(g, waveCard, 16.0f, 0.26f, 0.14f, 0.42f);

    g.setColour(juce::Colours::white.withAlpha(0.80f));
    g.setFont(fonts.makeMedium(10.0f, 0.18f));
    g.drawText("WAVEFORM TRIMMER",
               juce::Rectangle<float>(waveCard.getX() + 14.0f, waveCard.getY() + 10.0f, 200.0f, 20.0f),
               juce::Justification::centredLeft);

    // 3. Controls Glass Card
    const auto ctrlCard = juce::Rectangle<float>(18.0f, 376.0f, bounds.getWidth() - 36.0f, 94.0f);
    snapkey::GlassLookAndFeel::drawGlassPanel(g, ctrlCard, 16.0f, 0.28f, 0.15f, 0.44f);

    g.setColour(juce::Colours::white.withAlpha(0.82f));
    g.setFont(fonts.makeMedium(10.0f, 0.16f));
    g.drawText("THRESHOLD",
               juce::Rectangle<float>(ctrlCard.getX() + 14.0f, ctrlCard.getY() + 12.0f, 88.0f, 24.0f),
               juce::Justification::centredLeft);

    // Bottom status line
    const auto statusRect = juce::Rectangle<float>(22.0f, bounds.getBottom() - 26.0f, bounds.getWidth() - 44.0f, 18.0f);
    g.setColour(juce::Colours::white.withAlpha(0.62f));
    g.setFont(fonts.makeMedium(11.0f, 0.03f));
    g.drawText(statusText, statusRect, juce::Justification::centredLeft, true);
}

void LindoneSnapkeyEditor::resized()
{
    const int w = getWidth();

    // Header right glass pills
    openFileButton.setBounds(w - 18 - 96, 17, 96, 28);
    resetLiveButton.setBounds(openFileButton.getX() - 70, 17, 62, 28);
    liveModeButton.setBounds(resetLiveButton.getX() - 62, 17, 54, 28);

    // Copy Key pill inside Key card
    copyKeyButton.setBounds(w - 18 - 126, 78, 110, 32);

    // Zoom pills inside top-right of Waveform card
    const int zoomY = 199;
    zoomFullBtn.setBounds(w - 18 - 14 - 48, zoomY, 48, 22);
    zoom5sBtn.setBounds(zoomFullBtn.getX() - 42, zoomY, 36, 22);
    zoom2sBtn.setBounds(zoom5sBtn.getX() - 42, zoomY, 36, 22);

    // Waveform recessed well inside Waveform card
    waveformView.setBounds(30, 228, w - 60, 124);

    // Controls card Row 1: Threshold slider + Auto-Trim pill
    const int row1Y = 388;
    thresholdSlider.setBounds(118, row1Y, w - 118 - 134, 24);
    autoTrimButton.setBounds(w - 32 - 96, row1Y, 96, 24);

    // Controls card Row 2: Trim + Restore + Drag to DAW
    const int row2Y = 422;
    trimButton.setBounds(32, row2Y, 134, 34);
    restoreButton.setBounds(174, row2Y, 96, 34);
    dragToDawHandle.setBounds(278, row2Y, w - 32 - 278, 34);
}
