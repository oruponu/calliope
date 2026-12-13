#include "edit/time/ClipCuts.h"
#include "edit/time/LineCrossings.h"
#include "model/controller/ControllerKind.h"
#include <algorithm>
#include <iterator>
#include <utility>

namespace ClipCuts
{
MidiClip before(const MidiClip& clip, int cut)
{
    const int contentCut = clip.toContentTick(cut);
    ClipContent content;
    for (auto note : clip.getContent().notes)
    {
        if (note.startTick >= contentCut)
            continue;
        note.duration = std::min(note.duration, contentCut - note.startTick);
        content.notes.push_back(note);
    }
    std::ranges::copy_if(clip.getContent().events, std::back_inserter(content.events),
                         [contentCut](const MidiEvent& e) { return e.tick < contentCut; });
    // The line reaches the cut's value on the last tick before the cut, so the part ends at the cut and the value
    // held from there is the one at the cut.
    const int lastTick = contentCut - 1;
    for (const auto& crossing : lineCrossings(clip.getContent().events, contentCut, false))
    {
        const auto kind = ControllerKind::of(crossing.point);
        const bool pointAtLastTick = std::ranges::any_of(content.events, [&](const MidiEvent& e)
                                                         { return e.tick == lastTick && kind->matches(e); });
        if (pointAtLastTick)
            continue;
        auto end = crossing.point;
        end.tick = lastTick;
        content.events.push_back(end);
    }
    return clip.withRange(clip.getStart(), cut - clip.getStart(), clip.getContentOffset())
        .withContent(std::move(content));
}

MidiClip from(const MidiClip& clip, int cut)
{
    const int contentCut = clip.toContentTick(cut);
    ClipContent content;
    std::ranges::copy_if(clip.getContent().notes, std::back_inserter(content.notes),
                         [contentCut](const MidiNote& n) { return n.startTick >= contentCut; });
    for (const auto& crossing : lineCrossings(clip.getContent().events, contentCut, false))
    {
        if (crossing.nextAtTick)
            continue;
        auto restart = crossing.point;
        restart.ramp = false;
        content.events.push_back(restart);
    }
    std::ranges::copy_if(clip.getContent().events, std::back_inserter(content.events),
                         [contentCut](const MidiEvent& e) { return e.tick >= contentCut; });
    std::ranges::stable_sort(content.events, {}, &MidiEvent::tick);
    return clip.withRange(cut, clip.getEnd() - cut, contentCut).withContent(std::move(content));
}

MidiClip asNew(const MidiClip& clip)
{
    return MidiClip{clip.getStart(), clip.getLength(), clip.getContentOffset(), clip.getContent()};
}
} // namespace ClipCuts
