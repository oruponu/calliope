#pragma once

#include "engine/playback/PlaybackProcessor.h"
#include "engine/render/RenderEvent.h"
#include <cstdint>
#include <vector>

class RenderEventScheduler : private PlaybackListener
{
public:
    // The snapshot must outlive the scheduler.
    RenderEventScheduler(const PlaybackSnapshot& renderedRef, int startTick, int endTick, double sampleRate);

    // The sample of endTick, where the end events are sent.
    std::int64_t getEndSample() const;
    // The events before toSample not yet taken, in the order they are sent. Call with toSample increasing.
    std::vector<RenderEvent> takeUntil(std::int64_t toSample);
    // Whether every event, the end events included, has been taken.
    bool isFinished() const;

private:
    std::int64_t sampleOf(int tick) const;
    void finishEvents();

    void onNoteOn(const PlaybackTrackContext& ctx, const MidiNote& note) override;
    void onNoteOff(const PlaybackTrackContext& ctx, const MidiNote& note) override;
    void onSysEx(const PlaybackTrackContext& ctx, const SysExEvent& sysEx) override;
    void onMidiEvent(const PlaybackTrackContext& ctx, const MidiEvent& event) override;

    const PlaybackSnapshot& rendered;
    int startTick;
    int endTick;
    double sampleRate;
    int processedTick;
    PlaybackProcessor processor;
    std::vector<RenderEvent> pending;
    bool sendingEndEvents = false;
    bool generatedAllEvents = false;
};
