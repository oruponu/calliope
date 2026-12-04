#pragma once

#include "edit/event/NoteEdit.h"
#include "edit/event/NoteRef.h"
#include "model/event/MidiNote.h"
#include <optional>
#include <utility>
#include <vector>

namespace NoteTranspose
{
// Returns nullopt so no note changes if any shifted pitch would leave 0-127. A zero-semitone shift returns an empty
// edit list.
std::optional<std::vector<NoteEdit>> bySemitones(const std::vector<std::pair<NoteRef, MidiNote>>& notes, int semitones);
} // namespace NoteTranspose
