#include "MainComponent.h"

MainComponent::MainComponent()
{
    titleLabel.setText("DEDrum Studio", juce::dontSendNotification);
    titleLabel.setJustificationType(juce::Justification::centred);
    titleLabel.setColour(juce::Label::textColourId, juce::Colours::white);
    titleLabel.setFont(juce::Font(28.0f, juce::Font::bold));

    statusLabel.setText("Milestone 1: JUCE standalone app skeleton is running.",
                        juce::dontSendNotification);
    statusLabel.setJustificationType(juce::Justification::centred);
    statusLabel.setColour(juce::Label::textColourId, juce::Colours::lightgrey);
    statusLabel.setFont(juce::Font(16.0f));

    addAndMakeVisible(titleLabel);
    addAndMakeVisible(statusLabel);

    setSize(800, 500);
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
}