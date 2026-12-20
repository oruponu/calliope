#pragma once

#include "edit/clip/ClipPlacement.h"
#include "model/MidiSequence.h"
#include "model/clip/ClipId.h"
#include "model/clip/MidiClip.h"
#include "model/track/TrackId.h"
#include <algorithm>
#include <map>
#include <ranges>
#include <variant>
#include <vector>

// Whole copies of the clips one action changed or added, so that undo and redo can put them back with the same ids.
class ClipChangeRecord
{
public:
    void willChange(const MidiSequence& sequence, ClipId id)
    {
        if (!added.contains(id) && !std::ranges::contains(before, id, &MidiClip::getId))
            before.push_back(sequence.getClip(id));
    }

    ClipId addClip(MidiSequence& sequence, int trackIndex, ClipPlacement::NewClip range)
    {
        const ClipId id = sequence.addClip(trackIndex, MidiClip{range.start, range.length, 0, {}});
        added[id] = sequence.getTrack(trackIndex).getId();
        return id;
    }

    ClipId open(MidiSequence& sequence, int trackIndex, const std::variant<ClipId, ClipPlacement::NewClip>& placed)
    {
        if (const auto* range = std::get_if<ClipPlacement::NewClip>(&placed))
            return addClip(sequence, trackIndex, *range);
        const ClipId clip = std::get<ClipId>(placed);
        willChange(sequence, clip);
        return clip;
    }

    // To be called once the action has made all its changes.
    void finish(const MidiSequence& sequence)
    {
        after.clear();
        for (const auto& clip : before)
            after.push_back(sequence.getClip(clip.getId()));
        for (const auto id : added | std::views::keys)
            after.push_back(sequence.getClip(id));
    }

    bool undo(MidiSequence& sequence) const
    {
        if (!std::ranges::all_of(after, [&](const MidiClip& clip) { return hasClip(sequence, clip.getId()); }))
            return false;
        MidiSequence::ChangeBatch batch(sequence);
        for (const auto id : added | std::views::keys)
            sequence.removeClip(id);
        for (const auto& clip : before)
            sequence.restoreClip(clip);
        return true;
    }

    bool redo(MidiSequence& sequence) const
    {
        if (!std::ranges::all_of(before, [&](const MidiClip& clip) { return hasClip(sequence, clip.getId()); }) ||
            !std::ranges::all_of(added | std::views::values,
                                 [&](TrackId track) { return sequence.indexOf(track) >= 0; }))
            return false;
        MidiSequence::ChangeBatch batch(sequence);
        for (const auto& clip : after)
        {
            if (const auto it = added.find(clip.getId()); it != added.end())
                sequence.insertClip(sequence.indexOf(it->second), clip);
            else
                sequence.restoreClip(clip);
        }
        return true;
    }

private:
    static bool hasClip(const MidiSequence& sequence, ClipId id) { return sequence.locate(id).has_value(); }

    std::vector<MidiClip> before;
    std::vector<MidiClip> after;
    std::map<ClipId, TrackId> added;
};
