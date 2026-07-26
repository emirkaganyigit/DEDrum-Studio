#pragma once

#include <JuceHeader.h>
#include <atomic>

class MainComponent final : public juce::AudioAppComponent
{
public:
    MainComponent();
    ~MainComponent() override;

    void prepareToPlay(int samplesPerBlockExpected, double sampleRate) override;
    void getNextAudioBlock(const juce::AudioSourceChannelInfo& bufferToFill) override;
    void releaseResources() override;

    void paint(juce::Graphics& g) override;
    void resized() override;

private:
    void updatePhaseDelta();

    juce::Label titleLabel;
    juce::Label statusLabel;
    juce::TextButton testToneButton;

    std::atomic<bool> testToneEnabled { false };

    double currentSampleRate = 44100.0;
    double phase = 0.0;
    double phaseDelta = 0.0;
    double testToneFrequency = 440.0;
    float testToneGain = 0.05f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(MainComponent)
};