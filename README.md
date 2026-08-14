# DEDrum Studio

DEDrum Studio is a standalone desktop drum application built with C++, JUCE, and CMake.

The project is designed for the Donner DED-200 Max electronic drum kit. It receives MIDI input from the drum module, triggers mapped drum samples with low latency, manages custom drum kits, records new samples directly into kits, plays backing tracks, applies basic master effects, and records the final mixed output to WAV.

## Current Features

- Standalone JUCE desktop application
- MIDI input selection and live MIDI monitor
- Donner DED-200 Max MIDI note mapping
- Velocity-sensitive drum triggering
- Drum kit folder management
- Create and switch between different drum kits
- User-selectable sample folder
- WAV sample playback with synthetic fallback sounds
- Built-in Sample Recorder window
- Record one-shot samples directly into the selected kit
- Manual sample preview
- Re-record flow with automatic backup of existing samples
- Sample quality processing:
  - One-shot capture
  - Pre-roll to avoid cutting the transient
  - Automatic silence trimming
  - DC offset removal
  - Short fade in / fade out
  - Peak normalization to approximately -1 dB
  - Clipping detection and rejection
- Master volume control
- Global velocity curve control
- Drum group mixer:
  - Kick
  - Snare
  - Toms
  - Hi-hat
  - Cymbals
- Cymbal choke detection for crash and ride pads
- Audio settings dialog
- Live audio device status:
  - Device name
  - Sample rate
  - Buffer size
  - Estimated latency
  - CPU usage
- Backing track loading and playback
- Track transport controls:
  - Play / pause
  - Restart
  - Skip backward
  - Skip forward
  - Timeline seeking
  - Start delay
- Waveform timeline view
- Master effects:
  - Bass
  - Treble
  - Ambience
  - Room size
- Output limiter
- WAV recording of the final mixed output
- Recording level meter
- Live recording level graph
- Persistent settings

## Target Hardware

The project is primarily tested with:

- Donner DED-200 Max electronic drum kit
- USB MIDI connection
- Windows audio output
- Optional audio input for recording samples

Bluetooth audio is not recommended for live electronic drums because it usually adds noticeable latency. A wired audio output or low-latency audio interface is recommended.

For recording samples into the app, the source sound must reach the computer as an audio input. Recommended options include:

- Phone / audio source into a USB audio interface
- Phone / audio source into computer line input
- Phone speaker into laptop microphone, with lower quality

## MIDI Mapping

The current mapping is based on the Donner DED-200 Max MIDI output.

| Drum Part | MIDI Note | Sample Filename |
|---|---:|---|
| Kick | 36 | `kick.wav` |
| Snare Head | 38 | `snare_head.wav` |
| Snare Rim | 37 | `snare_rim.wav` |
| Tom 1 | 48 | `tom_1.wav` |
| Tom 2 | 45 | `tom_2.wav` |
| Floor Tom | 43 | `floor_tom.wav` |
| Hi-hat Closed | 42 | `hihat_closed.wav` |
| Hi-hat Open | 46 | `hihat_open.wav` |
| Hi-hat Pedal | 44 | `hihat_pedal.wav` |
| Crash 1 Bow | 49 | `crash_1_bow.wav` |
| Crash 1 Edge | 55 | `crash_1_edge.wav` |
| Crash 2 | 57 | `crash_2.wav` |
| Ride Bow | 51 | `ride_bow.wav` |
| Ride Edge | 59 | `ride_edge.wav` |

If a sample is missing, DEDrum Studio uses a synthetic fallback sound so the pad can still be tested.

## Kit System

DEDrum Studio includes a built-in drum kit system. Each kit is stored as a separate folder under the `kits/` directory.

Example kit structure:

```text
kits/
└── My Drum Kit/
    ├── kit.json
    ├── kick.wav
    ├── snare_head.wav
    ├── snare_rim.wav
    ├── tom_1.wav
    ├── tom_2.wav
    ├── floor_tom.wav
    ├── hihat_closed.wav
    ├── hihat_open.wav
    ├── hihat_pedal.wav
    ├── crash_1_bow.wav
    ├── crash_1_edge.wav
    ├── crash_2.wav
    ├── ride_bow.wav
    └── ride_edge.wav
```

The app can create and switch between different drum kits from the main window.

A kit contains:

- `kit.json` metadata
- WAV samples for mapped drum elements
- Optional backup samples created during re-recording

User-created kits and recorded samples are local runtime data and should not be committed to the repository.

## Sample Recorder

The Sample Recorder is available from a separate window.

It allows recording one-shot drum samples directly into the currently selected kit.

Workflow:

1. Select or create a kit.
2. Open the `Sample Recorder` window.
3. Select a drum element, such as Kick, Snare Head, or Ride Bow.
4. Press `Record Sample`.
5. Play the source sound into the selected audio input.
6. The app waits for the input signal, captures the sample, processes it, and saves it into the current kit folder.
7. Use `Preview Sample` to hear the result.
8. Use `Re-record Sample` to replace an existing sample.

The recorder does not automatically preview the sample after saving. Preview is manual through the `Preview Sample` button.

### Sample Processing

Recorded samples are automatically processed before being saved:

- One-shot capture
- Pre-roll to avoid cutting the transient
- Automatic silence trimming
- DC offset removal
- Short fade in / fade out
- Peak normalization to approximately -1 dB
- Clipping detection and rejection
- Automatic backup when re-recording an existing sample

If clipping is detected, the sample is rejected instead of being saved. Lower the source or input volume and record again.

## Sample Folder

Sample files are not included in this repository.

This is intentional because most drum samples are copyrighted. Users should provide their own legally usable WAV samples.

Expected sample names:

```text
kick.wav
snare_head.wav
snare_rim.wav
tom_1.wav
tom_2.wav
floor_tom.wav
hihat_closed.wav
hihat_open.wav
hihat_pedal.wav
crash_1_bow.wav
crash_1_edge.wav
crash_2.wav
ride_bow.wav
ride_edge.wav
```

You can either:

- Create a kit inside the app and record samples into it.
- Select a custom sample folder from inside the app with `Choose Sample Folder`.

## Backing Tracks and Recording

DEDrum Studio can load a backing track and record the final mixed output.

The recorded WAV includes:

- Backing track audio
- Live drum sample playback
- Master volume
- Bass / treble / ambience effects
- Output limiter

Recordings are saved into:

```text
recordings/
```

The recording system currently exports WAV files.

## Project Structure

```text
src/
│   Main.cpp
│   MainComponent.cpp
│   MainComponent.h
│
├── audio/
│   └── DrumEngine.cpp
│
├── midi/
│   └── MidiInput.cpp
│
├── recording/
│   └── Recorder.cpp
│
├── samples/
│   └── SampleManager.cpp
│
├── settings/
│   └── Settings.cpp
│
├── track/
│   └── TrackPlayback.cpp
│
└── ui/
    ├── EffectsPanel.cpp
    ├── SampleRecorderPanel.cpp
    └── TrackControlPanel.cpp
```

## Main Modules

### `MainComponent.cpp`

Contains the main application UI layout, audio callback, timer updates, audio status display, audio settings dialog, and top-level window controls.

### `audio/DrumEngine.cpp`

Contains the drum voice engine, note mapping, velocity curve, mixer gain logic, choke logic, master effects, limiter, and fallback synthesis.

### `midi/MidiInput.cpp`

Handles MIDI device selection, MIDI input opening, MIDI event parsing, and MIDI monitor logging.

### `samples/SampleManager.cpp`

Handles sample folder selection, kit folder management, WAV sample loading, sample lookup, kit metadata, and kit switching.

### `track/TrackPlayback.cpp`

Handles backing track loading, playback, seeking, position control, skip controls, and start delay.

### `recording/Recorder.cpp`

Handles final mix WAV recording, sample recording, one-shot capture, sample processing, recording status, recording folder access, and output level metering.

### `ui/TrackControlPanel.cpp`

Contains the track control window, waveform view, output level meter, and live recording level graph.

### `ui/EffectsPanel.cpp`

Contains the master effects window for bass, treble, ambience, and room size.

### `ui/SampleRecorderPanel.cpp`

Contains the separate Sample Recorder window, element selection, input level display, manual preview, and re-record flow UI.

## Build Requirements

- Windows
- Git
- CMake
- Visual Studio Build Tools 2026 or compatible MSVC toolchain
- JUCE source code as a Git submodule in `external/JUCE`

## Build Instructions

Clone the repository including submodules:

```bat
git clone --recurse-submodules <repository-url>
cd dedrum-studio
```

Configure the project:

```bat
cmake -S . -B build -G "Visual Studio 18 2026" -A x64
```

Build Debug:

```bat
cmake --build build --config Debug
```

Run Debug:

```bat
"build\DEDrumStudio_artefacts\Debug\DEDrum Studio.exe"
```

Build Release:

```bat
cmake --build build --config Release
```

Run Release:

```bat
"build\DEDrumStudio_artefacts\Release\DEDrum Studio.exe"
```

## Usage

1. Connect the Donner DED-200 Max to the computer via USB.
2. Open DEDrum Studio.
3. Open `Audio Settings`.
4. Choose the correct output device.
5. Choose the correct input device if you want to record samples.
6. Select the DED-200 Max MIDI input from the MIDI input list.
7. Select or create a drum kit.
8. Open `Sample Recorder` if you want to record samples into the selected kit.
9. Hit the pads and check the MIDI monitor.
10. Load a backing track if needed.
11. Open `Track Controls` for waveform, transport, seeking, and recording tools.
12. Open `Effects` to adjust bass, treble, ambience, and room size.
13. Press `Record` to capture the final mixed output as a WAV file.

## Recommended Audio Settings

For live playing, use the lowest stable buffer size.

Typical starting point:

```text
Sample rate: 48000 Hz
Buffer size: 128 - 256 samples
```

If clicks, pops, or glitches occur, increase the buffer size.

Bluetooth audio is not recommended because of high latency.

For sample recording, avoid clipping. If the sample is rejected because of clipping, lower the phone, source, microphone, or interface input level and record again.

## Repository Notes

The repository should not include user-recorded samples, backing tracks, or final recordings.

Ignored runtime data should include:

```text
recordings/
kits/*
audio sample files
backing tracks
build/
```

The repository may include only example metadata or placeholder files, such as:

```text
kits/example-kit/kit.json
assets/samples/.gitkeep
screenshots/.gitkeep
```

## Known Limitations

- Only WAV recording is currently implemented.
- MP3 export is not implemented yet.
- Advanced per-piece mixer routing is not implemented yet.
- The sample engine currently expects one sample per mapped drum articulation.
- Velocity layer support is not implemented yet.
- Automatic sample preview is intentionally not enabled.
- No installer is provided yet.
- The UI is functional but not yet fully polished visually.

## Roadmap

Planned future improvements:

- Per-piece sample layers
- Velocity layer support
- Per-piece pan and effects
- Better kit preset import/export
- Metronome
- Count-in recording
- MP3 export
- Installer packaging
- Improved UI theme
- ASIO-focused low-latency setup guide
- Optional sample quality controls:
  - Input gain
  - Trigger threshold
  - Stop threshold
  - Normalize target
  - Fade duration

## License

This project is licensed under the AGPL-3.0 license.

JUCE is used under its open-source licensing terms. Commercial distribution may require reviewing JUCE licensing requirements separately.

## Author

Created by Emir Kagan Yigit as a C++ / JUCE electronic drum software project.