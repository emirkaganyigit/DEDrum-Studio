#include "MainComponent.h"

MainComponent::MainComponent()
{
    titleLabel.setText("DEDrum Studio", juce::dontSendNotification);
    titleLabel.setJustificationType(juce::Justification::centred);
    titleLabel.setColour(juce::Label::textColourId, juce::Colours::white);
    titleLabel.setFont(juce::Font(28.0f, juce::Font::bold));

    statusLabel.setText("Milestone 2: Audio callback test tone.",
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

    addAndMakeVisible(titleLabel);
    addAndMakeVisible(statusLabel);
    addAndMakeVisible(testToneButton);

    setSize(800, 500);

    setAudioChannels(0, 2);
}

MainComponent::~MainComponent()
{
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

    titleLabel.setBounds(area.removeFromTop(80));
    statusLabel.setBounds(area.removeFromTop(40));

    area.removeFromTop(24);
    testToneButton.setBounds(area.removeFromTop(40).withSizeKeepingCentre(220, 40));
}

void MainComponent::updatePhaseDelta()
{
    phaseDelta = juce::MathConstants<double>::twoPi * testToneFrequency / currentSampleRate;
}