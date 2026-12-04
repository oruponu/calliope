#include "edit/event/NoteVelocityEdit.h"
#include <algorithm>
#include <cmath>

std::vector<NoteEdit> NoteVelocityEdit::edits(const std::vector<std::pair<NoteRef, MidiNote>>& notes,
                                              VelocityEditMode mode, int value)
{
    std::vector<NoteEdit> result;
    result.reserve(notes.size());

    for (const auto& [ref, note] : notes)
    {
        int velocity = note.velocity;
        switch (mode)
        {
        case VelocityEditMode::SetTo:
            velocity = value;
            break;
        case VelocityEditMode::Add:
            velocity += value;
            break;
        case VelocityEditMode::Scale:
            velocity = static_cast<int>(std::lround(velocity * value / 100.0));
            break;
        }

        velocity = std::clamp(velocity, 1, 127);
        if (velocity != note.velocity)
            result.push_back({ref, {.velocity = velocity}});
    }

    return result;
}
