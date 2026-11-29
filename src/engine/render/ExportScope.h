#pragma once

#include "engine/playback/PlaybackSnapshot.h"
#include <functional>
#include <optional>

struct ExportScope
{
    // Only the contexts, notes, events and SysEx of the tracks that go into the export.
    PlaybackSnapshot rendered;
    // Audible tracks with at least one note, event or SysEx that the export leaves out.
    int midiDeviceTracks = 0;
    int missingPluginTracks = 0;
};

// audible is PlaybackSnapshot::build(sequence). hasPlugin reports whether a track has a loaded plugin.
ExportScope makeExportScope(const PlaybackSnapshot& audible, const std::function<bool(TrackId)>& hasPlugin);

// The tick just past the last thing the snapshot sends: a note's end, or one past an event's or SysEx's tick, so
// that a range ending there still sends it. nullopt when the snapshot sends nothing.
std::optional<int> songEndTick(const PlaybackSnapshot& rendered);
