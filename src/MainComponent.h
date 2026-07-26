#pragma once

#include <JuceHeader.h>
#include <atomic>
#include <memory>

class MainComponent final : public juce::AudioAppComponent,
                            public juce::MidiInputCallback
{
public:
    MainComponent();
    ~MainComponent() override;

    void prepareToPlay(int samplesPerBlockExpected, double sampleRate) override;
    void getNextAudioBlock(const juce::AudioSourceChannelInfo& bufferToFill) override;
    void releaseResources() override;

    void handleIncomingMidiMessage(juce::MidiInput* source,
                                   const juce::MidiMessage& message) override;

    void paint(juce::Graphics& g) override;
    void resized() override;

private:
    void updatePhaseDelta();

    void refreshMidiInputList();
    void openSelectedMidiInput();
    void closeMidiInput();

    juce::String formatMidiMessage(const juce::MidiMessage& message) const;
    void appendMidiLogMessage(const juce::String& text);

    juce::Label titleLabel;
    juce::Label statusLabel;

    juce::TextButton testToneButton;

    juce::Label midiInputLabel;
    juce::ComboBox midiInputBox;
    juce::TextButton refreshMidiButton;
    juce::TextEditor midiMonitor;

    juce::Array<juce::MidiDeviceInfo> availableMidiInputs;
    std::unique_ptr<juce::MidiInput> activeMidiInput;

    std::atomic<bool> testToneEnabled { false };

    double currentSampleRate = 44100.0;
    double phase = 0.0;
    double phaseDelta = 0.0;
    double testToneFrequency = 440.0;
    float testToneGain = 0.05f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(MainComponent)
};