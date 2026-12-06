#pragma once

#include "model/MidiSequence.h"
#include <juce_data_structures/juce_data_structures.h>

class NoteAddAction : public juce::UndoableAction
{
public:
    NoteAddAction(MidiSequence* seq, ClipId clipId, const MidiNote& contentNote)
        : sequence(seq), clip(clipId), note(contentNote)
    {
    }

    bool perform() override
    {
        sequence->addNote(clip, note);
        addedIndex = static_cast<int>(sequence->getClip(clip).getContent().notes.size()) - 1;
        return true;
    }

    bool undo() override
    {
        sequence->removeNote(clip, addedIndex);
        return true;
    }

    int getSizeInUnits() override { return 1; }

    int getAddedIndex() const { return addedIndex; }

private:
    MidiSequence* sequence;
    ClipId clip;
    MidiNote note;
    int addedIndex = -1;
};
