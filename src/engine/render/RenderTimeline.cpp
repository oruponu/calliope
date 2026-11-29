#include "engine/render/RenderTimeline.h"

RenderTimeline::RenderTimeline(const PlaybackSnapshot& renderedRef, int startTick, int endTick, std::int64_t endSample,
                               double sampleRate, LoopRange loop)
    : rendered(renderedRef), startTick(startTick), endTick(endTick), endSample(endSample), sampleRate(sampleRate),
      loop(loop)
{
}

PlayheadPosition RenderTimeline::positionAt(std::int64_t timelineSample) const
{
    const double elapsedMs = static_cast<double>(timelineSample) * 1000.0 / sampleRate;
    double tick = endTick;
    bool playing = false;
    if (timelineSample < 0)
    {
        const double ticksPerMs = rendered.getTempoAt(startTick) * rendered.ticksPerQuarterNote / 60000.0;
        tick = startTick + elapsedMs * ticksPerMs;
        playing = true;
    }
    else if (timelineSample < endSample)
    {
        tick = rendered.tickAfter(startTick, elapsedMs);
        playing = true;
    }
    return playheadPositionAt(rendered, tick, sampleRate, {playing, false, false}, loop);
}
