#pragma once

#include "model/MidiSequence.h"
#include <juce_data_structures/juce_data_structures.h>
#include <vector>

class MultiNoteAddAction : public juce::UndoableAction
{
public:
    // Content ticks.
    MultiNoteAddAction(MidiSequence* seq, ClipId clipId, const std::vector<MidiNote>& notesToAdd)
        : sequence(seq), clip(clipId), notes(notesToAdd)
    {
    }

    bool perform() override
    {
        addedStartIndex = static_cast<int>(sequence->getClip(clip).getContent().notes.size());
        MidiSequence::ChangeBatch batch(*sequence);
        for (const auto& note : notes)
            sequence->addNote(clip, note);
        return true;
    }

    bool undo() override
    {
        MidiSequence::ChangeBatch batch(*sequence);
        for (int i = static_cast<int>(notes.size()) - 1; i >= 0; --i)
            sequence->removeNote(clip, addedStartIndex + i);
        return true;
    }

    int getSizeInUnits() override { return static_cast<int>(notes.size()); }

    int getAddedStartIndex() const { return addedStartIndex; }
    int getAddedCount() const { return static_cast<int>(notes.size()); }

private:
    MidiSequence* sequence;
    ClipId clip;
    std::vector<MidiNote> notes;
    int addedStartIndex = 0;
};
