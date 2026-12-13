#include "edit/time/InsertSilence.h"
#include "edit/time/AttributeMeta.h"
#include "edit/time/ClipCuts.h"
#include "edit/time/TimeSignatureBars.h"
#include "model/clip/MidiClip.h"
#include "model/event/MidiEvent.h"
#include <algorithm>
#include <limits>
#include <optional>
#include <vector>

namespace
{
constexpr long long intMax = std::numeric_limits<int>::max();

class InsertShift
{
public:
    InsertShift(int start, long long length) : start(start), length(length) {}

    bool failed() const { return overflow; }

    bool moves(int tick) const { return tick >= start; }

    void tick(int& value)
    {
        if (!moves(value))
            return;
        const long long shifted = value + length;
        if (shifted > intMax)
            overflow = true;
        else
            value = static_cast<int>(shifted);
    }

    template <typename T> void all(std::vector<T>& items)
    {
        for (auto& item : items)
            tick(item.tick);
    }

private:
    int start;
    long long length;
    bool overflow = false;
};

// Moves every change back and, when the insertion is at the very start, leaves a copy of the one in effect at tick 0.
template <typename T> void shiftChanges(std::vector<T>& changes, InsertShift& shift, bool keepFirst)
{
    std::optional<T> atZero;
    if (keepFirst)
    {
        const auto found = std::ranges::find_last_if(changes, [](const T& c) { return c.tick == 0; });
        if (!found.empty())
            atZero = found.front();
    }
    shift.all(changes);
    if (atZero)
        changes.insert(changes.begin(), *atZero);
}

// What stays when the silence goes in at the very start: the settings at tick 0.
template <typename T> void shiftUnlessKept(std::vector<T>& items, InsertShift& shift, bool atSongStart, auto keeps)
{
    for (auto& item : items)
        if (!(atSongStart && item.tick == 0 && keeps(item)))
            shift.tick(item.tick);
    // Kept items stay at tick 0 while the ones before them in the list may have moved.
    std::ranges::stable_sort(items, {}, &T::tick);
}

long long lastSongTick(const MidiClip& clip)
{
    long long last = clip.getEnd();
    for (const auto& note : clip.getContent().notes)
        last = std::max(last, static_cast<long long>(clip.toSongTick(note.startTick)) + note.duration);
    for (const auto& event : clip.getContent().events)
        last = std::max(last, static_cast<long long>(clip.toSongTick(event.tick)));
    return last;
}

// Clips from start on move back by length; a clip across start splits there, its back part moving with them.
std::vector<MidiClip> insertIntoClips(const std::vector<MidiClip>& clips, int start, long long length, bool& overflow)
{
    std::vector<MidiClip> result;
    for (const auto& clip : clips)
    {
        if (clip.getEnd() <= start && clip.getStart() < start)
        {
            result.push_back(clip);
            continue;
        }
        const bool splits = clip.getStart() < start;
        if (splits)
            result.push_back(ClipCuts::before(clip, start));
        const auto moving = splits ? ClipCuts::asNew(ClipCuts::from(clip, start)) : clip;
        if (lastSongTick(moving) + length > intMax)
        {
            overflow = true;
            continue;
        }
        result.push_back(moving.withRange(static_cast<int>(moving.getStart() + length), moving.getLength(),
                                          moving.getContentOffset()));
    }
    std::ranges::stable_sort(result, {}, &MidiClip::getStart);
    return result;
}
} // namespace

std::expected<TimedContents, TimeEditError> insertSilence(const TimedContents& before, int start, int end)
{
    if (end <= start)
        return std::unexpected(TimeEditError::EmptyRange);

    const long long length = static_cast<long long>(end) - start;
    TimedContents result = before;
    InsertShift shift(start, length);
    const bool atSongStart = start == 0;
    bool clipOverflow = false;

    shiftChanges(result.tempoChanges, shift, atSongStart);
    shiftChanges(result.timeSignatureChanges, shift, atSongStart);
    shift.all(result.keySignatureChanges);
    shift.all(result.chordChanges);
    shiftUnlessKept(result.metaEvents, shift, atSongStart, [](const MetaEvent& m) { return isAttributeMeta(m.type); });
    for (auto& track : result.tracks)
    {
        track.clips = insertIntoClips(track.clips, start, length, clipOverflow);
        shiftUnlessKept(track.sysExEvents, shift, atSongStart, [](const SysExEvent&) { return true; });
        shiftUnlessKept(track.metaEvents, shift, atSongStart,
                        [](const MetaEvent& m) { return isAttributeMeta(m.type); });
    }

    if (shift.failed() || clipOverflow)
        return std::unexpected(TimeEditError::TickOverflow);
    if (!timeSignaturesStartBars(result.timeSignatureChanges, result.ticksPerQuarterNote))
        return std::unexpected(TimeEditError::TimeSignatureOffBar);
    return result;
}
