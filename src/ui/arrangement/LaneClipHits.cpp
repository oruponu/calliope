#include "ui/arrangement/LaneClipHits.h"
#include <ranges>

std::optional<ClipId> clipAt(const MidiTrack& track, int tick)
{
    for (const auto& clip : track.getClips() | std::views::reverse)
        if (clip.getStart() <= tick && tick < clip.getEnd())
            return clip.getId();
    return std::nullopt;
}
