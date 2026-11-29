#include "engine/render/RenderEventScheduler.h"
#include "engine/chase/Chase.h"
#include <algorithm>
#include <cmath>
#include <iterator>
#include <utility>

RenderEventScheduler::RenderEventScheduler(const PlaybackSnapshot& renderedRef, int startTick, int endTick,
                                           double sampleRate)
    : rendered(renderedRef), startTick(startTick), endTick(endTick), sampleRate(sampleRate), processedTick(startTick)
{
    for (const auto& scheduled : chaseEvents(rendered, startTick))
        pending.push_back({0, scheduled.ctx, scheduled.event});
    processor.resetCursors(rendered, startTick);
}

std::int64_t RenderEventScheduler::getEndSample() const
{
    return sampleOf(endTick);
}

std::vector<RenderEvent> RenderEventScheduler::takeUntil(std::int64_t toSample)
{
    while (!generatedAllEvents && (pending.empty() || pending.back().sample < toSample))
    {
        if (processedTick < endTick)
        {
            const int nextTick = std::min(endTick, processedTick + rendered.ticksPerQuarterNote);
            processor.process(rendered, processedTick, nextTick, *this);
            processedTick = nextTick;
        }
        else
        {
            finishEvents();
        }
    }

    const auto firstRemaining = std::find_if(pending.begin(), pending.end(),
                                             [toSample](const RenderEvent& event) { return event.sample >= toSample; });
    std::vector<RenderEvent> taken;
    taken.reserve(static_cast<std::size_t>(firstRemaining - pending.begin()));
    std::move(pending.begin(), firstRemaining, std::back_inserter(taken));
    pending.erase(pending.begin(), firstRemaining);
    return taken;
}

bool RenderEventScheduler::isFinished() const
{
    return generatedAllEvents && pending.empty();
}

std::int64_t RenderEventScheduler::sampleOf(int tick) const
{
    return std::llround(rendered.msBetween(startTick, tick) * sampleRate / 1000.0);
}

void RenderEventScheduler::finishEvents()
{
    sendingEndEvents = true;
    processor.sendAllNoteOffs(*this);
    sendingEndEvents = false;

    std::vector<std::pair<TrackId, int>> released;
    for (const auto& ctx : rendered.contexts)
    {
        const auto target = std::pair{ctx.routeTarget, ctx.channel};
        if (std::find(released.begin(), released.end(), target) != released.end())
            continue;
        released.push_back(target);
        pending.push_back({getEndSample(), ctx, MidiEvent{MidiEvent::Type::ControlChange, endTick, 64, 0, false}});
        pending.push_back({getEndSample(), ctx, MidiEvent{MidiEvent::Type::ControlChange, endTick, 66, 0, false}});
    }
    generatedAllEvents = true;
}

void RenderEventScheduler::onNoteOn(const PlaybackTrackContext& ctx, const MidiNote& note)
{
    pending.push_back({sampleOf(note.startTick), ctx, RenderNoteOn{note}});
}

void RenderEventScheduler::onNoteOff(const PlaybackTrackContext& ctx, const MidiNote& note)
{
    pending.push_back({sendingEndEvents ? getEndSample() : sampleOf(note.endTick()), ctx, RenderNoteOff{note}});
}

void RenderEventScheduler::onSysEx(const PlaybackTrackContext& ctx, const SysExEvent& sysEx)
{
    pending.push_back({sampleOf(sysEx.tick), ctx, sysEx});
}

void RenderEventScheduler::onMidiEvent(const PlaybackTrackContext& ctx, const MidiEvent& event)
{
    pending.push_back({sampleOf(event.tick), ctx, event});
}
