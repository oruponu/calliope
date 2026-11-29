#pragma once

#include "engine/playback/PlaybackSnapshot.h"
#include "engine/playhead/PlayheadPosition.h"
#include "engine/transport/LoopRange.h"
#include <cstdint>

class RenderTimeline
{
public:
    // endSample is the sample of endTick (RenderEventScheduler::getEndSample). The snapshot must outlive this.
    RenderTimeline(const PlaybackSnapshot& renderedRef, int startTick, int endTick, std::int64_t endSample,
                   double sampleRate, LoopRange loop);

    // timelineSample counts from startTick and is negative before it.
    PlayheadPosition positionAt(std::int64_t timelineSample) const;

private:
    const PlaybackSnapshot& rendered;
    int startTick;
    int endTick;
    std::int64_t endSample;
    double sampleRate;
    LoopRange loop;
};
