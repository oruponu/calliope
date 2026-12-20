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
ClipRange covering(const MidiClip& clip, const TimelineMap& timeline, const ClipLimits& limits)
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
    {
        const int barStart = timeline.barStartToTick(timeline.tickToBarBeatTick(std::max(firstSongTick, 0)).bar);
        start = std::min(start, std::max(barStart, limits.earliestStart));
    }
    int end = clip.getEnd();
    if (const int lastSongTick = clip.toSongTick(span->last); lastSongTick >= end)
        end = std::max(end, std::min(barEndAfter(lastSongTick, timeline), limits.latestEnd));

    const int contentOffset = clip.getContentOffset() - (clip.getStart() - start);
    const int contentShift = std::max(-contentOffset, 0);
    return {start, end - start, contentOffset + contentShift, contentShift};
}

ClipLimits limitsFor(const MidiClip& clip, const std::vector<MidiClip>& trackClips)
{
    ClipLimits limits;
    for (const auto& other : trackClips)
    {
        if (other.getId() == clip.getId())
            continue;
        if (other.getStart() >= clip.getEnd())
            limits.latestEnd = std::min(limits.latestEnd, other.getStart());
        else if (other.getEnd() <= clip.getStart())
            limits.earliestStart = std::max(limits.earliestStart, other.getEnd());
    }
    return limits;
}
} // namespace ClipCoverage
