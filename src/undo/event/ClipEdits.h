#pragma once

#include "edit/clip/ClipPlacement.h"
#include "model/MidiSequence.h"
#include "model/clip/ClipId.h"
#include "model/clip/MidiClip.h"
#include "model/track/TrackId.h"
#include "undo/UndoHistory.h"
#include "undo/event/ClipAddAction.h"
#include "undo/event/ClipsDeleteAction.h"
#include <optional>
#include <set>
#include <vector>

inline void deleteClips(UndoHistory& history, MidiSequence& sequence, const std::set<ClipId>& clips)
{
    if (clips.empty())
        return;
    history.beginNewTransaction(clips.size() > 1 ? "Delete Clips" : "Delete Clip");
    history.perform(new ClipsDeleteAction(&sequence, std::vector<ClipId>(clips.begin(), clips.end())));
}

inline std::optional<ClipId> addEmptyClip(UndoHistory& history, MidiSequence& sequence, TrackId track,
                                          ClipPlacement::NewClip range)
{
    history.beginNewTransaction("Add Clip");
    auto* action = new ClipAddAction(&sequence, track, MidiClip{range.start, range.length, 0, {}});
    // A failed perform deletes the action.
    if (!history.perform(action))
        return std::nullopt;
    return action->getClipId();
}
