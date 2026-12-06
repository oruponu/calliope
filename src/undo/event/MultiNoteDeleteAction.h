#pragma once

#include "model/MidiSequence.h"
#include <algorithm>
#include <functional>
#include <juce_data_structures/juce_data_structures.h>
#include <map>
#include <vector>

struct DeletedNoteInfo
{
    ClipId clip;
    int noteIndex;
    MidiNote note; // content ticks
};

class MultiNoteDeleteAction : public juce::UndoableAction
{
public:
    template <typename NoteRefSet>
    MultiNoteDeleteAction(MidiSequence* seq, const NoteRefSet& selectedNotes) : sequence(seq)
    {
        std::map<ClipId, std::vector<int>> byClip;
        for (const auto& ref : selectedNotes)
            byClip[ref.clip].push_back(ref.noteIndex);

        for (auto& [clip, indices] : byClip)
            std::sort(indices.begin(), indices.end(), std::greater<int>());

        for (const auto& [clip, indices] : byClip)
            for (int idx : indices)
                deletedNotes.push_back({clip, idx, seq->getClip(clip).getContent().notes[static_cast<size_t>(idx)]});
    }

    bool perform() override
    {
        MidiSequence::ChangeBatch batch(*sequence);
        for (const auto& info : deletedNotes)
            sequence->removeNote(info.clip, info.noteIndex);
        return true;
    }

    bool undo() override
    {
        MidiSequence::ChangeBatch batch(*sequence);
        for (auto it = deletedNotes.rbegin(); it != deletedNotes.rend(); ++it)
            sequence->insertNote(it->clip, it->noteIndex, it->note);
        return true;
    }

    int getSizeInUnits() override { return static_cast<int>(deletedNotes.size()); }

private:
    MidiSequence* sequence;
    std::vector<DeletedNoteInfo> deletedNotes;
};
