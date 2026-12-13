#pragma once

#include "model/clip/ClipId.h"
#include <set>

// The first press of what may become a double-click on a clip.
struct FirstClipPress
{
    ClipId clip{};
    std::set<ClipId> selectionBefore;
    bool commandDown = false;
    bool shiftDown = false;
};
