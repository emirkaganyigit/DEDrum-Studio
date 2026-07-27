#include "MainComponent.h"
#include <vector>
#include <cmath>

namespace
{
    juce::String formatTime(double seconds)
    {
        seconds = juce::jmax(0.0, seconds);

        const auto totalSeconds = static_cast<int>(seconds + 0.5);
        const auto minutes = totalSeconds / 60;
        const auto remainingSeconds = totalSeconds % 60;

        return juce::String::formatted("%02d:%02d", minutes, remainingSeconds);
    }
}

MainComponent::MainComponent()
{
    configureApplicationProperties();

    audioFormatManager.registerBasicFormats();

    titleLabel.setText("DEDrum Studio", juce::dontSendNotification);
    titleLabel.setJustificationType(juce::Justification::centred);
    titleLabel.setColour(juce::Label::textColourId, juce::Colours::white);
    titleLabel.setFont(juce::FontOptions(28.0f, juce::Font::bold));

    statusLabel.setText("Milestone 9: Audio settings dialog.",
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

    setSize(980,880);
    recordingThread.startThread();

    initialiseDefaultSampleDirectory();
    loadSavedSettings();
    loadAvailableSamples();
    refreshMidiInputList();

    auto savedAudioState = getSavedAudioDeviceState();
    setAudioChannels(0, 2, savedAudioState.get());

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

void MainComponent::handleIncomingMidiMessage(juce::MidiInput*, const juce::MidiMessage& message)
{
    juce::String eventSuffix;

    if (message.isNoteOn())
    {
        DrumMapping mapping;

        if (getMappingForNote(message.getNoteNumber(), mapping))
        {
            const float rawVelocity = juce::jlimit(0.0f, 1.0f, message.getFloatVelocity());
            const float shapedVelocity = applyVelocityCurve(rawVelocity);

            if (mapping.chokeGroup != 0)
                resetChokeTrackingForGroup(mapping.chokeGroup);

            enqueueNoteEvent(message.getNoteNumber(), shapedVelocity);
            eventSuffix = "  <-- TRIGGER: " + juce::String(mapping.name);
        }
    }
    else if (message.isNoteOff())
    {
        const int chokeGroup = getCymbalChokeGroupForNote(message.getNoteNumber());

        if (chokeGroup != 0 && registerRepeatedNoteOffForChoke(chokeGroup))
        {
            enqueueChokeEvent(chokeGroup);
            eventSuffix = "  <-- CHOKE: " + juce::String(getChokeGroupName(chokeGroup));
        }
    }

    auto formattedMessage = formatMidiMessage(message);

    if (eventSuffix.isNotEmpty())
        formattedMessage += eventSuffix;

    juce::Component::SafePointer<MainComponent> safeThis(this);

    juce::MessageManager::callAsync([safeThis, formattedMessage]
    {
        if (safeThis != nullptr)
            safeThis->appendMidiLogMessage(formattedMessage);
    });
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

void MainComponent::refreshMidiInputList()
{
    closeMidiInput();

    availableMidiInputs = juce::MidiInput::getAvailableDevices();

    midiInputBox.clear(juce::dontSendNotification);

    if (availableMidiInputs.isEmpty())
    {
        midiInputBox.addItem("No MIDI inputs found", 1);
        midiInputBox.setSelectedId(1, juce::dontSendNotification);
        appendMidiLogMessage("No MIDI inputs found.");
        return;
    }

    for (int i = 0; i < availableMidiInputs.size(); ++i)
        midiInputBox.addItem(availableMidiInputs[i].name, i + 1);

    midiInputBox.setSelectedId(1, juce::dontSendNotification);
    openSelectedMidiInput();

    appendMidiLogMessage("MIDI input list refreshed.");
}

void MainComponent::openSelectedMidiInput()
{
    closeMidiInput();

    const int selectedIndex = midiInputBox.getSelectedId() - 1;

    if (selectedIndex < 0 || selectedIndex >= availableMidiInputs.size())
        return;

    const auto& selectedDevice = availableMidiInputs[selectedIndex];

    activeMidiInput = juce::MidiInput::openDevice(selectedDevice.identifier, this);

    if (activeMidiInput == nullptr)
    {
        appendMidiLogMessage("Failed to open MIDI input: " + selectedDevice.name);
        return;
    }

    activeMidiInput->start();

    appendMidiLogMessage("Opened MIDI input: " + selectedDevice.name);
}

void MainComponent::closeMidiInput()
{
    if (activeMidiInput != nullptr)
    {
        activeMidiInput->stop();
        activeMidiInput.reset();
    }
}
void MainComponent::configureApplicationProperties()
{
    juce::PropertiesFile::Options options;

    options.applicationName = "DEDrumStudio";
    options.filenameSuffix = "settings";
    options.folderName = "DEDrum Studio";
    options.osxLibrarySubFolder = "Application Support";

    appProperties.setStorageParameters(options);
}

void MainComponent::loadSavedSettings()
{
    auto* settings = appProperties.getUserSettings();

    if (settings == nullptr)
        return;

    const auto savedSampleFolder = settings->getValue("sampleFolder");

    if (savedSampleFolder.isNotEmpty())
    {
        const juce::File savedDirectory(savedSampleFolder);

        if (savedDirectory.isDirectory())
        {
            sampleDirectory = savedDirectory;
            updateSampleFolderLabel();
        }
    }

    const auto savedMasterGain = static_cast<float>(
        settings->getDoubleValue("masterGain", static_cast<double>(masterGain.load()))
    );

    const auto safeMasterGain = juce::jlimit(0.0f, 1.25f, savedMasterGain);

    masterGain.store(safeMasterGain);
    masterVolumeSlider.setValue(safeMasterGain, juce::dontSendNotification);

    appendMidiLogMessage("Loaded saved settings.");

    const auto savedVelocityCurve = static_cast<float>(
        settings->getDoubleValue("velocityCurve", static_cast<double>(velocityCurve.load()))
    );

    const auto safeVelocityCurve = juce::jlimit(0.40f, 2.50f, savedVelocityCurve);

    velocityCurve.store(safeVelocityCurve);
    velocityCurveSlider.setValue(safeVelocityCurve, juce::dontSendNotification);

    auto loadLevelSetting = [settings](const juce::String& key,
                                   std::atomic<float>& target,
                                   juce::Slider& slider)
{
        const auto savedValue = static_cast<float>(
            settings->getDoubleValue(key, static_cast<double>(target.load()))
        );

        const auto safeValue = juce::jlimit(0.0f, 1.50f, savedValue);

        target.store(safeValue);
        slider.setValue(safeValue, juce::dontSendNotification);
};

    loadLevelSetting("kickLevel", kickLevel, kickLevelSlider);
    loadLevelSetting("snareLevel", snareLevel, snareLevelSlider);
    loadLevelSetting("tomLevel", tomLevel, tomLevelSlider);
    loadLevelSetting("hihatLevel", hihatLevel, hihatLevelSlider);
    loadLevelSetting("cymbalLevel", cymbalLevel, cymbalLevelSlider);

    const auto savedBackingGain = static_cast<float>(
        settings->getDoubleValue("backingTrackGain", static_cast<double>(backingTrackGain.load()))
    );

    const auto safeBackingGain = juce::jlimit(0.0f, 1.25f, savedBackingGain);

    backingTrackGain.store(safeBackingGain);
    backingTrackVolumeSlider.setValue(safeBackingGain, juce::dontSendNotification);

    const auto savedBackingTrackPath = settings->getValue("backingTrackFile");

    if (savedBackingTrackPath.isNotEmpty())
    {
        const juce::File savedBackingTrack(savedBackingTrackPath);

        if (savedBackingTrack.existsAsFile())
            loadBackingTrackFile(savedBackingTrack);
    }
    const auto savedTrackStartDelay = settings->getDoubleValue(
        "trackStartDelaySeconds",
        trackStartDelaySeconds.load()
    );

    trackStartDelaySeconds.store(juce::jlimit(0.0, 10.0, savedTrackStartDelay));
    bassGainDb.store(static_cast<float>(
        juce::jlimit(-12.0,
                     12.0,
                     settings->getDoubleValue("bassGainDb", static_cast<double>(bassGainDb.load())))
    ));

    trebleGainDb.store(static_cast<float>(
        juce::jlimit(-12.0,
                     12.0,
                     settings->getDoubleValue("trebleGainDb", static_cast<double>(trebleGainDb.load())))
    ));

    ambienceAmount.store(static_cast<float>(
        juce::jlimit(0.0,
                     1.0,
                     settings->getDoubleValue("ambienceAmount", static_cast<double>(ambienceAmount.load())))
    ));

    roomSizeAmount.store(static_cast<float>(
        juce::jlimit(0.10,
                     1.0,
                     settings->getDoubleValue("roomSizeAmount", static_cast<double>(roomSizeAmount.load())))
    ));

    updateMasterEffects();
}

void MainComponent::saveSettings()
{
    auto* settings = appProperties.getUserSettings();

    if (settings == nullptr)
        return;

    settings->setValue("sampleFolder", sampleDirectory.getFullPathName());
    settings->setValue("masterGain", static_cast<double>(masterGain.load()));
    settings->setValue("velocityCurve", static_cast<double>(velocityCurve.load()));

    settings->setValue("bassGainDb", static_cast<double>(bassGainDb.load()));
    settings->setValue("trebleGainDb", static_cast<double>(trebleGainDb.load()));
    settings->setValue("ambienceAmount", static_cast<double>(ambienceAmount.load()));
    settings->setValue("roomSizeAmount", static_cast<double>(roomSizeAmount.load()));
    settings->setValue("backingTrackGain", static_cast<double>(backingTrackGain.load()));

    if (backingTrackFile.existsAsFile())
        settings->setValue("backingTrackFile", backingTrackFile.getFullPathName());

    settings->setValue("kickLevel", static_cast<double>(kickLevel.load()));
    settings->setValue("snareLevel", static_cast<double>(snareLevel.load()));
    settings->setValue("tomLevel", static_cast<double>(tomLevel.load()));
    settings->setValue("hihatLevel", static_cast<double>(hihatLevel.load()));
    settings->setValue("cymbalLevel", static_cast<double>(cymbalLevel.load()));
    auto audioDeviceState = deviceManager.createStateXml();

    if (audioDeviceState != nullptr)
        settings->setValue("audioDeviceState", audioDeviceState.get());

    appProperties.saveIfNeeded();
    settings->setValue("trackStartDelaySeconds", trackStartDelaySeconds.load());
}

std::unique_ptr<juce::XmlElement> MainComponent::getSavedAudioDeviceState()
{
    auto* settings = appProperties.getUserSettings();

    if (settings == nullptr)
        return nullptr;

    return std::unique_ptr<juce::XmlElement>(settings->getXmlValue("audioDeviceState"));
}
void MainComponent::initialiseDefaultSampleDirectory()
{
    sampleDirectory = juce::File::getCurrentWorkingDirectory()
                          .getChildFile("assets")
                          .getChildFile("samples");

    if (! sampleDirectory.isDirectory())
    {
        auto searchDir = juce::File::getSpecialLocation(juce::File::currentExecutableFile)
                             .getParentDirectory();

        for (int i = 0; i < 8; ++i)
        {
            auto candidate = searchDir.getChildFile("assets")
                                      .getChildFile("samples");

            if (candidate.isDirectory())
            {
                sampleDirectory = candidate;
                break;
            }

            searchDir = searchDir.getParentDirectory();
        }
    }

    updateSampleFolderLabel();
}

void MainComponent::chooseSampleFolder()
{
    sampleFolderChooser = std::make_unique<juce::FileChooser>(
        "Choose sample folder",
        sampleDirectory,
        "*"
    );

    juce::Component::SafePointer<MainComponent> safeThis(this);

    sampleFolderChooser->launchAsync(
        juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectDirectories,
        [safeThis](const juce::FileChooser& chooser)
        {
            if (safeThis == nullptr)
                return;

            const auto result = chooser.getResult();

            if (! result.isDirectory())
                return;

            safeThis->sampleDirectory = result;
            safeThis->updateSampleFolderLabel();
            safeThis->reloadSamples();
            safeThis->saveSettings();
        }
    );
}

void MainComponent::reloadSamples()
{
    for (auto& voice : voices)
        voice.active = false;

    loadAvailableSamples();
}

void MainComponent::updateSampleFolderLabel()
{
    sampleFolderLabel.setText("Sample Folder: " + sampleDirectory.getFullPathName(),
                              juce::dontSendNotification);
}
void MainComponent::chooseBackingTrack()
{
    const auto startDirectory = backingTrackFile.existsAsFile()
                              ? backingTrackFile.getParentDirectory()
                              : sampleDirectory;

    backingTrackChooser = std::make_unique<juce::FileChooser>(
        "Choose track",
        startDirectory,
        "*.wav;*.aiff;*.aif;*.flac;*.mp3"
    );

    juce::Component::SafePointer<MainComponent> safeThis(this);

    backingTrackChooser->launchAsync(
        juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
        [safeThis](const juce::FileChooser& chooser)
        {
            if (safeThis == nullptr)
                return;

            const auto result = chooser.getResult();

            if (! result.existsAsFile())
                return;

            if (safeThis->loadBackingTrackFile(result))
                safeThis->saveSettings();
        }
    );
}

bool MainComponent::loadBackingTrackFile(const juce::File& file)
{
    if (! file.existsAsFile())
    {
        appendMidiLogMessage("Track not found: " + file.getFullPathName());
        return false;
    }

    std::unique_ptr<juce::AudioFormatReader> reader(audioFormatManager.createReaderFor(file));

    if (reader == nullptr)
    {
        appendMidiLogMessage("Failed to read track: " + file.getFullPathName());
        return false;
    }

    const auto lengthInSamples = static_cast<int>(reader->lengthInSamples);

    if (lengthInSamples <= 0)
    {
        appendMidiLogMessage("Track is empty: " + file.getFullPathName());
        return false;
    }

    juce::AudioBuffer<float> loadedBuffer;
    loadedBuffer.setSize(static_cast<int>(reader->numChannels), lengthInSamples);

    reader->read(&loadedBuffer,
                 0,
                 lengthInSamples,
                 0,
                 true,
                 true);

    {
        const juce::ScopedLock lock(backingTrackLock);

        backingTrackPlaying.store(false);
        backingTrackLoaded.store(false);

        backingTrackBuffer.makeCopyOf(loadedBuffer);
        backingTrackSampleRate = reader->sampleRate;
        backingTrackReadPosition = 0.0;
        backingTrackFile = file;

        backingTrackLoaded.store(true);
    }

    updateBackingTrackLabel();
    appendMidiLogMessage("Loaded track: " + file.getFullPathName());

    return true;
}

void MainComponent::toggleBackingTrackPlayback()
{
    if (! backingTrackLoaded.load())
    {
        appendMidiLogMessage("No track loaded.");
        return;
    }

    if (backingTrackPlaying.load())
    {
        backingTrackPlaying.store(false);
        backingTrackDelaySamplesRemaining.store(0);

        playBackingTrackButton.setButtonText("Play Track");
        appendMidiLogMessage("Track paused.");
        return;
    }

    {
        const juce::ScopedLock lock(backingTrackLock);

        if (backingTrackReadPosition >= static_cast<double>(backingTrackBuffer.getNumSamples() - 1))
            backingTrackReadPosition = 0.0;
    }

    const auto delaySeconds = juce::jlimit(0.0, 10.0, trackStartDelaySeconds.load());
    const auto delaySamples = static_cast<int>(std::round(delaySeconds * currentSampleRate));

    backingTrackDelaySamplesRemaining.store(juce::jmax(0, delaySamples));

    backingTrackPlaying.store(true);
    playBackingTrackButton.setButtonText("Stop Track");

    if (delaySamples > 0)
        appendMidiLogMessage("Track will start after " + juce::String(delaySeconds, 1) + " seconds.");
    else
        appendMidiLogMessage("Track playing.");
}

void MainComponent::updateBackingTrackLabel()
{
    if (backingTrackFile.existsAsFile())
    {
        backingTrackLabel.setText("Track: " + backingTrackFile.getFileName(),
                                  juce::dontSendNotification);
        backingTrackLabel.setTooltip(backingTrackFile.getFullPathName());
        return;
    }

    backingTrackLabel.setText("Track: none loaded", juce::dontSendNotification);
    backingTrackLabel.setTooltip({});
}

float MainComponent::getNextBackingTrackSample()
{
    if (! backingTrackLoaded.load(std::memory_order_relaxed)
        || ! backingTrackPlaying.load(std::memory_order_relaxed))
    {
        return 0.0f;
    }
    if (backingTrackDelaySamplesRemaining.load(std::memory_order_relaxed) > 0)
    {
        backingTrackDelaySamplesRemaining.fetch_sub(1, std::memory_order_relaxed);
        return 0.0f;
    }

    juce::ScopedTryLock lock(backingTrackLock);

    if (! lock.isLocked())
        return 0.0f;

    const int totalSamples = backingTrackBuffer.getNumSamples();

    if (totalSamples <= 0)
    {
        backingTrackPlaying.store(false);
        return 0.0f;
    }

    if (backingTrackReadPosition >= static_cast<double>(totalSamples - 1))
    {
        backingTrackPlaying.store(false);
        backingTrackReadPosition = 0.0;
        return 0.0f;
    }

    const int index = static_cast<int>(backingTrackReadPosition);
    const float fraction = static_cast<float>(backingTrackReadPosition - static_cast<double>(index));

    float mixedSample = 0.0f;

    for (int channel = 0; channel < backingTrackBuffer.getNumChannels(); ++channel)
    {
        const float sampleA = backingTrackBuffer.getSample(channel, index);
        const float sampleB = backingTrackBuffer.getSample(channel, juce::jmin(index + 1, totalSamples - 1));

        mixedSample += sampleA + ((sampleB - sampleA) * fraction);
    }

    mixedSample /= static_cast<float>(juce::jmax(1, backingTrackBuffer.getNumChannels()));

    const double increment = backingTrackSampleRate > 0.0 && currentSampleRate > 0.0
                           ? backingTrackSampleRate / currentSampleRate
                           : 1.0;

    backingTrackReadPosition += increment;

    return mixedSample * backingTrackGain.load(std::memory_order_relaxed);
}
double MainComponent::getBackingTrackLengthSeconds()
{
    const juce::ScopedLock lock(backingTrackLock);

    if (! backingTrackLoaded.load() || backingTrackSampleRate <= 0.0)
        return 0.0;

    return static_cast<double>(backingTrackBuffer.getNumSamples()) / backingTrackSampleRate;
}

double MainComponent::getBackingTrackPositionSeconds()
{
    const juce::ScopedLock lock(backingTrackLock);

    if (! backingTrackLoaded.load() || backingTrackSampleRate <= 0.0)
        return 0.0;

    return backingTrackReadPosition / backingTrackSampleRate;
}

void MainComponent::setBackingTrackPositionSeconds(double seconds)
{
    const juce::ScopedLock lock(backingTrackLock);

    if (! backingTrackLoaded.load() || backingTrackSampleRate <= 0.0)
        return;

    const auto totalSamples = static_cast<double>(backingTrackBuffer.getNumSamples());
    const auto requestedSample = seconds * backingTrackSampleRate;

    backingTrackReadPosition = juce::jlimit(0.0,
                                            juce::jmax(0.0, totalSamples - 1.0),
                                            requestedSample);
}

void MainComponent::skipBackingTrackSeconds(double secondsDelta)
{
    setBackingTrackPositionSeconds(getBackingTrackPositionSeconds() + secondsDelta);
}

void MainComponent::setTrackStartDelaySeconds(double seconds)
{
    trackStartDelaySeconds.store(juce::jlimit(0.0, 10.0, seconds));
    saveSettings();
}

double MainComponent::getTrackStartDelaySeconds() const
{
    return trackStartDelaySeconds.load();
}
void MainComponent::toggleRecording()
{
    if (recordingEnabled.load())
    {
        stopRecording();
        return;
    }

    startRecording();
}

void MainComponent::startRecording()
{
    if (activeRecordingWriter.load() != nullptr)
        return;

    auto outputFile = createRecordingFile();

    if (outputFile == juce::File{})
    {
        appendMidiLogMessage("Failed to create recording file.");
        return;
    }

    juce::WavAudioFormat wavFormat;

    std::unique_ptr<juce::FileOutputStream> outputStream(outputFile.createOutputStream());

    if (outputStream == nullptr || ! outputStream->openedOk())
    {
        appendMidiLogMessage("Failed to open recording file: " + outputFile.getFullPathName());
        return;
    }

    std::unique_ptr<juce::AudioFormatWriter> writer(
        wavFormat.createWriterFor(outputStream.get(),
                                  currentSampleRate,
                                  2,
                                  24,
                                  {},
                                  0)
    );

    if (writer == nullptr)
    {
        appendMidiLogMessage("Failed to create WAV writer.");
        return;
    }

    outputStream.release();

    threadedRecordingWriter = std::make_unique<juce::AudioFormatWriter::ThreadedWriter>(
        writer.release(),
        recordingThread,
        32768
    );

    currentRecordingFile = outputFile;
    recordingStartTimeMs.store(juce::Time::getMillisecondCounterHiRes());

    activeRecordingWriter.store(threadedRecordingWriter.get(), std::memory_order_release);
    recordingEnabled.store(true);

    updateRecordingStatusLabel();
    appendMidiLogMessage("Recording started: " + currentRecordingFile.getFullPathName());
}

void MainComponent::stopRecording()
{
    auto* writer = activeRecordingWriter.exchange(nullptr, std::memory_order_acq_rel);

    if (writer == nullptr && ! recordingEnabled.load())
        return;

    recordingEnabled.store(false);
    threadedRecordingWriter.reset();

    updateRecordingStatusLabel();

    if (currentRecordingFile.existsAsFile())
        appendMidiLogMessage("Recording saved: " + currentRecordingFile.getFullPathName());
    else
        appendMidiLogMessage("Recording stopped.");
}

juce::File MainComponent::getRecordingsDirectory() const
{
    auto recordingsDirectory = juce::File::getCurrentWorkingDirectory()
                                   .getChildFile("recordings");

    if (! recordingsDirectory.isDirectory())
        recordingsDirectory.createDirectory();

    return recordingsDirectory;
}

juce::File MainComponent::createRecordingFile() const
{
    auto recordingsDirectory = getRecordingsDirectory();

    if (! recordingsDirectory.isDirectory())
        return {};

    auto timestamp = juce::Time::getCurrentTime().formatted("%Y%m%d_%H%M%S");

    return recordingsDirectory.getNonexistentChildFile("DEDrum_Recording_" + timestamp,
                                                       ".wav",
                                                       false);
}

void MainComponent::updateRecordingStatusLabel()
{
    if (recordingEnabled.load())
    {
        recordingStatusLabel.setText("Recording: active -> "
                                     + formatTime(getRecordingElapsedSeconds())
                                     + " -> "
                                     + currentRecordingFile.getFileName(),
                                     juce::dontSendNotification);

        recordingStatusLabel.setColour(juce::Label::textColourId, juce::Colours::red);
        return;
    }

    if (currentRecordingFile.existsAsFile())
    {
        recordingStatusLabel.setText("Recording: saved -> " + currentRecordingFile.getFileName(),
                                     juce::dontSendNotification);

        recordingStatusLabel.setColour(juce::Label::textColourId, juce::Colours::lightgreen);
        return;
    }

    recordingStatusLabel.setText("Recording: stopped", juce::dontSendNotification);
    recordingStatusLabel.setColour(juce::Label::textColourId, juce::Colours::lightgrey);
}
void MainComponent::updateOutputLevelMeters(const juce::AudioBuffer<float>& buffer,
                                            int startSample,
                                            int numSamples)
{
    if (buffer.getNumChannels() <= 0 || numSamples <= 0)
        return;

    const auto leftPeak = buffer.getMagnitude(0, startSample, numSamples);

    const auto rightPeak = buffer.getNumChannels() > 1
                         ? buffer.getMagnitude(1, startSample, numSamples)
                         : leftPeak;

    const auto previousLeft = outputPeakLeft.load(std::memory_order_relaxed);
    const auto previousRight = outputPeakRight.load(std::memory_order_relaxed);

    outputPeakLeft.store(juce::jmax(leftPeak, previousLeft * 0.88f),
                         std::memory_order_relaxed);

    outputPeakRight.store(juce::jmax(rightPeak, previousRight * 0.88f),
                          std::memory_order_relaxed);
}

float MainComponent::getOutputPeakLeft() const
{
    return outputPeakLeft.load(std::memory_order_relaxed);
}

float MainComponent::getOutputPeakRight() const
{
    return outputPeakRight.load(std::memory_order_relaxed);
}
void MainComponent::openRecordingsFolder()
{
    auto recordingsDirectory = getRecordingsDirectory();

    if (! recordingsDirectory.isDirectory())
    {
        appendMidiLogMessage("Recordings folder could not be opened.");
        return;
    }

    recordingsDirectory.revealToUser();
}

void MainComponent::openLastRecording()
{
    if (! currentRecordingFile.existsAsFile())
    {
        appendMidiLogMessage("No recording file to open.");
        return;
    }

    currentRecordingFile.revealToUser();
}

double MainComponent::getRecordingElapsedSeconds() const
{
    if (! recordingEnabled.load())
        return 0.0;

    const auto startedAt = recordingStartTimeMs.load();

    if (startedAt <= 0.0)
        return 0.0;

    const auto now = juce::Time::getMillisecondCounterHiRes();
    return juce::jmax(0.0, (now - startedAt) / 1000.0);
}

void MainComponent::showAudioSettings()

{
    auto* selector = new juce::AudioDeviceSelectorComponent(deviceManager,
                                                            0,
                                                            0,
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
float MainComponent::applyVelocityCurve(float velocity) const
{
    const float safeVelocity = juce::jlimit(0.0f, 1.0f, velocity);
    const float curve = juce::jlimit(0.40f, 2.50f, velocityCurve.load(std::memory_order_relaxed));

    return juce::jlimit(0.0f, 1.0f, std::pow(safeVelocity, curve));
}
void MainComponent::requestStopAllVoices()
{
    stopAllVoicesRequested.store(true);
    appendMidiLogMessage("Panic requested. Active voices will be stopped.");
}

void MainComponent::stopAllActiveVoices()
{
    for (auto& voice : voices)
        voice.active = false;

    const int writeIndex = pendingWriteIndex.load(std::memory_order_acquire);
    pendingReadIndex.store(writeIndex, std::memory_order_release);

    const int chokeWriteIndex = pendingChokeWriteIndex.load(std::memory_order_acquire);
    pendingChokeReadIndex.store(chokeWriteIndex, std::memory_order_release);
}
void MainComponent::loadAvailableSamples()
{
    for (auto& voice : voices)
        voice.active = false;

    for (auto& slot : sampleSlots)
    {
        slot.loaded = false;
        slot.sampleRate = 0.0;
        slot.buffer.setSize(0, 0);
    }

    appendMidiLogMessage("Scanning sample folder: " + sampleDirectory.getFullPathName());

    int loadedCount = 0;
    int mappedCount = 0;

    for (int note = 0; note < 128; ++note)
    {
        DrumMapping mapping;

        if (getMappingForNote(note, mapping))
        {
            ++mappedCount;

            if (loadSampleForMapping(mapping))
                ++loadedCount;
        }
    }

    appendMidiLogMessage("Sample scan complete. Loaded "
                         + juce::String(loadedCount)
                         + " of "
                         + juce::String(mappedCount)
                         + " mapped samples.");

    appendMidiLogMessage("Expected WAV names: kick.wav, snare_head.wav, snare_rim.wav, tom_1.wav, tom_2.wav, floor_tom.wav, hihat_closed.wav, hihat_open.wav, hihat_pedal.wav, crash_1_bow.wav, crash_1_edge.wav, crash_2.wav, ride_bow.wav, ride_edge.wav");
}

bool MainComponent::loadSampleForMapping(const DrumMapping& mapping)
{
    if (mapping.note < 0 || mapping.note >= static_cast<int>(sampleSlots.size()))
        return false;

    const juce::String filename(mapping.sampleFilename);

    if (filename.isEmpty())
        return false;

    const auto sampleFile = findSampleFile(filename);

    if (! sampleFile.existsAsFile())
        return false;

    std::unique_ptr<juce::AudioFormatReader> reader(audioFormatManager.createReaderFor(sampleFile));

    if (reader == nullptr)
    {
        appendMidiLogMessage("Failed to read sample: " + sampleFile.getFullPathName());
        return false;
    }

    const auto lengthInSamples = static_cast<int>(reader->lengthInSamples);

    if (lengthInSamples <= 0)
    {
        appendMidiLogMessage("Sample is empty: " + sampleFile.getFullPathName());
        return false;
    }

    auto& slot = sampleSlots[static_cast<size_t>(mapping.note)];

    slot.buffer.setSize(static_cast<int>(reader->numChannels), lengthInSamples);
    reader->read(&slot.buffer,
                 0,
                 lengthInSamples,
                 0,
                 true,
                 true);

    slot.sampleRate = reader->sampleRate;
    slot.loaded = true;

    appendMidiLogMessage("Loaded sample for " + juce::String(mapping.name) + ": " + sampleFile.getFullPathName());

    return true;
}

juce::File MainComponent::findSampleFile(const juce::String& filename) const
{
    auto sampleFile = sampleDirectory.getChildFile(filename);

    if (sampleFile.existsAsFile())
        return sampleFile;

    sampleFile = juce::File::getCurrentWorkingDirectory()
                     .getChildFile("assets")
                     .getChildFile("samples")
                     .getChildFile(filename);

    if (sampleFile.existsAsFile())
        return sampleFile;

    auto searchDir = juce::File::getSpecialLocation(juce::File::currentExecutableFile)
                         .getParentDirectory();

    for (int i = 0; i < 8; ++i)
    {
        auto candidate = searchDir.getChildFile("assets")
                                  .getChildFile("samples")
                                  .getChildFile(filename);

        if (candidate.existsAsFile())
            return candidate;

        searchDir = searchDir.getParentDirectory();
    }

    return sampleFile;
}

bool MainComponent::getMappingForNote(int note, DrumMapping& mapping) const
{
    switch (note)
    {
        case 36:
            mapping = { 36, "Kick", VoiceType::Kick, 140.0, 45.0, 0.22, 0, "kick.wav" };
            return true;

        case 38:
            mapping = { 38, "Snare Head", VoiceType::Snare, 220.0, 170.0, 0.20, 0, "snare_head.wav" };
            return true;

        case 37:
            mapping = { 37, "Snare Rim", VoiceType::Snare, 320.0, 220.0, 0.12, 0, "snare_rim.wav" };
            return true;

        case 48:
            mapping = { 48, "Tom 1", VoiceType::Tom, 180.0, 105.0, 0.32, 0, "tom_1.wav" };
            return true;

        case 45:
            mapping = { 45, "Tom 2", VoiceType::Tom, 145.0, 85.0, 0.34, 0, "tom_2.wav" };
            return true;

        case 43:
            mapping = { 43, "Floor Tom", VoiceType::Tom, 115.0, 65.0, 0.38, 0, "floor_tom.wav" };
            return true;

        case 42:
            mapping = { 42, "Hi-hat Closed", VoiceType::HiHat, 7000.0, 7000.0, 0.08, 1, "hihat_closed.wav" };
            return true;

        case 46:
            mapping = { 46, "Hi-hat Open", VoiceType::HiHat, 6000.0, 6000.0, 0.45, 1, "hihat_open.wav" };
            return true;

        case 44:
            mapping = { 44, "Hi-hat Pedal", VoiceType::PedalHiHat, 6500.0, 6500.0, 0.12, 1, "hihat_pedal.wav" };
            return true;

        case 49:
            mapping = { 49, "Crash 1 Bow", VoiceType::Cymbal, 650.0, 650.0, 1.35, 2, "crash_1_bow.wav" };
            return true;

        case 55:
            mapping = { 55, "Crash 1 Edge", VoiceType::Cymbal, 780.0, 780.0, 1.20, 2, "crash_1_edge.wav" };
            return true;

        case 57:
            mapping = { 57, "Crash 2", VoiceType::Cymbal, 720.0, 720.0, 1.45, 3, "crash_2.wav" };
            return true;

        case 51:
            mapping = { 51, "Ride Bow", VoiceType::Ride, 480.0, 480.0, 1.30, 4, "ride_bow.wav" };
            return true;

        case 59:
            mapping = { 59, "Ride Edge", VoiceType::Ride, 620.0, 620.0, 1.10, 4, "ride_edge.wav" };
            return true;

        default:
            return false;
    }
}

float MainComponent::getGainForVoiceType(VoiceType type, float velocity) const
{
    const float safeVelocity = juce::jlimit(0.0f, 1.0f, velocity);

    switch (type)
    {
        case VoiceType::Kick:
            return juce::jmap(safeVelocity, 0.15f, 0.95f);

        case VoiceType::Snare:
            return juce::jmap(safeVelocity, 0.12f, 0.85f);

        case VoiceType::Tom:
            return juce::jmap(safeVelocity, 0.12f, 0.85f);

        case VoiceType::HiHat:
            return juce::jmap(safeVelocity, 0.06f, 0.45f);

        case VoiceType::PedalHiHat:
            return juce::jmap(safeVelocity, 0.08f, 0.55f);

        case VoiceType::Cymbal:
            return juce::jmap(safeVelocity, 0.08f, 0.55f);

        case VoiceType::Ride:
            return juce::jmap(safeVelocity, 0.07f, 0.45f);
    }

    return safeVelocity;
}
float MainComponent::getMixerGainForVoiceType(VoiceType type) const
{
    switch (type)
    {
        case VoiceType::Kick:
            return kickLevel.load(std::memory_order_relaxed);

        case VoiceType::Snare:
            return snareLevel.load(std::memory_order_relaxed);

        case VoiceType::Tom:
            return tomLevel.load(std::memory_order_relaxed);

        case VoiceType::HiHat:
        case VoiceType::PedalHiHat:
            return hihatLevel.load(std::memory_order_relaxed);

        case VoiceType::Cymbal:
        case VoiceType::Ride:
            return cymbalLevel.load(std::memory_order_relaxed);
    }

    return 1.0f;
}
int MainComponent::getCymbalChokeGroupForNote(int note) const
{
    switch (note)
    {
        case 49:
        case 55:
            return 2; // Crash 1

        case 57:
            return 3; // Crash 2

        case 51:
        case 59:
            return 4; // Ride

        default:
            return 0;
    }
}

const char* MainComponent::getChokeGroupName(int chokeGroup) const
{
    switch (chokeGroup)
    {
        case 2:
            return "Crash 1";

        case 3:
            return "Crash 2";

        case 4:
            return "Ride";

        default:
            return "Unknown";
    }
}

void MainComponent::resetChokeTrackingForGroup(int chokeGroup)
{
    if (chokeGroup <= 0 || chokeGroup >= maxChokeGroupCount)
        return;

    lastChokeNoteOffMs[static_cast<size_t>(chokeGroup)] = 0.0;
    chokeNoteOffStreak[static_cast<size_t>(chokeGroup)] = 0;
}

bool MainComponent::registerRepeatedNoteOffForChoke(int chokeGroup)
{
    if (chokeGroup <= 0 || chokeGroup >= maxChokeGroupCount)
        return false;

    const auto groupIndex = static_cast<size_t>(chokeGroup);
    const double nowMs = juce::Time::getMillisecondCounterHiRes();
    const double previousMs = lastChokeNoteOffMs[groupIndex];

    if (previousMs > 0.0 && (nowMs - previousMs) <= chokeRepeatWindowMs)
        ++chokeNoteOffStreak[groupIndex];
    else
        chokeNoteOffStreak[groupIndex] = 1;

    lastChokeNoteOffMs[groupIndex] = nowMs;

    return chokeNoteOffStreak[groupIndex] >= 2;
}
void MainComponent::enqueueNoteEvent(int note, float velocity)
{
    const int writeIndex = pendingWriteIndex.load(std::memory_order_relaxed);
    const int nextWriteIndex = (writeIndex + 1) % pendingEventQueueSize;

    if (nextWriteIndex == pendingReadIndex.load(std::memory_order_acquire))
        return;

    pendingNoteEvents[writeIndex].note = note;
    pendingNoteEvents[writeIndex].velocityScaled =
        juce::roundToInt(juce::jlimit(0.0f, 1.0f, velocity) * 1000.0f);

    pendingWriteIndex.store(nextWriteIndex, std::memory_order_release);
}

bool MainComponent::dequeueNoteEvent(PendingNoteEvent& event)
{
    const int readIndex = pendingReadIndex.load(std::memory_order_relaxed);

    if (readIndex == pendingWriteIndex.load(std::memory_order_acquire))
        return false;

    event = pendingNoteEvents[readIndex];

    const int nextReadIndex = (readIndex + 1) % pendingEventQueueSize;
    pendingReadIndex.store(nextReadIndex, std::memory_order_release);

    return true;
}
void MainComponent::enqueueChokeEvent(int chokeGroup)
{
    const int writeIndex = pendingChokeWriteIndex.load(std::memory_order_relaxed);
    const int nextWriteIndex = (writeIndex + 1) % pendingEventQueueSize;

    if (nextWriteIndex == pendingChokeReadIndex.load(std::memory_order_acquire))
        return;

    pendingChokeEvents[writeIndex] = chokeGroup;

    pendingChokeWriteIndex.store(nextWriteIndex, std::memory_order_release);
}

bool MainComponent::dequeueChokeEvent(int& chokeGroup)
{
    const int readIndex = pendingChokeReadIndex.load(std::memory_order_relaxed);

    if (readIndex == pendingChokeWriteIndex.load(std::memory_order_acquire))
        return false;

    chokeGroup = pendingChokeEvents[readIndex];

    const int nextReadIndex = (readIndex + 1) % pendingEventQueueSize;
    pendingChokeReadIndex.store(nextReadIndex, std::memory_order_release);

    return true;
}
void MainComponent::triggerDrumVoice(int note, float velocity)
{
    DrumMapping mapping;

    if (! getMappingForNote(note, mapping))
        return;

    if (mapping.chokeGroup != 0)
        stopVoicesInChokeGroup(mapping.chokeGroup);

    auto* voice = findVoiceToUse();

    if (voice == nullptr)
        return;

    const float safeVelocity = juce::jlimit(0.0f, 1.0f, velocity);

    voice->active = true;
    voice->note = note;
    voice->samplePosition = 0;
    voice->durationSamples = juce::jmax(1, static_cast<int>(mapping.durationSeconds * currentSampleRate));
    voice->chokeGroup = mapping.chokeGroup;
    voice->type = mapping.type;
    voice->velocity = safeVelocity;
    voice->gain = getGainForVoiceType(mapping.type, safeVelocity)
            * getMixerGainForVoiceType(mapping.type);
    voice->phase = 0.0;
    voice->startFrequency = mapping.startFrequency;
    voice->endFrequency = mapping.endFrequency;

    voice->useSample = false;
    voice->sampleBuffer = nullptr;
    voice->sampleReadPosition = 0.0;
    voice->samplePositionIncrement = 1.0;

    if (note >= 0 && note < static_cast<int>(sampleSlots.size()))
    {
        const auto& slot = sampleSlots[static_cast<size_t>(note)];

        if (slot.loaded)
        {
            voice->useSample = true;
            voice->sampleBuffer = &slot.buffer;
            voice->sampleReadPosition = 0.0;
            voice->samplePositionIncrement = slot.sampleRate > 0.0
                                           ? slot.sampleRate / currentSampleRate
                                           : 1.0;

            voice->durationSamples = juce::jmax(
                1,
                static_cast<int>(static_cast<double>(slot.buffer.getNumSamples())
                                 / voice->samplePositionIncrement)
            );

            return;
        }
    }
}

MainComponent::DrumVoice* MainComponent::findVoiceToUse()
{
    for (auto& voice : voices)
    {
        if (! voice.active)
            return &voice;
    }

    auto* oldestVoice = &voices[0];

    for (auto& voice : voices)
    {
        if (voice.samplePosition > oldestVoice->samplePosition)
            oldestVoice = &voice;
    }

    return oldestVoice;
}

void MainComponent::stopVoicesInChokeGroup(int chokeGroup)
{
    for (auto& voice : voices)
    {
        if (voice.active && voice.chokeGroup == chokeGroup)
            voice.active = false;
    }
}

float MainComponent::getNextVoiceSample(DrumVoice& voice)
{
    if (! voice.active)
        return 0.0f;

    if (voice.useSample)
        return getNextLoadedSample(voice);

    const auto progress = static_cast<double>(voice.samplePosition)
                        / static_cast<double>(voice.durationSamples);

    float output = 0.0f;

    switch (voice.type)
    {
        case VoiceType::Kick:
        {
            const double startFrequency = voice.startFrequency * juce::jmap(static_cast<double>(voice.velocity),
                                                                            0.0, 1.0,
                                                                            0.75, 1.15);

            const double endFrequency = voice.endFrequency;
            const double frequency = startFrequency * std::pow(endFrequency / startFrequency, progress);
            const double envelope = std::exp(-progress * 9.0);

            output = static_cast<float>(std::sin(voice.phase) * envelope * voice.gain);

            const int clickLengthSamples = juce::jmax(1, static_cast<int>(0.005 * currentSampleRate));

            if (voice.samplePosition < clickLengthSamples)
            {
                const float clickProgress = static_cast<float>(voice.samplePosition)
                                          / static_cast<float>(clickLengthSamples);

                const float clickAmount = juce::jmap(voice.velocity, 0.03f, 0.25f);
                output += (1.0f - clickProgress) * voice.gain * clickAmount;
            }

            voice.phase += juce::MathConstants<double>::twoPi * frequency / currentSampleRate;
            break;
        }

        case VoiceType::Snare:
        {
            const double toneFrequency = voice.startFrequency
                                       * std::pow(voice.endFrequency / voice.startFrequency, progress);

            const double toneEnvelope = std::exp(-progress * 10.0);
            const double noiseEnvelope = std::exp(-progress * 8.0);

            const float tone = static_cast<float>(std::sin(voice.phase) * toneEnvelope);
            const float noise = getNextNoiseSample() * static_cast<float>(noiseEnvelope);

            output = ((tone * 0.35f) + (noise * 0.65f)) * voice.gain;

            voice.phase += juce::MathConstants<double>::twoPi * toneFrequency / currentSampleRate;
            break;
        }

        case VoiceType::Tom:
        {
            const double frequency = voice.startFrequency
                                   * std::pow(voice.endFrequency / voice.startFrequency, progress);

            const double envelope = std::exp(-progress * 5.5);

            output = static_cast<float>(std::sin(voice.phase) * envelope * voice.gain);

            voice.phase += juce::MathConstants<double>::twoPi * frequency / currentSampleRate;
            break;
        }

        case VoiceType::HiHat:
        {
            const double envelope = std::exp(-progress * 12.0);
            const float noise = getNextNoiseSample();

            output = noise * static_cast<float>(envelope) * voice.gain;
            break;
        }

        case VoiceType::PedalHiHat:
        {
            const double envelope = std::exp(-progress * 16.0);
            const float noise = getNextNoiseSample();

            output = noise * static_cast<float>(envelope) * voice.gain;
            break;
        }

        case VoiceType::Cymbal:
        {
            const double envelope = std::exp(-progress * 4.0);
            const float noise = getNextNoiseSample();

            const float ring = static_cast<float>(std::sin(voice.phase) * 0.25);
            output = ((noise * 0.75f) + ring) * static_cast<float>(envelope) * voice.gain;

            voice.phase += juce::MathConstants<double>::twoPi * voice.startFrequency / currentSampleRate;
            break;
        }

        case VoiceType::Ride:
        {
            const double envelope = std::exp(-progress * 5.0);
            const float noise = getNextNoiseSample() * 0.45f;

            const float ping = static_cast<float>(std::sin(voice.phase) * 0.55);
            output = (ping + noise) * static_cast<float>(envelope) * voice.gain;

            voice.phase += juce::MathConstants<double>::twoPi * voice.startFrequency / currentSampleRate;
            break;
        }
    }

    if (voice.phase >= juce::MathConstants<double>::twoPi)
        voice.phase -= juce::MathConstants<double>::twoPi;

    ++voice.samplePosition;

    if (voice.samplePosition >= voice.durationSamples)
        voice.active = false;

    return output;
}

float MainComponent::getNextLoadedSample(DrumVoice& voice)
{
    if (voice.sampleBuffer == nullptr || voice.sampleBuffer->getNumSamples() <= 0)
    {
        voice.active = false;
        return 0.0f;
    }

    const auto& buffer = *voice.sampleBuffer;
    const int totalSamples = buffer.getNumSamples();

    if (voice.sampleReadPosition >= static_cast<double>(totalSamples - 1))
    {
        voice.active = false;
        return 0.0f;
    }

    const int index = static_cast<int>(voice.sampleReadPosition);
    const float fraction = static_cast<float>(voice.sampleReadPosition - static_cast<double>(index));

    float mixedSample = 0.0f;

    for (int channel = 0; channel < buffer.getNumChannels(); ++channel)
    {
        const float sampleA = buffer.getSample(channel, index);
        const float sampleB = buffer.getSample(channel, juce::jmin(index + 1, totalSamples - 1));

        mixedSample += sampleA + ((sampleB - sampleA) * fraction);
    }

    mixedSample /= static_cast<float>(juce::jmax(1, buffer.getNumChannels()));

    voice.sampleReadPosition += voice.samplePositionIncrement;
    ++voice.samplePosition;

    if (voice.sampleReadPosition >= static_cast<double>(totalSamples - 1))
        voice.active = false;

    return mixedSample * voice.gain;
}
void MainComponent::prepareMasterEffects()
{
    juce::dsp::ProcessSpec spec;
    spec.sampleRate = currentSampleRate;
    spec.maximumBlockSize = 2048;
    spec.numChannels = 2;

    bassFilter.prepare(spec);
    trebleFilter.prepare(spec);
    ambienceReverb.prepare(spec);

    bassFilter.reset();
    trebleFilter.reset();
    ambienceReverb.reset();

    updateMasterEffects();
}

void MainComponent::updateMasterEffects()
{
    if (currentSampleRate <= 0.0)
        return;

    const auto bassDb = juce::jlimit(-12.0f, 12.0f, bassGainDb.load(std::memory_order_relaxed));
    const auto trebleDb = juce::jlimit(-12.0f, 12.0f, trebleGainDb.load(std::memory_order_relaxed));
    const auto ambience = juce::jlimit(0.0f, 1.0f, ambienceAmount.load(std::memory_order_relaxed));
    const auto roomSize = juce::jlimit(0.10f, 1.0f, roomSizeAmount.load(std::memory_order_relaxed));

    *bassFilter.state = *juce::dsp::IIR::Coefficients<float>::makeLowShelf(
        currentSampleRate,
        120.0f,
        0.707f,
        juce::Decibels::decibelsToGain(bassDb)
    );

    *trebleFilter.state = *juce::dsp::IIR::Coefficients<float>::makeHighShelf(
        currentSampleRate,
        5500.0f,
        0.707f,
        juce::Decibels::decibelsToGain(trebleDb)
    );

    juce::dsp::Reverb::Parameters params;
    params.roomSize = roomSize;
    params.damping = 0.45f;
    params.wetLevel = ambience * 0.35f;
    params.dryLevel = 1.0f;
    params.width = 1.0f;
    params.freezeMode = 0.0f;

    ambienceReverb.setParameters(params);
}

void MainComponent::resetMasterEffects()
{
    bassGainDb.store(0.0f);
    trebleGainDb.store(0.0f);
    ambienceAmount.store(0.0f);
    roomSizeAmount.store(0.35f);

    updateMasterEffects();
    saveSettings();
}
void MainComponent::prepareLimiter()
{
    juce::dsp::ProcessSpec spec;
    spec.sampleRate = currentSampleRate;
    spec.maximumBlockSize = 2048;
    spec.numChannels = 2;

    outputLimiter.prepare(spec);
    outputLimiter.setThreshold(-1.0f);
    outputLimiter.setRelease(80.0f);
    outputLimiter.reset();
}
float MainComponent::getNextNoiseSample()
{
    noiseState = (noiseState * 1664525u) + 1013904223u;

    const auto value = static_cast<int>((noiseState >> 16u) & 0x7fffu);
    return (static_cast<float>(value) / 16384.0f) - 1.0f;
}
juce::String MainComponent::formatMidiMessage(const juce::MidiMessage& message) const
{
    if (message.isNoteOn())
    {
        return "Note On  | note: "
             + juce::String(message.getNoteNumber())
             + " | velocity: "
             + juce::String(message.getVelocity())
             + " | channel: "
             + juce::String(message.getChannel());
    }

    if (message.isNoteOff())
    {
        return "Note Off | note: "
             + juce::String(message.getNoteNumber())
             + " | channel: "
             + juce::String(message.getChannel());
    }

    if (message.isController())
    {
        return "CC       | number: "
             + juce::String(message.getControllerNumber())
             + " | value: "
             + juce::String(message.getControllerValue())
             + " | channel: "
             + juce::String(message.getChannel());
    }

    if (message.isAftertouch())
    {
        return "Aftertouch | note: "
             + juce::String(message.getNoteNumber())
             + " | value: "
             + juce::String(message.getAfterTouchValue())
             + " | channel: "
             + juce::String(message.getChannel());
    }

    if (message.isPitchWheel())
    {
        return "Pitch Wheel | value: "
             + juce::String(message.getPitchWheelValue())
             + " | channel: "
             + juce::String(message.getChannel());
    }

    return "Other MIDI message";
}

void MainComponent::appendMidiLogMessage(const juce::String& text)
{
    midiMonitor.moveCaretToEnd();
    midiMonitor.insertTextAtCaret(text + "\n");
}

class MainComponent::WaveformView final : public juce::Component,
                                          private juce::ChangeListener,
                                          private juce::Timer
{
public:
    explicit WaveformView(MainComponent& ownerToUse)
        : owner(ownerToUse),
          thumbnail(512, owner.audioFormatManager, owner.thumbnailCache)
    {
        thumbnail.addChangeListener(this);
        startTimerHz(20);
    }

    ~WaveformView() override
    {
        stopTimer();
        thumbnail.removeChangeListener(this);
    }

    void paint(juce::Graphics& g) override
    {
        const auto bounds = getLocalBounds();

        g.fillAll(juce::Colour(0xff141414));
        g.setColour(juce::Colour(0xff343434));
        g.drawRect(bounds, 1);

        auto waveformArea = bounds.reduced(8);

        refreshTrackSourceIfNeeded();

        const auto lengthSeconds = owner.getBackingTrackLengthSeconds();

        if (! currentTrackFile.existsAsFile() || lengthSeconds <= 0.0)
        {
            g.setColour(juce::Colours::grey);
            g.drawFittedText("No track loaded",
                             waveformArea,
                             juce::Justification::centred,
                             1);
            return;
        }

        g.setColour(juce::Colour(0xff252525));

        for (int i = 1; i < 10; ++i)
        {
            const auto x = waveformArea.getX()
                         + static_cast<int>((waveformArea.getWidth() * i) / 10.0);

            g.drawVerticalLine(x,
                               static_cast<float>(waveformArea.getY()),
                               static_cast<float>(waveformArea.getBottom()));
        }

        g.setColour(juce::Colour(0xff7aa7ff));

        if (thumbnail.getTotalLength() > 0.0)
        {
            thumbnail.drawChannels(g,
                                   waveformArea,
                                   0.0,
                                   lengthSeconds,
                                   1.0f);
        }
        else
        {
            g.drawFittedText("Building waveform...",
                             waveformArea,
                             juce::Justification::centred,
                             1);
        }

        const auto positionSeconds = owner.getBackingTrackPositionSeconds();
        const auto ratio = lengthSeconds > 0.0
                         ? juce::jlimit(0.0, 1.0, positionSeconds / lengthSeconds)
                         : 0.0;

        const auto playheadX = waveformArea.getX()
                           + static_cast<int>(ratio * waveformArea.getWidth());

        g.setColour(juce::Colours::white);
        g.drawVerticalLine(playheadX,
                           static_cast<float>(waveformArea.getY()),
                           static_cast<float>(waveformArea.getBottom()));

        g.setColour(juce::Colours::white.withAlpha(0.85f));
        g.drawText(formatTime(positionSeconds),
                   waveformArea.withTrimmedLeft(6).removeFromTop(20),
                   juce::Justification::centredLeft);
    }

    void mouseDown(const juce::MouseEvent& event) override
    {
        seekFromMousePosition(event.position.x);
    }

    void mouseDrag(const juce::MouseEvent& event) override
    {
        seekFromMousePosition(event.position.x);
    }

private:
    void timerCallback() override
    {
        refreshTrackSourceIfNeeded();
        repaint();
    }

    void changeListenerCallback(juce::ChangeBroadcaster*) override
    {
        repaint();
    }

    void refreshTrackSourceIfNeeded()
    {
        const auto file = owner.backingTrackFile;

        if (file == currentTrackFile)
            return;

        currentTrackFile = file;

        if (currentTrackFile.existsAsFile())
            thumbnail.setSource(new juce::FileInputSource(currentTrackFile));
        else
            thumbnail.clear();
    }

    void seekFromMousePosition(float xPosition)
    {
        const auto lengthSeconds = owner.getBackingTrackLengthSeconds();

        if (lengthSeconds <= 0.0)
            return;

        auto waveformArea = getLocalBounds().reduced(8);

        const auto ratio = juce::jlimit(0.0,
                                        1.0,
                                        (static_cast<double>(xPosition) - waveformArea.getX())
                                            / juce::jmax(1, waveformArea.getWidth()));

        owner.setBackingTrackPositionSeconds(ratio * lengthSeconds);
    }

    MainComponent& owner;
    juce::AudioThumbnail thumbnail;
    juce::File currentTrackFile;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(WaveformView)
};

class MainComponent::LevelMeterComponent final : public juce::Component,
                                                 private juce::Timer
{
public:
    explicit LevelMeterComponent(MainComponent& ownerToUse)
        : owner(ownerToUse)
    {
        startTimerHz(30);
    }

    ~LevelMeterComponent() override
    {
        stopTimer();
    }

    void paint(juce::Graphics& g) override
    {
        const auto bounds = getLocalBounds();

        g.fillAll(juce::Colour(0xff141414));
        g.setColour(juce::Colour(0xff343434));
        g.drawRect(bounds, 1);

        auto area = bounds.reduced(8);

        auto leftRow = area.removeFromTop(22);
        area.removeFromTop(6);
        auto rightRow = area.removeFromTop(22);

        drawMeterRow(g, leftRow, "L", owner.getOutputPeakLeft());
        drawMeterRow(g, rightRow, "R", owner.getOutputPeakRight());
    }

private:
    void timerCallback() override
    {
        repaint();
    }

    static void drawMeterRow(juce::Graphics& g,
                         juce::Rectangle<int> row,
                         const juce::String& label,
                         float peak)
    {
        peak = juce::jlimit(0.0f, 1.0f, peak);

        auto labelArea = row.removeFromLeft(24);

        g.setColour(juce::Colours::lightgrey);
        g.drawText(label, labelArea, juce::Justification::centredLeft);

        g.setColour(juce::Colour(0xff242424));
        g.fillRect(row);

        const auto filledWidth = static_cast<int>(row.getWidth() * peak);
        auto filled = row.withWidth(filledWidth);

        g.setColour(peak > 0.95f ? juce::Colours::red : juce::Colours::lightgreen);
        g.fillRect(filled);

        g.setColour(juce::Colour(0xff555555));
        g.drawRect(row, 1);

        const auto db = peak > 0.0001f
                    ? juce::Decibels::gainToDecibels(peak)
                    : -80.0f;

        g.setColour(juce::Colours::white.withAlpha(0.85f));
        g.drawText(juce::String(db, 1) + " dB",
                row.reduced(6, 0),
                juce::Justification::centredRight);
    }

    MainComponent& owner;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(LevelMeterComponent)
};

class MainComponent::OutputHistoryView final : public juce::Component,
                                               private juce::Timer
{
public:
    explicit OutputHistoryView(MainComponent& ownerToUse)
        : owner(ownerToUse)
    {
        startTimerHz(30);
    }

    ~OutputHistoryView() override
    {
        stopTimer();
    }

    void paint(juce::Graphics& g) override
    {
        const auto bounds = getLocalBounds();

        g.fillAll(juce::Colour(0xff141414));
        g.setColour(juce::Colour(0xff343434));
        g.drawRect(bounds, 1);

        auto area = bounds.reduced(8);

        if (leftHistory.empty() && rightHistory.empty())
        {
            g.setColour(juce::Colours::grey);
            g.drawFittedText("Recording level graph will appear here while recording.",
                             area,
                             juce::Justification::centred,
                             2);
            return;
        }

        const auto halfHeight = area.getHeight() / 2;

        auto leftArea = area.removeFromTop(halfHeight - 3);
        area.removeFromTop(6);
        auto rightArea = area;

        drawHistory(g, leftArea, "L", leftHistory);
        drawHistory(g, rightArea, "R", rightHistory);

        g.setColour(juce::Colours::white.withAlpha(0.65f));

        const auto statusText = owner.recordingEnabled.load()
                            ? "Recording..."
                            : "Last recording level history";

        g.drawText(statusText,
                   bounds.reduced(10).removeFromTop(20),
                   juce::Justification::centredRight);
    }

private:
    void timerCallback() override
    {
        const bool recordingNow = owner.recordingEnabled.load();

        if (recordingNow && ! wasRecording)
        {
            leftHistory.clear();
            rightHistory.clear();
        }

        wasRecording = recordingNow;

        if (recordingNow)
        {
            appendPeak(owner.getOutputPeakLeft(), owner.getOutputPeakRight());
        }

        repaint();
    }

    void appendPeak(float leftPeak, float rightPeak)
    {
        leftPeak = juce::jlimit(0.0f, 1.0f, leftPeak);
        rightPeak = juce::jlimit(0.0f, 1.0f, rightPeak);

        leftHistory.push_back(leftPeak);
        rightHistory.push_back(rightPeak);

        while (leftHistory.size() > maxHistoryPoints)
            leftHistory.erase(leftHistory.begin());

        while (rightHistory.size() > maxHistoryPoints)
            rightHistory.erase(rightHistory.begin());
    }

    static void drawHistory(juce::Graphics& g,
                            juce::Rectangle<int> area,
                            const juce::String& label,
                            const std::vector<float>& history)
    {
        g.setColour(juce::Colour(0xff202020));
        g.fillRect(area);

        g.setColour(juce::Colour(0xff555555));
        g.drawRect(area, 1);

        auto labelArea = area.removeFromLeft(24);

        g.setColour(juce::Colours::lightgrey);
        g.drawText(label, labelArea, juce::Justification::centredLeft);

        auto graphArea = area.reduced(4, 3);

        if (history.empty() || graphArea.getWidth() <= 1)
            return;

        juce::Path path;

        const auto bottom = static_cast<float>(graphArea.getBottom());
        const auto height = static_cast<float>(graphArea.getHeight());
        const auto width = static_cast<float>(juce::jmax(1, graphArea.getWidth()));
        const auto count = static_cast<int>(history.size());

        for (int i = 0; i < count; ++i)
        {
            const auto x = static_cast<float>(graphArea.getX())
                         + (static_cast<float>(i) / static_cast<float>(juce::jmax(1, count - 1))) * width;

            const auto peak = juce::jlimit(0.0f, 1.0f, history[static_cast<size_t>(i)]);
            const auto y = bottom - (peak * height);

            if (i == 0)
                path.startNewSubPath(x, y);
            else
                path.lineTo(x, y);
        }

        g.setColour(juce::Colour(0xff7aa7ff));
        g.strokePath(path, juce::PathStrokeType(2.0f));

        const auto lastPeak = history.back();

        g.setColour(lastPeak > 0.95f ? juce::Colours::red : juce::Colours::lightgreen);

        const auto lastBarWidth = static_cast<int>(graphArea.getWidth() * lastPeak);
        g.fillRect(graphArea.withWidth(lastBarWidth).withHeight(3).withY(graphArea.getBottom() - 3));
    }

    MainComponent& owner;

    std::vector<float> leftHistory;
    std::vector<float> rightHistory;

    bool wasRecording = false;

    static constexpr size_t maxHistoryPoints = 1800;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(OutputHistoryView)
};

class MainComponent::TrackControlPanel final : public juce::Component,
                                               private juce::Timer
{
public:
    explicit TrackControlPanel(MainComponent& ownerToUse)
    : owner(ownerToUse),
      waveformView(ownerToUse),
      levelMeter(ownerToUse),
      outputHistoryView(ownerToUse)
    {
        titleLabel.setText("Track Controls", juce::dontSendNotification);
        titleLabel.setFont(juce::FontOptions(20.0f, juce::Font::bold));
        titleLabel.setColour(juce::Label::textColourId, juce::Colours::white);

        trackLabel.setText("Track: none loaded", juce::dontSendNotification);
        trackLabel.setColour(juce::Label::textColourId, juce::Colours::lightgrey);

        timeLabel.setText("Time: 00:00 / 00:00", juce::dontSendNotification);
        timeLabel.setColour(juce::Label::textColourId, juce::Colours::lightgrey);
        timeLabel.setJustificationType(juce::Justification::centredRight);

        restartButton.setButtonText("Restart");
        restartButton.onClick = [this]
        {
            owner.setBackingTrackPositionSeconds(0.0);
        };

        back10Button.setButtonText("-10s");
        back10Button.onClick = [this]
        {
            owner.skipBackingTrackSeconds(-10.0);
        };

        back5Button.setButtonText("-5s");
        back5Button.onClick = [this]
        {
            owner.skipBackingTrackSeconds(-5.0);
        };

        playPauseButton.setButtonText("Play");
        playPauseButton.onClick = [this]
        {
            owner.toggleBackingTrackPlayback();
        };

        forward5Button.setButtonText("+5s");
        forward5Button.onClick = [this]
        {
            owner.skipBackingTrackSeconds(5.0);
        };

        forward10Button.setButtonText("+10s");
        forward10Button.onClick = [this]
        {
            owner.skipBackingTrackSeconds(10.0);
        };

        delayLabel.setText("Start Delay:", juce::dontSendNotification);
        delayLabel.setColour(juce::Label::textColourId, juce::Colours::white);

        delaySlider.setRange(0.0, 10.0, 0.1);
        delaySlider.setValue(owner.getTrackStartDelaySeconds(), juce::dontSendNotification);
        delaySlider.setTextBoxStyle(juce::Slider::TextBoxRight, false, 80, 24);
        delaySlider.setNumDecimalPlacesToDisplay(1);
        delaySlider.onValueChange = [this]
        {
            owner.setTrackStartDelaySeconds(delaySlider.getValue());
        };

        recordButton.setButtonText("Record");
        recordButton.onClick = [this]
        {
            owner.toggleRecording();
        };

        openFolderButton.setButtonText("Open Recordings Folder");
        openFolderButton.onClick = [this]
        {
            owner.openRecordingsFolder();
        };

        openLastButton.setButtonText("Open Last Recording");
        openLastButton.onClick = [this]
        {
            owner.openLastRecording();
        };


        recordingGraphTitleLabel.setText("Recording Level Graph:", juce::dontSendNotification);
        recordingGraphTitleLabel.setColour(juce::Label::textColourId, juce::Colours::white);
        levelTitleLabel.setText("Output Level:", juce::dontSendNotification);
        levelTitleLabel.setColour(juce::Label::textColourId, juce::Colours::white);

        statusLabel.setText("Ready", juce::dontSendNotification);
        statusLabel.setColour(juce::Label::textColourId, juce::Colours::lightgrey);

        addAndMakeVisible(titleLabel);
        addAndMakeVisible(trackLabel);
        addAndMakeVisible(timeLabel);

        addAndMakeVisible(waveformView);

        addAndMakeVisible(restartButton);
        addAndMakeVisible(back10Button);
        addAndMakeVisible(back5Button);
        addAndMakeVisible(playPauseButton);
        addAndMakeVisible(forward5Button);
        addAndMakeVisible(forward10Button);

        addAndMakeVisible(delayLabel);
        addAndMakeVisible(delaySlider);

        addAndMakeVisible(recordButton);
        addAndMakeVisible(openFolderButton);
        addAndMakeVisible(openLastButton);

        addAndMakeVisible(recordingGraphTitleLabel);
        addAndMakeVisible(outputHistoryView);

        addAndMakeVisible(levelTitleLabel);
        addAndMakeVisible(levelMeter);
        addAndMakeVisible(statusLabel);

        setSize(900, 650);
        startTimerHz(10);
        refreshState();
    }

    ~TrackControlPanel() override
    {
        stopTimer();
    }

    void resized() override
    {
        auto area = getLocalBounds().reduced(16);

        auto titleRow = area.removeFromTop(30);
        titleLabel.setBounds(titleRow.removeFromLeft(250));
        timeLabel.setBounds(titleRow);

        area.removeFromTop(6);
        trackLabel.setBounds(area.removeFromTop(24));

        area.removeFromTop(10);
        waveformView.setBounds(area.removeFromTop(150));

        area.removeFromTop(12);

        auto transportRow = area.removeFromTop(36);
        restartButton.setBounds(transportRow.removeFromLeft(90));
        transportRow.removeFromLeft(8);
        back10Button.setBounds(transportRow.removeFromLeft(70));
        transportRow.removeFromLeft(8);
        back5Button.setBounds(transportRow.removeFromLeft(70));
        transportRow.removeFromLeft(8);
        playPauseButton.setBounds(transportRow.removeFromLeft(100));
        transportRow.removeFromLeft(8);
        forward5Button.setBounds(transportRow.removeFromLeft(70));
        transportRow.removeFromLeft(8);
        forward10Button.setBounds(transportRow.removeFromLeft(70));

        area.removeFromTop(12);

        auto delayRow = area.removeFromTop(36);
        delayLabel.setBounds(delayRow.removeFromLeft(100));
        delaySlider.setBounds(delayRow.removeFromLeft(260));
        delayRow.removeFromLeft(20);
        recordButton.setBounds(delayRow.removeFromLeft(150));

        area.removeFromTop(10);

        auto openRow = area.removeFromTop(34);
        openFolderButton.setBounds(openRow.removeFromLeft(210));
        openRow.removeFromLeft(10);
        openLastButton.setBounds(openRow.removeFromLeft(190));

        area.removeFromTop(12);

        recordingGraphTitleLabel.setBounds(area.removeFromTop(22));
        outputHistoryView.setBounds(area.removeFromTop(96));

        area.removeFromTop(12);

        levelTitleLabel.setBounds(area.removeFromTop(22));
        levelMeter.setBounds(area.removeFromTop(64));

        area.removeFromTop(10);
        statusLabel.setBounds(area.removeFromTop(28));
    }

private:
    void timerCallback() override
    {
        refreshState();
    }

    void refreshState()
    {
        const auto lengthSeconds = owner.getBackingTrackLengthSeconds();
        const auto positionSeconds = owner.getBackingTrackPositionSeconds();

        timeLabel.setText("Time: "
                          + formatTime(positionSeconds)
                          + " / "
                          + formatTime(lengthSeconds),
                          juce::dontSendNotification);

        playPauseButton.setButtonText(owner.backingTrackPlaying.load() ? "Pause" : "Play");
        recordButton.setButtonText(owner.recordingEnabled.load() ? "Stop Recording" : "Record");

        delaySlider.setValue(owner.getTrackStartDelaySeconds(), juce::dontSendNotification);

        if (owner.backingTrackFile.existsAsFile())
            trackLabel.setText("Track: " + owner.backingTrackFile.getFileName(), juce::dontSendNotification);
        else
            trackLabel.setText("Track: none loaded", juce::dontSendNotification);

        if (owner.recordingEnabled.load())
        {
            statusLabel.setText("Recording active: "
                                + formatTime(owner.getRecordingElapsedSeconds())
                                + " -> "
                                + owner.currentRecordingFile.getFileName(),
                                juce::dontSendNotification);

            statusLabel.setColour(juce::Label::textColourId, juce::Colours::red);
        }
        else if (owner.currentRecordingFile.existsAsFile())
        {
            statusLabel.setText("Last recording: " + owner.currentRecordingFile.getFileName(),
                                juce::dontSendNotification);

            statusLabel.setColour(juce::Label::textColourId, juce::Colours::lightgreen);
        }
        else
        {
            statusLabel.setText("Ready", juce::dontSendNotification);
            statusLabel.setColour(juce::Label::textColourId, juce::Colours::lightgrey);
        }
    }

    MainComponent& owner;

    WaveformView waveformView;
    LevelMeterComponent levelMeter;
    OutputHistoryView outputHistoryView;

    juce::Label titleLabel;
    juce::Label trackLabel;
    juce::Label timeLabel;

    juce::TextButton restartButton;
    juce::TextButton back10Button;
    juce::TextButton back5Button;
    juce::TextButton playPauseButton;
    juce::TextButton forward5Button;
    juce::TextButton forward10Button;

    juce::Label delayLabel;
    juce::Slider delaySlider;

    juce::TextButton recordButton;
    juce::TextButton openFolderButton;
    juce::TextButton openLastButton;

    juce::Label recordingGraphTitleLabel;
    juce::Label levelTitleLabel;
    juce::Label statusLabel;


    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(TrackControlPanel)
};


void MainComponent::showTrackControls()
{
    auto* panel = new TrackControlPanel(*this);

    juce::DialogWindow::LaunchOptions options;
    options.content.setOwned(panel);
    options.dialogTitle = "Track Controls";
    options.dialogBackgroundColour = juce::Colour(0xff202020);
    options.escapeKeyTriggersCloseButton = true;
    options.useNativeTitleBar = true;
    options.resizable = true;

    options.launchAsync();
}

class MainComponent::EffectsPanel final : public juce::Component,
                                          private juce::Timer
{
public:
    explicit EffectsPanel(MainComponent& ownerToUse)
        : owner(ownerToUse)
    {
        titleLabel.setText("Master Effects", juce::dontSendNotification);
        titleLabel.setFont(juce::FontOptions(20.0f, juce::Font::bold));
        titleLabel.setColour(juce::Label::textColourId, juce::Colours::white);

        setupSlider(bassLabel,
                    bassSlider,
                    "Bass:",
                    -12.0,
                    12.0,
                    0.1,
                    owner.bassGainDb.load(),
                    " dB");

        bassSlider.onValueChange = [this]
        {
            owner.bassGainDb.store(static_cast<float>(bassSlider.getValue()));
            owner.updateMasterEffects();
            owner.saveSettings();
        };

        setupSlider(trebleLabel,
                    trebleSlider,
                    "Treble:",
                    -12.0,
                    12.0,
                    0.1,
                    owner.trebleGainDb.load(),
                    " dB");

        trebleSlider.onValueChange = [this]
        {
            owner.trebleGainDb.store(static_cast<float>(trebleSlider.getValue()));
            owner.updateMasterEffects();
            owner.saveSettings();
        };

        setupSlider(ambienceLabel,
                    ambienceSlider,
                    "Ambience:",
                    0.0,
                    1.0,
                    0.01,
                    owner.ambienceAmount.load(),
                    "");

        ambienceSlider.onValueChange = [this]
        {
            owner.ambienceAmount.store(static_cast<float>(ambienceSlider.getValue()));
            owner.updateMasterEffects();
            owner.saveSettings();
        };

        setupSlider(roomSizeLabel,
                    roomSizeSlider,
                    "Room Size:",
                    0.10,
                    1.0,
                    0.01,
                    owner.roomSizeAmount.load(),
                    "");

        roomSizeSlider.onValueChange = [this]
        {
            owner.roomSizeAmount.store(static_cast<float>(roomSizeSlider.getValue()));
            owner.updateMasterEffects();
            owner.saveSettings();
        };

        resetButton.setButtonText("Reset Effects");
        resetButton.onClick = [this]
        {
            owner.resetMasterEffects();
            refreshState();
        };

        infoLabel.setText("Effects are applied to both live output and recorded WAV files.",
                          juce::dontSendNotification);
        infoLabel.setColour(juce::Label::textColourId, juce::Colours::lightgrey);

        addAndMakeVisible(titleLabel);

        addAndMakeVisible(bassLabel);
        addAndMakeVisible(bassSlider);

        addAndMakeVisible(trebleLabel);
        addAndMakeVisible(trebleSlider);

        addAndMakeVisible(ambienceLabel);
        addAndMakeVisible(ambienceSlider);

        addAndMakeVisible(roomSizeLabel);
        addAndMakeVisible(roomSizeSlider);

        addAndMakeVisible(resetButton);
        addAndMakeVisible(infoLabel);

        setSize(560, 270);
        startTimerHz(5);
        refreshState();
    }

    ~EffectsPanel() override
    {
        stopTimer();
    }

    void resized() override
    {
        auto area = getLocalBounds().reduced(16);

        titleLabel.setBounds(area.removeFromTop(30));

        area.removeFromTop(10);
        layoutSliderRow(area, bassLabel, bassSlider);

        area.removeFromTop(8);
        layoutSliderRow(area, trebleLabel, trebleSlider);

        area.removeFromTop(8);
        layoutSliderRow(area, ambienceLabel, ambienceSlider);

        area.removeFromTop(8);
        layoutSliderRow(area, roomSizeLabel, roomSizeSlider);

        area.removeFromTop(14);
        resetButton.setBounds(area.removeFromTop(34).removeFromLeft(150));

        area.removeFromTop(10);
        infoLabel.setBounds(area.removeFromTop(28));
    }

private:
    void timerCallback() override
    {
        refreshState();
    }

    static void setupSlider(juce::Label& label,
                            juce::Slider& slider,
                            const juce::String& labelText,
                            double minimum,
                            double maximum,
                            double interval,
                            double initialValue,
                            const juce::String& suffix)
    {
        label.setText(labelText, juce::dontSendNotification);
        label.setColour(juce::Label::textColourId, juce::Colours::white);

        slider.setRange(minimum, maximum, interval);
        slider.setValue(initialValue, juce::dontSendNotification);
        slider.setTextBoxStyle(juce::Slider::TextBoxRight, false, 90, 24);
        slider.setNumDecimalPlacesToDisplay(interval < 0.1 ? 2 : 1);

        if (suffix.isNotEmpty())
            slider.setTextValueSuffix(suffix);
    }

    static void layoutSliderRow(juce::Rectangle<int>& area,
                                juce::Label& label,
                                juce::Slider& slider)
    {
        auto row = area.removeFromTop(36);
        label.setBounds(row.removeFromLeft(100));
        slider.setBounds(row);
    }

    void refreshState()
    {
        bassSlider.setValue(owner.bassGainDb.load(), juce::dontSendNotification);
        trebleSlider.setValue(owner.trebleGainDb.load(), juce::dontSendNotification);
        ambienceSlider.setValue(owner.ambienceAmount.load(), juce::dontSendNotification);
        roomSizeSlider.setValue(owner.roomSizeAmount.load(), juce::dontSendNotification);
    }

    MainComponent& owner;

    juce::Label titleLabel;

    juce::Label bassLabel;
    juce::Slider bassSlider;

    juce::Label trebleLabel;
    juce::Slider trebleSlider;

    juce::Label ambienceLabel;
    juce::Slider ambienceSlider;

    juce::Label roomSizeLabel;
    juce::Slider roomSizeSlider;

    juce::TextButton resetButton;
    juce::Label infoLabel;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(EffectsPanel)
};

void MainComponent::showEffectsWindow()
{
    auto* panel = new EffectsPanel(*this);

    juce::DialogWindow::LaunchOptions options;
    options.content.setOwned(panel);
    options.dialogTitle = "Effects";
    options.dialogBackgroundColour = juce::Colour(0xff202020);
    options.escapeKeyTriggersCloseButton = true;
    options.useNativeTitleBar = true;
    options.resizable = true;

    options.launchAsync();
}