#include "ui/arrangement/LaneClipHits.h"
#include <algorithm>
#include <ranges>

std::optional<ClipId> clipAt(const MidiTrack& track, int tick)
{
    for (const auto& clip : track.getClips() | std::views::reverse)
        if (clip.getStart() <= tick && tick < clip.getEnd())
            return clip.getId();
    return std::nullopt;
}

std::set<ClipId> clipsInArea(const MidiSequence& sequence, int firstRow, int lastRow, int startTick, int endTick)
{
    std::set<ClipId> clips;
    for (int row = std::max(0, firstRow); row <= std::min(lastRow, sequence.getNumTracks() - 1); ++row)
        for (const auto& clip : sequence.getTrack(row).getClips())
            if (clip.getStart() <= endTick && clip.getEnd() > startTick)
                clips.insert(clip.getId());
    return clips;
}
