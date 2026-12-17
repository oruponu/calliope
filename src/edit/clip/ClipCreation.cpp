#include "edit/clip/ClipCreation.h"
#include <algorithm>

namespace ClipCreation
{
ClipPlacement::NewClip freeBarPart(const std::vector<MidiClip>& clips, int tick, const TimelineMap& timeline)
{
    const int bar = timeline.tickToBarBeatTick(tick).bar;
    int start = timeline.barStartToTick(bar);
    int end = timeline.barStartToTick(bar + 1);
    for (const auto& clip : clips)
    {
        if (clip.getEnd() <= tick)
            start = std::max(start, clip.getEnd());
        else if (clip.getStart() > tick)
            end = std::min(end, clip.getStart());
    }
    return {start, end - start};
}
} // namespace ClipCreation
