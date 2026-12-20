#pragma once

#include "model/MidiSequence.h"
#include "model/TimedContents.h"
#include "undo/UndoHistory.h"
#include <juce_data_structures/juce_data_structures.h>
#include <utility>

class ReplaceTimedContentsAction : public juce::UndoableAction
{
public:
    ReplaceTimedContentsAction(MidiSequence* seq, TimedContents before, TimedContents after)
        : sequence(seq), before(std::move(before)), after(std::move(after))
    {
    }

    bool perform() override
    {
        if (performed)
        {
            sequence->restoreTimedContents(after);
            return true;
        }
        sequence->setTimedContents(after);
        // The first perform gives new clips their ids; redo must bring back the same ones.
        after = sequence->getTimedContents();
        performed = true;
        return true;
    }

    bool undo() override
    {
        sequence->restoreTimedContents(before);
        return true;
    }

    int getSizeInUnits() override { return 1; }

private:
    MidiSequence* sequence;
    TimedContents before;
    TimedContents after;
    bool performed = false;
};

inline void performReplaceTimedContents(UndoHistory& undoHistory, MidiSequence* sequence,
                                        const juce::String& transactionName, TimedContents before, TimedContents after)
{
    undoHistory.beginNewTransaction(transactionName);
    undoHistory.perform(new ReplaceTimedContentsAction(sequence, std::move(before), std::move(after)));
}
