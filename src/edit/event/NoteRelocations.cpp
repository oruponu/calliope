#include "edit/event/NoteRelocations.h"
#include <iterator>

void NoteRelocations::add(ClipId from, int fromIndex, ClipId to, int toIndex)
{
    moved[{from, fromIndex}] = {to, toIndex};
    removed[from].insert(fromIndex);
}

NoteRef NoteRelocations::after(const NoteRef& ref) const
{
    if (ref.isRecorded())
        return ref;
    NoteRef result = ref;
    if (const auto it = moved.find({ref.clip, ref.noteIndex}); it != moved.end())
    {
        result.clip = it->second.first;
        result.noteIndex = it->second.second;
    }
    if (const auto it = removed.find(result.clip); it != removed.end())
        result.noteIndex -=
            static_cast<int>(std::distance(it->second.begin(), it->second.lower_bound(result.noteIndex)));
    return result;
}
