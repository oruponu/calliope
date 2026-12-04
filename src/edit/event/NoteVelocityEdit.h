#pragma once

#include "edit/event/NoteEdit.h"
#include "edit/event/NoteRef.h"
#include "edit/event/VelocityEditMode.h"
#include "model/event/MidiNote.h"
#include <utility>
#include <vector>

namespace NoteVelocityEdit
{
// Clamps calculated velocities to 1-127 and omits notes whose velocity would not change.
std::vector<NoteEdit> edits(const std::vector<std::pair<NoteRef, MidiNote>>& notes, VelocityEditMode mode, int value);
} // namespace NoteVelocityEdit
