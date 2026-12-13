#pragma once

#include "model/MidiSequence.h"
#include "model/clip/ClipId.h"
#include "model/clip/MidiClip.h"
#include "model/track/TrackId.h"
#include <juce_data_structures/juce_data_structures.h>
#include <optional>
#include <utility>

// Adds the clip on the first perform and puts it back with the same id on redo.
class ClipAddAction : public juce::UndoableAction
{
public:
    ClipAddAction(MidiSequence* seq, TrackId trackId, MidiClip newClip)
        : sequence(seq), track(trackId), clip(std::move(newClip))
    {
    }

    bool perform() override
    {
        const int trackIndex = sequence->indexOf(track);
        if (trackIndex < 0)
            return false;
        if (removed.has_value())
            sequence->insertClip(trackIndex, *removed);
        else
            clipId = sequence->addClip(trackIndex, clip);
        return true;
    }

    bool undo() override
    {
        if (!sequence->locate(clipId).has_value())
            return false;
        removed = sequence->removeClip(clipId);
        return true;
    }

    int getSizeInUnits() override { return 1; }

    // Valid after the first perform.
    ClipId getClipId() const { return clipId; }

private:
    MidiSequence* sequence;
    TrackId track;
    MidiClip clip;
    ClipId clipId{};
    // The clip as undo took it out, which is how redo puts it back.
    std::optional<MidiClip> removed;
};
