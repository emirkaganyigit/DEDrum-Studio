#include "../MainComponent.h"

#include <vector>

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