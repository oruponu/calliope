#pragma once

#include "model/MidiSequence.h"
#include "model/clip/ClipId.h"
#include "undo/UndoHistory.h"
#include "undo/event/ClipSnapshot.h"
#include <juce_data_structures/juce_data_structures.h>
#include <utility>
#include <vector>

class ReplaceEventsAction : public juce::UndoableAction
{
public:
    // The events are in song ticks.
    ReplaceEventsAction(MidiSequence* seq, ClipId clipId, std::vector<MidiEvent> after)
        : sequence(seq), clip(clipId), after(std::move(after))
    {
    }

    bool perform() override
    {
        if (!sequence->locate(clip).has_value())
            return false;
        snapshot.clear();
        snapshot.take(*sequence, clip);
        sequence->setEvents(clip, after);
        return true;
    }

    bool undo() override
    {
        if (!sequence->locate(clip).has_value())
            return false;
        snapshot.restore(*sequence);
        return true;
    }

    int getSizeInUnits() override { return 1; }

private:
    MidiSequence* sequence;
    ClipId clip;
    std::vector<MidiEvent> after;
    ClipSnapshot snapshot;
};

inline void performReplaceEvents(UndoHistory& undoHistory, MidiSequence* sequence, const juce::String& transactionName,
                                 ClipId clip, std::vector<MidiEvent> after)
{
    undoHistory.beginNewTransaction(transactionName);
    undoHistory.perform(new ReplaceEventsAction(sequence, clip, std::move(after)));
}
