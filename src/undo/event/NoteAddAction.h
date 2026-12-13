#pragma once

#include "model/MidiSequence.h"
#include "undo/event/ClipSnapshot.h"
#include <juce_data_structures/juce_data_structures.h>

class NoteAddAction : public juce::UndoableAction
{
public:
    NoteAddAction(MidiSequence* seq, ClipId clipId, const MidiNote& songNote)
        : sequence(seq), clip(clipId), note(songNote)
    {
    }

    bool perform() override
    {
        snapshot.clear();
        snapshot.take(*sequence, clip);
        addedIndex = sequence->addNote(clip, note);
        return true;
    }

    bool undo() override
    {
        snapshot.restore(*sequence);
        return true;
    }

    int getSizeInUnits() override { return 1; }

    int getAddedIndex() const { return addedIndex; }

private:
    MidiSequence* sequence;
    ClipId clip;
    MidiNote note;
    int addedIndex = -1;
    ClipSnapshot snapshot;
};
