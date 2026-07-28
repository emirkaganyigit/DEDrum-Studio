#include "../MainComponent.h"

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