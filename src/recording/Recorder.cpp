#include "../MainComponent.h"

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

void MainComponent::toggleRecording()
{
    if (recordingEnabled.load())
    {
        stopRecording();
        return;
    }

    startRecording();
}

void MainComponent::startRecording()
{
    if (activeRecordingWriter.load() != nullptr)
        return;

    auto outputFile = createRecordingFile();

    if (outputFile == juce::File{})
    {
        appendMidiLogMessage("Failed to create recording file.");
        return;
    }

    juce::WavAudioFormat wavFormat;

    std::unique_ptr<juce::FileOutputStream> outputStream(outputFile.createOutputStream());

    if (outputStream == nullptr || ! outputStream->openedOk())
    {
        appendMidiLogMessage("Failed to open recording file: " + outputFile.getFullPathName());
        return;
    }

    std::unique_ptr<juce::AudioFormatWriter> writer(
        wavFormat.createWriterFor(outputStream.get(),
                                  currentSampleRate,
                                  2,
                                  24,
                                  {},
                                  0)
    );

    if (writer == nullptr)
    {
        appendMidiLogMessage("Failed to create WAV writer.");
        return;
    }

    outputStream.release();

    threadedRecordingWriter = std::make_unique<juce::AudioFormatWriter::ThreadedWriter>(
        writer.release(),
        recordingThread,
        32768
    );

    currentRecordingFile = outputFile;
    recordingStartTimeMs.store(juce::Time::getMillisecondCounterHiRes());

    activeRecordingWriter.store(threadedRecordingWriter.get(), std::memory_order_release);
    recordingEnabled.store(true);

    updateRecordingStatusLabel();
    appendMidiLogMessage("Recording started: " + currentRecordingFile.getFullPathName());
}

void MainComponent::stopRecording()
{
    auto* writer = activeRecordingWriter.exchange(nullptr, std::memory_order_acq_rel);

    if (writer == nullptr && ! recordingEnabled.load())
        return;

    recordingEnabled.store(false);
    threadedRecordingWriter.reset();

    updateRecordingStatusLabel();

    if (currentRecordingFile.existsAsFile())
        appendMidiLogMessage("Recording saved: " + currentRecordingFile.getFullPathName());
    else
        appendMidiLogMessage("Recording stopped.");
}

juce::File MainComponent::getRecordingsDirectory() const
{
    auto recordingsDirectory = juce::File::getCurrentWorkingDirectory()
                                   .getChildFile("recordings");

    if (! recordingsDirectory.isDirectory())
        recordingsDirectory.createDirectory();

    return recordingsDirectory;
}

juce::File MainComponent::createRecordingFile() const
{
    auto recordingsDirectory = getRecordingsDirectory();

    if (! recordingsDirectory.isDirectory())
        return {};

    auto timestamp = juce::Time::getCurrentTime().formatted("%Y%m%d_%H%M%S");

    return recordingsDirectory.getNonexistentChildFile("DEDrum_Recording_" + timestamp,
                                                       ".wav",
                                                       false);
}

void MainComponent::updateRecordingStatusLabel()
{
    if (recordingEnabled.load())
    {
        recordingStatusLabel.setText("Recording: active -> "
                                     + formatTime(getRecordingElapsedSeconds())
                                     + " -> "
                                     + currentRecordingFile.getFileName(),
                                     juce::dontSendNotification);

        recordingStatusLabel.setColour(juce::Label::textColourId, juce::Colours::red);
        return;
    }

    if (currentRecordingFile.existsAsFile())
    {
        recordingStatusLabel.setText("Recording: saved -> " + currentRecordingFile.getFileName(),
                                     juce::dontSendNotification);

        recordingStatusLabel.setColour(juce::Label::textColourId, juce::Colours::lightgreen);
        return;
    }

    recordingStatusLabel.setText("Recording: stopped", juce::dontSendNotification);
    recordingStatusLabel.setColour(juce::Label::textColourId, juce::Colours::lightgrey);
}

void MainComponent::updateOutputLevelMeters(const juce::AudioBuffer<float>& buffer,
                                            int startSample,
                                            int numSamples)
{
    if (buffer.getNumChannels() <= 0 || numSamples <= 0)
        return;

    const auto leftPeak = buffer.getMagnitude(0, startSample, numSamples);

    const auto rightPeak = buffer.getNumChannels() > 1
                         ? buffer.getMagnitude(1, startSample, numSamples)
                         : leftPeak;

    const auto previousLeft = outputPeakLeft.load(std::memory_order_relaxed);
    const auto previousRight = outputPeakRight.load(std::memory_order_relaxed);

    outputPeakLeft.store(juce::jmax(leftPeak, previousLeft * 0.88f),
                         std::memory_order_relaxed);

    outputPeakRight.store(juce::jmax(rightPeak, previousRight * 0.88f),
                          std::memory_order_relaxed);
}

float MainComponent::getOutputPeakLeft() const
{
    return outputPeakLeft.load(std::memory_order_relaxed);
}

float MainComponent::getOutputPeakRight() const
{
    return outputPeakRight.load(std::memory_order_relaxed);
}

void MainComponent::openRecordingsFolder()
{
    auto recordingsDirectory = getRecordingsDirectory();

    if (! recordingsDirectory.isDirectory())
    {
        appendMidiLogMessage("Recordings folder could not be opened.");
        return;
    }

    recordingsDirectory.revealToUser();
}

void MainComponent::openLastRecording()
{
    if (! currentRecordingFile.existsAsFile())
    {
        appendMidiLogMessage("No recording file to open.");
        return;
    }

    currentRecordingFile.revealToUser();
}

double MainComponent::getRecordingElapsedSeconds() const
{
    if (! recordingEnabled.load())
        return 0.0;

    const auto startedAt = recordingStartTimeMs.load();

    if (startedAt <= 0.0)
        return 0.0;

    const auto now = juce::Time::getMillisecondCounterHiRes();
    return juce::jmax(0.0, (now - startedAt) / 1000.0);
}