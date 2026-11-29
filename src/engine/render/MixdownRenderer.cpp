#include "engine/render/MixdownRenderer.h"
#include "engine/playback/MidiMessages.h"
#include <algorithm>
#include <variant>

namespace
{
juce::MidiMessage toMidiMessage(const RenderEvent& event)
{
    if (const auto* noteOn = std::get_if<RenderNoteOn>(&event.message))
        return MidiMessages::noteOn(event.ctx.channel, noteOn->note);
    if (const auto* noteOff = std::get_if<RenderNoteOff>(&event.message))
        return MidiMessages::noteOff(event.ctx.channel, noteOff->note);
    if (const auto* midiEvent = std::get_if<MidiEvent>(&event.message))
        return MidiMessages::event(event.ctx.channel, *midiEvent);
    return MidiMessages::sysEx(std::get<SysExEvent>(event.message));
}
} // namespace

MixdownRenderer::MixdownRenderer(const PlaybackSnapshot& renderedRef, int startTick, int endTick, double sampleRate,
                                 int blockSize, std::unordered_map<TrackId, RenderSource*> sources, LoopRange loop)
    : blockSize(blockSize), scheduler(renderedRef, startTick, endTick, sampleRate),
      timeline(renderedRef, startTick, endTick, scheduler.getEndSample(), sampleRate, loop), tailTracker(sampleRate),
      mixBuffer(2, blockSize)
{
    sourceStates.reserve(sources.size());
    for (const auto& [trackId, source] : sources)
    {
        const int latencySamples = source->getLatencySamples();
        sourceStates.push_back({trackId,
                                source,
                                latencySamples,
                                source->getNumMixedChannels(),
                                juce::AudioBuffer<float>(source->getNumBufferChannels(), blockSize),
                                {}});
        maxLatencySamples = std::max(maxLatencySamples, latencySamples);
    }
}

int MixdownRenderer::renderNextBlock(juce::AudioBuffer<float>& out)
{
    if (finished)
        return 0;

    jassert(out.getNumChannels() >= 2);
    jassert(out.getNumSamples() >= blockSize);
    out.clear(0, 0, blockSize);
    out.clear(1, 0, blockSize);
    mixBuffer.clear();
    for (auto& state : sourceStates)
    {
        state.buffer.clear();
        state.midi.clear();
    }

    const std::int64_t processEnd = processingSample + blockSize;
    queueEvents(processEnd);
    dispatchEvents(processEnd);

    for (auto& state : sourceStates)
    {
        state.source->process(state.buffer, state.midi,
                              timeline.positionAt(processingSample - (maxLatencySamples - state.latencySamples)));
        for (int channel = 0; channel < state.mixedChannels; ++channel)
            mixBuffer.addFrom(channel, 0, state.buffer, channel, 0, blockSize);
    }

    const int skippedSamples =
        static_cast<int>(std::clamp<std::int64_t>(maxLatencySamples - processingSample, 0, blockSize));
    const int numWritten = blockSize - skippedSamples;
    for (int channel = 0; channel < 2; ++channel)
        out.copyFrom(channel, 0, mixBuffer, channel, skippedSamples, numWritten);

    processingSample = processEnd;
    if (numWritten == 0)
        return 0;

    const std::int64_t blockStart = writtenSamples;
    const std::int64_t endSample = scheduler.getEndSample();
    writtenSamples += numWritten;
    if (scheduler.isFinished() && writtenSamples > endSample)
    {
        const int tailOffset = static_cast<int>(std::max<std::int64_t>(0, endSample - blockStart));
        const int tailSamples = numWritten - tailOffset;
        const float peak =
            std::max(out.getMagnitude(0, tailOffset, tailSamples), out.getMagnitude(1, tailOffset, tailSamples));
        finished = tailTracker.feed(peak, tailSamples);
    }

    return numWritten;
}

bool MixdownRenderer::isFinished() const
{
    return finished;
}

double MixdownRenderer::getProgress() const
{
    const std::int64_t endSample = scheduler.getEndSample();
    if (endSample <= 0)
        return 1.0;
    return std::clamp(static_cast<double>(writtenSamples) / static_cast<double>(endSample), 0.0, 1.0);
}

void MixdownRenderer::queueEvents(std::int64_t toSample)
{
    for (const auto& event : scheduler.takeUntil(toSample))
    {
        const auto source = std::find_if(sourceStates.begin(), sourceStates.end(), [&](const SourceState& state)
                                         { return state.trackId == event.ctx.routeTarget; });
        if (source == sourceStates.end())
            continue;

        const std::size_t sourceIndex = static_cast<std::size_t>(source - sourceStates.begin());
        pendingMessages.push_back(
            {event.sample + maxLatencySamples - source->latencySamples, sourceIndex, toMidiMessage(event)});
    }
}

void MixdownRenderer::dispatchEvents(std::int64_t toSample)
{
    auto message = pendingMessages.begin();
    while (message != pendingMessages.end())
    {
        if (message->sample >= toSample)
        {
            ++message;
            continue;
        }

        jassert(message->sample >= processingSample);
        const int position = static_cast<int>(std::max<std::int64_t>(0, message->sample - processingSample));
        sourceStates[message->sourceIndex].midi.addEvent(message->message, position);
        message = pendingMessages.erase(message);
    }
}
