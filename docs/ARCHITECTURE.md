# Architecture

DEDrum Studio is organized around a real-time MIDI-to-audio pipeline.

## High-Level Flow

```text
DED-200 Max
    ↓ MIDI
MIDI Input Manager
    ↓
Drum Mapper
    ↓
Sampler Engine
    ↓
Mixer / Effects
    ↓
Audio Output