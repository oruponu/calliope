#pragma once

#include "edit/event/NoteLayer.h"
#include "model/clip/ClipId.h"
#include <compare>

struct NoteRef
{
    int trackIndex = -1;
    // The note's clip; empty for a recorded note.
    ClipId clip{};
    // The note's index in the clip's content, or its recorded note id when layer is Recording.
    int noteIndex = -1;
    NoteLayer layer = NoteLayer::Sequence;

    bool isValid() const { return trackIndex >= 0 && noteIndex >= 0; }
    bool isRecorded() const { return layer == NoteLayer::Recording; }
    auto operator<=>(const NoteRef&) const = default;
};
