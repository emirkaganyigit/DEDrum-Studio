#include "../MainComponent.h"

void MainComponent::configureApplicationProperties()
{
    juce::PropertiesFile::Options options;

    options.applicationName = "DEDrumStudio";
    options.filenameSuffix = "settings";
    options.folderName = "DEDrum Studio";
    options.osxLibrarySubFolder = "Application Support";

    appProperties.setStorageParameters(options);
}

void MainComponent::loadSavedSettings()
{
    auto* settings = appProperties.getUserSettings();

    if (settings == nullptr)
        return;

    const auto savedSampleFolder = settings->getValue("sampleFolder");

    if (savedSampleFolder.isNotEmpty())
    {
        const juce::File savedDirectory(savedSampleFolder);

        if (savedDirectory.isDirectory())
        {
            sampleDirectory = savedDirectory;
            updateSampleFolderLabel();
        }
    }

    const auto savedCurrentKitPath = settings->getValue("currentKitPath");

    if (savedCurrentKitPath.isNotEmpty())
    {
        const juce::File savedKitDirectory(savedCurrentKitPath);

        if (savedKitDirectory.isDirectory())
        {
            currentKitDirectory = savedKitDirectory;
            sampleDirectory = currentKitDirectory;
            updateKitControls();
            updateSampleFolderLabel();
        }
    }

    const auto savedMasterGain = static_cast<float>(
        settings->getDoubleValue("masterGain", static_cast<double>(masterGain.load()))
    );

    const auto safeMasterGain = juce::jlimit(0.0f, 1.25f, savedMasterGain);

    masterGain.store(safeMasterGain);
    masterVolumeSlider.setValue(safeMasterGain, juce::dontSendNotification);

    const auto savedVelocityCurve = static_cast<float>(
        settings->getDoubleValue("velocityCurve", static_cast<double>(velocityCurve.load()))
    );

    const auto safeVelocityCurve = juce::jlimit(0.40f, 2.50f, savedVelocityCurve);

    velocityCurve.store(safeVelocityCurve);
    velocityCurveSlider.setValue(safeVelocityCurve, juce::dontSendNotification);

    auto loadLevelSetting = [settings](const juce::String& key,
                                       std::atomic<float>& target,
                                       juce::Slider& slider)
    {
        const auto savedValue = static_cast<float>(
            settings->getDoubleValue(key, static_cast<double>(target.load()))
        );

        const auto safeValue = juce::jlimit(0.0f, 1.50f, savedValue);

        target.store(safeValue);
        slider.setValue(safeValue, juce::dontSendNotification);
    };

    loadLevelSetting("kickLevel", kickLevel, kickLevelSlider);
    loadLevelSetting("snareLevel", snareLevel, snareLevelSlider);
    loadLevelSetting("tomLevel", tomLevel, tomLevelSlider);
    loadLevelSetting("hihatLevel", hihatLevel, hihatLevelSlider);
    loadLevelSetting("cymbalLevel", cymbalLevel, cymbalLevelSlider);

    const auto savedBackingGain = static_cast<float>(
        settings->getDoubleValue("backingTrackGain", static_cast<double>(backingTrackGain.load()))
    );

    const auto safeBackingGain = juce::jlimit(0.0f, 1.25f, savedBackingGain);

    backingTrackGain.store(safeBackingGain);
    backingTrackVolumeSlider.setValue(safeBackingGain, juce::dontSendNotification);

    const auto savedBackingTrackPath = settings->getValue("backingTrackFile");

    if (savedBackingTrackPath.isNotEmpty())
    {
        const juce::File savedBackingTrack(savedBackingTrackPath);

        if (savedBackingTrack.existsAsFile())
            loadBackingTrackFile(savedBackingTrack);
    }

    const auto savedTrackStartDelay = settings->getDoubleValue(
        "trackStartDelaySeconds",
        trackStartDelaySeconds.load()
    );

    trackStartDelaySeconds.store(juce::jlimit(0.0, 10.0, savedTrackStartDelay));

    bassGainDb.store(static_cast<float>(
        juce::jlimit(-12.0,
                     12.0,
                     settings->getDoubleValue("bassGainDb", static_cast<double>(bassGainDb.load())))
    ));

    trebleGainDb.store(static_cast<float>(
        juce::jlimit(-12.0,
                     12.0,
                     settings->getDoubleValue("trebleGainDb", static_cast<double>(trebleGainDb.load())))
    ));

    ambienceAmount.store(static_cast<float>(
        juce::jlimit(0.0,
                     1.0,
                     settings->getDoubleValue("ambienceAmount", static_cast<double>(ambienceAmount.load())))
    ));

    roomSizeAmount.store(static_cast<float>(
        juce::jlimit(0.10,
                     1.0,
                     settings->getDoubleValue("roomSizeAmount", static_cast<double>(roomSizeAmount.load())))
    ));

    updateMasterEffects();

    appendMidiLogMessage("Loaded saved settings.");
}

void MainComponent::saveSettings()
{
    auto* settings = appProperties.getUserSettings();

    if (settings == nullptr)
        return;

    settings->setValue("sampleFolder", sampleDirectory.getFullPathName());

    settings->setValue("currentKitPath", currentKitDirectory.getFullPathName());
    settings->setValue("currentKitName", currentKitDirectory.getFileName());

    settings->setValue("masterGain", static_cast<double>(masterGain.load()));
    settings->setValue("velocityCurve", static_cast<double>(velocityCurve.load()));

    settings->setValue("bassGainDb", static_cast<double>(bassGainDb.load()));
    settings->setValue("trebleGainDb", static_cast<double>(trebleGainDb.load()));
    settings->setValue("ambienceAmount", static_cast<double>(ambienceAmount.load()));
    settings->setValue("roomSizeAmount", static_cast<double>(roomSizeAmount.load()));

    settings->setValue("backingTrackGain", static_cast<double>(backingTrackGain.load()));
    settings->setValue("trackStartDelaySeconds", trackStartDelaySeconds.load());

    if (backingTrackFile.existsAsFile())
        settings->setValue("backingTrackFile", backingTrackFile.getFullPathName());

    settings->setValue("kickLevel", static_cast<double>(kickLevel.load()));
    settings->setValue("snareLevel", static_cast<double>(snareLevel.load()));
    settings->setValue("tomLevel", static_cast<double>(tomLevel.load()));
    settings->setValue("hihatLevel", static_cast<double>(hihatLevel.load()));
    settings->setValue("cymbalLevel", static_cast<double>(cymbalLevel.load()));

    auto audioDeviceState = deviceManager.createStateXml();

    if (audioDeviceState != nullptr)
        settings->setValue("audioDeviceState", audioDeviceState.get());

    appProperties.saveIfNeeded();
}

std::unique_ptr<juce::XmlElement> MainComponent::getSavedAudioDeviceState()
{
    auto* settings = appProperties.getUserSettings();

    if (settings == nullptr)
        return nullptr;

    return std::unique_ptr<juce::XmlElement>(settings->getXmlValue("audioDeviceState"));
}