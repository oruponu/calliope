#pragma once

#include "model/MidiSequence.h"
#include "model/clip/ClipId.h"
#include "undo/UndoHistory.h"
#include "undo/event/ClipsDeleteAction.h"
#include <set>
#include <vector>

inline void deleteClips(UndoHistory& history, MidiSequence& sequence, const std::set<ClipId>& clips)
{
    if (clips.empty())
        return;
    history.beginNewTransaction(clips.size() > 1 ? "Delete Clips" : "Delete Clip");
    history.perform(new ClipsDeleteAction(&sequence, std::vector<ClipId>(clips.begin(), clips.end())));
}
