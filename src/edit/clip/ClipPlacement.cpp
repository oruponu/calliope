#include "edit/clip/ClipPlacement.h"
#include <algorithm>
#include <ranges>

namespace
{
bool holds(const MidiClip& clip, int tick)
{
    return tick >= clip.getStart() && tick < clip.getEnd();
}

int barOf(int tick, const TimelineMap& timeline)
{
    return timeline.tickToBarBeatTick(tick).bar;
}

bool neighbours(const MidiClip& clip, int bar, const TimelineMap& timeline)
{
    const int first = barOf(clip.getStart(), timeline);
    const int last = barOf(std::max(clip.getStart(), clip.getEnd() - 1), timeline);
    return bar >= first - 1 && bar <= last + 1;
}
} // namespace

namespace ClipPlacement
{
std::variant<ClipId, NewClip> place(const std::vector<MidiClip>& clips, ClipId active, int startTick, int endTick,
                                    const TimelineMap& timeline)
{
    const auto activeClip = std::ranges::find(clips, active, &MidiClip::getId);
    if (activeClip != clips.end() && holds(*activeClip, startTick))
        return active;
    if (const auto holding =
            std::ranges::find_if(clips, [startTick](const MidiClip& c) { return holds(c, startTick); });
        holding != clips.end())
        return holding->getId();

    const int bar = barOf(startTick, timeline);
    if (activeClip != clips.end() && neighbours(*activeClip, bar, timeline))
        return active;
    if (const auto neighbour =
            std::ranges::find_if(clips, [&](const MidiClip& c) { return neighbours(c, bar, timeline); });
        neighbour != clips.end())
        return neighbour->getId();

    const int start = timeline.barStartToTick(bar);
    const int end = timeline.barStartToTick(barOf(std::max(startTick, endTick - 1), timeline) + 1);
    return NewClip{start, end - start};
}

std::variant<ClipId, NewClip> placeMoved(const std::vector<MidiClip>& clips, ClipId source, int startTick, int endTick,
                                         const TimelineMap& timeline)
{
    const auto placed = place(clips, source, startTick, endTick, timeline);
    if (std::holds_alternative<NewClip>(placed))
        return source;
    return placed;
}

ClipId activeAfter(ClipId active, const std::vector<ClipId>& landed)
{
    if (landed.empty())
        return active;
    const ClipId first = landed.front();
    if (active == ClipId{} || std::ranges::all_of(landed, [first](ClipId clip) { return clip == first; }))
        return first;
    return active;
}
} // namespace ClipPlacement
