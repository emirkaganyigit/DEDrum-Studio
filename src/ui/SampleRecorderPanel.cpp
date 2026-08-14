#include "../MainComponent.h"

#include <cmath>

class MainComponent::SampleRecorderPanel final : public juce::Component,
                                                 private juce::Timer
{
public:
    explicit SampleRecorderPanel(MainComponent& ownerToUse)
        : owner(ownerToUse)
    {
        headingLabel.setText("Sample Recorder", juce::dontSendNotification);
        headingLabel.setColour(juce::Label::textColourId, juce::Colours::white);
        headingLabel.setFont(juce::Font(22.0f, juce::Font::bold));
        addAndMakeVisible(headingLabel);

        kitInfoLabel.setColour(juce::Label::textColourId, juce::Colours::lightgrey);
        addAndMakeVisible(kitInfoLabel);

        qualityInfoLabel.setText("Quality: one-shot capture, 30 ms pre-roll, auto-trim, DC removal, fade in/out, normalize -1 dB, clipping reject",
                                 juce::dontSendNotification);
        qualityInfoLabel.setColour(juce::Label::textColourId, juce::Colours::lightgrey);
        addAndMakeVisible(qualityInfoLabel);

        inputLevelLabel.setText("Input: -80.0 dB", juce::dontSendNotification);
        inputLevelLabel.setColour(juce::Label::textColourId, juce::Colours::lightgrey);
        addAndMakeVisible(inputLevelLabel);

        openKitFolderButton.setButtonText("Open Kit Folder");
        openKitFolderButton.onClick = [this]
        {
            if (owner.currentKitDirectory.isDirectory())
                owner.currentKitDirectory.revealToUser();
            else
                owner.appendMidiLogMessage("No active kit folder to open.");
        };
        addAndMakeVisible(openKitFolderButton);

        owner.sampleRecorderLabel.setColour(juce::Label::textColourId, juce::Colours::white);

        addAndMakeVisible(owner.sampleRecorderLabel);
        addAndMakeVisible(owner.sampleRecorderElementBox);
        addAndMakeVisible(owner.sampleRecordButton);
        addAndMakeVisible(owner.sampleStopButton);
        addAndMakeVisible(owner.sampleRecorderStatusLabel);

        owner.sampleStopButton.setEnabled(owner.sampleRecordingEnabled.load());
        owner.sampleRecordButton.setEnabled(! owner.sampleRecordingEnabled.load());

        updateKitInfo();
        updateInputLevel();

        startTimerHz(20);
    }

    ~SampleRecorderPanel() override
    {
        stopTimer();
    }

    void paint(juce::Graphics& g) override
    {
        g.fillAll(juce::Colour(0xff202020));

        auto bounds = getLocalBounds().reduced(14);
        g.setColour(juce::Colour(0xff3a3a3a));
        g.drawRoundedRectangle(bounds.toFloat(), 8.0f, 1.0f);
    }

    void resized() override
    {
        auto area = getLocalBounds().reduced(24);

        headingLabel.setBounds(area.removeFromTop(34));

        area.removeFromTop(6);
        kitInfoLabel.setBounds(area.removeFromTop(26));

        area.removeFromTop(6);
        qualityInfoLabel.setBounds(area.removeFromTop(42));

        area.removeFromTop(10);

        auto elementRow = area.removeFromTop(34);
        owner.sampleRecorderLabel.setBounds(elementRow.removeFromLeft(80));
        owner.sampleRecorderElementBox.setBounds(elementRow.removeFromLeft(230));
        elementRow.removeFromLeft(12);
        openKitFolderButton.setBounds(elementRow.removeFromLeft(150));

        area.removeFromTop(12);

        auto buttonRow = area.removeFromTop(36);
        owner.sampleRecordButton.setBounds(buttonRow.removeFromLeft(150));
        buttonRow.removeFromLeft(12);
        owner.sampleStopButton.setBounds(buttonRow.removeFromLeft(190));

        area.removeFromTop(12);
        inputLevelLabel.setBounds(area.removeFromTop(28));

        area.removeFromTop(8);
        owner.sampleRecorderStatusLabel.setBounds(area.removeFromTop(54));
    }

private:
    void timerCallback() override
    {
        updateKitInfo();
        updateInputLevel();

        const bool isRecording = owner.sampleRecordingEnabled.load();

        owner.sampleRecordButton.setEnabled(! isRecording);
        owner.sampleStopButton.setEnabled(isRecording);

        if (isRecording)
            owner.updateSampleRecorderStatusLabel();
    }

    void updateKitInfo()
    {
        const auto kitName = owner.currentKitDirectory.isDirectory()
                           ? owner.currentKitDirectory.getFileName()
                           : "No active kit";

        kitInfoLabel.setText("Current Kit: " + kitName,
                             juce::dontSendNotification);
    }

    void updateInputLevel()
    {
        const float peak = owner.sampleRecorderInputPeak.load();
        const double peakDb = peak > 0.0001f
                            ? juce::Decibels::gainToDecibels(peak)
                            : -80.0;

        juce::String text;

        text << "Input: "
             << juce::String(peakDb, 1)
             << " dB";

        if (owner.sampleRecorderClipped.load())
            text << " | CLIPPING";

        inputLevelLabel.setText(text, juce::dontSendNotification);

        inputLevelLabel.setColour(juce::Label::textColourId,
                                  owner.sampleRecorderClipped.load()
                                      ? juce::Colours::orange
                                      : juce::Colours::lightgrey);
    }

    MainComponent& owner;

    juce::Label headingLabel;
    juce::Label kitInfoLabel;
    juce::Label qualityInfoLabel;
    juce::Label inputLevelLabel;
    juce::TextButton openKitFolderButton;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(SampleRecorderPanel)
};

void MainComponent::showSampleRecorderWindow()
{
    if (sampleRecorderWindow != nullptr)
    {
        sampleRecorderWindow->setVisible(true);
        sampleRecorderWindow->toFront(true);
        return;
    }

    class RecorderWindow final : public juce::DocumentWindow
    {
    public:
        RecorderWindow()
            : juce::DocumentWindow("Sample Recorder",
                                   juce::Colour(0xff202020),
                                   juce::DocumentWindow::closeButton)
        {
            setUsingNativeTitleBar(true);
            setResizable(true, true);
        }

        void closeButtonPressed() override
        {
            setVisible(false);
        }

    private:
        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(RecorderWindow)
    };

    sampleRecorderWindow = std::make_unique<RecorderWindow>();
    sampleRecorderWindow->setContentOwned(new SampleRecorderPanel(*this), true);
    sampleRecorderWindow->centreWithSize(760, 300);
    sampleRecorderWindow->setVisible(true);
}