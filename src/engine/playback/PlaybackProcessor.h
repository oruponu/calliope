#pragma once

#include "engine/playback/PlaybackListener.h"
#include "engine/playback/PlaybackSnapshot.h"
#include <cstddef>
#include <mutex>
#include <vector>

class PlaybackProcessor
{
public:
    void resetCursors(const PlaybackSnapshot& snap, int tick);
    void process(const PlaybackSnapshot& snap, int fromTick, int toTick, PlaybackListener& sink);
    void sendAllNoteOffs(PlaybackListener& sink);
    void releaseActiveNotesForTrack(TrackId trackId, PlaybackListener& sink);
    void releaseActiveNotesOnPlugin(TrackId pluginTrack, PlaybackListener& sink);

private:
    template <class Predicate> void releaseActiveNotesWhere(Predicate shouldRelease, PlaybackListener& sink);
    // The caller holds activeNotesMutex.
    void offEndingAt(int tick, PlaybackListener& sink);

    std::size_t noteCursor = 0;
    std::size_t eventCursor = 0;
    std::size_t sysExCursor = 0;
    std::vector<ScheduledNote> activeNotes;
    std::mutex activeNotesMutex;
};
