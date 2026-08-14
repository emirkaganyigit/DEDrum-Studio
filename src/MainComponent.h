#pragma once

#include <JuceHeader.h>
#include <array>
#include <atomic>
#include <cstdint>
#include <memory>

class MainComponent final : public juce::AudioAppComponent,
                            public juce::MidiInputCallback,
                            private juce::Timer
{
public:
    MainComponent();
    ~MainComponent() override;

    void prepareToPlay(int samplesPerBlockExpected, double sampleRate) override;
    void getNextAudioBlock(const juce::AudioSourceChannelInfo& bufferToFill) override;
    void releaseResources() override;

    void handleIncomingMidiMessage(juce::MidiInput* source,
                                   const juce::MidiMessage& message) override;

    void paint(juce::Graphics& g) override;
    void resized() override;
    void timerCallback() override;

private:
    enum class VoiceType
    {
        Kick,
        Snare,
        Tom,
        HiHat,
        PedalHiHat,
        Cymbal,
        Ride
    };

    struct DrumMapping
    {
        int note = 0;
        const char* name = "";
        VoiceType type = VoiceType::Kick;
        double startFrequency = 100.0;
        double endFrequency = 50.0;
        double durationSeconds = 0.20;
        int chokeGroup = 0;
        const char* sampleFilename = "";
    };

    struct DrumVoice
    {
        bool active = false;

        int note = 0;
        int samplePosition = 0;
        int durationSamples = 1;
        int chokeGroup = 0;

        VoiceType type = VoiceType::Kick;

        float velocity = 1.0f;
        float gain = 0.0f;

        double phase = 0.0;
        double startFrequency = 100.0;
        double endFrequency = 50.0;

        bool useSample = false;
        const juce::AudioBuffer<float>* sampleBuffer = nullptr;
        double sampleReadPosition = 0.0;
        double samplePositionIncrement = 1.0;
    };

    struct PendingNoteEvent
    {
        int note = 0;
        int velocityScaled = 0;
    };

    struct SampleSlot
    {
        juce::AudioBuffer<float> buffer;
        double sampleRate = 0.0;
        bool loaded = false;
    };

    class TrackControlPanel;
    class EffectsPanel;
    class SampleRecorderPanel;
    class WaveformView;
    class LevelMeterComponent;
    class OutputHistoryView;

    static constexpr int maxVoiceCount = 48;
    static constexpr int pendingEventQueueSize = 128;
    static constexpr int maxChokeGroupCount = 8;
    static constexpr double chokeRepeatWindowMs = 220.0;
    static constexpr double maxSampleRecordingSeconds = 12.0;

    static constexpr double sampleRecorderPreRollSeconds = 0.030;
    static constexpr double sampleRecorderTriggerThresholdDb = -36.0;
    static constexpr double sampleRecorderStopThresholdDb = -48.0;
    static constexpr double sampleRecorderAutoStopSilenceSeconds = 0.40;
    static constexpr double sampleRecorderMinimumCaptureSeconds = 0.08;

    void updatePhaseDelta();

    void refreshMidiInputList();
    void openSelectedMidiInput();
    void closeMidiInput();

    void configureApplicationProperties();
    void loadSavedSettings();
    void saveSettings();
    std::unique_ptr<juce::XmlElement> getSavedAudioDeviceState();

    void initialiseDefaultSampleDirectory();
    void chooseSampleFolder();
    void reloadSamples();
    void updateSampleFolderLabel();

    void initialiseKitSystem();
    juce::File getKitsRootDirectory() const;
    void refreshKitList();
    void createNewKit();
    void saveCurrentKitMetadata();
    void selectKitByName(const juce::String& kitName);
    void updateKitControls();
    juce::String sanitiseKitName(const juce::String& name) const;

    void chooseBackingTrack();
    bool loadBackingTrackFile(const juce::File& file);
    void toggleBackingTrackPlayback();
    void updateBackingTrackLabel();
    float getNextBackingTrackSample();

    void showTrackControls();
    void showSampleRecorderWindow();

    void showEffectsWindow();
    void prepareMasterEffects();
    void updateMasterEffects();
    void resetMasterEffects();

    double getBackingTrackLengthSeconds();
    double getBackingTrackPositionSeconds();
    void setBackingTrackPositionSeconds(double seconds);
    void skipBackingTrackSeconds(double secondsDelta);

    void setTrackStartDelaySeconds(double seconds);
    double getTrackStartDelaySeconds() const;

    void toggleRecording();
    void startRecording();
    void stopRecording();

    juce::File getRecordingsDirectory() const;
    juce::File createRecordingFile() const;
    void openRecordingsFolder();
    void openLastRecording();

    double getRecordingElapsedSeconds() const;
    void updateRecordingStatusLabel();

    void updateOutputLevelMeters(const juce::AudioBuffer<float>& buffer,
                                 int startSample,
                                 int numSamples);
    float getOutputPeakLeft() const;
    float getOutputPeakRight() const;

    void populateSampleRecorderElementList();
    int getSelectedSampleRecorderNote() const;
    void startSampleRecording();
    void stopSampleRecording();
    void captureSampleRecorderInput(const juce::AudioBuffer<float>& buffer,
                                    int startSample,
                                    int numSamples);
    juce::File getSampleFileForNote(int note) const;
    void processAndSaveRecordedSample(int note,
                                      const juce::AudioBuffer<float>& sourceBuffer,
                                      int numSamples);
    void updateSampleRecorderStatusLabel();

    void showAudioSettings();
    void updateAudioStatusLabel();
    float applyVelocityCurve(float velocity) const;
    float getMixerGainForVoiceType(VoiceType type) const;

    void requestStopAllVoices();
    void stopAllActiveVoices();

    void loadAvailableSamples();
    bool loadSampleForMapping(const DrumMapping& mapping);
    juce::File findSampleFile(const juce::String& filename) const;

    bool getMappingForNote(int note, DrumMapping& mapping) const;
    float getGainForVoiceType(VoiceType type, float velocity) const;

    int getCymbalChokeGroupForNote(int note) const;
    const char* getChokeGroupName(int chokeGroup) const;
    void resetChokeTrackingForGroup(int chokeGroup);
    bool registerRepeatedNoteOffForChoke(int chokeGroup);

    void enqueueNoteEvent(int note, float velocity);
    bool dequeueNoteEvent(PendingNoteEvent& event);

    void enqueueChokeEvent(int chokeGroup);
    bool dequeueChokeEvent(int& chokeGroup);

    void triggerDrumVoice(int note, float velocity);
    DrumVoice* findVoiceToUse();
    void stopVoicesInChokeGroup(int chokeGroup);

    float getNextVoiceSample(DrumVoice& voice);
    float getNextLoadedSample(DrumVoice& voice);
    float getNextNoiseSample();
    void prepareLimiter();

    juce::String formatMidiMessage(const juce::MidiMessage& message) const;
    void appendMidiLogMessage(const juce::String& text);

    juce::Label titleLabel;
    juce::Label statusLabel;

    juce::TextButton testToneButton;
    juce::TextButton audioSettingsButton;
    juce::Label audioStatusLabel;

    juce::Label masterVolumeLabel;
    juce::Slider masterVolumeSlider;
    juce::TextButton panicButton;
    juce::Label velocityCurveLabel;
    juce::Slider velocityCurveSlider;
    juce::Label mixerLabel;

    juce::Label kickLevelLabel;
    juce::Slider kickLevelSlider;

    juce::Label snareLevelLabel;
    juce::Slider snareLevelSlider;

    juce::Label tomLevelLabel;
    juce::Slider tomLevelSlider;

    juce::Label hihatLevelLabel;
    juce::Slider hihatLevelSlider;

    juce::Label cymbalLevelLabel;
    juce::Slider cymbalLevelSlider;

    juce::Label kitLabel;
    juce::ComboBox kitBox;
    juce::TextButton newKitButton;
    juce::TextButton saveKitButton;

    juce::TextButton sampleRecorderWindowButton;

    juce::Label sampleRecorderLabel;
    juce::ComboBox sampleRecorderElementBox;
    juce::TextButton sampleRecordButton;
    juce::TextButton sampleStopButton;
    juce::Label sampleRecorderStatusLabel;

    juce::Label sampleFolderLabel;
    juce::TextButton chooseSampleFolderButton;
    juce::TextButton reloadSamplesButton;

    juce::Label backingTrackLabel;
    juce::TextButton chooseBackingTrackButton;
    juce::TextButton playBackingTrackButton;
    juce::TextButton trackControlsButton;
    juce::TextButton effectsButton;

    juce::Label backingTrackVolumeLabel;
    juce::Slider backingTrackVolumeSlider;

    juce::TextButton recordButton;
    juce::Label recordingStatusLabel;

    juce::Label midiInputLabel;
    juce::ComboBox midiInputBox;
    juce::TextButton refreshMidiButton;
    juce::TextEditor midiMonitor;

    juce::Array<juce::MidiDeviceInfo> availableMidiInputs;
    std::unique_ptr<juce::MidiInput> activeMidiInput;

    std::unique_ptr<juce::FileChooser> sampleFolderChooser;
    std::unique_ptr<juce::FileChooser> backingTrackChooser;
    std::unique_ptr<juce::AlertWindow> newKitWindow;
    std::unique_ptr<juce::DocumentWindow> sampleRecorderWindow;

    juce::File kitsRootDirectory;
    juce::File currentKitDirectory;
    juce::File sampleDirectory;
    juce::File backingTrackFile;
    juce::File currentRecordingFile;

    juce::ApplicationProperties appProperties;

    juce::AudioFormatManager audioFormatManager;
    juce::AudioThumbnailCache thumbnailCache { 8 };

    std::array<SampleSlot, 128> sampleSlots {};

    juce::CriticalSection backingTrackLock;
    juce::AudioBuffer<float> backingTrackBuffer;
    double backingTrackSampleRate = 0.0;
    double backingTrackReadPosition = 0.0;

    std::atomic<bool> backingTrackLoaded { false };
    std::atomic<bool> backingTrackPlaying { false };
    std::atomic<float> backingTrackGain { 0.70f };

    std::atomic<double> trackStartDelaySeconds { 0.0 };
    std::atomic<int> backingTrackDelaySamplesRemaining { 0 };

    juce::TimeSliceThread recordingThread { "DEDrum Recorder Thread" };
    std::unique_ptr<juce::AudioFormatWriter::ThreadedWriter> threadedRecordingWriter;
    std::atomic<juce::AudioFormatWriter::ThreadedWriter*> activeRecordingWriter { nullptr };
    std::atomic<bool> recordingEnabled { false };
    std::atomic<double> recordingStartTimeMs { 0.0 };

    std::atomic<float> outputPeakLeft { 0.0f };
    std::atomic<float> outputPeakRight { 0.0f };

    juce::AudioBuffer<float> sampleRecorderBuffer;
    juce::AudioBuffer<float> sampleRecorderPreRollBuffer;

    std::atomic<bool> sampleRecordingEnabled { false };
    std::atomic<bool> sampleRecorderArmed { false };
    std::atomic<bool> sampleRecorderHasDetectedSignal { false };
    std::atomic<bool> sampleRecorderPendingAutoStop { false };

    std::atomic<int> sampleRecordingWritePosition { 0 };
    std::atomic<int> sampleRecordingTargetNote { 36 };
    std::atomic<int> sampleRecorderPreRollWritePosition { 0 };
    std::atomic<int> sampleRecorderSilenceSampleCounter { 0 };
    std::atomic<int> sampleRecorderArmSampleCounter { 0 };

    std::atomic<float> sampleRecorderInputPeak { 0.0f };
    std::atomic<bool> sampleRecorderClipped { false };

    std::atomic<bool> testToneEnabled { false };
    std::atomic<float> masterGain { 0.85f };
    std::atomic<float> velocityCurve { 1.0f };
    std::atomic<float> kickLevel { 1.0f };
    std::atomic<float> snareLevel { 1.0f };
    std::atomic<float> tomLevel { 1.0f };
    std::atomic<float> hihatLevel { 1.0f };
    std::atomic<float> cymbalLevel { 1.0f };
    std::atomic<bool> stopAllVoicesRequested { false };

    std::array<PendingNoteEvent, pendingEventQueueSize> pendingNoteEvents {};
    std::atomic<int> pendingWriteIndex { 0 };
    std::atomic<int> pendingReadIndex { 0 };

    std::array<int, pendingEventQueueSize> pendingChokeEvents {};
    std::atomic<int> pendingChokeWriteIndex { 0 };
    std::atomic<int> pendingChokeReadIndex { 0 };

    std::array<double, maxChokeGroupCount> lastChokeNoteOffMs {};
    std::array<int, maxChokeGroupCount> chokeNoteOffStreak {};

    std::array<DrumVoice, maxVoiceCount> voices {};

    double currentSampleRate = 44100.0;

    double phase = 0.0;
    double phaseDelta = 0.0;
    double testToneFrequency = 440.0;
    float testToneGain = 0.05f;

    juce::dsp::ProcessorDuplicator<juce::dsp::IIR::Filter<float>,
                                   juce::dsp::IIR::Coefficients<float>> bassFilter;

    juce::dsp::ProcessorDuplicator<juce::dsp::IIR::Filter<float>,
                                   juce::dsp::IIR::Coefficients<float>> trebleFilter;

    juce::dsp::Reverb ambienceReverb;
    juce::dsp::Limiter<float> outputLimiter;
    juce::AudioBuffer<float> limiterWorkBuffer;

    std::atomic<float> bassGainDb { 0.0f };
    std::atomic<float> trebleGainDb { 0.0f };
    std::atomic<float> ambienceAmount { 0.0f };
    std::atomic<float> roomSizeAmount { 0.35f };
    std::uint32_t noiseState = 0x12345678u;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(MainComponent)
};