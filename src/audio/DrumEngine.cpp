#include "../MainComponent.h"

#include <cmath>

float MainComponent::applyVelocityCurve(float velocity) const
{
    const float safeVelocity = juce::jlimit(0.0f, 1.0f, velocity);
    const float curve = juce::jlimit(0.40f, 2.50f, velocityCurve.load(std::memory_order_relaxed));

    return juce::jlimit(0.0f, 1.0f, std::pow(safeVelocity, curve));
}

void MainComponent::requestStopAllVoices()
{
    stopAllVoicesRequested.store(true);
    appendMidiLogMessage("Panic requested. Active voices will be stopped.");
}

void MainComponent::stopAllActiveVoices()
{
    for (auto& voice : voices)
        voice.active = false;

    const int writeIndex = pendingWriteIndex.load(std::memory_order_acquire);
    pendingReadIndex.store(writeIndex, std::memory_order_release);

    const int chokeWriteIndex = pendingChokeWriteIndex.load(std::memory_order_acquire);
    pendingChokeReadIndex.store(chokeWriteIndex, std::memory_order_release);
}

bool MainComponent::getMappingForNote(int note, DrumMapping& mapping) const
{
    switch (note)
    {
        case 36:
            mapping = { 36, "Kick", VoiceType::Kick, 140.0, 45.0, 0.22, 0, "kick.wav" };
            return true;

        case 38:
            mapping = { 38, "Snare Head", VoiceType::Snare, 220.0, 170.0, 0.20, 0, "snare_head.wav" };
            return true;

        case 37:
            mapping = { 37, "Snare Rim", VoiceType::Snare, 320.0, 220.0, 0.12, 0, "snare_rim.wav" };
            return true;

        case 48:
            mapping = { 48, "Tom 1", VoiceType::Tom, 180.0, 105.0, 0.32, 0, "tom_1.wav" };
            return true;

        case 45:
            mapping = { 45, "Tom 2", VoiceType::Tom, 145.0, 85.0, 0.34, 0, "tom_2.wav" };
            return true;

        case 43:
            mapping = { 43, "Floor Tom", VoiceType::Tom, 115.0, 65.0, 0.38, 0, "floor_tom.wav" };
            return true;

        case 42:
            mapping = { 42, "Hi-hat Closed", VoiceType::HiHat, 7000.0, 7000.0, 0.08, 1, "hihat_closed.wav" };
            return true;

        case 46:
            mapping = { 46, "Hi-hat Open", VoiceType::HiHat, 6000.0, 6000.0, 0.45, 1, "hihat_open.wav" };
            return true;

        case 44:
            mapping = { 44, "Hi-hat Pedal", VoiceType::PedalHiHat, 6500.0, 6500.0, 0.12, 1, "hihat_pedal.wav" };
            return true;

        case 49:
            mapping = { 49, "Crash 1 Bow", VoiceType::Cymbal, 650.0, 650.0, 1.35, 2, "crash_1_bow.wav" };
            return true;

        case 55:
            mapping = { 55, "Crash 1 Edge", VoiceType::Cymbal, 780.0, 780.0, 1.20, 2, "crash_1_edge.wav" };
            return true;

        case 57:
            mapping = { 57, "Crash 2", VoiceType::Cymbal, 720.0, 720.0, 1.45, 3, "crash_2.wav" };
            return true;

        case 51:
            mapping = { 51, "Ride Bow", VoiceType::Ride, 480.0, 480.0, 1.30, 4, "ride_bow.wav" };
            return true;

        case 59:
            mapping = { 59, "Ride Edge", VoiceType::Ride, 620.0, 620.0, 1.10, 4, "ride_edge.wav" };
            return true;

        default:
            return false;
    }
}

float MainComponent::getGainForVoiceType(VoiceType type, float velocity) const
{
    const float safeVelocity = juce::jlimit(0.0f, 1.0f, velocity);

    switch (type)
    {
        case VoiceType::Kick:
            return juce::jmap(safeVelocity, 0.15f, 0.95f);

        case VoiceType::Snare:
            return juce::jmap(safeVelocity, 0.12f, 0.85f);

        case VoiceType::Tom:
            return juce::jmap(safeVelocity, 0.12f, 0.85f);

        case VoiceType::HiHat:
            return juce::jmap(safeVelocity, 0.06f, 0.45f);

        case VoiceType::PedalHiHat:
            return juce::jmap(safeVelocity, 0.08f, 0.55f);

        case VoiceType::Cymbal:
            return juce::jmap(safeVelocity, 0.08f, 0.55f);

        case VoiceType::Ride:
            return juce::jmap(safeVelocity, 0.07f, 0.45f);
    }

    return safeVelocity;
}

float MainComponent::getMixerGainForVoiceType(VoiceType type) const
{
    switch (type)
    {
        case VoiceType::Kick:
            return kickLevel.load(std::memory_order_relaxed);

        case VoiceType::Snare:
            return snareLevel.load(std::memory_order_relaxed);

        case VoiceType::Tom:
            return tomLevel.load(std::memory_order_relaxed);

        case VoiceType::HiHat:
        case VoiceType::PedalHiHat:
            return hihatLevel.load(std::memory_order_relaxed);

        case VoiceType::Cymbal:
        case VoiceType::Ride:
            return cymbalLevel.load(std::memory_order_relaxed);
    }

    return 1.0f;
}

int MainComponent::getCymbalChokeGroupForNote(int note) const
{
    switch (note)
    {
        case 49:
        case 55:
            return 2;

        case 57:
            return 3;

        case 51:
        case 59:
            return 4;

        default:
            return 0;
    }
}

const char* MainComponent::getChokeGroupName(int chokeGroup) const
{
    switch (chokeGroup)
    {
        case 2:
            return "Crash 1";

        case 3:
            return "Crash 2";

        case 4:
            return "Ride";

        default:
            return "Unknown";
    }
}

void MainComponent::resetChokeTrackingForGroup(int chokeGroup)
{
    if (chokeGroup <= 0 || chokeGroup >= maxChokeGroupCount)
        return;

    lastChokeNoteOffMs[static_cast<size_t>(chokeGroup)] = 0.0;
    chokeNoteOffStreak[static_cast<size_t>(chokeGroup)] = 0;
}

bool MainComponent::registerRepeatedNoteOffForChoke(int chokeGroup)
{
    if (chokeGroup <= 0 || chokeGroup >= maxChokeGroupCount)
        return false;

    const auto groupIndex = static_cast<size_t>(chokeGroup);
    const double nowMs = juce::Time::getMillisecondCounterHiRes();
    const double previousMs = lastChokeNoteOffMs[groupIndex];

    if (previousMs > 0.0 && (nowMs - previousMs) <= chokeRepeatWindowMs)
        ++chokeNoteOffStreak[groupIndex];
    else
        chokeNoteOffStreak[groupIndex] = 1;

    lastChokeNoteOffMs[groupIndex] = nowMs;

    return chokeNoteOffStreak[groupIndex] >= 2;
}

void MainComponent::enqueueNoteEvent(int note, float velocity)
{
    const int writeIndex = pendingWriteIndex.load(std::memory_order_relaxed);
    const int nextWriteIndex = (writeIndex + 1) % pendingEventQueueSize;

    if (nextWriteIndex == pendingReadIndex.load(std::memory_order_acquire))
        return;

    pendingNoteEvents[writeIndex].note = note;
    pendingNoteEvents[writeIndex].velocityScaled =
        juce::roundToInt(juce::jlimit(0.0f, 1.0f, velocity) * 1000.0f);

    pendingWriteIndex.store(nextWriteIndex, std::memory_order_release);
}

bool MainComponent::dequeueNoteEvent(PendingNoteEvent& event)
{
    const int readIndex = pendingReadIndex.load(std::memory_order_relaxed);

    if (readIndex == pendingWriteIndex.load(std::memory_order_acquire))
        return false;

    event = pendingNoteEvents[readIndex];

    const int nextReadIndex = (readIndex + 1) % pendingEventQueueSize;
    pendingReadIndex.store(nextReadIndex, std::memory_order_release);

    return true;
}

void MainComponent::enqueueChokeEvent(int chokeGroup)
{
    const int writeIndex = pendingChokeWriteIndex.load(std::memory_order_relaxed);
    const int nextWriteIndex = (writeIndex + 1) % pendingEventQueueSize;

    if (nextWriteIndex == pendingChokeReadIndex.load(std::memory_order_acquire))
        return;

    pendingChokeEvents[writeIndex] = chokeGroup;

    pendingChokeWriteIndex.store(nextWriteIndex, std::memory_order_release);
}

bool MainComponent::dequeueChokeEvent(int& chokeGroup)
{
    const int readIndex = pendingChokeReadIndex.load(std::memory_order_relaxed);

    if (readIndex == pendingChokeWriteIndex.load(std::memory_order_acquire))
        return false;

    chokeGroup = pendingChokeEvents[readIndex];

    const int nextReadIndex = (readIndex + 1) % pendingEventQueueSize;
    pendingChokeReadIndex.store(nextReadIndex, std::memory_order_release);

    return true;
}

void MainComponent::triggerDrumVoice(int note, float velocity)
{
    DrumMapping mapping;

    if (! getMappingForNote(note, mapping))
        return;

    if (mapping.chokeGroup != 0)
        stopVoicesInChokeGroup(mapping.chokeGroup);

    auto* voice = findVoiceToUse();

    if (voice == nullptr)
        return;

    const float safeVelocity = juce::jlimit(0.0f, 1.0f, velocity);

    voice->active = true;
    voice->note = note;
    voice->samplePosition = 0;
    voice->durationSamples = juce::jmax(1, static_cast<int>(mapping.durationSeconds * currentSampleRate));
    voice->chokeGroup = mapping.chokeGroup;
    voice->type = mapping.type;
    voice->velocity = safeVelocity;
    voice->gain = getGainForVoiceType(mapping.type, safeVelocity)
                * getMixerGainForVoiceType(mapping.type);
    voice->phase = 0.0;
    voice->startFrequency = mapping.startFrequency;
    voice->endFrequency = mapping.endFrequency;

    voice->useSample = false;
    voice->sampleBuffer = nullptr;
    voice->sampleReadPosition = 0.0;
    voice->samplePositionIncrement = 1.0;

    if (note >= 0 && note < static_cast<int>(sampleSlots.size()))
    {
        const auto& slot = sampleSlots[static_cast<size_t>(note)];

        if (slot.loaded)
        {
            voice->useSample = true;
            voice->sampleBuffer = &slot.buffer;
            voice->sampleReadPosition = 0.0;
            voice->samplePositionIncrement = slot.sampleRate > 0.0
                                           ? slot.sampleRate / currentSampleRate
                                           : 1.0;

            voice->durationSamples = juce::jmax(
                1,
                static_cast<int>(static_cast<double>(slot.buffer.getNumSamples())
                                 / voice->samplePositionIncrement)
            );

            return;
        }
    }
}

MainComponent::DrumVoice* MainComponent::findVoiceToUse()
{
    for (auto& voice : voices)
    {
        if (! voice.active)
            return &voice;
    }

    auto* oldestVoice = &voices[0];

    for (auto& voice : voices)
    {
        if (voice.samplePosition > oldestVoice->samplePosition)
            oldestVoice = &voice;
    }

    return oldestVoice;
}

void MainComponent::stopVoicesInChokeGroup(int chokeGroup)
{
    for (auto& voice : voices)
    {
        if (voice.active && voice.chokeGroup == chokeGroup)
            voice.active = false;
    }
}

float MainComponent::getNextVoiceSample(DrumVoice& voice)
{
    if (! voice.active)
        return 0.0f;

    if (voice.useSample)
        return getNextLoadedSample(voice);

    const auto progress = static_cast<double>(voice.samplePosition)
                        / static_cast<double>(voice.durationSamples);

    float output = 0.0f;

    switch (voice.type)
    {
        case VoiceType::Kick:
        {
            const double startFrequency = voice.startFrequency * juce::jmap(static_cast<double>(voice.velocity),
                                                                            0.0, 1.0,
                                                                            0.75, 1.15);

            const double endFrequency = voice.endFrequency;
            const double frequency = startFrequency * std::pow(endFrequency / startFrequency, progress);
            const double envelope = std::exp(-progress * 9.0);

            output = static_cast<float>(std::sin(voice.phase) * envelope * voice.gain);

            const int clickLengthSamples = juce::jmax(1, static_cast<int>(0.005 * currentSampleRate));

            if (voice.samplePosition < clickLengthSamples)
            {
                const float clickProgress = static_cast<float>(voice.samplePosition)
                                          / static_cast<float>(clickLengthSamples);

                const float clickAmount = juce::jmap(voice.velocity, 0.03f, 0.25f);
                output += (1.0f - clickProgress) * voice.gain * clickAmount;
            }

            voice.phase += juce::MathConstants<double>::twoPi * frequency / currentSampleRate;
            break;
        }

        case VoiceType::Snare:
        {
            const double toneFrequency = voice.startFrequency
                                       * std::pow(voice.endFrequency / voice.startFrequency, progress);

            const double toneEnvelope = std::exp(-progress * 10.0);
            const double noiseEnvelope = std::exp(-progress * 8.0);

            const float tone = static_cast<float>(std::sin(voice.phase) * toneEnvelope);
            const float noise = getNextNoiseSample() * static_cast<float>(noiseEnvelope);

            output = ((tone * 0.35f) + (noise * 0.65f)) * voice.gain;

            voice.phase += juce::MathConstants<double>::twoPi * toneFrequency / currentSampleRate;
            break;
        }

        case VoiceType::Tom:
        {
            const double frequency = voice.startFrequency
                                   * std::pow(voice.endFrequency / voice.startFrequency, progress);

            const double envelope = std::exp(-progress * 5.5);

            output = static_cast<float>(std::sin(voice.phase) * envelope * voice.gain);

            voice.phase += juce::MathConstants<double>::twoPi * frequency / currentSampleRate;
            break;
        }

        case VoiceType::HiHat:
        {
            const double envelope = std::exp(-progress * 12.0);
            const float noise = getNextNoiseSample();

            output = noise * static_cast<float>(envelope) * voice.gain;
            break;
        }

        case VoiceType::PedalHiHat:
        {
            const double envelope = std::exp(-progress * 16.0);
            const float noise = getNextNoiseSample();

            output = noise * static_cast<float>(envelope) * voice.gain;
            break;
        }

        case VoiceType::Cymbal:
        {
            const double envelope = std::exp(-progress * 4.0);
            const float noise = getNextNoiseSample();

            const float ring = static_cast<float>(std::sin(voice.phase) * 0.25);
            output = ((noise * 0.75f) + ring) * static_cast<float>(envelope) * voice.gain;

            voice.phase += juce::MathConstants<double>::twoPi * voice.startFrequency / currentSampleRate;
            break;
        }

        case VoiceType::Ride:
        {
            const double envelope = std::exp(-progress * 5.0);
            const float noise = getNextNoiseSample() * 0.45f;

            const float ping = static_cast<float>(std::sin(voice.phase) * 0.55);
            output = (ping + noise) * static_cast<float>(envelope) * voice.gain;

            voice.phase += juce::MathConstants<double>::twoPi * voice.startFrequency / currentSampleRate;
            break;
        }
    }

    if (voice.phase >= juce::MathConstants<double>::twoPi)
        voice.phase -= juce::MathConstants<double>::twoPi;

    ++voice.samplePosition;

    if (voice.samplePosition >= voice.durationSamples)
        voice.active = false;

    return output;
}

float MainComponent::getNextLoadedSample(DrumVoice& voice)
{
    if (voice.sampleBuffer == nullptr || voice.sampleBuffer->getNumSamples() <= 0)
    {
        voice.active = false;
        return 0.0f;
    }

    const auto& buffer = *voice.sampleBuffer;
    const int totalSamples = buffer.getNumSamples();

    if (voice.sampleReadPosition >= static_cast<double>(totalSamples - 1))
    {
        voice.active = false;
        return 0.0f;
    }

    const int index = static_cast<int>(voice.sampleReadPosition);
    const float fraction = static_cast<float>(voice.sampleReadPosition - static_cast<double>(index));

    float mixedSample = 0.0f;

    for (int channel = 0; channel < buffer.getNumChannels(); ++channel)
    {
        const float sampleA = buffer.getSample(channel, index);
        const float sampleB = buffer.getSample(channel, juce::jmin(index + 1, totalSamples - 1));

        mixedSample += sampleA + ((sampleB - sampleA) * fraction);
    }

    mixedSample /= static_cast<float>(juce::jmax(1, buffer.getNumChannels()));

    voice.sampleReadPosition += voice.samplePositionIncrement;
    ++voice.samplePosition;

    if (voice.sampleReadPosition >= static_cast<double>(totalSamples - 1))
        voice.active = false;

    return mixedSample * voice.gain;
}

void MainComponent::prepareMasterEffects()
{
    juce::dsp::ProcessSpec spec;
    spec.sampleRate = currentSampleRate;
    spec.maximumBlockSize = 2048;
    spec.numChannels = 2;

    bassFilter.prepare(spec);
    trebleFilter.prepare(spec);
    ambienceReverb.prepare(spec);

    bassFilter.reset();
    trebleFilter.reset();
    ambienceReverb.reset();

    updateMasterEffects();
}

void MainComponent::updateMasterEffects()
{
    if (currentSampleRate <= 0.0)
        return;

    const auto bassDb = juce::jlimit(-12.0f, 12.0f, bassGainDb.load(std::memory_order_relaxed));
    const auto trebleDb = juce::jlimit(-12.0f, 12.0f, trebleGainDb.load(std::memory_order_relaxed));
    const auto ambience = juce::jlimit(0.0f, 1.0f, ambienceAmount.load(std::memory_order_relaxed));
    const auto roomSize = juce::jlimit(0.10f, 1.0f, roomSizeAmount.load(std::memory_order_relaxed));

    *bassFilter.state = *juce::dsp::IIR::Coefficients<float>::makeLowShelf(
        currentSampleRate,
        120.0f,
        0.707f,
        juce::Decibels::decibelsToGain(bassDb)
    );

    *trebleFilter.state = *juce::dsp::IIR::Coefficients<float>::makeHighShelf(
        currentSampleRate,
        5500.0f,
        0.707f,
        juce::Decibels::decibelsToGain(trebleDb)
    );

    juce::dsp::Reverb::Parameters params;
    params.roomSize = roomSize;
    params.damping = 0.45f;
    params.wetLevel = ambience * 0.35f;
    params.dryLevel = 1.0f;
    params.width = 1.0f;
    params.freezeMode = 0.0f;

    ambienceReverb.setParameters(params);
}

void MainComponent::resetMasterEffects()
{
    bassGainDb.store(0.0f);
    trebleGainDb.store(0.0f);
    ambienceAmount.store(0.0f);
    roomSizeAmount.store(0.35f);

    updateMasterEffects();
    saveSettings();
}

void MainComponent::prepareLimiter()
{
    juce::dsp::ProcessSpec spec;
    spec.sampleRate = currentSampleRate;
    spec.maximumBlockSize = 2048;
    spec.numChannels = 2;

    outputLimiter.prepare(spec);
    outputLimiter.setThreshold(-1.0f);
    outputLimiter.setRelease(80.0f);
    outputLimiter.reset();
}

float MainComponent::getNextNoiseSample()
{
    noiseState = (noiseState * 1664525u) + 1013904223u;

    const auto value = static_cast<int>((noiseState >> 16u) & 0x7fffu);
    return (static_cast<float>(value) / 16384.0f) - 1.0f;
}