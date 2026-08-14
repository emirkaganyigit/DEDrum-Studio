cmake_minimum_required(VERSION 3.22)

project(DEDrumStudio VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_subdirectory(external/JUCE)

juce_add_gui_app(DEDrumStudio
    PRODUCT_NAME "DEDrum Studio"
    COMPANY_NAME "EmirAudio"
    VERSION "0.1.0"
)

juce_generate_juce_header(DEDrumStudio)

target_sources(DEDrumStudio
    PRIVATE
        src/Main.cpp
        src/MainComponent.h
        src/MainComponent.cpp
        src/audio/DrumEngine.cpp
        src/midi/MidiInput.cpp
        src/recording/Recorder.cpp
        src/samples/SampleManager.cpp
        src/settings/Settings.cpp
        src/track/TrackPlayback.cpp
        src/ui/EffectsPanel.cpp
        src/ui/TrackControlPanel.cpp
        src/ui/SampleRecorderPanel.cpp
)

target_compile_definitions(DEDrumStudio
    PRIVATE
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
)

target_link_libraries(DEDrumStudio
    PRIVATE
        juce::juce_gui_extra
        juce::juce_audio_utils
        juce::juce_audio_devices
        juce::juce_audio_formats
        juce::juce_dsp

    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags
)