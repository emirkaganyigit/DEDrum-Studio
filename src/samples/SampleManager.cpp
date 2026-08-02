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

void MainComponent::initialiseKitSystem()
{
    kitsRootDirectory = getKitsRootDirectory();

    if (! kitsRootDirectory.isDirectory())
        kitsRootDirectory.createDirectory();

    auto defaultKitDirectory = kitsRootDirectory.getChildFile("Default Kit");

    if (! defaultKitDirectory.isDirectory())
        defaultKitDirectory.createDirectory();

    currentKitDirectory = defaultKitDirectory;
    sampleDirectory = currentKitDirectory;

    saveCurrentKitMetadata();
    updateKitControls();
    updateSampleFolderLabel();
    refreshKitList();

    appendMidiLogMessage("Kit system ready: " + currentKitDirectory.getFileName());
}

juce::File MainComponent::getKitsRootDirectory() const
{
    auto kitsDirectory = juce::File::getCurrentWorkingDirectory()
                             .getChildFile("kits");

    if (! kitsDirectory.isDirectory())
        kitsDirectory.createDirectory();

    return kitsDirectory;
}

void MainComponent::refreshKitList()
{
    if (! kitsRootDirectory.isDirectory())
        kitsRootDirectory = getKitsRootDirectory();

    juce::Array<juce::File> kitDirectories;
    kitsRootDirectory.findChildFiles(kitDirectories,
                                     juce::File::findDirectories,
                                     false);

    juce::StringArray kitNames;

    for (const auto& directory : kitDirectories)
    {
        if (directory.isDirectory())
            kitNames.add(directory.getFileName());
    }

    if (! kitNames.contains("Default Kit"))
        kitNames.add("Default Kit");

    kitNames.sort(true);

    kitBox.clear(juce::dontSendNotification);

    for (int i = 0; i < kitNames.size(); ++i)
        kitBox.addItem(kitNames[i], i + 1);

    const auto currentName = currentKitDirectory.isDirectory()
                           ? currentKitDirectory.getFileName()
                           : "Default Kit";

    const int currentIndex = kitNames.indexOf(currentName);

    if (currentIndex >= 0)
        kitBox.setSelectedId(currentIndex + 1, juce::dontSendNotification);
    else if (kitNames.size() > 0)
        kitBox.setSelectedId(1, juce::dontSendNotification);

    updateKitControls();
}

void MainComponent::createNewKit()
{
    newKitWindow = std::make_unique<juce::AlertWindow>(
        "New Kit",
        "Enter a name for the new drum kit.",
        juce::AlertWindow::NoIcon
    );

    auto* window = newKitWindow.get();

    window->addTextEditor("kitName", "New Kit", "Kit Name:");
    window->addButton("Create", 1, juce::KeyPress(juce::KeyPress::returnKey));
    window->addButton("Cancel", 0, juce::KeyPress(juce::KeyPress::escapeKey));

    juce::Component::SafePointer<MainComponent> safeThis(this);

    window->enterModalState(
        true,
        juce::ModalCallbackFunction::create(
            [safeThis](int result)
            {
                if (safeThis == nullptr)
                    return;

                auto* activeWindow = safeThis->newKitWindow.get();

                if (activeWindow == nullptr)
                    return;

                if (result != 1)
                {
                    safeThis->newKitWindow.reset();
                    return;
                }

                auto kitName = safeThis->sanitiseKitName(
                    activeWindow->getTextEditorContents("kitName")
                );

                safeThis->newKitWindow.reset();

                if (kitName.isEmpty())
                {
                    safeThis->appendMidiLogMessage("Kit creation cancelled: empty kit name.");
                    return;
                }

                if (! safeThis->kitsRootDirectory.isDirectory())
                    safeThis->kitsRootDirectory = safeThis->getKitsRootDirectory();

                auto newKitDirectory = safeThis->kitsRootDirectory.getChildFile(kitName);

                if (newKitDirectory.isDirectory())
                {
                    safeThis->appendMidiLogMessage("Kit already exists, selecting it: " + kitName);
                    safeThis->selectKitByName(kitName);
                    return;
                }

                if (! newKitDirectory.createDirectory())
                {
                    safeThis->appendMidiLogMessage("Failed to create kit: "
                                                   + newKitDirectory.getFullPathName());
                    return;
                }

                safeThis->currentKitDirectory = newKitDirectory;
                safeThis->sampleDirectory = safeThis->currentKitDirectory;

                safeThis->saveCurrentKitMetadata();
                safeThis->refreshKitList();
                safeThis->updateKitControls();
                safeThis->updateSampleFolderLabel();
                safeThis->reloadSamples();
                safeThis->saveSettings();

                safeThis->appendMidiLogMessage("Created new kit: "
                                               + safeThis->currentKitDirectory.getFileName());
            }
        ),
        false
    );
}

void MainComponent::saveCurrentKitMetadata()
{
    if (! currentKitDirectory.isDirectory())
        return;

    juce::StringArray sampleLines;

    for (int note = 0; note < 128; ++note)
    {
        DrumMapping mapping;

        if (! getMappingForNote(note, mapping))
            continue;

        auto key = juce::String(mapping.name)
                       .toLowerCase()
                       .replace(" ", "_")
                       .replace("-", "_");

        juce::String line;

        line << "    \""
             << key
             << "\": \""
             << mapping.sampleFilename
             << "\"";

        sampleLines.add(line);
    }

    auto safeKitName = currentKitDirectory.getFileName().replace("\"", "\\\"");

    juce::String json;

    json << "{\n";
    json << "  \"name\": \"" << safeKitName << "\",\n";
    json << "  \"version\": 1,\n";
    json << "  \"sample_format\": \"wav\",\n";
    json << "  \"sample_quality\": {\n";
    json << "    \"auto_trim_silence\": true,\n";
    json << "    \"fade_in_ms\": 2,\n";
    json << "    \"fade_out_ms\": 8,\n";
    json << "    \"normalize_peak_db\": -1.0,\n";
    json << "    \"detect_clipping\": true\n";
    json << "  },\n";
    json << "  \"samples\": {\n";
    json << sampleLines.joinIntoString(",\n") << "\n";
    json << "  }\n";
    json << "}\n";

    const auto metadataFile = currentKitDirectory.getChildFile("kit.json");

    if (! metadataFile.replaceWithText(json))
    {
        appendMidiLogMessage("Failed to save kit metadata: " + metadataFile.getFullPathName());
        return;
    }

    appendMidiLogMessage("Saved kit metadata: " + metadataFile.getFullPathName());
}

void MainComponent::selectKitByName(const juce::String& kitName)
{
    if (kitName.isEmpty())
        return;

    if (! kitsRootDirectory.isDirectory())
        kitsRootDirectory = getKitsRootDirectory();

    const auto safeKitName = sanitiseKitName(kitName);
    const auto selectedDirectory = kitsRootDirectory.getChildFile(safeKitName);

    if (! selectedDirectory.isDirectory())
    {
        appendMidiLogMessage("Kit not found: " + safeKitName);
        return;
    }

    if (selectedDirectory == currentKitDirectory)
        return;

    for (auto& voice : voices)
        voice.active = false;

    currentKitDirectory = selectedDirectory;
    sampleDirectory = currentKitDirectory;

    updateKitControls();
    updateSampleFolderLabel();
    reloadSamples();
    saveSettings();

    appendMidiLogMessage("Selected kit: " + currentKitDirectory.getFileName());
}

void MainComponent::updateKitControls()
{
    const auto kitName = currentKitDirectory.isDirectory()
                       ? currentKitDirectory.getFileName()
                       : "No Kit";

    kitLabel.setTooltip("Current Kit: " + kitName);
    kitBox.setTooltip("Current Kit: " + kitName);
    newKitButton.setTooltip("Create a new empty drum kit folder.");
    saveKitButton.setTooltip("Save kit metadata.");
}

juce::String MainComponent::sanitiseKitName(const juce::String& name) const
{
    auto safeName = name.trim();

    static const juce::String invalidCharacters("\\/:*?\"<>|");

    for (int i = 0; i < invalidCharacters.length(); ++i)
        safeName = safeName.replaceCharacter(invalidCharacters[i], '_');

    while (safeName.contains("  "))
        safeName = safeName.replace("  ", " ");

    safeName = safeName.substring(0, 64).trim();

    if (safeName == "." || safeName == "..")
        return "New Kit";

    return safeName;
}