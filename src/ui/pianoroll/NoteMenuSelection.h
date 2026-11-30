#pragma once

#include "edit/event/NoteRef.h"
#include <set>

namespace NoteMenuSelection
{
inline std::set<NoteRef> afterRightClick(const std::set<NoteRef>& selected, NoteRef clicked)
{
    if (selected.contains(clicked))
        return selected;
    return {clicked};
}
} // namespace NoteMenuSelection
