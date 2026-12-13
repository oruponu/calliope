#pragma once

#include "model/MidiSequence.h"
#include "undo/event/ClipSnapshot.h"
#include <algorithm>
#include <functional>
#include <juce_data_structures/juce_data_structures.h>
#include <map>
#include <vector>

class MultiNoteDeleteAction : public juce::UndoableAction
{
public:
    template <typename NoteRefSet>
    MultiNoteDeleteAction(MidiSequence* seq, const NoteRefSet& selectedNotes) : sequence(seq)
    {
        for (const auto& ref : selectedNotes)
            byClip[ref.clip].push_back(ref.noteIndex);
        // From the back, so that removing one note leaves the earlier indices in place.
        for (auto& [clip, indices] : byClip)
            std::sort(indices.begin(), indices.end(), std::greater<int>());
    }

    bool perform() override
    {
        snapshot.clear();
        MidiSequence::ChangeBatch batch(*sequence);
        for (const auto& [clip, indices] : byClip)
        {
            snapshot.take(*sequence, clip);
            for (int index : indices)
                sequence->removeNote(clip, index);
        }
        return true;
    }

    bool undo() override
    {
        snapshot.restore(*sequence);
        return true;
    }

    int getSizeInUnits() override
    {
        int units = 0;
        for (const auto& [clip, indices] : byClip)
            units += static_cast<int>(indices.size());
        return units;
    }

private:
    MidiSequence* sequence;
    std::map<ClipId, std::vector<int>> byClip;
    ClipSnapshot snapshot;
};
