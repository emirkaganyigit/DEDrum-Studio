# Technical Decisions

## Decision 001 - Build a Standalone App Instead of a VST Plugin

DEDrum Studio will start as a standalone desktop application rather than a VST plugin.

Reasoning:

- The app should work without REAPER or another DAW.
- Standalone development is easier to test during early development.
- Audio, MIDI, UI, backing track playback, and recording can be controlled in one application.
- A plugin version can be considered later if the internal engine becomes stable.

## Decision 002 - Use C++ and JUCE

The project will use C++ and JUCE.

Reasoning:

- The app requires low-latency real-time audio.
- JUCE provides audio, MIDI, GUI, and cross-platform application tools.
- C++ is appropriate for performance-sensitive audio applications.
- JUCE can support both standalone apps and plugin formats if needed later.

## Decision 003 - Do Not Commit Audio Samples

The repository will not include real drum sample libraries.

Reasoning:

- Drum samples may be copyrighted.
- Users should provide their own legally usable samples.
- The repository should focus on source code, documentation, and kit definition format.