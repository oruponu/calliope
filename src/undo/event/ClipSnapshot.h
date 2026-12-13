#pragma once

#include "model/MidiSequence.h"
#include "model/clip/ClipId.h"
#include "model/clip/MidiClip.h"
#include <algorithm>
#include <vector>

// The clips an edit is about to change, as they were, so that undo can put them back whole: range, offset and
// content ticks included.
class ClipSnapshot
{
public:
    void clear() { clips.clear(); }

    void take(const MidiSequence& sequence, ClipId id)
    {
        if (std::ranges::none_of(clips, [id](const MidiClip& clip) { return clip.getId() == id; }))
            clips.push_back(sequence.getClip(id));
    }

    void restore(MidiSequence& sequence) const
    {
        MidiSequence::ChangeBatch batch(sequence);
        for (const auto& clip : clips)
            if (sequence.locate(clip.getId()).has_value())
                sequence.restoreClip(clip);
    }

private:
    std::vector<MidiClip> clips;
};
