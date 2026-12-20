#pragma once

#include "edit/event/NoteRef.h"
#include "model/clip/ClipId.h"
#include <map>
#include <set>
#include <utility>

// Where notes that an edit moved between clips are now, for following references taken before the edit.
class NoteRelocations
{
public:
    // Both indices are from before the notes that went elsewhere are removed from their clips.
    void add(ClipId from, int fromIndex, ClipId to, int toIndex);
    NoteRef after(const NoteRef& ref) const;

private:
    std::map<std::pair<ClipId, int>, std::pair<ClipId, int>> moved;
    std::map<ClipId, std::set<int>> removed;
};
