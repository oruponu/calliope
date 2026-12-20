#pragma once

#include "edit/clip/ClipPlacement.h"
#include "model/MidiSequence.h"
#include "model/clip/ClipId.h"
#include "model/event/MidiNote.h"
#include "model/track/TrackId.h"
#include "undo/event/ClipChangeRecord.h"
#include "undo/event/PlacedNote.h"
#include <algorithm>
#include <juce_data_structures/juce_data_structures.h>
#include <utility>
#include <vector>

// Adds the notes in time order, each in the clip that ClipPlacement::place gives once the notes before it are in.
class PlaceNotesAction : public juce::UndoableAction
{
public:
    // The notes are in song ticks.
    PlaceNotesAction(MidiSequence* seq, TrackId trackId, ClipId activeClip, std::vector<MidiNote> notesToAdd)
        : sequence(seq), track(trackId), active(activeClip), notes(std::move(notesToAdd))
    {
        std::ranges::stable_sort(notes, {}, &MidiNote::startTick);
    }

    bool perform() override
    {
        if (performed)
            return record.redo(*sequence);
        const int trackIndex = sequence->indexOf(track);
        if (trackIndex < 0)
            return false;

        MidiSequence::ChangeBatch batch(*sequence);
        for (const auto& note : notes)
        {
            const ClipId clip =
                record.open(*sequence, trackIndex,
                            ClipPlacement::place(sequence->getTrack(trackIndex).getClips(), active, note.startTick,
                                                 note.endTick(), sequence->getTimeline()));
            placed.push_back({clip, sequence->addNote(clip, note)});
        }
        record.finish(*sequence);
        performed = true;
        return true;
    }

    bool undo() override { return record.undo(*sequence); }

    int getSizeInUnits() override { return static_cast<int>(notes.size()); }

    // In time order. Valid after the first perform.
    const std::vector<PlacedNote>& getPlaced() const { return placed; }

private:
    MidiSequence* sequence;
    TrackId track;
    ClipId active;
    std::vector<MidiNote> notes;
    ClipChangeRecord record;
    std::vector<PlacedNote> placed;
    bool performed = false;
};
