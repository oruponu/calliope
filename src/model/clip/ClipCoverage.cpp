#include "model/clip/ClipCoverage.h"
#include <algorithm>
#include <optional>

namespace
{
struct ContentSpan
{
    int first;
    int last;
};

std::optional<ContentSpan> contentSpan(const ClipContent& content)
{
    std::optional<ContentSpan> span;
    const auto reach = [&](int from, int to)
    { span = span ? ContentSpan{std::min(span->first, from), std::max(span->last, to)} : ContentSpan{from, to}; };
    // A note's end is exclusive, so its last sounding tick decides its bar.
    for (const auto& note : content.notes)
        reach(note.startTick, std::max(note.startTick, note.endTick() - 1));
    for (const auto& event : content.events)
        reach(event.tick, event.tick);
    return span;
}

int barEndAfter(int songTick, const TimelineMap& timeline)
{
    return timeline.barStartToTick(timeline.tickToBarBeatTick(songTick).bar + 1);
}
} // namespace

namespace ClipCoverage
{
ClipRange covering(const MidiClip& clip, const TimelineMap& timeline)
{
    const auto span = contentSpan(clip.getContent());
    if (!span)
        return {clip.getStart(), std::max(clip.getLength(), barEndAfter(clip.getStart(), timeline) - clip.getStart()),
                clip.getContentOffset(), 0};

    int start = clip.getStart();
    if (const int firstSongTick = clip.toSongTick(span->first); firstSongTick < start)
        start = timeline.barStartToTick(timeline.tickToBarBeatTick(std::max(firstSongTick, 0)).bar);
    const int end = std::max(clip.getEnd(), barEndAfter(clip.toSongTick(span->last), timeline));

    const int contentOffset = clip.getContentOffset() - (clip.getStart() - start);
    const int contentShift = std::max(-contentOffset, 0);
    return {start, end - start, contentOffset + contentShift, contentShift};
}
} // namespace ClipCoverage
