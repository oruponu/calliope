#include "edit/time/DeleteTime.h"
#include "edit/time/AttributeMeta.h"
#include "edit/time/ClipCuts.h"
#include "edit/time/TimeSignatureBars.h"
#include "model/chase/ChaseDifference.h"
#include "model/chase/ChaseScan.h"
#include "model/clip/ClipFlattening.h"
#include "model/clip/ClipId.h"
#include "model/clip/MidiClip.h"
#include "model/controller/ControllerKind.h"
#include "model/controller/ControllerPointConversion.h"
#include "model/event/MidiEvent.h"
#include <algorithm>
#include <cstdint>
#include <utility>
#include <vector>

namespace
{
struct DeletedRange
{
    int start;
    int end;

    bool removes(int tick) const { return tick >= start && tick < end; }
    int moved(int tick) const { return tick >= end ? tick - (end - start) : tick; }
};

// The last change in the range moves to the start unless one at the end replaces it, keeping its place in the list.
template <typename T> std::vector<T> deleteChanges(const std::vector<T>& changes, const DeletedRange& range)
{
    const bool changesAtEnd = std::ranges::any_of(changes, [&range](const T& c) { return c.tick == range.end; });
    const auto last = std::ranges::find_last_if(changes, [&range](const T& c) { return range.removes(c.tick); });
    bool carried = changesAtEnd || last.empty();

    std::vector<T> result;
    for (auto change : changes)
    {
        if (range.removes(change.tick))
        {
            if (!carried)
            {
                auto kept = last.front();
                kept.tick = range.start;
                result.push_back(kept);
                carried = true;
            }
            continue;
        }
        change.tick = range.moved(change.tick);
        result.push_back(change);
    }
    return result;
}

// What stays when the deletion starts at the very start: the settings at tick 0.
template <typename T> std::vector<T> deleteItems(const std::vector<T>& items, const DeletedRange& range, auto keeps)
{
    std::vector<T> result;
    for (auto item : items)
    {
        if (range.removes(item.tick) && !(range.start == 0 && item.tick == 0 && keeps(item)))
            continue;
        item.tick = range.moved(item.tick);
        result.push_back(item);
    }
    return result;
}

// The clip that will come first, by start and then id, among those starting at or after tick. A clip without an id
// gets a fresh one when set, so it comes after the others at its start.
MidiClip* firstClipFrom(std::vector<MidiClip>& clips, int tick)
{
    MidiClip* first = nullptr;
    const auto key = [](const MidiClip& clip)
    { return std::pair{clip.getStart(), clip.getId() == ClipId{} ? ~0u : static_cast<std::uint32_t>(clip.getId())}; };
    for (auto& clip : clips)
        if (clip.getStart() >= tick && (first == nullptr || key(clip) < key(*first)))
            first = &clip;
    return first;
}

// The channel events that take the state the track's played events leave just before the range's start to the state
// they leave just before its end.
std::vector<MidiEvent> carriedEvents(const std::vector<MidiClip>& clips, const DeletedRange& range)
{
    ChaseScan atStart;
    ChaseScan atEnd;
    for (const auto& event : ClipFlattening::playedEvents(clips))
    {
        if (event.tick < range.start)
            atStart.apply(event);
        if (event.tick < range.end)
            atEnd.apply(event);
    }
    return chaseEventsToReach(atStart.items(range.start), atEnd.items(range.start), false);
}

// Clips inside the range go; one across the start ends there, one across the end starts there and moves to the start,
// one across both splits into two, and the ones after the end move forward. The carried state goes to the start of
// the first clip at or after the range's start.
std::vector<MidiClip> deleteFromClips(const std::vector<MidiClip>& clips, const DeletedRange& range)
{
    std::vector<MidiClip> result;
    for (const auto& clip : clips)
    {
        const bool startsBefore = clip.getStart() < range.start;
        const bool endsAfter = clip.getEnd() > range.end;
        if (startsBefore && clip.getEnd() <= range.start)
        {
            result.push_back(clip);
            continue;
        }
        if (clip.getStart() >= range.end)
        {
            result.push_back(clip.withRange(range.moved(clip.getStart()), clip.getLength(), clip.getContentOffset()));
            continue;
        }
        if (startsBefore)
            result.push_back(ClipCuts::before(clip, range.start));
        if (endsAfter)
        {
            auto back = ClipCuts::from(clip, range.end);
            back = back.withRange(range.start, back.getLength(), back.getContentOffset())
                       .withContent({back.getContent().notes, convertStepsToPoints(back.getContent().events)});
            result.push_back(startsBefore ? ClipCuts::asNew(back) : back);
        }
    }

    if (auto* target = firstClipFrom(result, range.start))
    {
        auto events = carriedEvents(clips, range);
        // A line's point at the clip's start already gives the value there.
        const int windowStart = target->getContentOffset();
        std::erase_if(events,
                      [&](const MidiEvent& carried)
                      {
                          const auto kind = ControllerKind::of(carried);
                          return kind && kind->canRamp() &&
                                 std::ranges::any_of(target->getContent().events, [&](const MidiEvent& e)
                                                     { return e.tick == windowStart && kind->matches(e); });
                      });
        if (!events.empty())
        {
            for (auto& event : events)
                event.tick = target->getContentOffset();
            const auto& existing = target->getContent().events;
            events.insert(events.end(), existing.begin(), existing.end());
            std::ranges::stable_sort(events, {}, &MidiEvent::tick);
            *target = target->withContent({target->getContent().notes, convertStepsToPoints(events)});
        }
    }
    std::ranges::stable_sort(result, {}, &MidiClip::getStart);
    return result;
}
} // namespace

std::expected<TimedContents, TimeEditError> deleteTime(const TimedContents& before, int start, int end)
{
    if (end <= start)
        return std::unexpected(TimeEditError::EmptyRange);

    const DeletedRange range{start, end};
    TimedContents result = before;
    result.tempoChanges = deleteChanges(before.tempoChanges, range);
    result.timeSignatureChanges = deleteChanges(before.timeSignatureChanges, range);
    result.keySignatureChanges = deleteChanges(before.keySignatureChanges, range);
    result.chordChanges = deleteChanges(before.chordChanges, range);
    result.metaEvents =
        deleteItems(before.metaEvents, range, [](const MetaEvent& m) { return isAttributeMeta(m.type); });
    for (auto& track : result.tracks)
    {
        track.clips = deleteFromClips(track.clips, range);
        track.sysExEvents = deleteItems(track.sysExEvents, range, [](const SysExEvent&) { return true; });
        track.metaEvents =
            deleteItems(track.metaEvents, range, [](const MetaEvent& m) { return isAttributeMeta(m.type); });
    }

    if (!timeSignaturesStartBars(result.timeSignatureChanges, result.ticksPerQuarterNote))
        return std::unexpected(TimeEditError::TimeSignatureOffBar);
    return result;
}
