# MIDI Mapping

This document records the MIDI note mapping observed from the Donner DED-200 Max drum module.

## Device

- Drum kit: Donner DED-200 Max
- MIDI channel: 10

## Observed note mapping

| Instrument | Zone / Action | MIDI Note | Notes |
|---|---:|---:|---|
| Kick | Pedal | 36 | Main kick trigger |
| Snare | Head | 38 | Main snare trigger |
| Snare | Rim | 37 | Rim / side-stick style trigger |
| Tom 1 | Head | 48 | High tom |
| Tom 2 | Head | 45 | Mid tom |
| Tom 3 | Head | 43 | Floor tom |
| Hi-hat | Closed | 42 | Closed hi-hat trigger |
| Hi-hat | Open | 46 | Open hi-hat trigger |
| Hi-hat | Pedal | 44 | Foot pedal trigger |
| Crash 1 | Bow | 49 | Main crash 1 trigger |
| Crash 1 | Edge | 55 | Crash 1 edge trigger |
| Crash 2 | Bow / Edge | 57 | Crash 2 trigger |
| Ride | Bow | 51 | Main ride trigger |
| Ride | Edge | 59 | Ride edge trigger |

## Choke behavior

Crash 1 choke was observed as repeated Note Off messages for notes 49 and 55.

Ride choke was observed as repeated Note Off messages for notes 51 and 59.

This suggests that cymbal choking should initially be handled by stopping active cymbal voices when extra Note Off messages are received for cymbal notes in the same choke group.

## First implementation targets

The first sampler implementation should prioritize:

1. Kick - note 36
2. Snare head - note 38
3. Closed hi-hat - note 42
4. Open hi-hat - note 46
5. Tom 1 - note 48
6. Tom 2 - note 45
7. Floor tom - note 43
8. Crash 1 bow - note 49
9. Ride bow - note 51

Secondary implementation targets:

1. Snare rim - note 37
2. Crash 1 edge - note 55
3. Crash 2 - note 57
4. Ride edge - note 59
5. Hi-hat pedal - note 44
6. Cymbal choke groups