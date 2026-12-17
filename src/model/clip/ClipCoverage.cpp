#include "model/clip/ClipCoverage.h"
#include <algorithm>
#include <limits>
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

// The largest int when a full bar from the start of the bar holding songTick would pass it. The next bar starts no
// later than that, since a time signature change cuts the bar before it short.
int barEndAfter(int songTick, const TimelineMap& timeline)
{
    const int bar = timeline.tickToBarBeatTick(songTick).bar;
    const int barStart = timeline.barStartToTick(bar);
    const auto signature = timeline.getTimeSignatureAt(barStart);
    const long long ticksPerBar = 4LL * timeline.getTicksPerQuarterNote() * signature.numerator / signature.denominator;
    if (barStart + ticksPerBar > std::numeric_limits<int>::max())
        return std::numeric_limits<int>::max();
    return timeline.barStartToTick(bar + 1);
}
} // namespace

namespace ClipCoverage
{
ClipRange covering(const MidiClip& clip, const TimelineMap& timeline)
{
    const auto span = contentSpan(clip.getContent());
    if (!span)
    {
        const int length =
            clip.getLength() > 0 ? clip.getLength() : barEndAfter(clip.getStart(), timeline) - clip.getStart();
        return {clip.getStart(), length, clip.getContentOffset(), 0};
    }

    int start = clip.getStart();
    if (const int firstSongTick = clip.toSongTick(span->first); firstSongTick < start)
        start = timeline.barStartToTick(timeline.tickToBarBeatTick(std::max(firstSongTick, 0)).bar);
    const int lastSongTick = clip.toSongTick(span->last);
    const int end = lastSongTick < clip.getEnd() ? clip.getEnd() : barEndAfter(lastSongTick, timeline);

    const int contentOffset = clip.getContentOffset() - (clip.getStart() - start);
    const int contentShift = std::max(-contentOffset, 0);
    return {start, end - start, contentOffset + contentShift, contentShift};
}
} // namespace ClipCoverage
