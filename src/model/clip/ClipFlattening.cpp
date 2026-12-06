#include "model/clip/ClipFlattening.h"
#include "model/controller/ControllerKind.h"
#include "model/controller/ControllerRamps.h"
#include <algorithm>
#include <map>
#include <optional>
#include <utility>

namespace
{
// Clips at the same start keep their ids' order, so overlapping clips play in a fixed order.
std::vector<const MidiClip*> inClipOrder(const std::vector<MidiClip>& clips)
{
    std::vector<const MidiClip*> ordered;
    ordered.reserve(clips.size());
    for (const auto& clip : clips)
        ordered.push_back(&clip);
    std::ranges::stable_sort(ordered, [](const MidiClip* a, const MidiClip* b)
                             { return std::pair{a->getStart(), a->getId()} < std::pair{b->getStart(), b->getId()}; });
    return ordered;
}

// For each controller whose stored line crosses the window's start (the previous point before it, the next point
// after it and ramping), a point at the start with the line's value there. Nothing when a point or a ramp step of
// that controller already lies on the start.
std::vector<MidiEvent> rampStartPoints(const MidiClip& clip, const std::vector<MidiEvent>& expanded)
{
    const int windowStart = clip.getContentOffset();
    auto stored = clip.getContent().events;
    std::ranges::stable_sort(stored, {}, &MidiEvent::tick);

    std::map<std::pair<MidiEvent::Type, int>, MidiEvent> previous;
    std::map<std::pair<MidiEvent::Type, int>, bool> decided;
    std::vector<MidiEvent> points;
    for (const auto& event : stored)
    {
        const auto kind = ControllerKind::of(event);
        if (!kind.has_value())
            continue;
        const std::pair key{kind->type, kind->number};
        if (event.tick >= windowStart && !decided[key])
        {
            decided[key] = true;
            const auto it = previous.find(key);
            const bool crosses = event.tick > windowStart && event.ramp && kind->canRamp() && it != previous.end();
            const bool stepsAtStart = std::ranges::any_of(
                expanded, [&](const MidiEvent& e) { return e.tick == windowStart && ControllerKind::of(e) == kind; });
            if (crosses && !stepsAtStart)
            {
                auto point = kind->point(windowStart, rampValueAt(it->second.tick, kind->valueOf(it->second),
                                                                  event.tick, kind->valueOf(event), windowStart));
                point.ramp = false;
                points.push_back(point);
            }
        }
        previous.insert_or_assign(key, event);
    }
    return points;
}
} // namespace

namespace ClipFlattening
{
std::vector<MidiNote> playedNotes(const std::vector<MidiClip>& clips)
{
    std::vector<MidiNote> played;
    for (const auto* clip : inClipOrder(clips))
    {
        const int windowEnd = clip->getContentOffset() + clip->getLength();
        for (const auto& note : clip->getContent().notes)
        {
            if (!clip->showsContentTick(note.startTick))
                continue;
            auto cut = note;
            cut.duration = std::min(note.endTick(), windowEnd) - note.startTick;
            played.push_back(clip->toSongNote(cut));
        }
    }
    std::ranges::stable_sort(played, {}, &MidiNote::startTick);
    return played;
}

std::vector<MidiEvent> playedEvents(const std::vector<MidiClip>& clips)
{
    std::vector<MidiEvent> played;
    for (const auto* clip : inClipOrder(clips))
    {
        const auto expanded = expandControllerRamps(clip->getContent().events);
        for (const auto& point : rampStartPoints(*clip, expanded))
            played.push_back(clip->toSongEvent(point));
        for (const auto& event : expanded)
            if (clip->showsContentTick(event.tick))
                played.push_back(clip->toSongEvent(event));
    }
    std::ranges::stable_sort(played, {}, &MidiEvent::tick);
    return played;
}
} // namespace ClipFlattening
