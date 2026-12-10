#include "PluginEditor.h"

namespace
{
const juce::Colour kBgDark      { 0xFF0E1016 };
const juce::Colour kCardBg      { 0xFF171B24 };
const juce::Colour kCardBorder  { 0xFF262C3B };
const juce::Colour kPurple      { 0xFF7C5CFF };
const juce::Colour kTeal        { 0xFF00D4AA };
const juce::Colour kTextPrimary { 0xFFF2F4F8 };
const juce::Colour kTextMuted   { 0xFF8B94A8 };

void styleButton(juce::TextButton& btn, juce::Colour bg, juce::Colour fg = kTextPrimary)
{
    btn.setColour(juce::TextButton::buttonColourId, bg);
    btn.setColour(juce::TextButton::buttonOnColourId, bg.brighter(0.18f));
    btn.setColour(juce::TextButton::textColourOffId, fg);
    btn.setColour(juce::TextButton::textColourOnId, fg);
}
} // namespace

//==============================================================================
void LindoneSnapkeyEditor::DragToDawHandle::paint(juce::Graphics& g)
{
    const auto r = getLocalBounds().toFloat();
    const auto baseCol = enabled ? (hovered ? kTeal.brighter(0.12f) : kTeal) : juce::Colour(0xFF252A36);
    g.setColour(baseCol);
    g.fillRoundedRectangle(r, 8.0f);

    g.setColour(enabled ? juce::Colour(0xFF0B1117) : juce::Colour(0xFF60687C));
    g.setFont(juce::FontOptions(13.0f, juce::Font::bold));
    g.drawText(enabled ? "Drag Beat to DAW  ->" : "Drop a beat first",
               r, juce::Justification::centred);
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
    setSize(580, 470);

    // Header buttons
    styleButton(openFileButton, juce::Colour(0xFF232838));
    openFileButton.onClick = [this] { openFileChooser(); };
    addAndMakeVisible(openFileButton);

    styleButton(liveModeButton, juce::Colour(0xFF232838));
    liveModeButton.onClick = [this]
    {
        processor.setShowingFileKey(false);
        refreshFromProcessor();
    };
    addAndMakeVisible(liveModeButton);

    styleButton(resetLiveButton, juce::Colour(0xFF232838));
    resetLiveButton.onClick = [this]
    {
        processor.getKeyDetector().resetLive();
        processor.setShowingFileKey(false);
        refreshFromProcessor();
    };
    addAndMakeVisible(resetLiveButton);

    // Copy key
    styleButton(copyKeyButton, kPurple);
    copyKeyButton.onClick = [this]
    {
        if (displayedKey.valid)
        {
            juce::SystemClipboard::copyTextToClipboard(displayedKey.keyName);
            copyKeyButton.setButtonText("Copied!");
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
        styleButton(btn, juce::Colour(0xFF202532));
        btn.onClick = [this, mode]
        {
            waveformView.setZoomMode(mode);
            styleButton(zoom2sBtn,   mode == snapkey::WaveformView::ZoomMode::First2Sec ? kPurple : juce::Colour(0xFF202532));
            styleButton(zoom5sBtn,   mode == snapkey::WaveformView::ZoomMode::First5Sec ? kPurple : juce::Colour(0xFF202532));
            styleButton(zoomFullBtn, mode == snapkey::WaveformView::ZoomMode::FullTrack ? kPurple : juce::Colour(0xFF202532));
        };
        addAndMakeVisible(btn);
    };
    setupZoomBtn(zoom2sBtn, snapkey::WaveformView::ZoomMode::First2Sec);
    setupZoomBtn(zoom5sBtn, snapkey::WaveformView::ZoomMode::First5Sec);
    setupZoomBtn(zoomFullBtn, snapkey::WaveformView::ZoomMode::FullTrack);
    styleButton(zoom2sBtn, kPurple);

    // Threshold slider
    threshLabel.setColour(juce::Label::textColourId, kTextMuted);
    threshLabel.setFont(juce::FontOptions(11.5f));
    addAndMakeVisible(threshLabel);

    thresholdSlider.setSliderStyle(juce::Slider::LinearHorizontal);
    thresholdSlider.setTextBoxStyle(juce::Slider::TextBoxRight, false, 56, 22);
    thresholdSlider.setRange(-60.0, -12.0, 1.0);
    thresholdSlider.setValue(processor.getThresholdDb(), juce::dontSendNotification);
    thresholdSlider.setTextValueSuffix(" dB");
    thresholdSlider.setColour(juce::Slider::thumbColourId, kTeal);
    thresholdSlider.setColour(juce::Slider::trackColourId, kPurple);
    thresholdSlider.setColour(juce::Slider::backgroundColourId, juce::Colour(0xFF232838));
    thresholdSlider.setColour(juce::Slider::textBoxTextColourId, kTextPrimary);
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

    // Auto-trim toggle
    autoTrimToggle.setToggleState(processor.getAutoTrim(), juce::dontSendNotification);
    autoTrimToggle.setColour(juce::ToggleButton::textColourId, kTextPrimary);
    autoTrimToggle.setColour(juce::ToggleButton::tickColourId, kTeal);
    autoTrimToggle.onClick = [this]
    {
        processor.setAutoTrim(autoTrimToggle.getToggleState());
    };
    addAndMakeVisible(autoTrimToggle);

    // Trim & Restore buttons
    styleButton(trimButton, kPurple);
    trimButton.onClick = [this]
    {
        processor.trimCurrentFileInPlace(waveformView.getTrimSample());
        refreshFromProcessor();
    };
    addAndMakeVisible(trimButton);

    styleButton(restoreButton, juce::Colour(0xFF282E3E));
    restoreButton.onClick = [this]
    {
        processor.restoreOriginalFile();
        refreshFromProcessor();
    };
    addAndMakeVisible(restoreButton);

    // Drag to DAW handle
    dragToDawHandle.getFileToDrag = [this]() -> juce::File
    {
        const juce::ScopedLock sl(processor.getStateLock());
        return processor.getBeatState().file;
    };
    addAndMakeVisible(dragToDawHandle);

    refreshFromProcessor();
    startTimerHz(12);
}

LindoneSnapkeyEditor::~LindoneSnapkeyEditor()
{
    stopTimer();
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
            copyKeyButton.setButtonText("Copy Key");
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
            trimButton.setButtonText(st.isTrimmed ? "Re-Trim" : "Trim In-Place");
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
    styleButton(liveModeButton, !showingFile ? kTeal : juce::Colour(0xFF232838),
                !showingFile ? juce::Colour(0xFF0B1117) : kTextPrimary);

    repaint();
}

void LindoneSnapkeyEditor::paint(juce::Graphics& g)
{
    g.fillAll(kBgDark);

    // Header bar
    const auto headerArea = juce::Rectangle<int>(16, 12, getWidth() - 32, 34);
    g.setColour(kTextPrimary);
    g.setFont(juce::FontOptions(18.0f, juce::Font::bold));
    g.drawText("LINDONE", headerArea.withWidth(92), juce::Justification::centredLeft);

    g.setColour(kTeal);
    g.drawText("SNAPKEY", headerArea.withTrimmedLeft(88).withWidth(100), juce::Justification::centredLeft);

    // Key readout card
    const auto keyCard = juce::Rectangle<float>(16.0f, 56.0f, static_cast<float>(getWidth() - 32), 116.0f);
    g.setColour(kCardBg);
    g.fillRoundedRectangle(keyCard, 12.0f);
    g.setColour(kCardBorder);
    g.drawRoundedRectangle(keyCard.reduced(0.5f), 12.0f, 1.0f);

    // Mode pill inside Key card
    const auto pillRect = juce::Rectangle<float>(keyCard.getX() + 14.0f, keyCard.getY() + 12.0f, 54.0f, 20.0f);
    g.setColour(showingFile ? kPurple : kTeal);
    g.fillRoundedRectangle(pillRect, 10.0f);
    g.setColour(showingFile ? kTextPrimary : juce::Colour(0xFF0B1117));
    g.setFont(juce::FontOptions(10.5f, juce::Font::bold));
    g.drawText(showingFile ? "FILE" : "LIVE", pillRect, juce::Justification::centred);

    if (currentFileName.isNotEmpty() && showingFile)
    {
        g.setColour(kTextMuted);
        g.setFont(juce::FontOptions(11.5f));
        g.drawText(currentFileName,
                   juce::Rectangle<float>(pillRect.getRight() + 10.0f, pillRect.getY(), 320.0f, 20.0f),
                   juce::Justification::centredLeft, true);
    }

    // Main Key Text
    if (displayedKey.valid)
    {
        g.setColour(kTextPrimary);
        g.setFont(juce::FontOptions(34.0f, juce::Font::bold));
        g.drawText(displayedKey.keyName,
                   juce::Rectangle<float>(keyCard.getX() + 14.0f, keyCard.getY() + 36.0f, 250.0f, 42.0f),
                   juce::Justification::centredLeft);

        // Camelot badge
        const auto camRect = juce::Rectangle<float>(keyCard.getX() + 14.0f, keyCard.getY() + 82.0f, 44.0f, 22.0f);
        g.setColour(juce::Colour(0xFF252B3B));
        g.fillRoundedRectangle(camRect, 6.0f);
        g.setColour(kTeal);
        g.setFont(juce::FontOptions(12.0f, juce::Font::bold));
        g.drawText(displayedKey.camelot, camRect, juce::Justification::centred);

        // Relative key + BPM
        juce::String sub = "Rel: " + displayedKey.relativeKey;
        if (displayedBpm >= 60.0f)
            sub += "   •   " + juce::String(static_cast<int>(std::round(displayedBpm))) + " BPM";

        g.setColour(kTextMuted);
        g.setFont(juce::FontOptions(12.5f));
        g.drawText(sub,
                   juce::Rectangle<float>(camRect.getRight() + 10.0f, camRect.getY(), 310.0f, 22.0f),
                   juce::Justification::centredLeft);

        // Confidence bar (right side under Copy button)
        const auto confBar = juce::Rectangle<float>(keyCard.getRight() - 126.0f, keyCard.getY() + 88.0f, 110.0f, 8.0f);
        g.setColour(juce::Colour(0xFF252B3B));
        g.fillRoundedRectangle(confBar, 4.0f);
        g.setColour(kTeal);
        g.fillRoundedRectangle(confBar.withWidth(confBar.getWidth() * displayedKey.confidence), 4.0f);
    }
    else
    {
        g.setColour(kTextMuted);
        g.setFont(juce::FontOptions(24.0f, juce::Font::bold));
        g.drawText(processor.isBusy() ? "Analyzing..." : "Waiting for audio...",
                   juce::Rectangle<float>(keyCard.getX() + 14.0f, keyCard.getY() + 44.0f, 360.0f, 40.0f),
                   juce::Justification::centredLeft);
    }

    // Status bar at very bottom
    const auto statusRect = juce::Rectangle<int>(18, getHeight() - 28, getWidth() - 36, 20);
    g.setColour(kTextMuted);
    g.setFont(juce::FontOptions(11.5f));
    g.drawText(statusText, statusRect, juce::Justification::centredLeft, true);
}

void LindoneSnapkeyEditor::resized()
{
    const int w = getWidth();

    // Header right buttons
    openFileButton.setBounds(w - 16 - 92, 16, 92, 26);
    resetLiveButton.setBounds(openFileButton.getX() - 62, 16, 56, 26);
    liveModeButton.setBounds(resetLiveButton.getX() - 56, 16, 50, 26);

    // Copy Key inside Key card
    copyKeyButton.setBounds(w - 16 - 124, 96, 108, 32);

    // Zoom buttons above waveform
    const int zoomY = 182;
    zoomFullBtn.setBounds(w - 16 - 44, zoomY, 44, 22);
    zoom5sBtn.setBounds(zoomFullBtn.getX() - 40, zoomY, 36, 22);
    zoom2sBtn.setBounds(zoom5sBtn.getX() - 40, zoomY, 36, 22);

    // Waveform view
    waveformView.setBounds(16, 208, w - 32, 134);

    // Controls row 1: Threshold slider + Auto-Trim toggle
    const int row1Y = 352;
    threshLabel.setBounds(16, row1Y, 64, 26);
    thresholdSlider.setBounds(82, row1Y, w - 82 - 126, 26);
    autoTrimToggle.setBounds(w - 16 - 102, row1Y, 102, 26);

    // Controls row 2: Trim + Restore + Drag to DAW
    const int row2Y = 390;
    trimButton.setBounds(16, row2Y, 128, 36);
    restoreButton.setBounds(152, row2Y, 96, 36);
    dragToDawHandle.setBounds(258, row2Y, w - 16 - 258, 36);
}
