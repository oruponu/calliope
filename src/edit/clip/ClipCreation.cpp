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

ClipPlacement::NewClip draggedRange(int pressTick, int currentTick, const TimelineGrid& grid)
{
    const int pressed = std::max(pressTick, 0);
    const int current = std::max(currentTick, 0);
    const int low = std::min(pressed, current);
    const int high = std::max(pressed, current);
    const int start = grid.floor(low);
    const int lastCell = grid.floor(high);
    const int end = grid.next(lastCell).value_or(lastCell + 1);
    return {start, end - start};
}
} // namespace ClipCreation
