#pragma once

#include "edit/clip/ClipPlacement.h"
#include "model/MidiSequence.h"
#include "model/clip/ClipId.h"
#include "model/clip/MidiClip.h"
#include "undo/UndoHistory.h"
#include "undo/event/ClipAddAction.h"
#include <juce_core/juce_core.h>
#include <variant>

// Starts a transaction for adding notes or points from startTick to endTick on the track and returns the clip they go
// in (see ClipPlacement::place). A new clip is added in the same transaction first.
inline ClipId beginPlacedEdit(UndoHistory& undoHistory, MidiSequence& sequence, int trackIndex, ClipId active,
                              int startTick, int endTick, const juce::String& transactionName)
{
    undoHistory.beginNewTransaction(transactionName);
    const auto& track = sequence.getTrack(trackIndex);
    const auto placed = ClipPlacement::place(track.getClips(), active, startTick, endTick, sequence.getTimeline());
    if (const auto* clip = std::get_if<ClipId>(&placed))
        return *clip;
    const auto& range = std::get<ClipPlacement::NewClip>(placed);
    auto* action = new ClipAddAction(&sequence, track.getId(), MidiClip{range.start, range.length, 0, {}});
    undoHistory.perform(action);
    return action->getClipId();
}
