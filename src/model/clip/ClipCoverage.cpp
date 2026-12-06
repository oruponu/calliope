#include "model/clip/ClipCoverage.h"
#include <algorithm>
#include <optional>

namespace ClipCoverage
{
int coveringLength(const MidiClip& clip, const TimelineMap& timeline)
{
    std::optional<int> lastContentTick;
    const auto reach = [&](int tick) { lastContentTick = std::max(lastContentTick.value_or(tick), tick); };
    // A note's end is exclusive, so its last sounding tick decides its bar.
    for (const auto& note : clip.getContent().notes)
        reach(std::max(note.startTick, note.endTick() - 1));
    for (const auto& event : clip.getContent().events)
        reach(event.tick);

    const int lastSongTick = lastContentTick.has_value() ? clip.toSongTick(*lastContentTick) : clip.getStart();
    const int barEnd = timeline.barStartToTick(timeline.tickToBarBeatTick(lastSongTick).bar + 1);
    return std::max(clip.getLength(), barEnd - clip.getStart());
}
} // namespace ClipCoverage
