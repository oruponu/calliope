#pragma once

#include "edit/event/LengthEditMode.h"
#include "edit/event/NoteEdit.h"
#include "edit/event/NoteRef.h"
#include "model/event/MidiNote.h"
#include <utility>
#include <vector>

namespace NoteLengthEdit
{
// Keeps calculated lengths at one tick or more, caps their end at INT_MAX, and omits unchanged notes.
std::vector<NoteEdit> edits(const std::vector<std::pair<NoteRef, MidiNote>>& notes, LengthEditMode mode, int value);
} // namespace NoteLengthEdit
