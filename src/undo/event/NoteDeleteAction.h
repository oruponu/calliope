#pragma once

#include "model/MidiSequence.h"
#include "undo/event/ClipSnapshot.h"
#include <juce_data_structures/juce_data_structures.h>

class NoteDeleteAction : public juce::UndoableAction
{
public:
    NoteDeleteAction(MidiSequence* seq, ClipId clipId, int noteIndex) : sequence(seq), clip(clipId), noteIdx(noteIndex)
    {
    }

    bool perform() override
    {
        snapshot.clear();
        snapshot.take(*sequence, clip);
        sequence->removeNote(clip, noteIdx);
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
    ClipSnapshot snapshot;
};
