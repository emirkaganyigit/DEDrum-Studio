#include "../MainComponent.h"

#include <cmath>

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

    if (outputFile.getFullPathName().isEmpty())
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

void MainComponent::populateSampleRecorderElementList()
{
    sampleRecorderElementBox.clear(juce::dontSendNotification);

    for (int note = 0; note < 128; ++note)
    {
        DrumMapping mapping;

        if (! getMappingForNote(note, mapping))
            continue;

        sampleRecorderElementBox.addItem(mapping.name, note + 1);
    }

    sampleRecorderElementBox.setSelectedId(36 + 1, juce::dontSendNotification);
    sampleRecordingTargetNote.store(36);
}

int MainComponent::getSelectedSampleRecorderNote() const
{
    const int selectedId = sampleRecorderElementBox.getSelectedId();

    if (selectedId <= 0)
        return 36;

    return selectedId - 1;
}

void MainComponent::startSampleRecording()
{
    if (sampleRecordingEnabled.load())
    {
        appendMidiLogMessage("Sample recording is already active.");
        return;
    }

    if (! currentKitDirectory.isDirectory())
    {
        appendMidiLogMessage("Cannot record sample: no active kit folder.");
        return;
    }

    const int targetNote = getSelectedSampleRecorderNote();

    DrumMapping mapping;

    if (! getMappingForNote(targetNote, mapping))
    {
        appendMidiLogMessage("Cannot record sample: selected element is not mapped.");
        return;
    }

    const int maxRecorderSamples = juce::jmax(
        1,
        static_cast<int>(currentSampleRate * maxSampleRecordingSeconds)
    );

    sampleRecorderBuffer.setSize(1, maxRecorderSamples);
    sampleRecorderBuffer.clear();

    const int preRollSamples = juce::jmax(
        1,
        static_cast<int>(currentSampleRate * sampleRecorderPreRollSeconds)
    );

    sampleRecorderPreRollBuffer.setSize(1, preRollSamples);
    sampleRecorderPreRollBuffer.clear();

    sampleRecordingTargetNote.store(targetNote);
    sampleRecordingWritePosition.store(0);
    sampleRecorderPreRollWritePosition.store(0);
    sampleRecorderSilenceSampleCounter.store(0);
    sampleRecorderArmSampleCounter.store(0);
    sampleRecorderInputPeak.store(0.0f);
    sampleRecorderClipped.store(false);
    sampleRecorderPendingAutoStop.store(false);

    sampleRecorderArmed.store(true);
    sampleRecorderHasDetectedSignal.store(false);
    sampleRecordingEnabled.store(true);

    sampleRecorderStatusLabel.setText("Armed: waiting for "
                                    + juce::String(mapping.name)
                                    + " input",
                                    juce::dontSendNotification);

    sampleRecorderStatusLabel.setColour(juce::Label::textColourId, juce::Colours::orange);

    appendMidiLogMessage("Sample recorder armed for "
                        + juce::String(mapping.name)
                        + ". Play the source sound now.");
}

void MainComponent::stopSampleRecording()
{
    const bool wasRecording = sampleRecordingEnabled.exchange(false);
    sampleRecorderArmed.store(false);
    sampleRecorderPendingAutoStop.store(false);

    const int writtenSamples = sampleRecordingWritePosition.load();

    if (! wasRecording && writtenSamples <= 0)
    {
        appendMidiLogMessage("No sample recording is active.");
        return;
    }

    if (writtenSamples <= 0)
    {
        sampleRecorderStatusLabel.setText("Sample Recorder: no input captured",
                                          juce::dontSendNotification);
        sampleRecorderStatusLabel.setColour(juce::Label::textColourId, juce::Colours::orange);

        appendMidiLogMessage("Sample recording stopped: no input captured.");
        return;
    }

    const int targetNote = sampleRecordingTargetNote.load();

    juce::AudioBuffer<float> capturedBuffer;
    capturedBuffer.setSize(1, writtenSamples);
    capturedBuffer.copyFrom(0,
                            0,
                            sampleRecorderBuffer,
                            0,
                            0,
                            writtenSamples);

    processAndSaveRecordedSample(targetNote, capturedBuffer, writtenSamples);

    sampleRecordingWritePosition.store(0);
    sampleRecorderInputPeak.store(0.0f);
}

void MainComponent::captureSampleRecorderInput(const juce::AudioBuffer<float>& buffer,
                                               int startSample,
                                               int numSamples)
{
    if (! sampleRecordingEnabled.load(std::memory_order_relaxed))
        return;

    if (sampleRecorderBuffer.getNumSamples() <= 0)
        return;

    const int availableChannels = buffer.getNumChannels();

    if (availableChannels <= 0)
        return;

    int writePosition = sampleRecordingWritePosition.load(std::memory_order_relaxed);
    const int capacity = sampleRecorderBuffer.getNumSamples();

    if (writePosition >= capacity)
    {
        sampleRecordingEnabled.store(false, std::memory_order_relaxed);
        return;
    }

    const int samplesToWrite = juce::jmin(numSamples, capacity - writePosition);

    float blockPeak = 0.0f;

    for (int i = 0; i < samplesToWrite; ++i)
    {
        float mixedInput = 0.0f;

        for (int channel = 0; channel < availableChannels; ++channel)
            mixedInput += buffer.getSample(channel, startSample + i);

        mixedInput /= static_cast<float>(availableChannels);

        const float absValue = std::abs(mixedInput);
        blockPeak = juce::jmax(blockPeak, absValue);

        if (absValue >= 0.98f)
            sampleRecorderClipped.store(true, std::memory_order_relaxed);

        sampleRecorderBuffer.setSample(0, writePosition + i, mixedInput);
    }

    sampleRecordingWritePosition.store(writePosition + samplesToWrite,
                                       std::memory_order_relaxed);

    const float previousPeak = sampleRecorderInputPeak.load(std::memory_order_relaxed);

    sampleRecorderInputPeak.store(juce::jmax(blockPeak, previousPeak * 0.90f),
                                  std::memory_order_relaxed);

    if (writePosition + samplesToWrite >= capacity)
        sampleRecordingEnabled.store(false, std::memory_order_relaxed);
}

juce::File MainComponent::getSampleFileForNote(int note) const
{
    DrumMapping mapping;

    if (! getMappingForNote(note, mapping))
        return {};

    if (! currentKitDirectory.isDirectory())
        return {};

    return currentKitDirectory.getChildFile(mapping.sampleFilename);
}

void MainComponent::processAndSaveRecordedSample(int note,
                                                 const juce::AudioBuffer<float>& sourceBuffer,
                                                 int numSamples)
{
    DrumMapping mapping;

    if (! getMappingForNote(note, mapping))
    {
        appendMidiLogMessage("Failed to save sample: unmapped note.");
        return;
    }

    if (numSamples <= 0 || sourceBuffer.getNumChannels() <= 0)
    {
        appendMidiLogMessage("Failed to save sample: empty recording.");
        return;
    }

    const auto targetFile = getSampleFileForNote(note);

    if (targetFile.getFullPathName().isEmpty())
    {
        appendMidiLogMessage("Failed to save sample: invalid target file.");
        return;
    }

    const float trimThreshold = juce::Decibels::decibelsToGain(-50.0f);
    const int preRollSamples = juce::jmax(0, static_cast<int>(currentSampleRate * 0.003));
    const int tailMarginSamples = juce::jmax(0, static_cast<int>(currentSampleRate * 0.025));

    int firstSoundSample = -1;
    int lastSoundSample = -1;

    float originalPeak = 0.0f;
    double dcSum = 0.0;

    for (int i = 0; i < numSamples; ++i)
    {
        const float sample = sourceBuffer.getSample(0, i);
        const float absSample = std::abs(sample);

        originalPeak = juce::jmax(originalPeak, absSample);
        dcSum += sample;

        if (absSample >= trimThreshold)
        {
            if (firstSoundSample < 0)
                firstSoundSample = i;

            lastSoundSample = i;
        }
    }

    if (firstSoundSample < 0 || lastSoundSample <= firstSoundSample)
    {
        sampleRecorderStatusLabel.setText("Sample Recorder: signal too quiet / silence detected",
                                          juce::dontSendNotification);
        sampleRecorderStatusLabel.setColour(juce::Label::textColourId, juce::Colours::orange);

        appendMidiLogMessage("Sample rejected for "
                             + juce::String(mapping.name)
                             + ": signal too quiet or silent.");
        return;
    }

    const bool clipped = sampleRecorderClipped.load() || originalPeak >= 0.98f;

    const int trimmedStart = juce::jmax(0, firstSoundSample - preRollSamples);
    const int trimmedEnd = juce::jmin(numSamples - 1, lastSoundSample + tailMarginSamples);
    const int trimmedLength = juce::jmax(1, trimmedEnd - trimmedStart + 1);

    juce::AudioBuffer<float> processedBuffer;
    processedBuffer.setSize(1, trimmedLength);

    const float dcOffset = static_cast<float>(dcSum / static_cast<double>(numSamples));

    for (int i = 0; i < trimmedLength; ++i)
    {
        const float sample = sourceBuffer.getSample(0, trimmedStart + i) - dcOffset;
        processedBuffer.setSample(0, i, sample);
    }

    const int fadeInSamples = juce::jmin(trimmedLength,
                                         static_cast<int>(currentSampleRate * 0.002));

    const int fadeOutSamples = juce::jmin(trimmedLength,
                                          static_cast<int>(currentSampleRate * 0.008));

    if (fadeInSamples > 1)
        processedBuffer.applyGainRamp(0, 0, fadeInSamples, 0.0f, 1.0f);

    if (fadeOutSamples > 1)
    {
        const int fadeOutStart = juce::jmax(0, trimmedLength - fadeOutSamples);
        processedBuffer.applyGainRamp(0, fadeOutStart, fadeOutSamples, 1.0f, 0.0f);
    }

    float processedPeak = processedBuffer.getMagnitude(0, 0, trimmedLength);

    if (processedPeak <= 0.0001f)
    {
        sampleRecorderStatusLabel.setText("Sample Recorder: processed sample too quiet",
                                          juce::dontSendNotification);
        sampleRecorderStatusLabel.setColour(juce::Label::textColourId, juce::Colours::orange);

        appendMidiLogMessage("Sample rejected for "
                             + juce::String(mapping.name)
                             + ": processed signal too quiet.");
        return;
    }

    const float targetPeak = juce::Decibels::decibelsToGain(-1.0f);
    const float normalizeGain = targetPeak / processedPeak;

    processedBuffer.applyGain(normalizeGain);

    processedPeak = processedBuffer.getMagnitude(0, 0, trimmedLength);

    if (targetFile.existsAsFile())
    {
        const auto timestamp = juce::Time::getCurrentTime().formatted("%Y%m%d_%H%M%S");

        auto backupFile = targetFile.getSiblingFile(
            targetFile.getFileNameWithoutExtension()
            + "_backup_"
            + timestamp
            + ".wav"
        );

        if (! targetFile.moveFileTo(backupFile))
        {
            appendMidiLogMessage("Failed to backup old sample: "
                                 + targetFile.getFullPathName());
            return;
        }

        appendMidiLogMessage("Old sample backed up: " + backupFile.getFileName());
    }

    juce::WavAudioFormat wavFormat;

    std::unique_ptr<juce::FileOutputStream> outputStream(targetFile.createOutputStream());

    if (outputStream == nullptr || ! outputStream->openedOk())
    {
        appendMidiLogMessage("Failed to open sample file for writing: "
                             + targetFile.getFullPathName());
        return;
    }

    std::unique_ptr<juce::AudioFormatWriter> writer(
        wavFormat.createWriterFor(outputStream.get(),
                                  currentSampleRate,
                                  1,
                                  24,
                                  {},
                                  0)
    );

    if (writer == nullptr)
    {
        appendMidiLogMessage("Failed to create WAV writer for sample.");
        return;
    }

    outputStream.release();

    if (! writer->writeFromAudioSampleBuffer(processedBuffer, 0, trimmedLength))
    {
        appendMidiLogMessage("Failed to write sample WAV: "
                             + targetFile.getFullPathName());
        return;
    }

    writer.reset();

    reloadSamples();
    saveCurrentKitMetadata();
    saveSettings();

    const double durationMs = (static_cast<double>(trimmedLength) / currentSampleRate) * 1000.0;
    const double peakDb = juce::Decibels::gainToDecibels(processedPeak);

    juce::String status;

    status << "Saved "
           << mapping.name
           << " | "
           << juce::String(durationMs, 0)
           << " ms | peak "
           << juce::String(peakDb, 1)
           << " dB";

    if (clipped)
        status << " | clipping detected";

    sampleRecorderStatusLabel.setText(status, juce::dontSendNotification);
    sampleRecorderStatusLabel.setColour(juce::Label::textColourId,
                                        clipped ? juce::Colours::orange
                                                : juce::Colours::lightgreen);

    appendMidiLogMessage("Saved recorded sample for "
                         + juce::String(mapping.name)
                         + ": "
                         + targetFile.getFullPathName());

    appendMidiLogMessage("Quality processing: auto-trim, DC removal, fade in/out, normalized to -1 dB.");

    if (clipped)
        appendMidiLogMessage("Warning: clipping was detected in the original input. Lower phone/input volume and re-record if needed.");
}

void MainComponent::updateSampleRecorderStatusLabel()
{
    DrumMapping mapping;

    const int note = sampleRecordingTargetNote.load();

    juce::String elementName = "Unknown";

    if (getMappingForNote(note, mapping))
        elementName = mapping.name;

    const int writtenSamples = sampleRecordingWritePosition.load();
    const double elapsedSeconds = currentSampleRate > 0.0
                                ? static_cast<double>(writtenSamples) / currentSampleRate
                                : 0.0;

    const float peak = sampleRecorderInputPeak.load();
    const double peakDb = peak > 0.0001f
                        ? juce::Decibels::gainToDecibels(peak)
                        : -80.0;

    juce::String status;

    status << "Recording "
           << elementName
           << " | "
           << juce::String(elapsedSeconds, 1)
           << " s"
           << " | input "
           << juce::String(peakDb, 1)
           << " dB";

    if (sampleRecorderClipped.load())
        status << " | CLIPPING";

    sampleRecorderStatusLabel.setText(status, juce::dontSendNotification);
    sampleRecorderStatusLabel.setColour(juce::Label::textColourId,
                                        sampleRecorderClipped.load()
                                            ? juce::Colours::orange
                                            : juce::Colours::red);
}