#pragma once

#include "model/MidiSequence.h"
#include "model/clip/ClipId.h"
#include "undo/UndoHistory.h"
#include <juce_data_structures/juce_data_structures.h>
#include <utility>
#include <vector>

class ReplaceEventsAction : public juce::UndoableAction
{
public:
    // The events are in content ticks.
    ReplaceEventsAction(MidiSequence* seq, ClipId clipId, std::vector<MidiEvent> before, std::vector<MidiEvent> after)
        : sequence(seq), clip(clipId), before(std::move(before)), after(std::move(after))
    {
    }

    bool perform() override { return replaceWith(after); }
    bool undo() override { return replaceWith(before); }
    int getSizeInUnits() override { return 1; }

private:
    bool replaceWith(const std::vector<MidiEvent>& events)
    {
        if (!sequence->locate(clip).has_value())
            return false;
        sequence->setEvents(clip, events);
        return true;
    }

    MidiSequence* sequence;
    ClipId clip;
    std::vector<MidiEvent> before;
    std::vector<MidiEvent> after;
};

inline void performReplaceEvents(UndoHistory& undoHistory, MidiSequence* sequence, const juce::String& transactionName,
                                 ClipId clip, std::vector<MidiEvent> before, std::vector<MidiEvent> after)
{
    undoHistory.beginNewTransaction(transactionName);
    undoHistory.perform(new ReplaceEventsAction(sequence, clip, std::move(before), std::move(after)));
}
