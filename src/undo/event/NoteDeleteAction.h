#pragma once

#include "model/MidiSequence.h"
#include <juce_data_structures/juce_data_structures.h>

class NoteDeleteAction : public juce::UndoableAction
{
public:
    NoteDeleteAction(MidiSequence* seq, ClipId clipId, int noteIndex) : sequence(seq), clip(clipId), noteIdx(noteIndex)
    {
    }

    bool perform() override
    {
        deletedNote = sequence->getClip(clip).getContent().notes[static_cast<size_t>(noteIdx)];
        sequence->removeNote(clip, noteIdx);
        return true;
    }

    bool undo() override
    {
        sequence->insertNote(clip, noteIdx, deletedNote);
        return true;
    }

    int getSizeInUnits() override { return 1; }

private:
    MidiSequence* sequence;
    ClipId clip;
    int noteIdx;
    MidiNote deletedNote;
};
