#pragma once

#include "edit/clip/ClipPlacement.h"
#include <optional>

// A clip a command drag in the lanes is drawing. range is empty until the drag starts.
struct ClipDraft
{
    int row = 0;
    int pressTick = 0;
    std::optional<ClipPlacement::NewClip> range;
};
