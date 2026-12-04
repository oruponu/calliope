#include "edit/event/NoteTranspose.h"
#include "edit/event/NoteEdits.h"

std::optional<std::vector<NoteEdit>> NoteTranspose::bySemitones(const std::vector<std::pair<NoteRef, MidiNote>>& notes,
                                                                int semitones)
{
    if (semitones == 0)
        return std::vector<NoteEdit>{};

    std::vector<MidiNote> values;
    values.reserve(notes.size());
    for (const auto& note : notes)
        values.push_back(note.second);
    if (!NoteEdits::canShiftPitch(values, semitones))
        return std::nullopt;

    std::vector<NoteEdit> edits;
    edits.reserve(notes.size());
    for (const auto& [ref, note] : notes)
        edits.push_back({ref, {.noteNumber = note.noteNumber + semitones}});
    return edits;
}
