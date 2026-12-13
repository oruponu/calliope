#pragma once

#include "model/MidiSequence.h"
#include "model/clip/ClipId.h"
#include <set>

struct ClipPress
{
    std::set<ClipId> selected;
    // A plain press on a clip of a multiple selection selects that clip alone on release, unless a drag starts.
    bool selectAloneOnRelease = false;
    // Whether the pressed clip is selected afterwards, so that it becomes the active clip.
    bool activates = false;
    bool operator==(const ClipPress&) const = default;
};

ClipPress pressClip(const std::set<ClipId>& current, ClipId clip, bool commandDown);
// The selection without the clips the sequence no longer has.
std::set<ClipId> existingClips(const MidiSequence& sequence, const std::set<ClipId>& selected);
