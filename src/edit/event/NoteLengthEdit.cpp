#include "edit/event/NoteLengthEdit.h"
#include <algorithm>
#include <limits>

std::vector<NoteEdit> NoteLengthEdit::edits(const std::vector<std::pair<NoteRef, MidiNote>>& notes, LengthEditMode mode,
                                            int value)
{
    std::vector<NoteEdit> result;
    result.reserve(notes.size());

    for (const auto& [ref, note] : notes)
    {
        long long length = note.duration;
        switch (mode)
        {
        case LengthEditMode::SetTo:
            length = value;
            break;
        case LengthEditMode::Add:
            length += value;
            break;
        case LengthEditMode::Subtract:
            length -= value;
            break;
        case LengthEditMode::Scale:
            length = (length * value + 50) / 100;
            break;
        }

        const long long maximumLength = static_cast<long long>(std::numeric_limits<int>::max()) - note.startTick;
        if (maximumLength < 1)
            continue;

        length = std::clamp(length, 1LL, maximumLength);
        if (length != note.duration)
            result.push_back({ref, {.endTick = note.startTick + static_cast<int>(length)}});
    }

    return result;
}
