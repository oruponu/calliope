#pragma once

#include "model/MidiSequence.h"
#include "undo/event/ClipSnapshot.h"
#include <juce_data_structures/juce_data_structures.h>

class NoteModifyAction : public juce::UndoableAction
{
public:
    // Song ticks.
    NoteModifyAction(MidiSequence* seq, ClipId clipId, int noteIndex, const MidiNote& after)
        : sequence(seq), clip(clipId), noteIdx(noteIndex), afterNote(after)
    {
    }

    bool perform() override
    {
        snapshot.clear();
        snapshot.take(*sequence, clip);
        sequence->setNote(clip, noteIdx, afterNote);
        return true;
    }

    bool undo() override
    {
        snapshot.restore(*sequence);
        return true;
    }

    int getSizeInUnits() override { return 1; }

private:
    MidiSequence* sequence;
    ClipId clip;
    int noteIdx;
    MidiNote afterNote;
    ClipSnapshot snapshot;
};
