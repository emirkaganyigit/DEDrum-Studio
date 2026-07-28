#include "../MainComponent.h"

#include <cmath>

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