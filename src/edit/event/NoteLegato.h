#pragma once

#include "edit/event/LegatoMode.h"
#include "edit/event/NoteEdit.h"
#include "edit/event/NoteRef.h"
#include "model/event/MidiNote.h"
#include <utility>
#include <vector>

namespace NoteLegato
{
// Aims each selected note's end at the earliest later start among trackNotes on its track, plus overlap; Legato only
// lengthens towards it, FixOverlaps only shortens, Both does either. Notes with no later start keep theirs. A positive
// overlap stops at the next note of the same pitch on the track. Lengths stay at one tick or more, ends stay within
// int, and unchanged notes are omitted. trackNotes holds every note on the selected notes' tracks.
std::vector<NoteEdit> edits(const std::vector<std::pair<NoteRef, MidiNote>>& selected,
                            const std::vector<std::pair<NoteRef, MidiNote>>& trackNotes, LegatoMode mode, int overlap);
} // namespace NoteLegato
