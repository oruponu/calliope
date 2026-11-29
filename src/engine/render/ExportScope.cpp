#include "engine/render/ExportScope.h"
#include <algorithm>
#include <set>

ExportScope makeExportScope(const PlaybackSnapshot& audible, const std::function<bool(TrackId)>& hasPlugin)
{
    std::set<TrackId> tracksWithContent;
    for (const auto& scheduled : audible.notes)
        tracksWithContent.insert(scheduled.ctx.trackId);
    for (const auto& scheduled : audible.events)
        tracksWithContent.insert(scheduled.ctx.trackId);
    for (const auto& scheduled : audible.sysExEvents)
        tracksWithContent.insert(scheduled.ctx.trackId);

    ExportScope scope;
    scope.rendered = audible;
    scope.rendered.notes.clear();
    scope.rendered.events.clear();
    scope.rendered.sysExEvents.clear();
    scope.rendered.contexts.clear();

    std::set<TrackId> renderedTracks;
    for (const auto& ctx : audible.contexts)
    {
        if (ctx.destination == MidiTrack::OutputDestination::Plugin && hasPlugin(ctx.routeTarget))
        {
            scope.rendered.contexts.push_back(ctx);
            renderedTracks.insert(ctx.trackId);
        }
        else if (tracksWithContent.contains(ctx.trackId))
        {
            if (ctx.destination == MidiTrack::OutputDestination::MidiDevice)
                ++scope.midiDeviceTracks;
            else if (ctx.destination == MidiTrack::OutputDestination::Plugin)
                ++scope.missingPluginTracks;
        }
    }

    for (const auto& scheduled : audible.notes)
        if (renderedTracks.contains(scheduled.ctx.trackId))
            scope.rendered.notes.push_back(scheduled);
    for (const auto& scheduled : audible.events)
        if (renderedTracks.contains(scheduled.ctx.trackId))
            scope.rendered.events.push_back(scheduled);
    for (const auto& scheduled : audible.sysExEvents)
        if (renderedTracks.contains(scheduled.ctx.trackId))
            scope.rendered.sysExEvents.push_back(scheduled);

    return scope;
}

std::optional<int> songEndTick(const PlaybackSnapshot& rendered)
{
    std::optional<int> endTick;
    const auto includeTick = [&endTick](int tick) { endTick = std::max(endTick.value_or(tick), tick); };

    for (const auto& scheduled : rendered.notes)
        includeTick(scheduled.note.endTick());
    for (const auto& scheduled : rendered.events)
        includeTick(scheduled.event.tick + 1);
    for (const auto& scheduled : rendered.sysExEvents)
        includeTick(scheduled.sysEx.tick + 1);

    return endTick;
}
