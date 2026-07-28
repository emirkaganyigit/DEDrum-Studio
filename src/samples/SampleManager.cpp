#include "../MainComponent.h"

void MainComponent::initialiseDefaultSampleDirectory()
{
    sampleDirectory = juce::File::getCurrentWorkingDirectory()
                          .getChildFile("assets")
                          .getChildFile("samples");

    if (! sampleDirectory.isDirectory())
    {
        auto searchDir = juce::File::getSpecialLocation(juce::File::currentExecutableFile)
                             .getParentDirectory();

        for (int i = 0; i < 8; ++i)
        {
            auto candidate = searchDir.getChildFile("assets")
                                      .getChildFile("samples");

            if (candidate.isDirectory())
            {
                sampleDirectory = candidate;
                break;
            }

            searchDir = searchDir.getParentDirectory();
        }
    }

    updateSampleFolderLabel();
}

void MainComponent::chooseSampleFolder()
{
    sampleFolderChooser = std::make_unique<juce::FileChooser>(
        "Choose sample folder",
        sampleDirectory,
        "*"
    );

    juce::Component::SafePointer<MainComponent> safeThis(this);

    sampleFolderChooser->launchAsync(
        juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectDirectories,
        [safeThis](const juce::FileChooser& chooser)
        {
            if (safeThis == nullptr)
                return;

            const auto result = chooser.getResult();

            if (! result.isDirectory())
                return;

            safeThis->sampleDirectory = result;
            safeThis->updateSampleFolderLabel();
            safeThis->reloadSamples();
            safeThis->saveSettings();
        }
    );
}

void MainComponent::reloadSamples()
{
    for (auto& voice : voices)
        voice.active = false;

    loadAvailableSamples();
}

void MainComponent::updateSampleFolderLabel()
{
    sampleFolderLabel.setText("Sample Folder: " + sampleDirectory.getFullPathName(),
                              juce::dontSendNotification);
}

void MainComponent::loadAvailableSamples()
{
    for (auto& voice : voices)
        voice.active = false;

    for (auto& slot : sampleSlots)
    {
        slot.loaded = false;
        slot.sampleRate = 0.0;
        slot.buffer.setSize(0, 0);
    }

    appendMidiLogMessage("Scanning sample folder: " + sampleDirectory.getFullPathName());

    int loadedCount = 0;
    int mappedCount = 0;

    for (int note = 0; note < 128; ++note)
    {
        DrumMapping mapping;

        if (getMappingForNote(note, mapping))
        {
            ++mappedCount;

            if (loadSampleForMapping(mapping))
                ++loadedCount;
        }
    }

    appendMidiLogMessage("Sample scan complete. Loaded "
                         + juce::String(loadedCount)
                         + " of "
                         + juce::String(mappedCount)
                         + " mapped samples.");

    appendMidiLogMessage("Expected WAV names: kick.wav, snare_head.wav, snare_rim.wav, tom_1.wav, tom_2.wav, floor_tom.wav, hihat_closed.wav, hihat_open.wav, hihat_pedal.wav, crash_1_bow.wav, crash_1_edge.wav, crash_2.wav, ride_bow.wav, ride_edge.wav");
}

bool MainComponent::loadSampleForMapping(const DrumMapping& mapping)
{
    if (mapping.note < 0 || mapping.note >= static_cast<int>(sampleSlots.size()))
        return false;

    const juce::String filename(mapping.sampleFilename);

    if (filename.isEmpty())
        return false;

    const auto sampleFile = findSampleFile(filename);

    if (! sampleFile.existsAsFile())
        return false;

    std::unique_ptr<juce::AudioFormatReader> reader(audioFormatManager.createReaderFor(sampleFile));

    if (reader == nullptr)
    {
        appendMidiLogMessage("Failed to read sample: " + sampleFile.getFullPathName());
        return false;
    }

    const auto lengthInSamples = static_cast<int>(reader->lengthInSamples);

    if (lengthInSamples <= 0)
    {
        appendMidiLogMessage("Sample is empty: " + sampleFile.getFullPathName());
        return false;
    }

    auto& slot = sampleSlots[static_cast<size_t>(mapping.note)];

    slot.buffer.setSize(static_cast<int>(reader->numChannels), lengthInSamples);
    reader->read(&slot.buffer,
                 0,
                 lengthInSamples,
                 0,
                 true,
                 true);

    slot.sampleRate = reader->sampleRate;
    slot.loaded = true;

    appendMidiLogMessage("Loaded sample for " + juce::String(mapping.name) + ": " + sampleFile.getFullPathName());

    return true;
}

juce::File MainComponent::findSampleFile(const juce::String& filename) const
{
    auto sampleFile = sampleDirectory.getChildFile(filename);

    if (sampleFile.existsAsFile())
        return sampleFile;

    sampleFile = juce::File::getCurrentWorkingDirectory()
                     .getChildFile("assets")
                     .getChildFile("samples")
                     .getChildFile(filename);

    if (sampleFile.existsAsFile())
        return sampleFile;

    auto searchDir = juce::File::getSpecialLocation(juce::File::currentExecutableFile)
                         .getParentDirectory();

    for (int i = 0; i < 8; ++i)
    {
        auto candidate = searchDir.getChildFile("assets")
                                  .getChildFile("samples")
                                  .getChildFile(filename);

        if (candidate.existsAsFile())
            return candidate;

        searchDir = searchDir.getParentDirectory();
    }

    return sampleFile;
}