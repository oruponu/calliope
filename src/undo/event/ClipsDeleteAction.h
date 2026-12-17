#pragma once

#include "model/MidiSequence.h"
#include "model/clip/ClipId.h"
#include "model/clip/MidiClip.h"
#include "model/track/TrackId.h"
#include "undo/event/RemovedClip.h"
#include <algorithm>
#include <juce_data_structures/juce_data_structures.h>
#include <utility>
#include <vector>

// Removes the clips the sequence still has and puts them back on their own tracks, found by id, on undo.
class ClipsDeleteAction : public juce::UndoableAction
{
public:
    ClipsDeleteAction(MidiSequence* seq, std::vector<ClipId> clipIds) : sequence(seq), clips(std::move(clipIds)) {}

    bool perform() override
    {
        removed.clear();
        MidiSequence::ChangeBatch batch(*sequence);
        for (const auto clip : clips)
        {
            const auto location = sequence->locate(clip);
            if (!location)
                continue;
            const TrackId track = sequence->getTrack(location->trackIndex).getId();
            removed.push_back({track, sequence->removeClip(clip)});
        }
        return !removed.empty();
    }

    bool undo() override
    {
        // All or none, so that a failed undo leaves no clip half put back.
        if (!std::ranges::all_of(removed, [this](const RemovedClip& r) { return sequence->indexOf(r.track) >= 0; }))
            return false;
        MidiSequence::ChangeBatch batch(*sequence);
        for (const auto& r : removed)
            sequence->insertClip(sequence->indexOf(r.track), r.clip);
        return true;
    }

    int getSizeInUnits() override { return static_cast<int>(clips.size()); }

private:
    MidiSequence* sequence;
    std::vector<ClipId> clips;
    std::vector<RemovedClip> removed;
};
