#pragma once

#include "engine/playback/PlaybackSnapshot.h"
#include "engine/render/RenderEventScheduler.h"
#include "engine/render/RenderSource.h"
#include "engine/render/RenderTimeline.h"
#include "engine/render/TailTracker.h"
#include <cstddef>
#include <cstdint>
#include <juce_audio_basics/juce_audio_basics.h>
#include <unordered_map>
#include <vector>

class MixdownRenderer
{
public:
    // sources: by the track ID that contexts route to. Everything passed in must outlive the renderer.
    MixdownRenderer(const PlaybackSnapshot& renderedRef, int startTick, int endTick, double sampleRate, int blockSize,
                    std::unordered_map<TrackId, RenderSource*> sources, LoopRange loop = {});

    // Writes the next samples of the mix to the start of out's first two channels (out holds at least blockSize
    // samples) and returns how many. May return 0 while latency is being skipped.
    int renderNextBlock(juce::AudioBuffer<float>& out);
    bool isFinished() const;
    // 0 to 1, by the samples written against the end of the range. Stays at 1 during the tail.
    double getProgress() const;

private:
    struct SourceState
    {
        TrackId trackId;
        RenderSource* source;
        int latencySamples;
        int mixedChannels;
        juce::AudioBuffer<float> buffer;
        juce::MidiBuffer midi;
    };

    struct PendingMessage
    {
        std::int64_t sample;
        std::size_t sourceIndex;
        juce::MidiMessage message;
    };

    void queueEvents(std::int64_t toSample);
    void dispatchEvents(std::int64_t toSample);

    int blockSize;
    RenderEventScheduler scheduler;
    RenderTimeline timeline;
    TailTracker tailTracker;
    std::vector<SourceState> sourceStates;
    std::vector<PendingMessage> pendingMessages;
    juce::AudioBuffer<float> mixBuffer;
    int maxLatencySamples = 0;
    std::int64_t processingSample = 0;
    std::int64_t writtenSamples = 0;
    bool finished = false;
};
