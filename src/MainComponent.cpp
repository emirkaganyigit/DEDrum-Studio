#include "MainComponent.h"

#include <cmath>

MainComponent::MainComponent()
{
    configureApplicationProperties();

    audioFormatManager.registerBasicFormats();

    titleLabel.setText("DEDrum Studio", juce::dontSendNotification);
    titleLabel.setJustificationType(juce::Justification::centred);
    titleLabel.setColour(juce::Label::textColourId, juce::Colours::white);
    titleLabel.setFont(juce::FontOptions(28.0f, juce::Font::bold));

    statusLabel.setText("DEDrum Studio ready.",
                        juce::dontSendNotification);
    statusLabel.setJustificationType(juce::Justification::centred);
    statusLabel.setColour(juce::Label::textColourId, juce::Colours::lightgrey);
    statusLabel.setFont(juce::FontOptions(16.0f));

    testToneButton.setButtonText("Test Tone: OFF");
    testToneButton.onClick = [this]
    {
        const bool newState = ! testToneEnabled.load();
        testToneEnabled.store(newState);

        testToneButton.setButtonText(newState ? "Test Tone: ON" : "Test Tone: OFF");
    };

    audioSettingsButton.setButtonText("Audio Settings");
    audioSettingsButton.onClick = [this]
    {
        showAudioSettings();
    };
    audioStatusLabel.setText("Audio Status: waiting for audio device...",
                         juce::dontSendNotification);
    audioStatusLabel.setColour(juce::Label::textColourId, juce::Colours::lightgrey);
    audioStatusLabel.setFont(juce::FontOptions(14.0f));
    audioStatusLabel.setJustificationType(juce::Justification::centredLeft);
    masterVolumeLabel.setText("Master Volume:", juce::dontSendNotification);
    masterVolumeLabel.setColour(juce::Label::textColourId, juce::Colours::white);

    masterVolumeSlider.setRange(0.0, 1.25, 0.01);
    masterVolumeSlider.setValue(0.85, juce::dontSendNotification);
    masterVolumeSlider.setTextBoxStyle(juce::Slider::TextBoxRight, false, 70, 24);
    masterVolumeSlider.setNumDecimalPlacesToDisplay(2);
    masterVolumeSlider.onValueChange = [this]
    {
        masterGain.store(static_cast<float>(masterVolumeSlider.getValue()));
        saveSettings();
    };

    panicButton.setButtonText("Panic");
    panicButton.onClick = [this]
    {
        requestStopAllVoices();
    };
    velocityCurveLabel.setText("Velocity Curve:", juce::dontSendNotification);
    velocityCurveLabel.setColour(juce::Label::textColourId, juce::Colours::white);

    velocityCurveSlider.setRange(0.40, 2.50, 0.01);
    velocityCurveSlider.setValue(1.0, juce::dontSendNotification);
    velocityCurveSlider.setTextBoxStyle(juce::Slider::TextBoxRight, false, 70, 24);
    velocityCurveSlider.setNumDecimalPlacesToDisplay(2);
    velocityCurveSlider.onValueChange = [this]
    {
        velocityCurve.store(static_cast<float>(velocityCurveSlider.getValue()));
        saveSettings();
    };

    mixerLabel.setText("Group Volumes:", juce::dontSendNotification);
    mixerLabel.setColour(juce::Label::textColourId, juce::Colours::white);

    auto setupLevelSlider = [this](juce::Label& label,
                                   juce::Slider& slider,
                                   const juce::String& labelText,
                                   std::atomic<float>& target)
    {
        label.setText(labelText, juce::dontSendNotification);
        label.setColour(juce::Label::textColourId, juce::Colours::white);

        slider.setRange(0.0, 1.50, 0.01);
        slider.setValue(1.0, juce::dontSendNotification);
        slider.setTextBoxStyle(juce::Slider::TextBoxRight, false, 55, 24);
        slider.setNumDecimalPlacesToDisplay(2);

        auto* sliderPtr = &slider;
        auto* targetPtr = &target;

        slider.onValueChange = [this, sliderPtr, targetPtr]
        {
            targetPtr->store(static_cast<float>(sliderPtr->getValue()));
            saveSettings();
        };
    };

    setupLevelSlider(kickLevelLabel, kickLevelSlider, "Kick:", kickLevel);
    setupLevelSlider(snareLevelLabel, snareLevelSlider, "Snare:", snareLevel);
    setupLevelSlider(tomLevelLabel, tomLevelSlider, "Toms:", tomLevel);
    setupLevelSlider(hihatLevelLabel, hihatLevelSlider, "Hi-hat:", hihatLevel);
    setupLevelSlider(cymbalLevelLabel, cymbalLevelSlider, "Cymbals:", cymbalLevel);

    kitLabel.setText("Kit:", juce::dontSendNotification);
    kitLabel.setColour(juce::Label::textColourId, juce::Colours::white);

    kitBox.onChange = [this]
    {
        const auto selectedKit = kitBox.getText();

        if (selectedKit.isNotEmpty())
            selectKitByName(selectedKit);
    };

    newKitButton.setButtonText("New Kit");
    newKitButton.onClick = [this]
    {
        createNewKit();
    };

    saveKitButton.setButtonText("Save Kit");
    saveKitButton.onClick = [this]
    {
        saveCurrentKitMetadata();
        saveSettings();
        appendMidiLogMessage("Kit saved: " + currentKitDirectory.getFileName());
    };

    sampleRecorderWindowButton.setButtonText("Sample Recorder");
    sampleRecorderWindowButton.onClick = [this]
    {
        showSampleRecorderWindow();
    };

    sampleRecorderLabel.setText("Element:", juce::dontSendNotification);
    sampleRecorderLabel.setColour(juce::Label::textColourId, juce::Colours::white);

    populateSampleRecorderElementList();

    sampleRecordButton.setButtonText("Record Sample");
    sampleRecordButton.onClick = [this]
    {
        startSampleRecording();
    };

    sampleStopButton.setButtonText("Stop Sample Recording");
    sampleStopButton.onClick = [this]
    {
        stopSampleRecording();
    };

    sampleRecorderStatusLabel.setText("Sample Recorder: ready", juce::dontSendNotification);
    sampleRecorderStatusLabel.setColour(juce::Label::textColourId, juce::Colours::lightgrey);

    sampleFolderLabel.setText("Sample Folder: not selected", juce::dontSendNotification);
    sampleFolderLabel.setColour(juce::Label::textColourId, juce::Colours::lightgrey);

    chooseSampleFolderButton.setButtonText("Choose Sample Folder");
    chooseSampleFolderButton.onClick = [this]
    {
        chooseSampleFolder();
    };

    reloadSamplesButton.setButtonText("Reload Samples");
    reloadSamplesButton.onClick = [this]
    {
        reloadSamples();
    };
    backingTrackLabel.setText("Track: none loaded", juce::dontSendNotification);
    backingTrackLabel.setColour(juce::Label::textColourId, juce::Colours::lightgrey);

    chooseBackingTrackButton.setButtonText("Load Track");
    chooseBackingTrackButton.onClick = [this]
    {
        chooseBackingTrack();
    };

    playBackingTrackButton.setButtonText("Play Track");
    playBackingTrackButton.onClick = [this]
    {
        toggleBackingTrackPlayback();
    };
    trackControlsButton.setButtonText("Track Controls");
    trackControlsButton.onClick = [this]
    {
        showTrackControls();
    };
    effectsButton.setButtonText("Effects");
    effectsButton.onClick = [this]
    {
        showEffectsWindow();
    };

    backingTrackVolumeLabel.setText("Track Volume:", juce::dontSendNotification);
    backingTrackVolumeLabel.setColour(juce::Label::textColourId, juce::Colours::white);

    backingTrackVolumeSlider.setRange(0.0, 1.25, 0.01);
    backingTrackVolumeSlider.setValue(0.70, juce::dontSendNotification);
    backingTrackVolumeSlider.setTextBoxStyle(juce::Slider::TextBoxRight, false, 70, 24);
    backingTrackVolumeSlider.setNumDecimalPlacesToDisplay(2);
    backingTrackVolumeSlider.onValueChange = [this]
    {
        backingTrackGain.store(static_cast<float>(backingTrackVolumeSlider.getValue()));
        saveSettings();
    };

    recordButton.setButtonText("Record");
    recordButton.onClick = [this]
    {
        toggleRecording();
    };

    recordingStatusLabel.setText("Recording: stopped", juce::dontSendNotification);
    recordingStatusLabel.setColour(juce::Label::textColourId, juce::Colours::lightgrey);

    midiInputLabel.setText("MIDI Input:", juce::dontSendNotification);
    midiInputLabel.setColour(juce::Label::textColourId, juce::Colours::white);

    midiInputBox.onChange = [this]
    {
        openSelectedMidiInput();
    };

    refreshMidiButton.setButtonText("Refresh MIDI");
    refreshMidiButton.onClick = [this]
    {
        refreshMidiInputList();
    };

    midiMonitor.setMultiLine(true);
    midiMonitor.setReadOnly(true);
    midiMonitor.setScrollbarsShown(true);
    midiMonitor.setCaretVisible(false);
    midiMonitor.setColour(juce::TextEditor::backgroundColourId, juce::Colour(0xff101010));
    midiMonitor.setColour(juce::TextEditor::textColourId, juce::Colours::lightgreen);
    midiMonitor.setText("MIDI monitor ready.\n"
                        "Select your DED-200 Max MIDI input.\n"
                        "Choose a sample folder or use assets/samples.\n"
                        "Use Audio Settings to change output device, sample rate, and buffer size.\n"
                        "Missing samples will use synthetic fallback.\n");

    addAndMakeVisible(titleLabel);
    addAndMakeVisible(statusLabel);
    addAndMakeVisible(testToneButton);
    addAndMakeVisible(audioSettingsButton);
    addAndMakeVisible(audioStatusLabel);
    addAndMakeVisible(masterVolumeLabel);
    addAndMakeVisible(masterVolumeSlider);
    addAndMakeVisible(panicButton);
    addAndMakeVisible(velocityCurveLabel);
    addAndMakeVisible(velocityCurveSlider);
    addAndMakeVisible(mixerLabel);

    addAndMakeVisible(kickLevelLabel);
    addAndMakeVisible(kickLevelSlider);

    addAndMakeVisible(snareLevelLabel);
    addAndMakeVisible(snareLevelSlider);

    addAndMakeVisible(tomLevelLabel);
    addAndMakeVisible(tomLevelSlider);

    addAndMakeVisible(hihatLevelLabel);
    addAndMakeVisible(hihatLevelSlider);

    addAndMakeVisible(cymbalLevelLabel);
    addAndMakeVisible(cymbalLevelSlider);

    addAndMakeVisible(kitLabel);
    addAndMakeVisible(kitBox);
    addAndMakeVisible(newKitButton);
    addAndMakeVisible(saveKitButton);

    addAndMakeVisible(sampleRecorderWindowButton);

    addAndMakeVisible(sampleFolderLabel);


    addAndMakeVisible(chooseSampleFolderButton);
    addAndMakeVisible(reloadSamplesButton);
    addAndMakeVisible(backingTrackLabel);
    addAndMakeVisible(chooseBackingTrackButton);
    addAndMakeVisible(playBackingTrackButton);
    addAndMakeVisible(trackControlsButton);
    addAndMakeVisible(effectsButton);
    addAndMakeVisible(backingTrackVolumeLabel);
    
    addAndMakeVisible(backingTrackVolumeSlider);

    addAndMakeVisible(recordButton);
    addAndMakeVisible(recordingStatusLabel);

    addAndMakeVisible(midiInputLabel);
    addAndMakeVisible(midiInputBox);
    addAndMakeVisible(refreshMidiButton);
    addAndMakeVisible(midiMonitor);

    setSize(980,950);
    recordingThread.startThread();

    initialiseKitSystem();
    loadSavedSettings();
    refreshKitList();
    loadAvailableSamples();
    refreshMidiInputList();

    auto savedAudioState = getSavedAudioDeviceState();
    setAudioChannels(2, 2, savedAudioState.get());

    startTimerHz(2);
    updateAudioStatusLabel();
}

MainComponent::~MainComponent()
{
    stopTimer();

    stopRecording();
    recordingThread.stopThread(1000);

    saveSettings();
    closeMidiInput();
    shutdownAudio();
}

void MainComponent::prepareToPlay(int, double sampleRate)
{
    currentSampleRate = sampleRate;

    const int maxRecorderSamples = juce::jmax(
        1,
        static_cast<int>(currentSampleRate * maxSampleRecordingSeconds)
    );

    sampleRecorderBuffer.setSize(1, maxRecorderSamples);
    sampleRecorderBuffer.clear();

    const int preRollSamples = juce::jmax(
        1,
        static_cast<int>(currentSampleRate * sampleRecorderPreRollSeconds)
    );

    sampleRecorderPreRollBuffer.setSize(1, preRollSamples);
    sampleRecorderPreRollBuffer.clear();

    sampleRecordingWritePosition.store(0);
    sampleRecorderPreRollWritePosition.store(0);
    sampleRecorderSilenceSampleCounter.store(0);
    sampleRecorderArmSampleCounter.store(0);
    sampleRecorderPendingAutoStop.store(false);
    sampleRecorderArmed.store(false);
    sampleRecorderHasDetectedSignal.store(false);

    phase = 0.0;
    updatePhaseDelta();

    pendingWriteIndex.store(0);
    pendingReadIndex.store(0);

    pendingChokeWriteIndex.store(0);
    pendingChokeReadIndex.store(0);

    lastChokeNoteOffMs.fill(0.0);
    chokeNoteOffStreak.fill(0);

    for (auto& voice : voices)
        voice.active = false;

    prepareMasterEffects();
    prepareLimiter();
}

void MainComponent::getNextAudioBlock(const juce::AudioSourceChannelInfo& bufferToFill)
{
    auto* buffer = bufferToFill.buffer;

    if (buffer == nullptr)
        return;

    captureSampleRecorderInput(*buffer, bufferToFill.startSample, bufferToFill.numSamples);

    buffer->clear(bufferToFill.startSample, bufferToFill.numSamples);

    if (stopAllVoicesRequested.exchange(false))
        stopAllActiveVoices();

    int chokeGroup = 0;

    while (dequeueChokeEvent(chokeGroup))
        stopVoicesInChokeGroup(chokeGroup);

    PendingNoteEvent event;

    while (dequeueNoteEvent(event))
        triggerDrumVoice(event.note, static_cast<float>(event.velocityScaled) / 1000.0f);

    for (int sample = 0; sample < bufferToFill.numSamples; ++sample)
    {
        float currentSample = 0.0f;

        if (testToneEnabled.load())
        {
            currentSample += static_cast<float>(std::sin(phase) * testToneGain);

            phase += phaseDelta;

            if (phase >= juce::MathConstants<double>::twoPi)
                phase -= juce::MathConstants<double>::twoPi;
        }

        for (auto& voice : voices)
            currentSample += getNextVoiceSample(voice);

        currentSample += getNextBackingTrackSample();

        const float outputGain = masterGain.load(std::memory_order_relaxed);
        currentSample *= outputGain;

        for (int channel = 0; channel < buffer->getNumChannels(); ++channel)
        {
            buffer->setSample(channel,
                              bufferToFill.startSample + sample,
                              currentSample);
        }
    }
    if (buffer->getNumChannels() > 0 && bufferToFill.numSamples > 0)
    {
        juce::dsp::AudioBlock<float> block(*buffer);
        auto subBlock = block.getSubBlock(static_cast<size_t>(bufferToFill.startSample),
                                        static_cast<size_t>(bufferToFill.numSamples));

        juce::dsp::ProcessContextReplacing<float> context(subBlock);

        bassFilter.process(context);
        trebleFilter.process(context);
        ambienceReverb.process(context);
        outputLimiter.process(context);
    }
    updateOutputLevelMeters(*buffer, bufferToFill.startSample, bufferToFill.numSamples);
    if (auto* writer = activeRecordingWriter.load(std::memory_order_acquire))
    {
        if (buffer->getNumChannels() > 0 && bufferToFill.numSamples > 0)
        {
            const float* channels[2];

            channels[0] = buffer->getReadPointer(0, bufferToFill.startSample);
            channels[1] = buffer->getNumChannels() > 1
                        ? buffer->getReadPointer(1, bufferToFill.startSample)
                        : channels[0];

            writer->write(channels, bufferToFill.numSamples);
        }
    }
}

void MainComponent::releaseResources()
{
}

void MainComponent::paint(juce::Graphics& g)
{
    g.fillAll(juce::Colour(0xff181818));

    auto panelBounds = getLocalBounds().reduced(24).toFloat();

    g.setColour(juce::Colour(0xff2a2a2a));
    g.fillRoundedRectangle(panelBounds, 12.0f);

    g.setColour(juce::Colour(0xff5f9ea0));
    g.drawRoundedRectangle(panelBounds, 12.0f, 2.0f);
}

void MainComponent::resized()
{
    auto area = getLocalBounds().reduced(40);

    titleLabel.setBounds(area.removeFromTop(56));
    statusLabel.setBounds(area.removeFromTop(30));

    area.removeFromTop(14);

    auto topButtonRow = area.removeFromTop(36);
    testToneButton.setBounds(topButtonRow.removeFromLeft(180));
    topButtonRow.removeFromLeft(12);
    audioSettingsButton.setBounds(topButtonRow.removeFromLeft(180));
    topButtonRow.removeFromLeft(12);
    panicButton.setBounds(topButtonRow.removeFromLeft(110));

    area.removeFromTop(12);

    auto masterRow = area.removeFromTop(36);
    masterVolumeLabel.setBounds(masterRow.removeFromLeft(130));
    masterVolumeSlider.setBounds(masterRow.removeFromLeft(360));

    area.removeFromTop(8);

    auto velocityRow = area.removeFromTop(36);
    velocityCurveLabel.setBounds(velocityRow.removeFromLeft(130));
    velocityCurveSlider.setBounds(velocityRow.removeFromLeft(360));

    area.removeFromTop(10);

    auto mixerRow1 = area.removeFromTop(34);
    mixerLabel.setBounds(mixerRow1.removeFromLeft(130));

    kickLevelLabel.setBounds(mixerRow1.removeFromLeft(50));
    kickLevelSlider.setBounds(mixerRow1.removeFromLeft(150));
    mixerRow1.removeFromLeft(10);

    snareLevelLabel.setBounds(mixerRow1.removeFromLeft(60));
    snareLevelSlider.setBounds(mixerRow1.removeFromLeft(150));
    mixerRow1.removeFromLeft(10);

    tomLevelLabel.setBounds(mixerRow1.removeFromLeft(55));
    tomLevelSlider.setBounds(mixerRow1.removeFromLeft(150));

    area.removeFromTop(6);

    auto mixerRow2 = area.removeFromTop(34);
    mixerRow2.removeFromLeft(130);

    hihatLevelLabel.setBounds(mixerRow2.removeFromLeft(60));
    hihatLevelSlider.setBounds(mixerRow2.removeFromLeft(150));
    mixerRow2.removeFromLeft(10);

    cymbalLevelLabel.setBounds(mixerRow2.removeFromLeft(75));
    cymbalLevelSlider.setBounds(mixerRow2.removeFromLeft(150));

    area.removeFromTop(10);
    backingTrackLabel.setBounds(area.removeFromTop(28));area.removeFromTop(10);

    auto kitRow = area.removeFromTop(36);
    kitLabel.setBounds(kitRow.removeFromLeft(50));
    kitBox.setBounds(kitRow.removeFromLeft(260));
    kitRow.removeFromLeft(10);
    newKitButton.setBounds(kitRow.removeFromLeft(110));
    kitRow.removeFromLeft(10);
    saveKitButton.setBounds(kitRow.removeFromLeft(110));
    kitRow.removeFromLeft(10);
    sampleRecorderWindowButton.setBounds(kitRow.removeFromLeft(170));

    area.removeFromTop(10);
    audioStatusLabel.setBounds(area.removeFromTop(42));

    area.removeFromTop(10);
    backingTrackLabel.setBounds(area.removeFromTop(28));

    auto backingRow = area.removeFromTop(36);
    chooseBackingTrackButton.setBounds(backingRow.removeFromLeft(120));
    backingRow.removeFromLeft(10);

    playBackingTrackButton.setBounds(backingRow.removeFromLeft(110));
    backingRow.removeFromLeft(10);

    trackControlsButton.setBounds(backingRow.removeFromLeft(140));
    backingRow.removeFromLeft(10);

    effectsButton.setBounds(backingRow.removeFromLeft(100));
    backingRow.removeFromLeft(18);

    backingTrackVolumeLabel.setBounds(backingRow.removeFromLeft(115));
    backingTrackVolumeSlider.setBounds(backingRow.removeFromLeft(220));

    area.removeFromTop(10);

    auto recordingRow = area.removeFromTop(36);
    recordButton.setBounds(recordingRow.removeFromLeft(130));
    recordingRow.removeFromLeft(12);
    recordingStatusLabel.setBounds(recordingRow);

    area.removeFromTop(14);
    sampleFolderLabel.setBounds(area.removeFromTop(28));

    auto sampleRow = area.removeFromTop(36);
    chooseSampleFolderButton.setBounds(sampleRow.removeFromLeft(220));
    sampleRow.removeFromLeft(12);
    reloadSamplesButton.setBounds(sampleRow.removeFromLeft(160));

    area.removeFromTop(20);

    auto midiRow = area.removeFromTop(36);
    midiInputLabel.setBounds(midiRow.removeFromLeft(90));
    midiInputBox.setBounds(midiRow.removeFromLeft(420));
    midiRow.removeFromLeft(12);
    refreshMidiButton.setBounds(midiRow.removeFromLeft(140));

    area.removeFromTop(16);
    midiMonitor.setBounds(area);
}

void MainComponent::updatePhaseDelta()
{
    phaseDelta = juce::MathConstants<double>::twoPi * testToneFrequency / currentSampleRate;
}

void MainComponent::showAudioSettings()
{
    auto* selector = new juce::AudioDeviceSelectorComponent(deviceManager,
                                                            0,
                                                            2,
                                                            2,
                                                            2,
                                                            false,
                                                            false,
                                                            true,
                                                            false);

    selector->setSize(620, 420);

    juce::DialogWindow::LaunchOptions options;
    options.content.setOwned(selector);
    options.dialogTitle = "Audio Settings";
    options.dialogBackgroundColour = juce::Colour(0xff202020);
    options.escapeKeyTriggersCloseButton = true;
    options.useNativeTitleBar = true;
    options.resizable = true;

    options.launchAsync();
}

void MainComponent::timerCallback()
{
    updateAudioStatusLabel();

    playBackingTrackButton.setButtonText(backingTrackPlaying.load()
                                             ? "Stop Track"
                                             : "Play Track");
    
    recordButton.setButtonText(recordingEnabled.load()
                                   ? "Stop Recording"
                                   : "Record");

    updateRecordingStatusLabel();
    if (sampleRecorderPendingAutoStop.exchange(false))
    {
        stopSampleRecording();
    }
    else if (sampleRecordingEnabled.load())
    {
        updateSampleRecorderStatusLabel();
    }
}

void MainComponent::updateAudioStatusLabel()
{
    auto* device = deviceManager.getCurrentAudioDevice();

    if (device == nullptr)
    {
        audioStatusLabel.setText("Audio Status: no active audio device",
                                 juce::dontSendNotification);
        return;
    }

    const double sampleRate = device->getCurrentSampleRate();
    const int bufferSize = device->getCurrentBufferSizeSamples();

    const double bufferLatencyMs = sampleRate > 0.0
                                 ? (static_cast<double>(bufferSize) / sampleRate) * 1000.0
                                 : 0.0;

    const double outputLatencyMs = sampleRate > 0.0
                                 ? (static_cast<double>(device->getOutputLatencyInSamples()) / sampleRate) * 1000.0
                                 : 0.0;

    const double cpuPercent = deviceManager.getCpuUsage() * 100.0;

    juce::String status;

    status << "Audio Status: "
           << device->getTypeName()
           << " | "
           << device->getName()
           << " | "
           << juce::String(sampleRate, 0)
           << " Hz | "
           << bufferSize
           << " samples | "
           << juce::String(bufferLatencyMs, 1)
           << " ms buffer | "
           << juce::String(outputLatencyMs, 1)
           << " ms output latency | CPU "
           << juce::String(cpuPercent, 1)
           << "%";

    audioStatusLabel.setText(status, juce::dontSendNotification);
    audioStatusLabel.setTooltip(status);
}