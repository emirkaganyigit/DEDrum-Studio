# DEDrum Studio

DEDrum Studio is a standalone electronic drum sampler, practice, and recording application designed around the Donner DED-200 Max electronic drum kit.

The goal of the project is to build a low-latency desktop application that can receive MIDI input from an electronic drum kit, trigger user-loaded drum samples, apply basic effects, play backing tracks, and record drum performances over songs.

## Project Status

Early development.

Current milestone:

- [x] Repository structure
- [x] Initial documentation
- [ ] JUCE standalone app skeleton
- [ ] Audio callback
- [ ] MIDI input monitor
- [ ] First sample trigger
- [ ] Drum kit loader
- [ ] Backing track playback
- [ ] MIDI recording
- [ ] WAV export

## Core Goals

- Standalone desktop app, not a DAW plugin
- Designed primarily for Donner DED-200 Max
- Low-latency MIDI-to-sample playback
- User-loadable drum kits
- Velocity-aware sample playback
- Backing track practice mode
- Drum performance recording
- WAV export for drum covers

## Non-Goals

This project is not intended to compete with full-featured commercial drum instruments such as BFD, Superior Drummer, or SSD.

The initial goal is to build a focused, educational, and portfolio-ready drum application for personal practice and recording.

## Planned Tech Stack

- C++
- JUCE
- CMake
- GitHub
- Windows-first development

## Repository Structure

```text
docs/               Project documentation
src/                Application source code
assets/samples/     User-owned local samples, not committed
kits/               Example kit definitions
screenshots/        UI screenshots for documentation