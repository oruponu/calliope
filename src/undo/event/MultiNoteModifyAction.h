#pragma once

#include "edit/clip/ClipPlacement.h"
#include "edit/event/NoteRelocations.h"
#include "model/MidiSequence.h"
#include "model/clip/ClipId.h"
#include "undo/event/ClipChangeRecord.h"
#include "undo/event/NoteModification.h"
#include <algorithm>
#include <functional>
#include <juce_data_structures/juce_data_structures.h>
#include <map>
#include <set>
#include <utility>
#include <vector>

// Notes whose start changes go, in the order of their new starts, in the clips that ClipPlacement::placeMoved gives,
// and each placement sees what the ones before it did to the clips.
class MultiNoteModifyAction : public juce::UndoableAction
{
public:
    MultiNoteModifyAction(MidiSequence* seq, std::vector<NoteModification> mods) : sequence(seq), mods(std::move(mods))
    {
        std::ranges::stable_sort(this->mods, {}, [](const NoteModification& m) { return m.after.startTick; });
    }

    bool perform() override
    {
        if (performed)
            return record.redo(*sequence);
        if (!std::ranges::all_of(mods,
                                 [this](const NoteModification& m) { return sequence->locate(m.clip).has_value(); }))
            return false;

        MidiSequence::ChangeBatch batch(*sequence);
        std::map<ClipId, std::set<int, std::greater<>>> leaving;
        for (const auto& m : mods)
        {
            record.willChange(*sequence, m.clip);
            const ClipId target = clipFor(m);
            if (target == m.clip)
            {
                sequence->setNote(m.clip, m.noteIndex, m.after);
                continue;
            }
            relocations.add(m.clip, m.noteIndex, target, sequence->addNote(target, m.after));
            leaving[m.clip].insert(m.noteIndex);
        }
        for (const auto& [clip, indices] : leaving)
            for (const int index : indices)
                sequence->removeNote(clip, index);
        record.finish(*sequence);
        performed = true;
        return true;
    }

    bool undo() override { return record.undo(*sequence); }

    int getSizeInUnits() override { return static_cast<int>(mods.size()); }

    // Valid after the first perform.
    const NoteRelocations& getRelocations() const { return relocations; }

private:
    ClipId clipFor(const NoteModification& m)
    {
        const auto& clip = sequence->getClip(m.clip);
        const auto& before = clip.getContent().notes[static_cast<size_t>(m.noteIndex)];
        if (clip.toSongTick(before.startTick) == m.after.startTick)
            return m.clip;
        const int trackIndex = sequence->locate(m.clip)->trackIndex;
        return record.open(*sequence, trackIndex,
                           ClipPlacement::placeMoved(sequence->getTrack(trackIndex).getClips(), m.clip,
                                                     m.after.startTick, m.after.endTick(), sequence->getTimeline()));
    }

    MidiSequence* sequence;
    std::vector<NoteModification> mods;
    ClipChangeRecord record;
    NoteRelocations relocations;
    bool performed = false;
};
