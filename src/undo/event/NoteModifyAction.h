#pragma once

#include "model/MidiSequence.h"
#include <juce_data_structures/juce_data_structures.h>

class NoteModifyAction : public juce::UndoableAction
{
public:
    // Content ticks.
    NoteModifyAction(MidiSequence* seq, ClipId clipId, int noteIndex, const MidiNote& before, const MidiNote& after)
        : sequence(seq), clip(clipId), noteIdx(noteIndex), beforeNote(before), afterNote(after)
    {
    }

    bool perform() override
    {
        sequence->setNote(clip, noteIdx, afterNote);
        return true;
    }

    bool undo() override
    {
        sequence->setNote(clip, noteIdx, beforeNote);
        return true;
    }

    int getSizeInUnits() override { return 1; }

private:
    MidiSequence* sequence;
    ClipId clip;
    int noteIdx;
    MidiNote beforeNote;
    MidiNote afterNote;
};
