
## 0.5 `docs/ROADMAP.md`

```markdown
# Roadmap

## Milestone 0 - Repository Foundation

- Create repository structure
- Add README
- Add license
- Add documentation skeleton
- Add example kit definition

## Milestone 1 - JUCE App Skeleton

Goal: create a standalone desktop window using JUCE.

Deliverables:

- CMake-based JUCE project
- Main application window
- Basic UI placeholder

## Milestone 2 - Audio Engine

Goal: initialize the audio device and confirm the audio callback works.

Deliverables:

- Audio device setup
- Test tone or click output
- Basic buffer size notes

## Milestone 3 - MIDI Monitor

Goal: read MIDI input from the Donner DED-200 Max.

Deliverables:

- MIDI input device list
- Selected MIDI input
- On-screen MIDI message monitor

## Milestone 4 - First Sample Trigger

Goal: trigger a WAV sample from a MIDI note.

Deliverables:

- Load one kick sample
- Trigger sample from MIDI note 36
- Velocity affects output level

## Milestone 5 - Full Drum Map

Goal: map the default DED-200 Max notes to drum pieces.

Deliverables:

- Kick
- Snare
- Hi-hat
- Toms
- Crash
- Ride

## Milestone 6 - Kit Loader

Goal: load user-defined drum kits from a JSON file.

Deliverables:

- kit.json parsing
- Sample path validation
- Missing sample warnings

## Milestone 7 - Realistic Playback

Goal: improve musical realism.

Deliverables:

- Velocity layers
- Round-robin samples
- Basic hi-hat state handling
- Cymbal choke support if available

## Milestone 8 - Effects

Goal: add simple mixing tools.

Deliverables:

- Channel gain
- Pan
- Reverb
- Compressor
- Master limiter

## Milestone 9 - Backing Track Player

Goal: allow users to practice over songs.

Deliverables:

- Load audio file
- Play/stop
- Backing track volume
- Basic waveform view

## Milestone 10 - Recording and Export

Goal: record drum performances and export the result.

Deliverables:

- MIDI performance recording
- MIDI playback
- Drum-only WAV export
- Backing track + drums WAV export