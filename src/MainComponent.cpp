#include "MainComponent.h"

MainComponent::MainComponent()
{
    titleLabel.setText("DEDrum Studio", juce::dontSendNotification);
    titleLabel.setJustificationType(juce::Justification::centred);
    titleLabel.setColour(juce::Label::textColourId, juce::Colours::white);
    titleLabel.setFont(juce::Font(28.0f, juce::Font::bold));

    statusLabel.setText("Milestone 3: MIDI input monitor.",
                        juce::dontSendNotification);
    statusLabel.setJustificationType(juce::Justification::centred);
    statusLabel.setColour(juce::Label::textColourId, juce::Colours::lightgrey);
    statusLabel.setFont(juce::Font(16.0f));

    testToneButton.setButtonText("Test Tone: OFF");
    testToneButton.onClick = [this]
    {
        const bool newState = ! testToneEnabled.load();
        testToneEnabled.store(newState);

        testToneButton.setButtonText(newState ? "Test Tone: ON" : "Test Tone: OFF");
    };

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
    midiMonitor.setText("MIDI monitor ready.\nConnect DED-200 Max via USB and select it from the MIDI input list.\n");

    addAndMakeVisible(titleLabel);
    addAndMakeVisible(statusLabel);
    addAndMakeVisible(testToneButton);

    addAndMakeVisible(midiInputLabel);
    addAndMakeVisible(midiInputBox);
    addAndMakeVisible(refreshMidiButton);
    addAndMakeVisible(midiMonitor);

    setSize(900, 600);

    refreshMidiInputList();

    setAudioChannels(0, 2);
}

MainComponent::~MainComponent()
{
    closeMidiInput();
    shutdownAudio();
}

void MainComponent::prepareToPlay(int, double sampleRate)
{
    currentSampleRate = sampleRate;
    phase = 0.0;
    updatePhaseDelta();
}

void MainComponent::getNextAudioBlock(const juce::AudioSourceChannelInfo& bufferToFill)
{
    auto* buffer = bufferToFill.buffer;

    if (buffer == nullptr)
        return;

    buffer->clear(bufferToFill.startSample, bufferToFill.numSamples);

    if (! testToneEnabled.load())
        return;

    for (int sample = 0; sample < bufferToFill.numSamples; ++sample)
    {
        const auto currentSample = static_cast<float>(std::sin(phase) * testToneGain);

        for (int channel = 0; channel < buffer->getNumChannels(); ++channel)
        {
            buffer->setSample(channel,
                              bufferToFill.startSample + sample,
                              currentSample);
        }

        phase += phaseDelta;

        if (phase >= juce::MathConstants<double>::twoPi)
            phase -= juce::MathConstants<double>::twoPi;
    }
}

void MainComponent::releaseResources()
{
}

void MainComponent::handleIncomingMidiMessage(juce::MidiInput*, const juce::MidiMessage& message)
{
    const auto formattedMessage = formatMidiMessage(message);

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

    titleLabel.setBounds(area.removeFromTop(60));
    statusLabel.setBounds(area.removeFromTop(32));

    area.removeFromTop(20);
    testToneButton.setBounds(area.removeFromTop(38).withSizeKeepingCentre(220, 38));

    area.removeFromTop(24);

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