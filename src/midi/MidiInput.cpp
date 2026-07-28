#include "../MainComponent.h"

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